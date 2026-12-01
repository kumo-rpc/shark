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

#include <shark/io/coded_stream.h>
#include <shark/persist.h>
#include <shark/persist/wire/wire_decide.h>
#include <shark/persist/wire/wire_plan.h>
#include <shark/persist/wire/wire_tag.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace shark {

    class WireSerializer final : public Serializer {
    public:
        explicit WireSerializer(io::CodedOutputStream* output);

        turbo::Result<uint64_t> measure(const Message* message) override;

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
            const TypeInfo* info{nullptr};
            uint16_t field_id{0};
            bool in_field{false};
            wire::WirePlan field_plan{};
        };

        turbo::Result<uint64_t> measure_body(const Message& message);
        turbo::Status emit_tag(const wire::WireTag& tag);
        turbo::Status emit_raw(const void* data, size_t size);
        turbo::Status emit_u32(uint32_t value);
        turbo::Status emit_u64(uint64_t value);
        turbo::Status write_inline_field(wire::WireType type, uint8_t value);
        turbo::Status write_fixed_field(wire::WireType type, const void* data, size_t size);
        turbo::Status write_integer_field(wire::WireType logical_type,
                                          const wire::IntegerEncodeDecision& decision,
                                          const void* fixed_bytes);
        turbo::Status write_length_delimited_bytes(wire::WireType type, std::string_view data);
        [[nodiscard]] bool measuring() const { return size_sink_ != nullptr; }

        io::CodedOutputStream* output_{nullptr};
        uint64_t* size_sink_{nullptr};
        std::vector<Frame> stack_;
    };

}  // namespace shark
