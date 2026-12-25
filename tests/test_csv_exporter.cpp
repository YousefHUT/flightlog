// Değerlerin metne çevrilmesini ve CSV kurallarını sınar.
#include "export/csv_exporter.hpp"
#include "export/value_formatter.hpp"

#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>

using flightlog::CsvExporter;
using flightlog::FieldValue;
using flightlog::formatValue;
using flightlog::Message;
using flightlog::MessageSchema;

namespace {

// Tek metin alanı olan, NOTE adlı mesaj üretir.
Message makeNote(const std::string& text) {
    return Message(std::make_shared<MessageSchema>(MessageSchema{"NOTE", {"Text"}}), {text});
}

// Verilen mesajların CSV çıktısını döndürür. messageName: dışa aktarılacak tip
std::string exportCsv(const std::string& messageName, const std::vector<Message>& messages) {
    // CSV'nin yazıldığı tampon
    std::ostringstream output;
    // Sınanan dışa aktarıcı
    CsvExporter exporter(messageName, [&output]() -> std::ostream& { return output; });
    // message: verilen mesajlardan biri
    for (const Message& message : messages) {
        exporter.onMessage(message);
    }
    return output.str();
}

}  // namespace

TEST_CASE("formatValue değeri kayıpsız ve kısa yazar", "[export]") {
    CHECK(formatValue(FieldValue{std::int64_t{-5}}) == "-5");
    CHECK(formatValue(FieldValue{std::numeric_limits<std::uint64_t>::max()}) == "18446744073709551615");
    CHECK(formatValue(FieldValue{12.34}) == "12.34");
    CHECK(formatValue(FieldValue{static_cast<double>(0.1F)}) == "0.10000000149011612");
    CHECK(formatValue(FieldValue{-122.3}) == "-122.3");
    CHECK(formatValue(FieldValue{std::numeric_limits<double>::quiet_NaN()}) == "nan");
    CHECK(formatValue(FieldValue{std::string("RTL")}) == "RTL");
    CHECK(formatValue(FieldValue{std::vector<std::int16_t>{1, -1, 0}}) == "1 -1 0");
}

TEST_CASE("CsvExporter başlık ve satırları yazar, diğer tipleri atlar", "[export]") {
    // İki alanlı şema
    const auto schema = std::make_shared<MessageSchema>(MessageSchema{"BAT", {"TimeUS", "Volt"}});

    CHECK(exportCsv("BAT", {Message(schema, {std::uint64_t{1}, 12.5}), makeNote("x"), Message(schema, {std::uint64_t{2}, 11.0})}) ==
          "TimeUS,Volt\n1,12.5\n2,11\n");
}

TEST_CASE("CsvExporter özel karakterli metni tırnak içine alır", "[export]") {
    CHECK(exportCsv("NOTE", {makeNote("a,b")}) == "Text\n\"a,b\"\n");
    CHECK(exportCsv("NOTE", {makeNote("a\"b")}) == "Text\n\"a\"\"b\"\n");
    CHECK(exportCsv("NOTE", {makeNote("a\nb")}) == "Text\n\"a\nb\"\n");
    CHECK(exportCsv("NOTE", {makeNote("a\rb")}) == "Text\n\"a\rb\"\n");
}

TEST_CASE("CsvExporter çıktıyı ancak ilk satırda açar ve satırları sayar", "[export]") {
    // Çıktının kaç kez açıldığı
    int openCount = 0;
    // CSV'nin yazıldığı tampon
    std::ostringstream output;
    // Sınanan dışa aktarıcı
    CsvExporter exporter("NOTE", [&]() -> std::ostream& {
        ++openCount;
        return output;
    });

    CHECK(openCount == 0);
    exporter.onMessage(makeNote("a"));
    exporter.onMessage(makeNote("b"));
    CHECK(openCount == 1);
    CHECK(exporter.rowCount() == 2);
}

TEST_CASE("CsvExporter log içinde değişen mesaj düzenini reddeder", "[export]") {
    // Aynı adlı ama farklı alanlı ikinci mesaj
    const Message changed(std::make_shared<MessageSchema>(MessageSchema{"NOTE", {"Text", "Extra"}}),
                          {std::string("a"), std::string("b")});

    CHECK_THROWS_AS(exportCsv("NOTE", {makeNote("a"), changed}), std::runtime_error);
}
