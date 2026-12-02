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

#include <shark/persist/toml/toml_serializer.h>

#include <shark/message.h>
#include <shark/persist/container_message.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>

#include <limits>
#include <sstream>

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

        bool type_info_is_user_struct(const TypeInfo* type) {
            type = unwrap_type_info(type);
            if (type == nullptr || type->symbol_type_ != SymbolType::STRUCT) {
                return false;
            }
            // User messages keep is_type_ false; phy_type_ may stay VOID.
            // Builtin list/set/map instantiations set is_type_ true.
            return !static_cast<const StructBase*>(type)->is_type_;
        }

    } // namespace

    TomlSerializer::TomlSerializer() = default;

    std::string_view TomlSerializer::toml() const {
        return text_;
    }

    bool TomlSerializer::is_struct_list(const TypeInfo* type) {
        type = unwrap_type_info(type);
        if (!is_list(type) && !is_set(type)) {
            return false;
        }
        return type_info_is_user_struct(container_argument_type(type, 0));
    }

    turbo::Status TomlSerializer::reject_if_nested_container(const TypeInfo* type) const {
        type = unwrap_type_info(type);
        if (type == nullptr) {
            return turbo::ok_status();
        }
        if (is_list(type) || is_set(type) || is_map(type)) {
            if (container_depth_ > 0) {
                return turbo::invalid_argument_error("toml config rejects nested containers");
            }
            if (array_of_tables_active_ && is_struct_list(type)) {
                return turbo::invalid_argument_error(
                    "toml config rejects nested array-of-tables");
            }
            if (is_map(type)) {
                const TypeInfo* key = container_argument_type(type, 0);
                if (key == nullptr || !is_string(key)) {
                    return turbo::invalid_argument_error("toml map key must be string");
                }
                const TypeInfo* value = container_argument_type(type, 1);
                if (value != nullptr && (is_list(value) || is_set(value) || is_map(value))) {
                    return turbo::invalid_argument_error("toml config rejects nested containers");
                }
            } else {
                const TypeInfo* elem = container_argument_type(type, 0);
                if (elem != nullptr && (is_list(elem) || is_set(elem) || is_map(elem))) {
                    return turbo::invalid_argument_error("toml config rejects nested containers");
                }
            }
        }
        return turbo::ok_status();
    }

    turbo::Status TomlSerializer::ensure_in_field() const {
        if (stack_.empty() || !stack_.back().in_field) {
            // Allowed for container elements (array / map entry without struct field key).
            if (!stack_.empty() && (stack_.back().kind == FrameKind::kArray || stack_.back().kind == FrameKind::kArrayOfTables || stack_.back().kind == FrameKind::kMapTable)) {
                return turbo::ok_status();
            }
            return turbo::failed_precondition_error("toml write outside a field");
        }
        return turbo::ok_status();
    }

    turbo::Status TomlSerializer::begin_message(const TypeInfo* info) {
        if (info == nullptr) {
            return turbo::invalid_argument_error("toml message type is missing");
        }
        if (unwrap_type_info(info) == nullptr) {
            return turbo::invalid_argument_error("toml message type is missing");
        }

        turbo::Status status = reject_if_nested_container(info);
        if (!status.ok()) {
            return status;
        }

        const bool container = is_list(info) || is_set(info) || is_map(info);
        if (stack_.empty()) {
            if (container) {
                return turbo::invalid_argument_error("toml config root must be a struct");
            }
            root_ = toml::table { };
            text_.clear();
            stack_.push_back(Frame { info, FrameKind::kTable, &root_, nullptr, 0, false, { }, { }, false });
            return turbo::ok_status();
        }

        Frame& parent = stack_.back();
        if (is_map(info)) {
            auto table = toml::table { };
            if (parent.kind != FrameKind::kTable || !parent.in_field || parent.pending_key.empty() || parent.table == nullptr) {
                return turbo::failed_precondition_error("toml map without field key");
            }
            parent.table->insert_or_assign(parent.pending_key, std::move(table));
            toml::table* table_ptr = parent.table->get_as<toml::table>(parent.pending_key);
            if (table_ptr == nullptr) {
                return turbo::internal_error("toml map table insert failed");
            }
            ++container_depth_;
            stack_.push_back(
                Frame { info, FrameKind::kMapTable, table_ptr, nullptr, 0, false, { }, { }, false });
            return turbo::ok_status();
        }
        if (container) {
            auto array = toml::array { };
            toml::array* array_ptr = nullptr;
            FrameKind kind = FrameKind::kArray;
            const bool struct_list = is_struct_list(info);
            if (struct_list) {
                if (array_of_tables_active_) {
                    return turbo::invalid_argument_error(
                        "toml config rejects nested array-of-tables");
                }
                kind = FrameKind::kArrayOfTables;
                array_of_tables_active_ = true;
            }
            if (parent.kind == FrameKind::kTable) {
                if (!parent.in_field || parent.pending_key.empty() || parent.table == nullptr) {
                    return turbo::failed_precondition_error("toml container without field key");
                }
                parent.table->insert_or_assign(parent.pending_key, std::move(array));
                array_ptr = parent.table->get_as<toml::array>(parent.pending_key);
            } else if (parent.kind == FrameKind::kArray || parent.kind == FrameKind::kArrayOfTables || parent.kind == FrameKind::kMapTable) {
                return turbo::invalid_argument_error("toml config rejects nested containers");
            } else {
                return turbo::failed_precondition_error("toml container parent is invalid");
            }
            if (array_ptr == nullptr) {
                return turbo::internal_error("toml array insert failed");
            }
            ++container_depth_;
            stack_.push_back(Frame { info, kind, nullptr, array_ptr, 0, false, { }, { }, false });
            return turbo::ok_status();
        }

        // Nested / element struct → table.
        auto table = toml::table { };
        toml::table* table_ptr = nullptr;
        bool in_aot_element = false;
        if (parent.kind == FrameKind::kTable) {
            if (!parent.in_field || parent.pending_key.empty() || parent.table == nullptr) {
                return turbo::failed_precondition_error("toml nested table without field key");
            }
            parent.table->insert_or_assign(parent.pending_key, std::move(table));
            table_ptr = parent.table->get_as<toml::table>(parent.pending_key);
        } else if (parent.kind == FrameKind::kArrayOfTables) {
            if (parent.array == nullptr) {
                return turbo::failed_precondition_error("toml array-of-tables is missing");
            }
            parent.array->push_back(std::move(table));
            table_ptr = parent.array->get(parent.array->size() - 1)->as_table();
            in_aot_element = true;
        } else if (parent.kind == FrameKind::kMapTable) {
            if (parent.pending_map_key.empty() || parent.table == nullptr) {
                return turbo::failed_precondition_error("toml map value without key");
            }
            parent.table->insert_or_assign(parent.pending_map_key, std::move(table));
            table_ptr = parent.table->get_as<toml::table>(parent.pending_map_key);
            parent.pending_map_key.clear();
        } else if (parent.kind == FrameKind::kArray) {
            return turbo::invalid_argument_error(
                "toml config rejects struct elements in scalar arrays");
        }
        if (table_ptr == nullptr) {
            return turbo::internal_error("toml table insert failed");
        }
        stack_.push_back(
            Frame { info, FrameKind::kTable, table_ptr, nullptr, 0, false, { }, { }, in_aot_element });
        return turbo::ok_status();
    }

    turbo::Status TomlSerializer::end_message() {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("toml end_message without begin_message");
        }
        const Frame frame = stack_.back();
        stack_.pop_back();
        if (frame.kind == FrameKind::kArray || frame.kind == FrameKind::kArrayOfTables || frame.kind == FrameKind::kMapTable) {
            --container_depth_;
            if (frame.kind == FrameKind::kArrayOfTables) {
                array_of_tables_active_ = false;
            }
        }
        if (stack_.empty()) {
            std::ostringstream out;
            out << root_;
            text_ = out.str();
        }
        return turbo::ok_status();
    }

    turbo::Status TomlSerializer::begin_field(uint16_t id) {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("toml field outside a message");
        }
        Frame& frame = stack_.back();
        if (frame.kind != FrameKind::kTable || frame.table == nullptr) {
            return turbo::failed_precondition_error("toml field requires a table frame");
        }
        const SchemaType* schema = unwrap_schema_type(SchemaType::from(frame.info));
        const SchemaStruct* structured = schema == nullptr ? nullptr : schema->as_struct();
        if (structured == nullptr) {
            return turbo::failed_precondition_error("toml field message is not a struct");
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
            return turbo::invalid_argument_error("toml field is missing");
        }
        if (field->type() != nullptr) {
            // SchemaField::type() is SchemaType*; constrain friends accept it as TypeInfo*.
            turbo::Status status = reject_if_nested_container(
                static_cast<const TypeInfo*>(static_cast<const void*>(field->type())));
            if (!status.ok()) {
                return status;
            }
            if (frame.in_array_of_tables_element && is_struct_list(static_cast<const TypeInfo*>(static_cast<const void*>(field->type())))) {
                return turbo::invalid_argument_error(
                    "toml config rejects nested array-of-tables");
            }
        }
        frame.field_id = id;
        frame.in_field = true;
        frame.pending_key = field->name();
        return turbo::ok_status();
    }

    turbo::Status TomlSerializer::end_field() {
        if (stack_.empty() || !stack_.back().in_field) {
            return turbo::failed_precondition_error("toml end_field without begin_field");
        }
        stack_.back().in_field = false;
        stack_.back().pending_key.clear();
        return turbo::ok_status();
    }

    turbo::Status TomlSerializer::write_field(bool value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        return insert_value(value);
    }

    turbo::Status TomlSerializer::write_field(int8_t value) {
        return write_field(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(uint8_t value) {
        return write_field(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(int16_t value) {
        return write_field(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(uint16_t value) {
        return write_field(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(int32_t value) {
        return write_field(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(uint32_t value) {
        return write_field(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(int64_t value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        return insert_value(value);
    }

    turbo::Status TomlSerializer::write_field(uint64_t value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        if (value > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
            return insert_value(std::to_string(value));
        }
        return insert_value(static_cast<int64_t>(value));
    }

    turbo::Status TomlSerializer::write_field(__int128 value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        return insert_value(int128_text(value));
    }

    turbo::Status TomlSerializer::write_field(unsigned __int128 value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        return insert_value(uint128_text(value));
    }

    turbo::Status TomlSerializer::write_field(float value) {
        return write_field(static_cast<double>(value));
    }

    turbo::Status TomlSerializer::write_field(double value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        return insert_value(value);
    }

    turbo::Status TomlSerializer::write_field(std::string_view value) {
        turbo::Status status = ensure_in_field();
        if (!status.ok()) {
            return status;
        }
        if (!stack_.empty() && stack_.back().kind == FrameKind::kMapTable && stack_.back().pending_map_key.empty()) {
            stack_.back().pending_map_key = std::string(value);
            return turbo::ok_status();
        }
        return insert_value(std::string(value));
    }

    turbo::Status TomlSerializer::write_field(const Message& value) {
        return const_cast<Message&>(value).serialize(this);
    }

    turbo::Status TomlSerializer::write_unknown_fields(const std::vector<Message::Entity>&) {
        // Config documents ignore unknown field blobs.
        return turbo::ok_status();
    }

} // namespace shark
