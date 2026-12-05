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

#include <shark/persist/toml/toml_deserializer.h>

#include <shark/message.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>

#include <limits>
#include <type_traits>

namespace shark {
    namespace {

        const SchemaType* unwrap_schema_type(const SchemaType* type) {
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

        turbo::Status parse_signed_text(std::string_view text, __int128* out) {
            if (out == nullptr || text.empty()) {
                return turbo::invalid_argument_error("toml int128 text is invalid");
            }
            bool negative = false;
            if (text.front() == '-') {
                negative = true;
                text.remove_prefix(1);
            }
            if (text.empty()) {
                return turbo::invalid_argument_error("toml int128 text is invalid");
            }
            unsigned __int128 value = 0;
            for (char c : text) {
                if (c < '0' || c > '9') {
                    return turbo::invalid_argument_error("toml int128 text is invalid");
                }
                value = value * 10 + static_cast<unsigned>(c - '0');
            }
            *out = negative ? -static_cast<__int128>(value) : static_cast<__int128>(value);
            return turbo::ok_status();
        }

        turbo::Status parse_unsigned_text(std::string_view text, unsigned __int128* out) {
            if (out == nullptr || text.empty()) {
                return turbo::invalid_argument_error("toml uint128 text is invalid");
            }
            unsigned __int128 value = 0;
            for (char c : text) {
                if (c < '0' || c > '9') {
                    return turbo::invalid_argument_error("toml uint128 text is invalid");
                }
                value = value * 10 + static_cast<unsigned>(c - '0');
            }
            *out = value;
            return turbo::ok_status();
        }

        template <typename T>
        turbo::Status read_int_node(const toml::node* node, T* value) {
            if (node == nullptr || value == nullptr) {
                return turbo::invalid_argument_error("toml integer node is missing");
            }
            if (const toml::value<int64_t>* number = node->as_integer()) {
                const int64_t raw = number->get();
                if constexpr (std::is_signed_v<T>) {
                    if (raw < static_cast<int64_t>(std::numeric_limits<T>::min()) || raw > static_cast<int64_t>(std::numeric_limits<T>::max())) {
                        return turbo::invalid_argument_error("toml integer out of range");
                    }
                } else {
                    if (raw < 0 || static_cast<uint64_t>(raw) > static_cast<uint64_t>(std::numeric_limits<T>::max())) {
                        return turbo::invalid_argument_error("toml integer out of range");
                    }
                }
                *value = static_cast<T>(raw);
                return turbo::ok_status();
            }
            if (const toml::value<std::string>* text = node->as_string()) {
                if constexpr (std::is_signed_v<T>) {
                    __int128 wide = 0;
                    turbo::Status status = parse_signed_text(text->get(), &wide);
                    if (!status.ok()) {
                        return status;
                    }
                    if (wide < static_cast<__int128>(std::numeric_limits<T>::min()) || wide > static_cast<__int128>(std::numeric_limits<T>::max())) {
                        return turbo::invalid_argument_error("toml integer out of range");
                    }
                    *value = static_cast<T>(wide);
                    return turbo::ok_status();
                } else {
                    unsigned __int128 wide = 0;
                    turbo::Status status = parse_unsigned_text(text->get(), &wide);
                    if (!status.ok()) {
                        return status;
                    }
                    if (wide > static_cast<unsigned __int128>(std::numeric_limits<T>::max())) {
                        return turbo::invalid_argument_error("toml integer out of range");
                    }
                    *value = static_cast<T>(wide);
                    return turbo::ok_status();
                }
            }
            return turbo::invalid_argument_error("toml integer is invalid");
        }

    } // namespace

    TomlDeserializer::TomlDeserializer(std::string_view text) {
        (void)reset(text);
    }

    turbo::Status TomlDeserializer::reset(std::string_view text) {
        stack_.clear();
        try {
            root_ = toml::parse(text);
        } catch (const toml::parse_error& error) {
            return turbo::invalid_argument_error(std::string(error.description()));
        }
        stack_.push_back(Frame { &root_, 0, false, false, false, { }, { } });
        return turbo::ok_status();
    }

