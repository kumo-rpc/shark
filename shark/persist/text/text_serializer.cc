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

#include <shark/persist/text/text_serializer.h>

#include <shark/message.h>
#include <shark/persist/container_message.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>

#include <turbo/numeric/int128.h>
#include <turbo/strings/str_cat.h>

#include <cstdio>

namespace shark {
    namespace {

        std::string int128_digits(__int128 value) {
            const turbo::int128 wide = static_cast<turbo::int128>(value);
            return turbo::str_cat(wide);
        }

        std::string uint128_digits(unsigned __int128 value) {
            const turbo::uint128 wide = static_cast<turbo::uint128>(value);
            return turbo::str_cat(wide);
        }

        const SchemaField* find_field_by_id(const SchemaStruct* structured, uint16_t id) {
            if (structured == nullptr) {
                return nullptr;
            }
            for (uint32_t i = 0; i < structured->field_size(); ++i) {
                const SchemaField* field = structured->field(i);
                if (field != nullptr && field->id() == id) {
                    return field;
                }
            }
            return nullptr;
        }

    } // namespace

    std::string_view TextSerializer::text() const {
        return out_;
    }

    void TextSerializer::write_indent() {
        for (int i = 0; i < indent_; ++i) {
            out_.append("  ");
        }
    }

    void TextSerializer::write_escaped_string(std::string_view value) {
        out_.push_back('"');
        for (unsigned char c : value) {
            switch (c) {
            case '\n':
                out_.append("\\n");
                break;
            case '\r':
                out_.append("\\r");
                break;
            case '\t':
                out_.append("\\t");
                break;
            case '"':
                out_.append("\\\"");
                break;
            case '\\':
                out_.append("\\\\");
                break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\%03o", c);
                    out_.append(buf);
                } else {
                    out_.push_back(static_cast<char>(c));
                }
                break;
            }
        }
        out_.push_back('"');
    }

    turbo::Status TextSerializer::write_scalar_prefix() {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("text write without message frame");
        }
        Frame& frame = stack_.back();
        if (frame.kind == FrameKind::kList) {
            if (frame.field_name.empty()) {
                return turbo::failed_precondition_error("text list element missing field name");
            }
            write_indent();
            out_.append(frame.field_name);
            out_.append(": ");
            return turbo::ok_status();
        }
        if (frame.kind == FrameKind::kMap) {
            if (frame.map_expect_key) {
                return turbo::ok_status();
            }
            if (frame.field_name.empty() || frame.pending_map_key.empty()) {
                return turbo::failed_precondition_error("text map value missing key");
            }
            write_indent();
            out_.append(frame.field_name);
            out_.append(" {\n");
            ++indent_;
            write_indent();
            out_.append("key: ");
            write_escaped_string(frame.pending_map_key);
            out_.push_back('\n');
            write_indent();
            out_.append("value: ");
            return turbo::ok_status();
        }
        if (!frame.in_field || frame.field_name.empty()) {
            return turbo::failed_precondition_error("text scalar outside a field");
        }
        write_indent();
        out_.append(frame.field_name);
        out_.append(": ");
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::emit_bool(bool value) {
        turbo::Status status = write_scalar_prefix();
        if (!status.ok()) {
            return status;
        }
        Frame& frame = stack_.back();
        if (frame.kind == FrameKind::kMap && frame.map_expect_key) {
            return turbo::invalid_argument_error("text map key must be string");
        }
        out_.append(value ? "true" : "false");
        out_.push_back('\n');
        if (frame.kind == FrameKind::kMap && !frame.map_expect_key) {
            --indent_;
            write_indent();
            out_.append("}\n");
            frame.pending_map_key.clear();
            frame.map_expect_key = true;
        }
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::emit_number(std::string_view digits) {
        turbo::Status status = write_scalar_prefix();
        if (!status.ok()) {
            return status;
        }
        Frame& frame = stack_.back();
        if (frame.kind == FrameKind::kMap && frame.map_expect_key) {
            return turbo::invalid_argument_error("text map key must be string");
        }
        out_.append(digits);
        out_.push_back('\n');
        if (frame.kind == FrameKind::kMap && !frame.map_expect_key) {
            --indent_;
            write_indent();
            out_.append("}\n");
            frame.pending_map_key.clear();
            frame.map_expect_key = true;
        }
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::emit_string(std::string_view value) {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("text write without message frame");
        }
        Frame& frame = stack_.back();
        if (frame.kind == FrameKind::kMap && frame.map_expect_key) {
            frame.pending_map_key = std::string(value);
            frame.map_expect_key = false;
            return turbo::ok_status();
        }
        turbo::Status status = write_scalar_prefix();
        if (!status.ok()) {
            return status;
        }
        write_escaped_string(value);
        out_.push_back('\n');
        if (frame.kind == FrameKind::kMap && !frame.map_expect_key) {
            --indent_;
            write_indent();
            out_.append("}\n");
            frame.pending_map_key.clear();
            frame.map_expect_key = true;
        }
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::begin_message(const TypeInfo* info) {
        if (info == nullptr) {
            return turbo::invalid_argument_error("text message type is missing");
        }
        if (unwrap_type_info(info) == nullptr) {
            return turbo::invalid_argument_error("text message type is missing");
        }

        if (stack_.empty()) {
            if (is_list(info) || is_set(info) || is_map(info)) {
                return turbo::invalid_argument_error("text root must be a struct");
            }
            out_.clear();
            stack_.push_back(Frame { info, FrameKind::kStruct, { }, false, true, { } });
            return turbo::ok_status();
        }

        Frame& parent = stack_.back();
        std::string inherited_name = parent.field_name;

        if (is_map(info)) {
            stack_.push_back(Frame { info, FrameKind::kMap, inherited_name, false, true, { } });
            return turbo::ok_status();
        }
        if (is_list(info) || is_set(info)) {
            stack_.push_back(Frame { info, FrameKind::kList, inherited_name, false, true, { } });
            return turbo::ok_status();
        }

        // Nested / list-element struct.
        if (parent.kind == FrameKind::kList) {
            write_indent();
            out_.append(inherited_name);
            out_.append(" {\n");
            ++indent_;
            stack_.push_back(Frame { info, FrameKind::kStruct, { }, false, true, { } });
            return turbo::ok_status();
        }
        if (parent.kind == FrameKind::kMap) {
            if (parent.map_expect_key || parent.pending_map_key.empty()) {
                return turbo::failed_precondition_error("text map message value without key");
            }
            write_indent();
            out_.append(parent.field_name);
            out_.append(" {\n");
            ++indent_;
            write_indent();
            out_.append("key: ");
            write_escaped_string(parent.pending_map_key);
            out_.push_back('\n');
            write_indent();
            out_.append("value {\n");
            ++indent_;
            stack_.push_back(Frame { info, FrameKind::kStruct, { }, false, true, { } });
            return turbo::ok_status();
        }
        if (!parent.in_field || parent.field_name.empty()) {
            return turbo::failed_precondition_error("text nested message without field");
        }
        write_indent();
        out_.append(parent.field_name);
        out_.append(" {\n");
        ++indent_;
        stack_.push_back(Frame { info, FrameKind::kStruct, { }, false, true, { } });
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::end_message() {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("text end_message without begin_message");
        }
        const Frame frame = stack_.back();
        stack_.pop_back();
        if (frame.kind == FrameKind::kStruct) {
            if (!stack_.empty()) {
                --indent_;
                write_indent();
                out_.append("}\n");
                Frame& parent = stack_.back();
                if (parent.kind == FrameKind::kMap && !parent.map_expect_key) {
                    --indent_;
                    write_indent();
                    out_.append("}\n");
                    parent.pending_map_key.clear();
                    parent.map_expect_key = true;
                }
            }
        }
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::begin_field(uint16_t id) {
        if (stack_.empty() || stack_.back().kind != FrameKind::kStruct) {
            return turbo::failed_precondition_error("text field requires a struct frame");
        }
        Frame& frame = stack_.back();
        const SchemaType* schema = SchemaType::from(unwrap_type_info(frame.info));
        const SchemaStruct* structured = schema == nullptr ? nullptr : schema->as_struct();
        const SchemaField* field = find_field_by_id(structured, id);
        if (field == nullptr || field->name().empty()) {
            return turbo::invalid_argument_error("text field is missing");
        }
        frame.field_name = field->name();
        frame.in_field = true;
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::end_field() {
        if (stack_.empty() || !stack_.back().in_field) {
            return turbo::failed_precondition_error("text end_field without begin_field");
        }
        stack_.back().in_field = false;
        stack_.back().field_name.clear();
        return turbo::ok_status();
    }

    turbo::Status TextSerializer::write_field(bool value) {
        return emit_bool(value);
    }

    turbo::Status TextSerializer::write_field(int8_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(uint8_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(int16_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(uint16_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(int32_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(uint32_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(int64_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(uint64_t value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(__int128 value) {
        return emit_number(int128_digits(value));
    }

    turbo::Status TextSerializer::write_field(unsigned __int128 value) {
        return emit_number(uint128_digits(value));
    }

    turbo::Status TextSerializer::write_field(float value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(double value) {
        return emit_number(turbo::str_cat(value));
    }

    turbo::Status TextSerializer::write_field(std::string_view value) {
        return emit_string(value);
    }

    turbo::Status TextSerializer::write_field(const Message& value) {
        return const_cast<Message&>(value).serialize(this);
    }

    turbo::Status TextSerializer::write_unknown_fields(const std::vector<Message::Entity>& fields) {
        for (const Message::Entity& field : fields) {
            write_indent();
            if (const std::string* name = std::get_if<std::string>(&field.identify)) {
                out_.append(*name);
            } else {
                out_.append(std::to_string(std::get<uint16_t>(field.identify)));
            }
            out_.append(": ");
            out_.append(field.value);
            out_.push_back('\n');
        }
        return turbo::ok_status();
    }

} // namespace shark
