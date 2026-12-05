// Copyright (C) 2026 Kumo inc. and its affiliates. All Rights Reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <shark/persist/json/json_serializer.h>

#include <shark/message.h>
#include <shark/schema/schema_pool_api.h>

#include <string>
#include <variant>

namespace shark {
    namespace {

        std::string int128_text(__int128 value) {
            bool negative = value < 0;
            unsigned __int128 number = negative ? static_cast<unsigned __int128>(-value) : static_cast<unsigned __int128>(value);
            char digits[40];
            int used = 0;
            do {
                digits[used++] = static_cast<char>('0' + static_cast<int>(number % 10));
                number /= 10;
            } while (number != 0);
            std::string text;
            if (negative) {
                text.push_back('-');
            }
            while (used > 0) {
                text.push_back(digits[--used]);
            }
            return text;
        }

        std::string uint128_text(unsigned __int128 value) {
            char digits[40];
            int used = 0;
            do {
                digits[used++] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            } while (value != 0);
            std::string text;
            while (used > 0) {
                text.push_back(digits[--used]);
            }
            return text;
        }

    } // namespace

    JsonSerializer::JsonSerializer()
        : writer_(buffer_) {
    }

    std::string_view JsonSerializer::json() const {
        return std::string_view(buffer_.GetString(), buffer_.GetSize());
    }

    turbo::Status JsonSerializer::begin_message(const TypeInfo* info) {
        if (info == nullptr) {
            return turbo::invalid_argument_error("json message type is missing");
        }
        const SchemaType* type = SchemaType::from(info);
        if (type->as_struct() == nullptr) {
            return turbo::invalid_argument_error("json message is not a struct");
        }
        switch (type->phy_type()) {
        case PhysicalType::LIST:
        case PhysicalType::SET:
        case PhysicalType::MAP:
            writer_.StartArray();
            break;
        default:
            writer_.StartObject();
            break;
        }
        stack_.push_back(Frame { info, 0, false });
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::end_message() {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("json end_message without begin_message");
        }
        const SchemaType* type = SchemaType::from(stack_.back().info);
        switch (type == nullptr ? PhysicalType::VOID : type->phy_type()) {
        case PhysicalType::LIST:
        case PhysicalType::SET:
        case PhysicalType::MAP:
            writer_.EndArray();
            break;
        default:
            writer_.EndObject();
            break;
        }
        stack_.pop_back();
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::begin_field(uint16_t id) {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("json field outside a message");
        }
        Frame& frame = stack_.back();
        const SchemaStruct* structured = SchemaType::from(frame.info)->as_struct();
        if (structured == nullptr) {
            return turbo::failed_precondition_error("json field message is not a struct");
        }
        const SchemaField* field = nullptr;
        for (uint32_t i = 0; i < structured->field_size(); ++i) {
            const SchemaField* item = structured->field(i);
            if (item != nullptr && item->id() == id) {
                field = item;
                break;
            }
        }
        if (field == nullptr || field->name().empty()) {
            return turbo::invalid_argument_error("json field is missing");
        }
        writer_.Key(field->name().data(), static_cast<rapidjson::SizeType>(field->name().size()), true);
        frame.field_id = id;
        frame.in_field = true;
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::end_field() {
        if (stack_.empty() || !stack_.back().in_field) {
            return turbo::failed_precondition_error("json end_field without begin_field");
        }
        stack_.back().in_field = false;
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(bool value) {
        writer_.Bool(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(int8_t value) {
        writer_.Int(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(uint8_t value) {
        writer_.Uint(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(int16_t value) {
        writer_.Int(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(uint16_t value) {
        writer_.Uint(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(int32_t value) {
        writer_.Int(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(uint32_t value) {
        writer_.Uint(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(int64_t value) {
        writer_.Int64(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(uint64_t value) {
        writer_.Uint64(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(__int128 value) {
        const std::string text = int128_text(value);
        writer_.String(text.data(), static_cast<rapidjson::SizeType>(text.size()), true);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(unsigned __int128 value) {
        const std::string text = uint128_text(value);
        writer_.String(text.data(), static_cast<rapidjson::SizeType>(text.size()), true);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(float value) {
        writer_.Double(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(double value) {
        writer_.Double(value);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(std::string_view value) {
        writer_.String(value.data(), static_cast<rapidjson::SizeType>(value.size()), true);
        return turbo::ok_status();
    }

    turbo::Status JsonSerializer::write_field(const Message& value) {
        return const_cast<Message&>(value).serialize(this);
    }

    turbo::Status JsonSerializer::write_unknown_fields(const std::vector<Message::Entity>& fields) {
        for (const Message::Entity& field : fields) {
            if (const std::string* name = std::get_if<std::string>(&field.identify)) {
                writer_.Key(name->data(), static_cast<rapidjson::SizeType>(name->size()), true);
            } else {
                const std::string key = std::to_string(std::get<uint16_t>(field.identify));
                writer_.Key(key.data(), static_cast<rapidjson::SizeType>(key.size()), true);
            }
            if (field.value.empty()) {
                writer_.Null();
                continue;
            }
            writer_.RawValue(field.value.data(), static_cast<rapidjson::SizeType>(field.value.size()), rapidjson::kObjectType);
        }
        return turbo::ok_status();
    }

} // namespace shark