    const toml::node* TomlDeserializer::current() const {
        if (stack_.empty()) {
            return nullptr;
        }
        return stack_.back().node;
    }

    turbo::Status TomlDeserializer::push_node(const toml::node* node, bool is_array) {
        if (node == nullptr) {
            return turbo::invalid_argument_error("toml node is missing");
        }
        stack_.push_back(Frame { node, 0, is_array, false, false, { }, { } });
        return turbo::ok_status();
    }

    turbo::Status TomlDeserializer::begin_map_table(const toml::table& table) {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("toml map frame is missing");
        }
        Frame& frame = stack_.back();
        frame.is_map_table = true;
        frame.is_array = false;
        frame.is_map_key = false;
        frame.cursor = 0;
        frame.map_key.clear();
        frame.map_entries.clear();
        frame.map_entries.reserve(table.size());
        for (auto&& [key, value] : table) {
            frame.map_entries.push_back(MapEntry { std::string(key.str()), &value });
        }
        return turbo::ok_status();
    }

    bool TomlDeserializer::container_has_more() const {
        if (stack_.empty()) {
            return false;
        }
        const Frame& frame = stack_.back();
        if (frame.is_map_table) {
            return frame.cursor < frame.map_entries.size() * 2;
        }
        if (!frame.is_array) {
            return false;
        }
        const toml::array* array = frame.node == nullptr ? nullptr : frame.node->as_array();
        if (array == nullptr) {
            return false;
        }
        return frame.cursor < array->size();
    }

