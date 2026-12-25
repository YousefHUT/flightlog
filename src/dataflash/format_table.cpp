#include "dataflash/format_table.hpp"

#include "dataflash/field_decoder.hpp"

#include <string_view>
#include <utility>
#include <vector>

namespace flightlog::dataflash {

namespace {

// FMT gövdesindeki alanların başlangıç konumları
constexpr std::size_t kTypeOffset = 0;       // Tanımlanan tipin numarası
constexpr std::size_t kLengthOffset = 1;     // Başlık dahil mesaj uzunluğu
constexpr std::size_t kNameOffset = 2;       // Mesaj adı
constexpr std::size_t kTypeCodesOffset = 6;  // Alan tipleri
constexpr std::size_t kColumnsOffset = 22;   // Virgüllü alan adları
// FMT gövdesinin uzunluğu
constexpr std::size_t kFormatBodyLength = 86;

// Virgülle ayrılmış alan adlarını listeye çevirir; boş metin boş liste verir.
std::vector<std::string> splitColumns(std::string_view columns) {
    // Ayrılan alan adları
    std::vector<std::string> names;
    while (!columns.empty()) {
        // Sıradaki virgülün konumu
        const std::size_t commaPosition = columns.find(',');
        names.emplace_back(columns.substr(0, commaPosition));
        if (commaPosition == std::string_view::npos) {
            break;
        }
        columns.remove_prefix(commaPosition + 1);
    }
    return names;
}

// typeCodes'taki alanların toplam uzunluğunu döndürür; bilinmeyen tip varsa boştur.
std::optional<std::size_t> totalFieldSize(const std::string& typeCodes) {
    // Alan boyutlarının toplamı
    std::size_t total = 0;
    // typeCode: sıradaki alanın tipi
    for (const char typeCode : typeCodes) {
        // Alanın boyutu; tip bilinmiyorsa boş
        const std::optional<std::size_t> size = fieldSize(typeCode);
        if (!size.has_value()) {
            return std::nullopt;
        }
        total += *size;
    }
    return total;
}

// Düzen kaydını kurar ve parçalarının birbiriyle tutarlı olup olmadığını denetler.
// bodyLength: gövde uzunluğu; name: mesaj adı; typeCodes: alan tipleri; columns: virgüllü alan adları
FormatEntry makeEntry(std::size_t bodyLength, std::string name, std::string typeCodes, std::string_view columns) {
    // Alan adları
    std::vector<std::string> fieldNames = splitColumns(columns);
    // Gövdeyi güvenle çözmek için uzunluk ve alan sayısı uyuşmalıdır
    const bool decodable = totalFieldSize(typeCodes) == bodyLength && fieldNames.size() == typeCodes.size();
    return FormatEntry{bodyLength, std::move(typeCodes),
                       std::make_shared<const MessageSchema>(MessageSchema{std::move(name), std::move(fieldNames)}),
                       decodable};
}

// FMT gövdesinin offset konumundaki typeCode tipli metin alanını okur.
std::string readText(char typeCode, const std::uint8_t* formatBody, std::size_t offset) {
    return std::get<std::string>(decodeField(typeCode, formatBody + offset));
}

}  // namespace

FormatTable::FormatTable() {
    entries_[kFormatTypeId] = makeEntry(kFormatBodyLength, "FMT", "BBnNZ", "Type,Length,Name,Format,Columns");
}

bool FormatTable::registerFormat(const std::uint8_t* formatBody) {
    // Tanımlanan tipin numarası
    const std::uint8_t typeId = formatBody[kTypeOffset];
    // Başlık dahil mesaj uzunluğu
    const std::size_t totalLength = formatBody[kLengthOffset];
    if (totalLength < kHeaderLength) {
        return false;
    }
    if (typeId != kFormatTypeId) {
        entries_[typeId] =
            makeEntry(totalLength - kHeaderLength, readText('n', formatBody, kNameOffset),
                      readText('N', formatBody, kTypeCodesOffset), readText('Z', formatBody, kColumnsOffset));
    }
    return true;
}

const FormatEntry* FormatTable::find(std::uint8_t typeId) const {
    // Tablodaki yer; tip tanımlanmamışsa boş
    const std::optional<FormatEntry>& entry = entries_[typeId];
    return entry.has_value() ? &*entry : nullptr;
}

}  // namespace flightlog::dataflash
