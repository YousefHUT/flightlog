// Uçuş analizlerinin arayüzü. Yeni analiz eklemek yeni bir Analyzer yazmaktır.
#pragma once

#include "flightlog/message_consumer.hpp"
#include "flightlog/summary_report.hpp"

namespace flightlog {

// Mesajları izleyen ve log bitince özete katkı yapan analiz.
class Analyzer : public MessageConsumer, public SummaryContributor {};

}  // namespace flightlog