    turbo::Status TomlDeserializer::container_next() {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("toml container frame is missing");
        }
        Frame& frame = stack_.back();
        if (frame.is_map_table) {
            if (frame.cursor >= frame.map_entries.size() * 2) {
                return turbo::outOf_range_error("toml map cursor is out of range");
            }
            const std::size_t entry_index = frame.cursor / 2;
            const bool key_step = (frame.cursor % 2) == 0;
            ++frame.cursor;
            if (key_step) {
                stack_.push_back(
                    Frame { nullptr, 0, false, false, true, frame.map_entries[entry_index].key, { } });
                return turbo::ok_status();
            }
            return push_node(frame.map_entries[entry_index].value, false);
        }
        if (!frame.is_array || frame.node == nullptr) {
            return turbo::failed_precondition_error("toml container frame is missing");
        }
        const toml::array* array = frame.node->as_array();
        if (array == nullptr) {
            return turbo::invalid_argument_error("toml value is not an array");
        }
        if (frame.cursor >= array->size()) {
            return turbo::outOf_range_error("toml container cursor is out of range");
        }
        const toml::node* element = array->get(frame.cursor++);
        return push_node(element, false);
    }

    void TomlDeserializer::container_done_element() {
        if (stack_.size() > 1) {
            stack_.pop_back();
        }
    }

    turbo::Status TomlDeserializer::read_table(Message* msg, const toml::table& table) {
        msg->clear_unknown_fields();
        const SchemaType* type = unwrap_schema_type(SchemaType::from(msg->get_schema()));
        const SchemaStruct* structured = type == nullptr ? nullptr : type->as_struct();
        if (structured == nullptr || structured->is_type()) {
            return turbo::invalid_argument_error("toml message is not a struct");
        }

        for (auto&& [key, value] : table) {
            const std::string name(key.str());
            const SchemaField* field = find_field_by_name(structured, name);
            if (field == nullptr) {
                return turbo::invalid_argument_error("toml unknown key: " + name);
            }
            void* ptr = msg->mark(field->id(), true);
            if (ptr == nullptr) {
                return turbo::invalid_argument_error("toml field mark failed");
            }
            const bool is_array = value.is_array();
            turbo::Status status = push_node(&value, is_array);
            if (!status.ok()) {
                return status;
            }
            status = msg->deserialize_field(field->id(), this);
            if (stack_.size() > 1) {
                stack_.pop_back();
            }
            if (!status.ok()) {
                return status;
            }
        }
        return turbo::ok_status();
    }

    turbo::Status TomlDeserializer::read(Message* msg) {
        if (msg == nullptr) {
            return turbo::invalid_argument_error("toml message is missing");
        }
        const toml::node* node = current();
        if (node == nullptr) {
            return turbo::failed_precondition_error("toml value stack is empty");
        }
        const SchemaType* type = unwrap_schema_type(SchemaType::from(msg->get_schema()));
        if (type == nullptr) {
            return turbo::invalid_argument_error("toml message type is missing");
        }
        if (type_is_map(type)) {
            const toml::table* table = node->as_table();
            if (table == nullptr) {
                return turbo::invalid_argument_error("toml map value is not a table");
            }
            turbo::Status status = begin_map_table(*table);
            if (!status.ok()) {
                return status;
            }
            return msg->deserialize(this);
        }
        if (type_is_list(type) || type_is_set(type)) {
            if (!node->is_array()) {
                return turbo::invalid_argument_error("toml list value is not an array");
            }
            if (!stack_.back().is_array) {
                stack_.back().is_array = true;
                stack_.back().cursor = 0;
            }
            return msg->deserialize(this);
        }
        const toml::table* table = node->as_table();
        if (table == nullptr) {
            return turbo::invalid_argument_error("toml struct value is not a table");
        }
        return read_table(msg, *table);
    }

    turbo::Status TomlDeserializer::read_field(bool* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("toml bool output is missing");
        }
        const toml::node* node = current();
        if (node == nullptr || !node->is_boolean()) {
            return turbo::invalid_argument_error("toml bool is invalid");
        }
        *value = node->as_boolean()->get();
        return turbo::ok_status();
    }

    turbo::Status TomlDeserializer::read_field(int8_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(uint8_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(int16_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(uint16_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(int32_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(uint32_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(int64_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(uint64_t* value) {
        return read_int_node(current(), value);
    }

    turbo::Status TomlDeserializer::read_field(__int128* value) {
        const toml::node* node = current();
        if (node == nullptr) {
            return turbo::invalid_argument_error("toml int128 node is missing");
        }
        if (const toml::value<int64_t>* number = node->as_integer()) {
            *value = number->get();
            return turbo::ok_status();
        }
        if (const toml::value<std::string>* text = node->as_string()) {
            return parse_signed_text(text->get(), value);
        }
        return turbo::invalid_argument_error("toml int128 is invalid");
    }

    turbo::Status TomlDeserializer::read_field(unsigned __int128* value) {
        const toml::node* node = current();
        if (node == nullptr) {
            return turbo::invalid_argument_error("toml uint128 node is missing");
        }
        if (const toml::value<int64_t>* number = node->as_integer()) {
            if (number->get() < 0) {
                return turbo::invalid_argument_error("toml uint128 is negative");
            }
            *value = static_cast<unsigned __int128>(number->get());
            return turbo::ok_status();
        }
        if (const toml::value<std::string>* text = node->as_string()) {
            return parse_unsigned_text(text->get(), value);
        }
        return turbo::invalid_argument_error("toml uint128 is invalid");
    }

    turbo::Status TomlDeserializer::read_field(float* value) {
        double wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<float>(wide);
        return turbo::ok_status();
    }

    turbo::Status TomlDeserializer::read_field(double* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("toml float output is missing");
        }
        const toml::node* node = current();
        if (node == nullptr) {
            return turbo::invalid_argument_error("toml float node is missing");
        }
        if (const toml::value<double>* number = node->as_floating_point()) {
            *value = number->get();
            return turbo::ok_status();
        }
        if (const toml::value<int64_t>* number = node->as_integer()) {
            *value = static_cast<double>(number->get());
            return turbo::ok_status();
        }
        return turbo::invalid_argument_error("toml float is invalid");
    }

    turbo::Status TomlDeserializer::read_field(std::string* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("toml string output is missing");
        }
        if (!stack_.empty() && stack_.back().is_map_key) {
            *value = stack_.back().map_key;
            return turbo::ok_status();
        }
        const toml::node* node = current();
        if (node == nullptr || !node->is_string()) {
            return turbo::invalid_argument_error("toml string is invalid");
        }
        *value = node->as_string()->get();
        return turbo::ok_status();
    }

    turbo::Status TomlDeserializer::read_field(Message* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("toml nested message is missing");
        }
        return read(value);
    }

} // namespace shark
