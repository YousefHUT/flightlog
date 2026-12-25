// Özet raporunu JSON olarak yazar.
#pragma once

#include "flightlog/report_writer.hpp"

namespace flightlog {

// Programların okuması için: sayılar yuvarlanmaz, bulunamayan değer null olur.
class JsonReportWriter : public ReportWriter {
public:
    // Raporun tamamını output'a yazar.
    void write(const SummaryReport& report, std::ostream& output) const override;
};

}  // namespace flightlog
