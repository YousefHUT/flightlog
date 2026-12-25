// Özet raporunu terminalde okunacak metin olarak yazar.
#pragma once

#include "flightlog/report_writer.hpp"

namespace flightlog {

// İnsanların okuması için: ondalıklı sayılar iki basamağa yuvarlanır, bulunamayan değer "-" olur.
class TextReportWriter : public ReportWriter {
public:
    // Raporun tamamını output'a yazar.
    void write(const SummaryReport& report, std::ostream& output) const override;
};

}  // namespace flightlog
