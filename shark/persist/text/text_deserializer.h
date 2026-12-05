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

#pragma once

#include <shark/io/lexer.h>
#include <shark/persist.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace shark {

    class SchemaField;

    class TextDeserializer final : public Deserializer {
    public:
        TextDeserializer() = default;
        explicit TextDeserializer(std::string_view text);

        turbo::Status reset(std::string_view text);

        turbo::Status read(Message* msg) override;

        turbo::Status read_field(bool* value) override;
        turbo::Status read_field(int8_t* value) override;
        turbo::Status read_field(uint8_t* value) override;
        turbo::Status read_field(int16_t* value) override;
        turbo::Status read_field(uint16_t* value) override;
        turbo::Status read_field(int32_t* value) override;
        turbo::Status read_field(uint32_t* value) override;
        turbo::Status read_field(int64_t* value) override;
        turbo::Status read_field(uint64_t* value) override;
        turbo::Status read_field(__int128* value) override;
        turbo::Status read_field(unsigned __int128* value) override;
        turbo::Status read_field(float* value) override;
        turbo::Status read_field(double* value) override;
        turbo::Status read_field(std::string* value) override;
        turbo::Status read_field(Message* value) override;

        [[nodiscard]] bool container_has_more() const override;
        turbo::Status container_next() override;
        void container_done_element() override;
        [[nodiscard]] bool container_append() const override;

    private:
        enum class FrameKind : uint8_t {
            kMessage = 0,
            kArray = 1,
            kScalar = 2,
        };

        struct ScalarValue {
            enum class Type : uint8_t {
                kBool,
                kNumber,
                kString,
                kIdent,
            };
            Type type { Type::kNumber };
            bool bool_value { false };
            std::string text;
        };

        struct Frame {
            FrameKind kind { FrameKind::kMessage };
            bool close_brace { false };
            ScalarValue scalar { };
            std::size_t array_remaining { 0 };
            bool array_open { false };
            // Single repeated message element: '{' already consumed.
            bool pending_message_element { false };
        };

        void skip_trivia();
        [[nodiscard]] bool at_end() const;
        [[nodiscard]] bool looking(std::string_view tok);
        [[nodiscard]] bool looking_type(parser::TokenType type);
        bool try_consume(std::string_view tok);
        bool try_consume_type(parser::TokenType type);
        turbo::Status consume(std::string_view tok);
        turbo::Status parse_scalar(ScalarValue* out);
        turbo::Status read_message_fields(Message* msg);
        turbo::Status push_scalar(ScalarValue value);
        turbo::Status begin_array_value();
        [[nodiscard]] static bool field_is_container(const SchemaField* field);

        std::string input_;
        std::unique_ptr<parser::ExpressionLexer> lexer_;
        std::vector<Frame> stack_;
    };

} // namespace shark
