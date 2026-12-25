// Analiz testleri için kısa yoldan mesaj üretir ve sonucu okur.
#pragma once

#include <flightlog/analyzer.hpp>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace flightlog::testing {

// Alan adı ve değeri
using NamedValue = std::pair<std::string, FieldValue>;

// name adlı mesajı kurar. seconds TimeUS alanına mikrosaniye olarak yazılır, fields arkasından eklenir.
inline Message makeMessage(const std::string& name, double seconds, const std::vector<NamedValue>& fields) {
    // Mesajın şeması ve değerleri
    MessageSchema schema{name, {"TimeUS"}};
    std::vector<FieldValue> values{static_cast<std::uint64_t>(seconds * 1e6)};
    // fieldName: alanın adı; value: alanın değeri
    for (const auto& [fieldName, value] : fields) {
        schema.fieldNames.push_back(fieldName);
        values.push_back(value);
    }
    return Message(std::make_shared<const MessageSchema>(std::move(schema)), std::move(values));
}

// GPS mesajı kurar. status: 3 ve üstü 3B kilit; instance: sensör numarası
inline Message makeGps(std::uint64_t status, double latitude, double longitude, double speed = 0.0,
                       std::uint64_t satellites = 10, std::uint64_t instance = 0) {
    return makeMessage("GPS", 1.0,
                       {{"I", instance}, {"Status", status}, {"NSats", satellites}, {"Lat", latitude},
                        {"Lng", longitude}, {"Spd", speed}});
}

// messages'ı Analyzer türünden bir analize verip raporunu döndürür.
// AnalyzerType: sınanan analiz sınıfı
template <typename AnalyzerType>
SummaryReport analyze(const std::vector<Message>& messages) {
    // Sınanan analiz
    AnalyzerType analyzer;
    // message: verilen mesajlardan biri
    for (const Message& message : messages) {
        analyzer.onMessage(message);
    }
    // Analizin doldurduğu rapor
    SummaryReport report;
    analyzer.contribute(report);
    return report;
}

// Rapordaki key anahtarlı değeri döndürür; anahtar yoksa std::out_of_range fırlatır.
inline ReportScalar valueOf(const SummaryReport& report, const std::string& key) {
    // field: raporun sıradaki tek değeri
    for (const ReportField& field : report.fields) {
        if (field.key == key) {
            return field.value;
        }
    }
    throw std::out_of_range("raporda yok: " + key);
}

// Raporda "bulunamadı" anlamına gelen değer
inline const ReportScalar kMissing{};

}  // namespace flightlog::testing
