// Akan okuyucuyu sağlam, bozuk ve kesik loglarla sınar.
#include <flightlog/dataflash_reader.hpp>

#include "support/log_builder.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <memory>
#include <random>
#include <string>
#include <vector>

using flightlog::LogReader;
using flightlog::makeDataflashReader;
using flightlog::MemoryByteSource;
using flightlog::Message;
using flightlog::ReadStatistics;
using flightlog::testing::Bytes;
using flightlog::testing::concat;
using flightlog::testing::LogBuilder;
using flightlog::testing::toBytes;

namespace {

// Testlerde kullanılan MODE mesajının tip numarası
constexpr std::uint8_t kModeTypeId = 150;

// Bir logun okunmasından çıkan her şey.
struct ReadResult {
    std::vector<Message> messages;  // Okunan mesajlar
    ReadStatistics statistics;      // Okuyucunun sayaçları
};

// bytes'ı sonuna kadar okur.
ReadResult readAll(const Bytes& bytes) {
    // Sınanan okuyucu
    const std::unique_ptr<LogReader> reader = makeDataflashReader(std::make_unique<MemoryByteSource>(bytes));
    // Toplanan sonuç
    ReadResult result{};
    // Sıradaki mesaj
    Message message;
    while (reader->next(message)) {
        result.messages.push_back(message);
    }
    result.statistics = reader->statistics();
    return result;
}

// time mikrosaniyesinde modeNumber moduna geçişin gövdesini kurar.
Bytes modeBody(std::uint64_t time, std::uint8_t modeNumber) {
    return concat({toBytes(time), {modeNumber, modeNumber, 1}});
}

// MODE tipini tanımlayan FMT mesajıyla başlayan log kurucusu döndürür.
LogBuilder logWithModeFormat() {
    // Kurulan log
    LogBuilder builder;
    builder.addFormat(kModeTypeId, "MODE", "QMBB", "TimeUS,Mode,ModeNum,Rsn", 14);
    return builder;
}

}  // namespace

TEST_CASE("DataflashReader mesajları sırayla çözer", "[reader]") {
    // Okuma sonucu
    const ReadResult result =
        readAll(logWithModeFormat().addMessage(kModeTypeId, modeBody(1000, 4)).addMessage(kModeTypeId, modeBody(2000, 6)).build());

    REQUIRE(result.messages.size() == 3);
    CHECK(result.messages[0].name() == "FMT");
    CHECK(result.messages[0].text("Name") == "MODE");
    CHECK(result.messages[1].name() == "MODE");
    CHECK(result.messages[1].number("TimeUS") == 1000.0);
    CHECK(result.messages[1].number("ModeNum") == 4.0);
    CHECK(result.messages[2].number("ModeNum") == 6.0);
    CHECK(result.statistics.messageCount == 3);
    CHECK(result.statistics.skippedBytes == 0);
    CHECK_FALSE(result.statistics.truncated);
}

TEST_CASE("DataflashReader çöpe dayanan mesajı da güvenmeyip atlar", "[reader]") {
    // İki mesaj arasında 5 çöp bayt olan logun sonucu. Bozulmanın ilk mesajın içinde başlayıp
    // başlamadığı bilinemez; bu yüzden 14 baytlık mesaj da atlanır.
    const ReadResult result = readAll(logWithModeFormat()
                                          .addMessage(kModeTypeId, modeBody(1000, 4))
                                          .addRaw({0x00, 0xA3, 0x11, 0x95, 0xFF})
                                          .addMessage(kModeTypeId, modeBody(2000, 6))
                                          .build());

    REQUIRE(result.messages.size() == 2);
    CHECK(result.messages[1].number("ModeNum") == 6.0);
    CHECK(result.statistics.skippedBytes == 19);
}

TEST_CASE("DataflashReader ortasından veri silinmiş mesajı uydurmaz", "[reader]") {
    // İlk MODE mesajının son 4 baytı silinmiş; gövdesi sonraki mesajın başını yutuyor
    Bytes damagedBody = modeBody(1000, 4);
    damagedBody.resize(damagedBody.size() - 4);
    // Okuma sonucu
    const ReadResult result = readAll(logWithModeFormat()
                                          .addMessage(kModeTypeId, damagedBody)
                                          .addMessage(kModeTypeId, modeBody(2000, 6))
                                          .addMessage(kModeTypeId, modeBody(3000, 9))
                                          .build());

    REQUIRE(result.messages.size() == 3);
    CHECK(result.messages[1].number("TimeUS") == 2000.0);
    CHECK(result.messages[2].number("TimeUS") == 3000.0);
}

