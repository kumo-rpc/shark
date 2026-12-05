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

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

namespace shark {

    class JsonSerializer : public Serializer {
    public:
        JsonSerializer();

        [[nodiscard]] std::string_view json() const;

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
        struct Frame {
            const TypeInfo* info { nullptr };
            uint16_t field_id { 0 };
            bool in_field { false };
        };

        rapidjson::StringBuffer buffer_;
        rapidjson::Writer<rapidjson::StringBuffer> writer_;
        std::vector<Frame> stack_;
    };

} // namespace shark
