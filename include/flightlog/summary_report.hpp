// Uçuş özetinin genel veri yapısı. Analizler buraya satır ekler, yazıcılar buradan okur; ikisi birbirini tanımaz.
#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace flightlog {

// Rapordaki tek değer; std::monostate "logda bulunamadı" demektir.
using ReportScalar = std::variant<std::monostate, double, std::int64_t, std::string>;

// Adı ve birimi olan tek değer.
struct ReportField {
    std::string key;     // JSON anahtarı, birimi de içerir: "max_altitude_m"
    std::string label;   // İnsanların okuyacağı ad; tablo hücrelerinde boş olabilir
    std::string unit;    // Birim, örneğin "m"; yoksa boş
    ReportScalar value;  // Değer
};

// Tekrarlanan kayıtlar, örneğin mod değişimleri.
struct ReportTable {
    std::string key;                             // JSON anahtarı
    std::string label;                           // İnsanların okuyacağı başlık
    std::vector<std::vector<ReportField>> rows;  // Her satır, hücrelerin listesidir
};

// Bir uçuşun özeti.
struct SummaryReport {
    std::vector<ReportField> fields;  // Tek değerler, ekleniş sırasıyla
    std::vector<ReportTable> tables;  // Tablolar, ekleniş sırasıyla
};

// Özete katkı yapan her parçanın arayüzü.
class SummaryContributor {
public:
    virtual ~SummaryContributor() = default;

    // Bulduklarını report'un sonuna ekler. Bulunamayan değer de boş olarak eklenir.
    virtual void contribute(SummaryReport& report) const = 0;
};

}  // namespace flightlog
