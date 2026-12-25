// Message tipinin alan arama davranışını sınar.
#include <flightlog/message.hpp>

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <stdexcept>
#include <vector>

using flightlog::FieldValue;
using flightlog::Message;
using flightlog::MessageSchema;

namespace {

// Bir sayı ve bir metin alanı olan örnek batarya mesajı üretir.
Message makeBatteryMessage() {
    // Örnek mesajın şeması
    const auto schema = std::make_shared<MessageSchema>(MessageSchema{"BAT", {"Volt", "Name"}});
    return Message(schema, {12.5, std::string("ana")});
}

}  // namespace

TEST_CASE("Message alanlara adıyla erişir", "[message]") {
    // Sınanan mesaj
    const Message message = makeBatteryMessage();

    CHECK(message.name() == "BAT");
    CHECK(message.values().size() == 2);
    CHECK(message.number("Volt") == 12.5);
    CHECK(message.text("Name") == "ana");
}

TEST_CASE("Message uyuşmayan tipte veya olmayan alanda değer uydurmaz", "[message]") {
    // Sınanan mesaj
    const Message message = makeBatteryMessage();

    CHECK_FALSE(message.number("Name").has_value());
    CHECK_FALSE(message.text("Volt").has_value());
    CHECK(message.find("Missing") == nullptr);
    CHECK_FALSE(message.number("Missing").has_value());
}

TEST_CASE("Message tam sayı alanlarını da sayı olarak verir", "[message]") {
    // İşaretli, işaretsiz ve dizi alanı olan şema
    const auto schema = std::make_shared<MessageSchema>(MessageSchema{"T", {"Signed", "Unsigned", "Array"}});
    // Sınanan mesaj
    const Message message(schema, {std::int64_t{-3}, std::uint64_t{7}, std::vector<std::int16_t>{1, 2}});

    CHECK(message.number("Signed") == -3.0);
    CHECK(message.number("Unsigned") == 7.0);
    CHECK_FALSE(message.number("Array").has_value());
}

TEST_CASE("Message değer sayısı şemayla uyuşmazsa kurulmaz", "[message]") {
    // İki alanlı şema
    const auto schema = std::make_shared<MessageSchema>(MessageSchema{"BAT", {"Volt", "Name"}});

    CHECK_THROWS_AS(Message(schema, {12.5}), std::invalid_argument);
}
