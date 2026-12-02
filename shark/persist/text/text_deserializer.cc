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

#include <shark/persist/text/text_deserializer.h>

#include <shark/message.h>
#include <shark/persist/container_message.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>

#include <turbo/numeric/int128.h>
#include <turbo/strings/numbers.h>
#include <turbo/strings/strip.h>

#include <cstdlib>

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

        std::string unquote(std::string_view token) {
            if (token.size() >= 2 && ((token.front() == '"' && token.back() == '"') || (token.front() == '\'' && token.back() == '\'') || (token.front() == '`' && token.back() == '`'))) {
                return std::string(token.substr(1, token.size() - 2));
            }
            return std::string(token);
        }

        bool parse_escape_string(std::string_view raw, std::string* out) {
            out->clear();
            for (std::size_t i = 0; i < raw.size(); ++i) {
                char c = raw[i];
                if (c != '\\' || i + 1 >= raw.size()) {
                    out->push_back(c);
                    continue;
                }
                char n = raw[++i];
                switch (n) {
                case 'n':
                    out->push_back('\n');
                    break;
                case 'r':
                    out->push_back('\r');
                    break;
                case 't':
                    out->push_back('\t');
                    break;
                case '"':
                case '\'':
                case '\\':
                    out->push_back(n);
                    break;
                default:
                    if (n >= '0' && n <= '7') {
                        int value = n - '0';
                        for (int k = 0; k < 2 && i + 1 < raw.size(); ++k) {
                            char d = raw[i + 1];
                            if (d < '0' || d > '7') {
                                break;
                            }
                            ++i;
                            value = value * 8 + (d - '0');
                        }
                        out->push_back(static_cast<char>(value));
                    } else {
                        out->push_back(n);
                    }
                    break;
                }
            }
            return true;
        }

    } // namespace

    TextDeserializer::TextDeserializer(std::string_view text) {
        (void)reset(text);
    }

    turbo::Status TextDeserializer::reset(std::string_view text) {
        input_.assign(text.data(), text.size());
        lexer_ = std::make_unique<parser::ExpressionLexer>(input_);
        stack_.clear();
        stack_.push_back(Frame { FrameKind::kMessage, false, { }, 0, false, false });
        return turbo::ok_status();
    }

    bool TextDeserializer::container_append() const {
        return true;
    }

    void TextDeserializer::skip_trivia() {
        if (lexer_ == nullptr) {
            return;
        }
        for (;;) {
            lexer_->consume_white_space(true);
            if (lexer_->look_at().type != parser::TokenType::Comment) {
                return;
            }
            lexer_->consume();
        }
    }

    bool TextDeserializer::at_end() const {
        if (lexer_ == nullptr) {
            return true;
        }
        auto* self = const_cast<TextDeserializer*>(this);
        self->skip_trivia();
        const parser::Token& tok = self->lexer_->look_at();
        return tok.is_end() || tok.is_error();
    }

    bool TextDeserializer::looking(std::string_view tok) {
        skip_trivia();
        return lexer_ != nullptr && lexer_->look_at(tok);
    }

    bool TextDeserializer::looking_type(parser::TokenType type) {
        skip_trivia();
        return lexer_ != nullptr && lexer_->look_at().type == type;
    }

    bool TextDeserializer::try_consume(std::string_view tok) {
        skip_trivia();
        if (lexer_ == nullptr || !lexer_->look_at(tok)) {
            return false;
        }
        lexer_->consume();
        return true;
    }

    bool TextDeserializer::try_consume_type(parser::TokenType type) {
        skip_trivia();
        if (lexer_ == nullptr || lexer_->look_at().type != type) {
            return false;
        }
        lexer_->consume();
        return true;
    }

    turbo::Status TextDeserializer::consume(std::string_view tok) {
        if (!try_consume(tok)) {
            return turbo::invalid_argument_error(std::string("text expected token: ") + std::string(tok));
        }
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::parse_scalar(ScalarValue* out) {
        skip_trivia();
        if (lexer_ == nullptr) {
            return turbo::failed_precondition_error("text lexer is missing");
        }
        const parser::Token& tok = lexer_->look_at();
        if (tok.type == parser::TokenType::BareWord) {
            const std::string_view word = tok.view();
            if (word == "true" || word == "True") {
                out->type = ScalarValue::Type::kBool;
                out->bool_value = true;
                out->text.clear();
                lexer_->consume();
                return turbo::ok_status();
            }
            if (word == "false" || word == "False") {
                out->type = ScalarValue::Type::kBool;
                out->bool_value = false;
                out->text.clear();
                lexer_->consume();
                return turbo::ok_status();
            }
            out->type = ScalarValue::Type::kIdent;
            out->text = std::string(word);
            lexer_->consume();
            return turbo::ok_status();
        }
        if (tok.type == parser::TokenType::Number || tok.type == parser::TokenType::Plus || tok.type == parser::TokenType::Minus) {
            std::string digits;
            if (tok.type == parser::TokenType::Plus || tok.type == parser::TokenType::Minus) {
                digits.push_back(tok.view().front());
                lexer_->consume();
                skip_trivia();
                if (lexer_->look_at().type != parser::TokenType::Number) {
                    return turbo::invalid_argument_error("text number is invalid");
                }
                digits.append(lexer_->look_at().view());
                lexer_->consume();
            } else {
                digits = std::string(tok.view());
                lexer_->consume();
            }
            out->type = ScalarValue::Type::kNumber;
            out->text = std::move(digits);
            return turbo::ok_status();
        }
        if (tok.type == parser::TokenType::StringLiteral || tok.type == parser::TokenType::QuotedIdentifier) {
            std::string raw = unquote(tok.view());
            std::string decoded;
            parse_escape_string(raw, &decoded);
            out->type = ScalarValue::Type::kString;
            out->text = std::move(decoded);
            lexer_->consume();
            return turbo::ok_status();
        }
        return turbo::invalid_argument_error("text scalar value is invalid");
    }

    turbo::Status TextDeserializer::push_scalar(ScalarValue value) {
        stack_.push_back(Frame { FrameKind::kScalar, false, std::move(value), 0, false, false });
        return turbo::ok_status();
    }

    bool TextDeserializer::field_is_container(const SchemaField* field) {
        if (field == nullptr || field->type() == nullptr) {
            return false;
        }
        const SchemaType* type = unwrap_schema_type(field->type());
        return type_is_list(type) || type_is_set(type) || type_is_map(type);
    }

    bool TextDeserializer::container_has_more() const {
        if (stack_.empty() || stack_.back().kind != FrameKind::kArray) {
            return false;
        }
        const Frame& frame = stack_.back();
        if (frame.array_remaining > 0) {
            return true;
        }
        if (!frame.array_open) {
            return false;
        }
        auto* self = const_cast<TextDeserializer*>(this);
        self->skip_trivia();
        if (self->looking("]")) {
            return false;
        }
        return !self->at_end();
    }

    turbo::Status TextDeserializer::container_next() {
        if (stack_.empty() || stack_.back().kind != FrameKind::kArray) {
            return turbo::failed_precondition_error("text container frame is missing");
        }
        Frame& frame = stack_.back();
        if (frame.array_remaining > 0) {
            --frame.array_remaining;
            if (frame.pending_message_element) {
                frame.pending_message_element = false;
                stack_.push_back(Frame { FrameKind::kMessage, true, { }, 0, false, false });
                return turbo::ok_status();
            }
            return push_scalar(frame.scalar);
        }
        if (!frame.array_open) {
            return turbo::failed_precondition_error("text container frame is missing");
        }
        skip_trivia();
        if (looking("]")) {
            return turbo::outOf_range_error("text container cursor is out of range");
        }
        if (looking("{")) {
            lexer_->consume();
            stack_.push_back(Frame { FrameKind::kMessage, true, { }, 0, false, false });
            return turbo::ok_status();
        }
        ScalarValue scalar;
        turbo::Status status = parse_scalar(&scalar);
        if (!status.ok()) {
            return status;
        }
        return push_scalar(std::move(scalar));
    }

    void TextDeserializer::container_done_element() {
        if (stack_.size() > 1) {
            stack_.pop_back();
        }
        if (!stack_.empty() && stack_.back().kind == FrameKind::kArray) {
            skip_trivia();
            try_consume(",");
        }
    }

    turbo::Status TextDeserializer::begin_array_value() {
        if (!try_consume("[")) {
            return turbo::invalid_argument_error("text array expected '['");
        }
        stack_.push_back(Frame { FrameKind::kArray, false, { }, 0, true, false });
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_message_fields(Message* msg) {
        msg->clear_unknown_fields();
        const SchemaType* type = unwrap_schema_type(SchemaType::from(msg->get_schema()));
        const SchemaStruct* structured = type == nullptr ? nullptr : type->as_struct();
        if (structured == nullptr || structured->is_type()) {
            return turbo::invalid_argument_error("text message is not a struct");
        }

        while (!at_end()) {
            skip_trivia();
            if (looking("}")) {
                break;
            }
            if (!looking_type(parser::TokenType::BareWord)) {
                return turbo::invalid_argument_error("text field name is missing");
            }
            const std::string name(lexer_->look_at().view());
            lexer_->consume();
            skip_trivia();
            try_consume(":");
            skip_trivia();

            const SchemaField* field = find_field_by_name(structured, name);
            if (field == nullptr) {
                // Keep unknown as name + remainder guess: skip one value.
                std::string snippet;
                if (looking("{")) {
                    snippet = "{...}";
                    int depth = 0;
                    do {
                        if (looking("{")) {
                            ++depth;
                            lexer_->consume();
                        } else if (looking("}")) {
                            --depth;
                            lexer_->consume();
                        } else {
                            snippet.append(lexer_->look_at().view());
                            snippet.push_back(' ');
                            lexer_->consume();
                        }
                    } while (depth > 0 && !at_end());
                } else if (looking("[")) {
                    snippet = "[...]";
                    int depth = 0;
                    do {
                        if (looking("[")) {
                            ++depth;
                            lexer_->consume();
                        } else if (looking("]")) {
                            --depth;
                            lexer_->consume();
                        } else {
                            lexer_->consume();
                        }
                    } while (depth > 0 && !at_end());
                } else {
                    ScalarValue scalar;
                    turbo::Status status = parse_scalar(&scalar);
                    if (!status.ok()) {
                        return status;
                    }
                    snippet = scalar.text.empty() ? (scalar.bool_value ? "true" : "false") : scalar.text;
                }
                msg->add_unknown_field(Message::Entity { name, snippet });
                (void)(try_consume(";") || try_consume(","));
                continue;
            }

            void* ptr = msg->mark(field->id(), true);
            if (ptr == nullptr) {
                return turbo::invalid_argument_error("text field mark failed");
            }

            turbo::Status status = turbo::ok_status();
            if (looking("{")) {
                lexer_->consume();
                if (field_is_container(field)) {
                    stack_.push_back(Frame { FrameKind::kArray, false, { }, 1, false, true });
                    status = msg->deserialize_field(field->id(), this);
                    if (stack_.size() > 1 && stack_.back().kind == FrameKind::kArray) {
                        stack_.pop_back();
                    }
                } else {
                    stack_.push_back(Frame { FrameKind::kMessage, true, { }, 0, false, false });
                    status = msg->deserialize_field(field->id(), this);
                    if (stack_.size() > 1 && stack_.back().kind == FrameKind::kMessage) {
                        stack_.pop_back();
                    }
                }
            } else if (looking("[")) {
                status = begin_array_value();
                if (!status.ok()) {
                    return status;
                }
                status = msg->deserialize_field(field->id(), this);
                if (!status.ok()) {
                    return status;
                }
                skip_trivia();
                status = consume("]");
                if (stack_.size() > 1 && stack_.back().kind == FrameKind::kArray) {
                    stack_.pop_back();
                }
            } else {
                ScalarValue scalar;
                status = parse_scalar(&scalar);
                if (!status.ok()) {
                    return status;
                }
                if (field_is_container(field)) {
                    stack_.push_back(Frame { FrameKind::kArray, false, std::move(scalar), 1, false, false });
                    status = msg->deserialize_field(field->id(), this);
                    if (stack_.size() > 1 && stack_.back().kind == FrameKind::kArray) {
                        stack_.pop_back();
                    }
                } else {
                    status = push_scalar(std::move(scalar));
                    if (!status.ok()) {
                        return status;
                    }
                    status = msg->deserialize_field(field->id(), this);
                    if (stack_.size() > 1 && stack_.back().kind == FrameKind::kScalar) {
                        stack_.pop_back();
                    }
                }
            }
            if (!status.ok()) {
                return status;
            }
            if (!(try_consume(";") || try_consume(","))) {
                // Separators are optional in TextFormat.
            }
        }

        if (!stack_.empty() && stack_.back().close_brace) {
            turbo::Status status = consume("}");
            if (!status.ok()) {
                return status;
            }
        }
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read(Message* msg) {
        if (msg == nullptr) {
            return turbo::invalid_argument_error("text message is missing");
        }
        const SchemaType* type = unwrap_schema_type(SchemaType::from(msg->get_schema()));
        if (type == nullptr) {
            return turbo::invalid_argument_error("text message type is missing");
        }
        if (type_is_list(type) || type_is_set(type) || type_is_map(type)) {
            return msg->deserialize(this);
        }
        return read_message_fields(msg);
    }

    turbo::Status TextDeserializer::read_field(bool* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text bool is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        if (scalar.type == ScalarValue::Type::kBool) {
            *value = scalar.bool_value;
            return turbo::ok_status();
        }
        return turbo::invalid_argument_error("text bool is invalid");
    }

    turbo::Status TextDeserializer::read_field(int8_t* value) {
        int64_t wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<int8_t>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(uint8_t* value) {
        uint64_t wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<uint8_t>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(int16_t* value) {
        int64_t wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<int16_t>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(uint16_t* value) {
        uint64_t wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<uint16_t>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(int32_t* value) {
        int64_t wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<int32_t>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(uint32_t* value) {
        uint64_t wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<uint32_t>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(int64_t* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text int64 is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        if (scalar.type != ScalarValue::Type::kNumber && scalar.type != ScalarValue::Type::kIdent) {
            return turbo::invalid_argument_error("text int64 is invalid");
        }
        if (!turbo::SimpleAtoi(scalar.text, value)) {
            return turbo::invalid_argument_error("text int64 parse failed");
        }
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(uint64_t* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text uint64 is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        if (scalar.type != ScalarValue::Type::kNumber && scalar.type != ScalarValue::Type::kIdent) {
            return turbo::invalid_argument_error("text uint64 is invalid");
        }
        if (!turbo::SimpleAtoi(scalar.text, value)) {
            return turbo::invalid_argument_error("text uint64 parse failed");
        }
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(__int128* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text int128 is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        turbo::int128 wide = 0;
        if (!turbo::SimpleAtoi(scalar.text, &wide)) {
            return turbo::invalid_argument_error("text int128 parse failed");
        }
        *value = static_cast<__int128>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(unsigned __int128* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text uint128 is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        turbo::uint128 wide = 0;
        if (!turbo::SimpleAtoi(scalar.text, &wide)) {
            return turbo::invalid_argument_error("text uint128 parse failed");
        }
        *value = static_cast<unsigned __int128>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(float* value) {
        double wide = 0;
        turbo::Status status = read_field(&wide);
        if (!status.ok()) {
            return status;
        }
        *value = static_cast<float>(wide);
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(double* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text double is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        if (!turbo::SimpleAtod(scalar.text, value)) {
            return turbo::invalid_argument_error("text double parse failed");
        }
        return turbo::ok_status();
    }

    turbo::Status TextDeserializer::read_field(std::string* value) {
        if (value == nullptr || stack_.empty() || stack_.back().kind != FrameKind::kScalar) {
            return turbo::invalid_argument_error("text string is invalid");
        }
        const ScalarValue& scalar = stack_.back().scalar;
        if (scalar.type == ScalarValue::Type::kString || scalar.type == ScalarValue::Type::kIdent || scalar.type == ScalarValue::Type::kNumber) {
            *value = scalar.text;
            return turbo::ok_status();
        }
        if (scalar.type == ScalarValue::Type::kBool) {
            *value = scalar.bool_value ? "true" : "false";
            return turbo::ok_status();
        }
        return turbo::invalid_argument_error("text string is invalid");
    }

    turbo::Status TextDeserializer::read_field(Message* value) {
        if (value == nullptr) {
            return turbo::invalid_argument_error("text nested message is missing");
        }
        return read(value);
    }

} // namespace shark
