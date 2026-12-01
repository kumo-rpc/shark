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

#include <shark/message.h>
#include <turbo/status/result.h>
#include <turbo/status/status.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace shark {

    class TypeInfo;

    class Serializer {
    public:
        virtual ~Serializer() = default;

        virtual turbo::Status begin_message(const TypeInfo* info) = 0;
        virtual turbo::Status end_message() = 0;
        virtual turbo::Status begin_field(uint16_t id) = 0;
        virtual turbo::Status end_field() = 0;

        virtual turbo::Status write_field(bool value) = 0;
        virtual turbo::Status write_field(int8_t value) = 0;
        virtual turbo::Status write_field(uint8_t value) = 0;
        virtual turbo::Status write_field(int16_t value) = 0;
        virtual turbo::Status write_field(uint16_t value) = 0;
        virtual turbo::Status write_field(int32_t value) = 0;
        virtual turbo::Status write_field(uint32_t value) = 0;
        virtual turbo::Status write_field(int64_t value) = 0;
        virtual turbo::Status write_field(uint64_t value) = 0;
        virtual turbo::Status write_field(__int128 value) = 0;
        virtual turbo::Status write_field(unsigned __int128 value) = 0;
        virtual turbo::Status write_field(float value) = 0;
        virtual turbo::Status write_field(double value) = 0;
        virtual turbo::Status write_field(std::string_view value) = 0;
        virtual turbo::Status write_field(const Message& value) = 0;

        virtual turbo::Status write_unknown_fields(const std::vector<Message::Entity>& fields) = 0;

        // Format-specific sizing. Default: unsupported. Wire (etc.) may override
        // and walk TypeInfo + values without a generated Message::byte_size.
        virtual turbo::Result<uint64_t> measure(const Message* message) {
            (void)message;
            return turbo::unimplemented_error("Serializer::measure");
        }
    };

    class Deserializer {
    public:
        virtual ~Deserializer() = default;

        virtual turbo::Status read(Message* msg) = 0;

        virtual turbo::Status read_field(bool* value) = 0;
        virtual turbo::Status read_field(int8_t* value) = 0;
        virtual turbo::Status read_field(uint8_t* value) = 0;
        virtual turbo::Status read_field(int16_t* value) = 0;
        virtual turbo::Status read_field(uint16_t* value) = 0;
        virtual turbo::Status read_field(int32_t* value) = 0;
        virtual turbo::Status read_field(uint32_t* value) = 0;
        virtual turbo::Status read_field(int64_t* value) = 0;
        virtual turbo::Status read_field(uint64_t* value) = 0;
        virtual turbo::Status read_field(__int128* value) = 0;
        virtual turbo::Status read_field(unsigned __int128* value) = 0;
        virtual turbo::Status read_field(float* value) = 0;
        virtual turbo::Status read_field(double* value) = 0;
        virtual turbo::Status read_field(std::string* value) = 0;
        virtual turbo::Status read_field(Message* value) = 0;

        // Sequential container iteration (list/set/map body).
        // JSON: indexed array; Wire: bytes remaining under the current limit.
        [[nodiscard]] virtual bool container_has_more() const = 0;
        virtual turbo::Status container_next() = 0;
        virtual void container_done_element() = 0;

        // JSON array helpers (also used to implement container_* above).
        [[nodiscard]] virtual bool current_is_array() const = 0;
        [[nodiscard]] virtual std::size_t current_array_size() const = 0;
        virtual turbo::Status push_array_element(std::size_t index) = 0;
        virtual void pop_value() = 0;
    };

}  // namespace shark
