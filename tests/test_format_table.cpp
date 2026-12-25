// FMT mesajlarından şema tablosu kurulmasını sınar.
#include "dataflash/format_table.hpp"

#include "support/log_builder.hpp"

#include <catch2/catch_test_macros.hpp>

using flightlog::dataflash::FormatEntry;
using flightlog::dataflash::FormatTable;
using flightlog::testing::formatBody;

TEST_CASE("FormatTable FMT mesajının kendisini baştan bilir", "[format_table]") {
    // Hiç kayıt yapılmamış tablo
    const FormatTable table;
    // FMT mesajının kaydı
    const FormatEntry* const entry = table.find(128);

    REQUIRE(entry != nullptr);
    CHECK(entry->bodyLength == 86);
    CHECK(entry->decodable);
    CHECK(entry->schema->name == "FMT");
    CHECK(entry->schema->fieldNames == std::vector<std::string>{"Type", "Length", "Name", "Format", "Columns"});
    CHECK(table.find(129) == nullptr);
}

TEST_CASE("FormatTable yeni mesaj tipini kaydeder", "[format_table]") {
    // Sınanan tablo
    FormatTable table;

    REQUIRE(table.registerFormat(formatBody(150, 14, "MODE", "QMBB", "TimeUS,Mode,ModeNum,Rsn").data()));
    // Kaydedilen MODE tipi
    const FormatEntry* const entry = table.find(150);
    REQUIRE(entry != nullptr);
    CHECK(entry->bodyLength == 11);
    CHECK(entry->decodable);
    CHECK(entry->typeCodes == "QMBB");
    CHECK(entry->schema->name == "MODE");
    CHECK(entry->schema->fieldNames == std::vector<std::string>{"TimeUS", "Mode", "ModeNum", "Rsn"});
}

TEST_CASE("FormatTable başlıktan kısa uzunluğu reddeder", "[format_table]") {
    // Sınanan tablo
    FormatTable table;

    CHECK_FALSE(table.registerFormat(formatBody(150, 2, "BAD", "B", "A").data()));
    CHECK(table.find(150) == nullptr);
}

TEST_CASE("FormatTable tutarsız tanımı çözülemez işaretler", "[format_table]") {
    // Sınanan tablo
    FormatTable table;

    CHECK(table.registerFormat(formatBody(150, 20, "LEN", "QMBB", "TimeUS,Mode,ModeNum,Rsn").data()));
    CHECK(table.registerFormat(formatBody(151, 12, "TYPE", "Qx", "TimeUS,X").data()));
    CHECK(table.registerFormat(formatBody(152, 6, "COLS", "BBB", "A,B").data()));

    // typeId: tutarsız tanımlanmış tiplerden biri
    for (const std::uint8_t typeId : {150, 151, 152}) {
        CAPTURE(typeId);
        REQUIRE(table.find(typeId) != nullptr);
        CHECK_FALSE(table.find(typeId)->decodable);
    }
    CHECK(table.find(150)->bodyLength == 17);
}

TEST_CASE("FormatTable aynı numaranın son tanımını kullanır", "[format_table]") {
    // Sınanan tablo
    FormatTable table;

    table.registerFormat(formatBody(150, 4, "OLD", "B", "A").data());
    table.registerFormat(formatBody(150, 5, "NEW", "H", "B").data());

    CHECK(table.find(150)->schema->name == "NEW");
    CHECK(table.find(150)->bodyLength == 2);
}

TEST_CASE("FormatTable bozuk bir FMT tanımının FMT'yi değiştirmesine izin vermez", "[format_table]") {
    // Sınanan tablo
    FormatTable table;

    CHECK(table.registerFormat(formatBody(128, 10, "FMT", "BBB", "A,B,C").data()));
    CHECK(table.find(128)->bodyLength == 86);
}
