#include "dataflash/field_decoder.hpp"

#include "core/text_encoding.hpp"

#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace flightlog::dataflash {

namespace {

// 'a' tipindeki dizinin eleman sayısı
constexpr std::size_t kArrayLength = 32;
// 'c', 'C', 'e', 'E' tiplerinin böleni
constexpr double kCentiDivisor = 100.0;
// 'L' tipinin (enlem/boylam) böleni
constexpr double kCoordinateDivisor = 1e7;

// fieldBytes'taki küçük uçlu (little-endian) tam sayıyı okur.
// Baytlar kaydırılarak birleştirildiği için sonuç bilgisayarın bayt sırasına bağlı değildir.
// Integer: okunacak tam sayı tipi
template <typename Integer>
Integer readLittleEndian(const std::uint8_t* fieldBytes) {
    // Birleştirilen bitler
    std::uint64_t bits = 0;
    // index: en düşük anlamlıdan başlayarak baytın sırası
    for (std::size_t index = 0; index < sizeof(Integer); ++index) {
        bits |= static_cast<std::uint64_t>(fieldBytes[index]) << (8 * index);
    }
    return static_cast<Integer>(static_cast<std::make_unsigned_t<Integer>>(bits));
}

// Tam sayı alanını, işaretine göre int64 veya uint64 olarak çözer.
template <typename Integer>
FieldValue decodeInteger(const std::uint8_t* fieldBytes) {
    // Hem int8_t hem int64_t gibi tipleri tek tipe genişletir
    using Wide = std::conditional_t<std::is_signed_v<Integer>, std::int64_t, std::uint64_t>;
    return static_cast<Wide>(readLittleEndian<Integer>(fieldBytes));
}

// 100'e bölünerek saklanan tam sayıyı çözer.
// Çarpma yerine bölme kullanılır: 1234 / 100, 12.34'e en yakın double'ı verir.
template <typename Integer>
FieldValue decodeCenti(const std::uint8_t* fieldBytes) {
    return static_cast<double>(readLittleEndian<Integer>(fieldBytes)) / kCentiDivisor;
}

// 10 milyona bölünerek saklanan enlem veya boylamı derece olarak çözer.
FieldValue decodeCoordinate(const std::uint8_t* fieldBytes) {
    return static_cast<double>(readLittleEndian<std::int32_t>(fieldBytes)) / kCoordinateDivisor;
}

// IEEE 754 ondalıklı sayısını çözer.
// Real: float veya double; Bits: aynı boyuttaki işaretsiz tam sayı
template <typename Real, typename Bits>
FieldValue decodeReal(const std::uint8_t* fieldBytes) {
    static_assert(sizeof(Real) == sizeof(Bits));
    // Sayının ham bitleri
    const Bits bits = readLittleEndian<Bits>(fieldBytes);
    // Bitlerin ondalıklı sayı olarak yorumu
    Real value;
    std::memcpy(&value, &bits, sizeof(value));
    return static_cast<double>(value);
}

// 16 bitlik ondalıklı sayıyı (IEEE 754 binary16) çözer; C++17'de hazır tipi yoktur.
FieldValue decodeHalf(const std::uint8_t* fieldBytes) {
    // Sayının ham bitleri: 1 işaret, 5 üs, 10 kesir
    const auto bits = readLittleEndian<std::uint16_t>(fieldBytes);
    // İşaret biti 1 ise sayı eksidir
    const double sign = (bits & 0x8000U) != 0 ? -1.0 : 1.0;
    // Kaydırılmış üs değeri
    const int exponent = (bits >> 10) & 0x1F;
    // Kesir bitleri
    const int fraction = bits & 0x3FF;
    if (exponent == 0x1F) {
        return fraction != 0 ? std::numeric_limits<double>::quiet_NaN()
                             : sign * std::numeric_limits<double>::infinity();
    }
    if (exponent == 0) {
        return sign * std::ldexp(fraction, -24);
    }
    return sign * std::ldexp(0x400 + fraction, exponent - 25);
}

// İlk sıfır baytında ya da alanın sonunda biten metni çözer.
// Length: alanın bayt cinsinden boyutu
template <std::size_t Length>
FieldValue decodeText(const std::uint8_t* fieldBytes) {
    // Alanın karakter olarak görünümü
    const char* const characters = reinterpret_cast<const char*>(fieldBytes);
    // Metni bitiren sıfır baytı; yoksa nullptr
    const void* const terminator = std::memchr(characters, '\0', Length);
    // Metnin gerçek uzunluğu
    const std::size_t textLength =
        terminator == nullptr ? Length : static_cast<std::size_t>(static_cast<const char*>(terminator) - characters);
    return toUtf8(std::string_view(characters, textLength));
}

// 32 elemanlı int16 dizisini çözer.
FieldValue decodeArray(const std::uint8_t* fieldBytes) {
    // Çözülen elemanlar
    std::vector<std::int16_t> elements(kArrayLength);
    // index: elemanın dizideki sırası
    for (std::size_t index = 0; index < kArrayLength; ++index) {
        elements[index] = readLittleEndian<std::int16_t>(fieldBytes + index * sizeof(std::int16_t));
    }
    return elements;
}

// Bir alan tipinin tablodaki tanımı.
struct FieldType {
    char typeCode;                             // FMT mesajındaki tip karakteri
    std::size_t size;                          // Bayt cinsinden boyut
    FieldValue (*decode)(const std::uint8_t*);  // Baytları değere çeviren fonksiyon
};

// Tüm alan tipleri. Kaynak: ArduPilot AP_Logger/LogStructure.h; 'g' pymavlink DFReader.py'den.
constexpr std::array<FieldType, 21> kFieldTypes{{
    {'a', kArrayLength * sizeof(std::int16_t), decodeArray},
    {'b', 1, decodeInteger<std::int8_t>},
    {'B', 1, decodeInteger<std::uint8_t>},
    {'g', 2, decodeHalf},
    {'h', 2, decodeInteger<std::int16_t>},
    {'H', 2, decodeInteger<std::uint16_t>},
    {'i', 4, decodeInteger<std::int32_t>},
    {'I', 4, decodeInteger<std::uint32_t>},
    {'f', 4, decodeReal<float, std::uint32_t>},
    {'d', 8, decodeReal<double, std::uint64_t>},
    {'n', 4, decodeText<4>},
    {'N', 16, decodeText<16>},
    {'Z', 64, decodeText<64>},
    {'c', 2, decodeCenti<std::int16_t>},
    {'C', 2, decodeCenti<std::uint16_t>},
    {'e', 4, decodeCenti<std::int32_t>},
    {'E', 4, decodeCenti<std::uint32_t>},
    {'L', 4, decodeCoordinate},
    {'M', 1, decodeInteger<std::uint8_t>},
    {'q', 8, decodeInteger<std::int64_t>},
    {'Q', 8, decodeInteger<std::uint64_t>},
}};

// typeCode'un tablodaki tanımını, yoksa nullptr döndürür.
const FieldType* findFieldType(char typeCode) {
    // fieldType: tablodaki sıradaki tanım
    for (const FieldType& fieldType : kFieldTypes) {
        if (fieldType.typeCode == typeCode) {
            return &fieldType;
        }
    }
    return nullptr;
}

}  // namespace

std::optional<std::size_t> fieldSize(char typeCode) {
    // Tipin tanımı; bilinmiyorsa nullptr
    const FieldType* const fieldType = findFieldType(typeCode);
    return fieldType == nullptr ? std::nullopt : std::optional<std::size_t>(fieldType->size);
}

FieldValue decodeField(char typeCode, const std::uint8_t* fieldBytes) {
    // Tipin tanımı; bilinmiyorsa nullptr
    const FieldType* const fieldType = findFieldType(typeCode);
    if (fieldType == nullptr) {
        throw std::invalid_argument("bilinmeyen DataFlash alan tipi");
    }
    return fieldType->decode(fieldBytes);
}

}  // namespace flightlog::dataflash