TEST_CASE("DataflashReader ardışık 0xA3 baytlarında gerçek başlığı kaçırmaz", "[reader]") {
    // Başlıktan hemen önce fazladan 0xA3 olan logun sonucu
    const ReadResult result = readAll(logWithModeFormat().addRaw({0xA3}).addMessage(kModeTypeId, modeBody(1000, 4)).build());

    CHECK(result.messages.size() == 2);
    CHECK(result.statistics.skippedBytes == 1);
}

TEST_CASE("DataflashReader tanımsız tipteki mesajı atlanmış bayt sayar", "[reader]") {
    // 0x77 tipi hiç tanımlanmamış olan logun sonucu
    const ReadResult result = readAll(
        logWithModeFormat().addMessage(0x77, {1, 2, 3, 4}).addMessage(kModeTypeId, modeBody(1000, 4)).build());

    REQUIRE(result.messages.size() == 2);
    CHECK(result.statistics.skippedBytes == 7);
}

TEST_CASE("DataflashReader çözülemeyen mesajı uzunluğu kadar atlar", "[reader]") {
    // 'x' diye bir alan tipi olmadığı için BAD çözülemez; gövdesi sahte bir başlık içerir
    const ReadResult result = readAll(logWithModeFormat()
                                          .addFormat(151, "BAD", "x", "Value", 7)
                                          .addMessage(151, {0xA3, 0x95, kModeTypeId, 0x00})
                                          .addMessage(kModeTypeId, modeBody(1000, 4))
                                          .build());

    REQUIRE(result.messages.size() == 3);
    CHECK(result.messages[2].number("ModeNum") == 4.0);
    CHECK(result.statistics.undecodedMessages == 1);
    CHECK(result.statistics.skippedBytes == 0);
}

TEST_CASE("DataflashReader yarım kalmış logun okunan kısmını verir", "[reader]") {
    // Son mesajı kesilecek log
    Bytes bytes =
        logWithModeFormat().addMessage(kModeTypeId, modeBody(1000, 4)).addMessage(kModeTypeId, modeBody(2000, 6)).build();
    bytes.resize(bytes.size() - 5);
    // Okuma sonucu
    const ReadResult result = readAll(bytes);

    CHECK(result.messages.size() == 2);
    CHECK(result.statistics.truncated);
    CHECK(result.statistics.skippedBytes == 0);
}

TEST_CASE("DataflashReader sonda kalan yarım başlığı atlanmış sayar", "[reader]") {
    // Sonunda tip numarası olmayan başlık bulunan logun sonucu
    const ReadResult result = readAll(logWithModeFormat().addRaw({0xA3, 0x95}).build());

    CHECK(result.messages.size() == 1);
    CHECK(result.statistics.skippedBytes == 2);
    CHECK_FALSE(result.statistics.truncated);
}

TEST_CASE("DataflashReader boş logda hemen biter", "[reader]") {
    // Boş logun sonucu
    const ReadResult result = readAll({});

    CHECK(result.messages.empty());
    CHECK(result.statistics.messageCount == 0);
    CHECK_FALSE(result.statistics.truncated);
}

TEST_CASE("DataflashReader rastgele veride çökmez ve her baytı hesaba katar", "[reader]") {
    // Rastgele üretecin tohumu
    const int seed = GENERATE(range(1, 21));
    CAPTURE(seed);
    // Tekrarlanabilir rastgele üreteç
    std::mt19937 generator(static_cast<std::mt19937::result_type>(seed));
    // Üretilen log
    LogBuilder builder = logWithModeFormat();
    // Başlık baytlarını sık üreten rastgele içerik
    Bytes noise(64 * 1024);
    // noiseByte: doldurulan bayt
    for (std::uint8_t& noiseByte : noise) {
        // 0-7 arası seçim: 0 ve 1 başlık baytlarını üretir
        const auto choice = generator() % 8;
        noiseByte = choice == 0 ? 0xA3 : choice == 1 ? 0x95 : static_cast<std::uint8_t>(generator());
    }
    // Okuma sonucu
    const ReadResult result = readAll(builder.addRaw(noise).build());

    CHECK(result.statistics.messageCount == result.messages.size());
    CHECK(result.statistics.skippedBytes > 0);
    CHECK(result.statistics.skippedBytes <= noise.size());
}
