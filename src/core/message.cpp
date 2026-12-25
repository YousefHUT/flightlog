#include "flightlog/message.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

namespace flightlog {

Message::Message() : schema_(std::make_shared<const MessageSchema>()) {}

Message::Message(std::shared_ptr<const MessageSchema> schema, std::vector<FieldValue> values)
    : schema_(std::move(schema)), values_(std::move(values)) {
    if (schema_ == nullptr || schema_->fieldNames.size() != values_.size()) {
        throw std::invalid_argument("mesajdaki değer sayısı şemadaki alan sayısıyla uyuşmuyor");
    }
}

const MessageSchema& Message::schema() const {
    return *schema_;
}

const std::string& Message::name() const {
    return schema_->name;
}

const std::vector<FieldValue>& Message::values() const {
    return values_;
}

const FieldValue* Message::find(std::string_view fieldName) const {
    // index: alanın şemadaki sırası. Mesajlarda en çok 16 alan olduğu için doğrusal arama yeterlidir.
    for (std::size_t index = 0; index < values_.size(); ++index) {
        if (schema_->fieldNames[index] == fieldName) {
            return &values_[index];
        }
    }
    return nullptr;
}

std::optional<double> Message::number(std::string_view fieldName) const {
    // Aranan alanın değeri; alan yoksa nullptr
    const FieldValue* const fieldValue = find(fieldName);
    if (fieldValue == nullptr) {
        return std::nullopt;
    }
    // value: alanın gerçek tipteki değeri; yalnızca sayısal tipler double'a çevrilir
    return std::visit(
        [](const auto& value) -> std::optional<double> {
            if constexpr (std::is_arithmetic_v<std::decay_t<decltype(value)>>) {
                return static_cast<double>(value);
            } else {
                return std::nullopt;
            }
        },
        *fieldValue);
}

std::optional<std::string> Message::text(std::string_view fieldName) const {
    // Aranan alanın değeri; alan yoksa nullptr
    const FieldValue* const fieldValue = find(fieldName);
    if (fieldValue == nullptr) {
        return std::nullopt;
    }
    // Değer metin değilse nullptr
    const std::string* const textValue = std::get_if<std::string>(fieldValue);
    return textValue == nullptr ? std::nullopt : std::optional<std::string>(*textValue);
}

}  // namespace flightlog
