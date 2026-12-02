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

#include <shark/persist.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace shark {

    class TextSerializer final : public Serializer {
    public:
        TextSerializer() = default;

        [[nodiscard]] std::string_view text() const;

        turbo::Status begin_message(const TypeInfo* info) override;
        turbo::Status end_message() override;
        turbo::Status begin_field(uint16_t id) override;
        turbo::Status end_field() override;

        turbo::Status write_field(bool value) override;
        turbo::Status write_field(int8_t value) override;
        turbo::Status write_field(uint8_t value) override;
        turbo::Status write_field(int16_t value) override;
        turbo::Status write_field(uint16_t value) override;
        turbo::Status write_field(int32_t value) override;
        turbo::Status write_field(uint32_t value) override;
        turbo::Status write_field(int64_t value) override;
        turbo::Status write_field(uint64_t value) override;
        turbo::Status write_field(__int128 value) override;
        turbo::Status write_field(unsigned __int128 value) override;
        turbo::Status write_field(float value) override;
        turbo::Status write_field(double value) override;
        turbo::Status write_field(std::string_view value) override;
        turbo::Status write_field(const Message& value) override;
        turbo::Status write_unknown_fields(const std::vector<Message::Entity>& fields) override;

    private:
        enum class FrameKind : uint8_t {
            kStruct = 0,
            kList = 1,
            kMap = 2,
        };

        struct Frame {
            const TypeInfo* info { nullptr };
            FrameKind kind { FrameKind::kStruct };
            std::string field_name;
            bool in_field { false };
            bool map_expect_key { true };
            std::string pending_map_key;
        };

        void write_indent();
        void write_escaped_string(std::string_view value);
        turbo::Status write_scalar_prefix();
        turbo::Status emit_bool(bool value);
        turbo::Status emit_number(std::string_view digits);
        turbo::Status emit_string(std::string_view value);

        std::string out_;
        std::vector<Frame> stack_;
        int indent_ { 0 };
    };

} // namespace shark
