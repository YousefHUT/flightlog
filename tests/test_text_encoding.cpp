// UTF-8 denetimini ve Latin-1 dönüşümünü sınar.
#include "core/text_encoding.hpp"

#include <catch2/catch_test_macros.hpp>

using flightlog::isValidUtf8;
using flightlog::toUtf8;

TEST_CASE("isValidUtf8 bozuk dizileri reddeder", "[text_encoding]") {
    CHECK(isValidUtf8(""));
    CHECK(isValidUtf8("GPS \xC3\xBC \xE2\x82\xAC \xF0\x9F\x9A\x81"));
    CHECK_FALSE(isValidUtf8("\xC3"));              // devam baytı eksik
    CHECK_FALSE(isValidUtf8("\x80"));              // tek başına devam baytı
    CHECK_FALSE(isValidUtf8("\xC0\xAF"));          // gereğinden uzun yazım
    CHECK_FALSE(isValidUtf8("\xED\xA0\x80"));      // UTF-16 vekil kodu
    CHECK_FALSE(isValidUtf8("\xF4\x90\x80\x80"));  // Unicode aralığının dışı
}

TEST_CASE("toUtf8 yalnızca geçersiz metni dönüştürür", "[text_encoding]") {
    CHECK(toUtf8("\xC3\xBC") == "\xC3\xBC");
    CHECK(toUtf8("25\xB0") == "25\xC2\xB0");
    CHECK(toUtf8("\xE9t\xE9") == "\xC3\xA9t\xC3\xA9");
}
