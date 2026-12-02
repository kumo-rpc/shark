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

#include <shark/persist/json/json_deserializer.h>

#include <shark/message.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>

#include <cctype>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <turbo/status/result.h>

#include <rapidjson/document.h>

namespace shark {
    namespace {

        struct ObjectMember {
            std::string key;
            std::string_view value;
        };

        std::size_t skip_ws(std::string_view text, std::size_t pos) {
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos])) != 0) {
                ++pos;
            }
            return pos;
        }

        turbo::Result<std::size_t> skip_string(std::string_view text, std::size_t pos) {
            if (pos >= text.size() || text[pos] != '"') {
                return turbo::invalid_argument_error("json string is missing");
            }
            ++pos;
            while (pos < text.size()) {
                const char c = text[pos++];
                if (c == '"') {
                    return pos;
                }
                if (c == '\\') {
                    if (pos >= text.size()) {
                        return turbo::invalid_argument_error("json string escape is truncated");
                    }
                    const char esc = text[pos++];
                    if (esc == 'u') {
                        if (pos + 4 > text.size()) {
                            return turbo::invalid_argument_error("json unicode escape is truncated");
                        }
                        pos += 4;
                    }
                }
            }
            return turbo::invalid_argument_error("json string is truncated");
        }

        turbo::Result<std::size_t> skip_json_value(std::string_view text, std::size_t pos) {
            pos = skip_ws(text, pos);
            if (pos >= text.size()) {
                return turbo::invalid_argument_error("json value is missing");
            }
            const char c = text[pos];
            if (c == '"') {
                return skip_string(text, pos);
            }
            if (c == '{' || c == '[') {
                const char open = c;
                const char close = (c == '{') ? '}' : ']';
                int depth = 1;
                ++pos;
                while (pos < text.size()) {
                    const char ch = text[pos];
                    if (ch == '"') {
                        auto next = skip_string(text, pos);
                        if (!next.ok()) {
                            return next;
                        }
                        pos = next.value();
                        continue;
                    }
                    if (ch == open) {
                        ++depth;
                    } else if (ch == close) {
                        --depth;
                        ++pos;
                        if (depth == 0) {
                            return pos;
                        }
                        continue;
                    }
                    ++pos;
                }
                return turbo::invalid_argument_error("json container is truncated");
            }
            if (c == 't') {
                if (text.substr(pos, 4) != "true") {
                    return turbo::invalid_argument_error("json true is invalid");
                }
                return pos + 4;
            }
            if (c == 'f') {
                if (text.substr(pos, 5) != "false") {
                    return turbo::invalid_argument_error("json false is invalid");
                }
                return pos + 5;
            }
            if (c == 'n') {
                if (text.substr(pos, 4) != "null") {
                    return turbo::invalid_argument_error("json null is invalid");
                }
                return pos + 4;
            }
            if (c == '-' || (c >= '0' && c <= '9')) {
                ++pos;
                while (pos < text.size()) {
                    const char ch = text[pos];
                    if ((ch >= '0' && ch <= '9') || ch == '+' || ch == '-' || ch == '.' || ch == 'e' || ch == 'E') {
                        ++pos;
                        continue;
                    }
                    break;
                }
                return pos;
            }
            return turbo::invalid_argument_error("json value is invalid");
        }

        turbo::Result<std::string> decode_json_string(std::string_view text) {
            if (text.size() < 2 || text.front() != '"' || text.back() != '"') {
                return turbo::invalid_argument_error("json key is not a string");
            }
            rapidjson::Document doc;
            doc.Parse(text.data(), text.size());
            if (doc.HasParseError() || !doc.IsString()) {
                return turbo::invalid_argument_error("json key parse failed");
            }
            return std::string(doc.GetString(), doc.GetStringLength());
        }

        turbo::Status parse_object_members(std::string_view object, std::vector<ObjectMember>* out) {
            if (out == nullptr) {
                return turbo::invalid_argument_error("json object output is missing");
            }
            out->clear();
            std::size_t pos = skip_ws(object, 0);
            if (pos >= object.size() || object[pos] != '{') {
                return turbo::invalid_argument_error("json object is missing");
            }
            ++pos;
            pos = skip_ws(object, pos);
            if (pos < object.size() && object[pos] == '}') {
                return turbo::ok_status();
            }
            while (pos < object.size()) {
                pos = skip_ws(object, pos);
                auto key_end = skip_string(object, pos);
                if (!key_end.ok()) {
                    return key_end.status();
                }
                const std::string_view key_text = object.substr(pos, key_end.value() - pos);
                auto key = decode_json_string(key_text);
                if (!key.ok()) {
                    return key.status();
                }
                pos = skip_ws(object, key_end.value());
                if (pos >= object.size() || object[pos] != ':') {
                    return turbo::invalid_argument_error("json object colon is missing");
                }
                ++pos;
                pos = skip_ws(object, pos);
                const std::size_t value_begin = pos;
                auto value_end = skip_json_value(object, pos);
                if (!value_end.ok()) {
                    return value_end.status();
                }
                out->push_back(ObjectMember { std::move(key.value()), object.substr(value_begin, value_end.value() - value_begin) });
                pos = skip_ws(object, value_end.value());
                if (pos < object.size() && object[pos] == ',') {
                    ++pos;
                    continue;
                }
                if (pos < object.size() && object[pos] == '}') {
                    return turbo::ok_status();
                }
                return turbo::invalid_argument_error("json object is truncated");
            }
            return turbo::invalid_argument_error("json object is truncated");
        }

        turbo::Status parse_array_elements(std::string_view array, std::vector<std::string_view>* out) {
            if (out == nullptr) {
                return turbo::invalid_argument_error("json array output is missing");
            }
            out->clear();
            std::size_t pos = skip_ws(array, 0);
            if (pos >= array.size() || array[pos] != '[') {
                return turbo::invalid_argument_error("json array is missing");
            }
            ++pos;
            pos = skip_ws(array, pos);
            if (pos < array.size() && array[pos] == ']') {
                return turbo::ok_status();
            }
            while (pos < array.size()) {
                pos = skip_ws(array, pos);
                const std::size_t value_begin = pos;
                auto value_end = skip_json_value(array, pos);
                if (!value_end.ok()) {
                    return value_end.status();
                }
                out->push_back(array.substr(value_begin, value_end.value() - value_begin));
                pos = skip_ws(array, value_end.value());
                if (pos < array.size() && array[pos] == ',') {
                    ++pos;
                    continue;
                }
                if (pos < array.size() && array[pos] == ']') {
                    return turbo::ok_status();
                }
                return turbo::invalid_argument_error("json array is truncated");
            }
            return turbo::invalid_argument_error("json array is truncated");
        }

        const SchemaType* unwrap_type(const SchemaType* type) {
            while (type != nullptr) {
                const SchemaTypeAlias* alias = type->as_alias();
                if (alias == nullptr) {
                    return type;
                }
                type = alias->target();
            }
            return nullptr;
        }

        const SchemaField* find_field_by_name(const SchemaStruct* structured, std::string_view name) {
            if (structured == nullptr) {
                return nullptr;
            }
            for (uint32_t i = 0; i < structured->field_size(); ++i) {
                const SchemaField* field = structured->field(i);
                if (field != nullptr && field->name() == name) {
                    return field;
                }
            }
            return nullptr;
        }

        turbo::Result<__int128> parse_int128_text(std::string_view text) {
            if (text.empty()) {
                return turbo::invalid_argument_error("int128 text is empty");
            }
            bool negative = false;
            std::size_t pos = 0;
            if (text[pos] == '-') {
                negative = true;
                ++pos;
            }
            if (pos >= text.size()) {
                return turbo::invalid_argument_error("int128 text is invalid");
            }
            unsigned __int128 value = 0;
            for (; pos < text.size(); ++pos) {
                const char c = text[pos];
                if (c < '0' || c > '9') {
                    return turbo::invalid_argument_error("int128 text is invalid");
                }
                value = value * 10 + static_cast<unsigned __int128>(c - '0');
            }
            if (negative) {
                return -static_cast<__int128>(value);
            }
            return static_cast<__int128>(value);
        }

        turbo::Result<unsigned __int128> parse_uint128_text(std::string_view text) {
            if (text.empty()) {
                return turbo::invalid_argument_error("uint128 text is empty");
            }
            unsigned __int128 value = 0;
            for (char c : text) {
                if (c < '0' || c > '9') {
                    return turbo::invalid_argument_error("uint128 text is invalid");
                }
                value = value * 10 + static_cast<unsigned __int128>(c - '0');
            }
            return value;
        }

        turbo::Status parse_current_document(std::string_view text, rapidjson::Document* doc) {
            if (doc == nullptr) {
                return turbo::invalid_argument_error("json document is missing");
            }
            doc->Parse(text.data(), text.size());
            if (doc->HasParseError()) {
                return turbo::invalid_argument_error("json value parse failed");
            }
            return turbo::ok_status();
        }

        template <typename T>
        turbo::Status read_signed_integer(const rapidjson::Value& value, T* out) {
            if (out == nullptr) {
                return turbo::invalid_argument_error("json integer output is missing");
            }
            if (value.IsInt64()) {
                const int64_t number = value.GetInt64();
                if (number < static_cast<int64_t>(std::numeric_limits<T>::min()) || number > static_cast<int64_t>(std::numeric_limits<T>::max())) {
                    return turbo::outOf_range_error("json integer is out of range");
                }
                *out = static_cast<T>(number);
                return turbo::ok_status();
            }
            if (value.IsUint64()) {
                const uint64_t number = value.GetUint64();
                if (number > static_cast<uint64_t>(std::numeric_limits<T>::max())) {
                    return turbo::outOf_range_error("json integer is out of range");
                }
                *out = static_cast<T>(number);
                return turbo::ok_status();
            }
            return turbo::invalid_argument_error("json integer is invalid");
        }

        template <typename T>
        turbo::Status read_unsigned_integer(const rapidjson::Value& value, T* out) {
            if (out == nullptr) {
                return turbo::invalid_argument_error("json integer output is missing");
            }
            if (value.IsUint64()) {
                const uint64_t number = value.GetUint64();
                if (number > static_cast<uint64_t>(std::numeric_limits<T>::max())) {
                    return turbo::outOf_range_error("json integer is out of range");
                }
                *out = static_cast<T>(number);
                return turbo::ok_status();
            }
            if (value.IsInt64()) {
                const int64_t number = value.GetInt64();
                if (number < 0 || static_cast<uint64_t>(number) > static_cast<uint64_t>(std::numeric_limits<T>::max())) {
                    return turbo::outOf_range_error("json integer is out of range");
                }
                *out = static_cast<T>(number);
                return turbo::ok_status();
            }
            return turbo::invalid_argument_error("json integer is invalid");
        }

        turbo::Status read_into_pointer(JsonDeserializer* in, const SchemaType* type, void* ptr) {
            type = unwrap_type(type);
            if (in == nullptr || type == nullptr || ptr == nullptr) {
                return turbo::invalid_argument_error("json field target is missing");
            }
            if (type_is_list(type) || type_is_set(type) || type_is_map(type)) {
                return turbo::unimplemented_error("container field requires deserialize_field");
            }
            if (const SchemaStruct* structured = type->as_struct()) {
                if (!structured->is_type()) {
                    return in->read_field(static_cast<Message*>(ptr));
                }
            }
            if (const SchemaEnum* enumeration = type->as_enum()) {
                switch (enumeration->underlying()) {
                case EnumBase::UnderlyingType::INT8:
                    return in->read_field(static_cast<int8_t*>(ptr));
                case EnumBase::UnderlyingType::UINT8:
                    return in->read_field(static_cast<uint8_t*>(ptr));
                case EnumBase::UnderlyingType::INT16:
                    return in->read_field(static_cast<int16_t*>(ptr));
                case EnumBase::UnderlyingType::UINT16:
                    return in->read_field(static_cast<uint16_t*>(ptr));
                case EnumBase::UnderlyingType::UINT32:
                    return in->read_field(static_cast<uint32_t*>(ptr));
                case EnumBase::UnderlyingType::INT32:
                case EnumBase::UnderlyingType::NONE:
                    return in->read_field(static_cast<int32_t*>(ptr));
                }
            }
            switch (type->phy_type()) {
            case PhysicalType::BOOL:
                return in->read_field(static_cast<bool*>(ptr));
            case PhysicalType::INT8:
                return in->read_field(static_cast<int8_t*>(ptr));
            case PhysicalType::UINT8:
                return in->read_field(static_cast<uint8_t*>(ptr));
            case PhysicalType::INT16:
                return in->read_field(static_cast<int16_t*>(ptr));
            case PhysicalType::UINT16:
                return in->read_field(static_cast<uint16_t*>(ptr));
            case PhysicalType::INT32:
                return in->read_field(static_cast<int32_t*>(ptr));
            case PhysicalType::UINT32:
                return in->read_field(static_cast<uint32_t*>(ptr));
            case PhysicalType::INT64:
                return in->read_field(static_cast<int64_t*>(ptr));
            case PhysicalType::UINT64:
                return in->read_field(static_cast<uint64_t*>(ptr));
            case PhysicalType::INT128:
                return in->read_field(static_cast<__int128*>(ptr));
            case PhysicalType::UINT128:
                return in->read_field(static_cast<unsigned __int128*>(ptr));
            case PhysicalType::FLOAT32:
                return in->read_field(static_cast<float*>(ptr));
            case PhysicalType::FLOAT64:
                return in->read_field(static_cast<double*>(ptr));
            case PhysicalType::STRING:
                return in->read_field(static_cast<std::string*>(ptr));
            default:
                break;
            }
            return turbo::invalid_argument_error("json field type is unsupported");
        }

    } // namespace

    JsonDeserializer::JsonDeserializer(std::string_view json) {
        (void)reset(json);
    }

    turbo::Status JsonDeserializer::reset(std::string_view json) {
        input_.assign(json.data(), json.size());
        stack_.clear();
        stack_.push_back(Frame { std::string_view(input_), { }, false });
        return turbo::ok_status();
    }

    std::string_view JsonDeserializer::current() const {
        if (stack_.empty()) {
            return { };
        }
        return stack_.back().value;
    }

    turbo::Status JsonDeserializer::ensure_array_elements() {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("json value stack is empty");
        }
        Frame& frame = stack_.back();
        if (frame.array_parsed) {
            return turbo::ok_status();
        }
        turbo::Status status = parse_array_elements(frame.value, &frame.array_elements);
        if (!status.ok()) {
            return status;
        }
        frame.array_parsed = true;
        return turbo::ok_status();
    }

    bool JsonDeserializer::container_has_more() const {
        if (!current_is_array()) {
            return false;
        }
        auto* self = const_cast<JsonDeserializer*>(this);
        if (!self->ensure_array_elements().ok()) {
            return false;
        }
        const Frame& frame = stack_.back();
        return frame.array_cursor < frame.array_elements.size();
    }

    turbo::Status JsonDeserializer::container_next() {
        turbo::Status status = ensure_array_elements();
        if (!status.ok()) {
            return status;
        }
        Frame& frame = stack_.back();
        if (frame.array_cursor >= frame.array_elements.size()) {
            return turbo::outOf_range_error("json container cursor is out of range");
        }
        const std::size_t index = frame.array_cursor++;
        return push_array_element(index);
    }

    void JsonDeserializer::container_done_element() {
        pop_value();
    }

    bool JsonDeserializer::current_is_array() const {
        const std::string_view text = current();
        const std::size_t pos = skip_ws(text, 0);
        return pos < text.size() && text[pos] == '[';
    }

    std::size_t JsonDeserializer::current_array_size() const {
        auto* self = const_cast<JsonDeserializer*>(this);
        if (!self->ensure_array_elements().ok()) {
            return 0;
        }
        return stack_.back().array_elements.size();
    }

    turbo::Status JsonDeserializer::push_array_element(std::size_t index) {
        turbo::Status status = ensure_array_elements();
        if (!status.ok()) {
            return status;
        }
        const Frame& frame = stack_.back();
        if (index >= frame.array_elements.size()) {
            return turbo::outOf_range_error("json array index is out of range");
        }
        stack_.push_back(Frame { frame.array_elements[index], { }, false });
        return turbo::ok_status();
    }

    void JsonDeserializer::pop_value() {
        if (stack_.size() > 1) {
            stack_.pop_back();
        }
    }

    turbo::Status JsonDeserializer::read(Message* msg) {
        if (msg == nullptr) {
            return turbo::invalid_argument_error("json message is missing");
        }
        if (stack_.empty()) {
            return turbo::failed_precondition_error("json value stack is empty");
        }
        const SchemaType* type = SchemaType::from(msg->get_schema());
        type = unwrap_type(type);
        if (type == nullptr) {
            return turbo::invalid_argument_error("json message type is missing");
        }
        if (type_is_list(type) || type_is_set(type) || type_is_map(type)) {
            return msg->deserialize(this);
        }
        return read_object(msg);
    }

    turbo::Status JsonDeserializer::read_object(Message* msg) {
        msg->clear_unknown_fields();
        std::vector<ObjectMember> members;
        turbo::Status status = parse_object_members(current(), &members);
        if (!status.ok()) {
            return status;
        }
        const SchemaType* type = unwrap_type(SchemaType::from(msg->get_schema()));
        const SchemaStruct* structured = type == nullptr ? nullptr : type->as_struct();
        if (structured == nullptr) {
            return turbo::invalid_argument_error("json message is not a struct");
        }
        for (const ObjectMember& member : members) {
            const SchemaField* field = find_field_by_name(structured, member.key);
            if (field == nullptr) {
                msg->add_unknown_field(Message::Entity { member.key, std::string(member.value) });
                continue;
            }
            void* ptr = msg->mark(field->id(), true);
            if (ptr == nullptr) {
                msg->add_unknown_field(Message::Entity { member.key, std::string(member.value) });
                continue;
            }
            stack_.push_back(Frame { member.value, { }, false });
            status = msg->deserialize_field(field->id(), this);
            if (status.code() == turbo::StatusCode::kUnimplemented) {
                status = read_into_pointer(this, field->type(), ptr);
            }
            stack_.pop_back();
            if (!status.ok()) {
                return status;
            }
        }
        return turbo::ok_status();
    }

    turbo::Status JsonDeserializer::read_field(bool* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json bool output is missing");
        }
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        if (!doc.IsBool()) {
            return turbo::invalid_argument_error("json bool is invalid");
        }
        *value = doc.GetBool();
        return turbo::ok_status();
    }

    turbo::Status JsonDeserializer::read_field(int8_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_signed_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(uint8_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_unsigned_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(int16_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_signed_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(uint16_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_unsigned_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(int32_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_signed_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(uint32_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_unsigned_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(int64_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_signed_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(uint64_t* value) {
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        return read_unsigned_integer(doc, value);
    }

    turbo::Status JsonDeserializer::read_field(__int128* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json int128 output is missing");
        }
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        if (doc.IsString()) {
            auto parsed = parse_int128_text(std::string_view(doc.GetString(), doc.GetStringLength()));
            if (!parsed.ok()) {
                return parsed.status();
            }
            *value = parsed.value();
            return turbo::ok_status();
        }
        if (doc.IsInt64()) {
            *value = doc.GetInt64();
            return turbo::ok_status();
        }
        if (doc.IsUint64()) {
            *value = static_cast<__int128>(doc.GetUint64());
            return turbo::ok_status();
        }
        return turbo::invalid_argument_error("json int128 is invalid");
    }

    turbo::Status JsonDeserializer::read_field(unsigned __int128* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json uint128 output is missing");
        }
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        if (doc.IsString()) {
            auto parsed = parse_uint128_text(std::string_view(doc.GetString(), doc.GetStringLength()));
            if (!parsed.ok()) {
                return parsed.status();
            }
            *value = parsed.value();
            return turbo::ok_status();
        }
        if (doc.IsUint64()) {
            *value = doc.GetUint64();
            return turbo::ok_status();
        }
        if (doc.IsInt64()) {
            if (doc.GetInt64() < 0) {
                return turbo::outOf_range_error("json uint128 is negative");
            }
            *value = static_cast<unsigned __int128>(doc.GetInt64());
            return turbo::ok_status();
        }
        return turbo::invalid_argument_error("json uint128 is invalid");
    }

    turbo::Status JsonDeserializer::read_field(float* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json float output is missing");
        }
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        if (!doc.IsNumber()) {
            return turbo::invalid_argument_error("json float is invalid");
        }
        *value = static_cast<float>(doc.GetDouble());
        return turbo::ok_status();
    }

    turbo::Status JsonDeserializer::read_field(double* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json double output is missing");
        }
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        if (!doc.IsNumber()) {
            return turbo::invalid_argument_error("json double is invalid");
        }
        *value = doc.GetDouble();
        return turbo::ok_status();
    }

    turbo::Status JsonDeserializer::read_field(std::string* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json string output is missing");
        }
        rapidjson::Document doc;
        turbo::Status status = parse_current_document(current(), &doc);
        if (!status.ok()) {
            return status;
        }
        if (!doc.IsString()) {
            return turbo::invalid_argument_error("json string is invalid");
        }
        value->assign(doc.GetString(), doc.GetStringLength());
        return turbo::ok_status();
    }

    turbo::Status JsonDeserializer::read_field(Message* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("json message output is missing");
        }
        return value->deserialize(this);
    }

} // namespace shark
