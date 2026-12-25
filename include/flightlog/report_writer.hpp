// Özet raporunu bir biçimde yazan parçaların arayüzü.
#pragma once

#include "flightlog/summary_report.hpp"

#include <iosfwd>

namespace flightlog {

// Raporu tek bir biçimde (metin, JSON...) yazar.
class ReportWriter {
public:
    virtual ~ReportWriter() = default;

    // report'un tamamını output'a yazar.
    virtual void write(const SummaryReport& report, std::ostream& output) const = 0;
};

}  // namespace flightlog
