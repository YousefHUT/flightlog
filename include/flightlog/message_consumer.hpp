// Log mesajlarını alan her parçanın arayüzü.
#pragma once

#include "flightlog/message.hpp"

namespace flightlog {

// Mesajları log sırasıyla, tek tek alır.
class MessageConsumer {
public:
    virtual ~MessageConsumer() = default;

    // Logdan okunan her mesaj için bir kez çağrılır. message yalnızca çağrı süresince geçerlidir.
    virtual void onMessage(const Message& message) = 0;
};

}  // namespace flightlog
