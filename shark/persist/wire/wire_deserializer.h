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
#include <shark/persist/wire/wire_plan.h>
#include <shark/persist/wire/wire_tag.h>

#include <cstdint>
#include <string>
#include <vector>

namespace shark {

    class WireDeserializer final : public Deserializer {
    public:
        explicit WireDeserializer(io::CodedInputStream* input);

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

        [[nodiscard]] bool current_is_array() const override;
        [[nodiscard]] std::size_t current_array_size() const override;
        turbo::Status push_array_element(std::size_t index) override;
        void pop_value() override;

    private:
        turbo::Status read_struct(Message* msg);
        turbo::Status read_container_message(Message* msg);
        [[nodiscard]] bool message_bytes_remain() const;
        turbo::Status read_tag(wire::WireTag* tag);
        turbo::Status skip_payload(const wire::WireTag& tag, std::string* raw_after_tag);
        turbo::Status consume_length_delimited_body(uint32_t* body_len);
        turbo::Status read_raw(void* data, int size);
        turbo::Status read_le_u32(uint32_t* value);
        turbo::Status read_le_u64(uint64_t* value);
        turbo::Status read_bytes(std::string* out, uint32_t size);

        template <typename T>
        turbo::Status read_signed_integer(T* value, uint8_t logical_width, wire::WireType expected);
        template <typename T>
        turbo::Status read_unsigned_integer(T* value, uint8_t logical_width, wire::WireType expected);

        turbo::Status expect_type(wire::WireType expected) const;
        turbo::Status enter_length_delimited_child(uint32_t body_len);
        void leave_length_delimited_child();

        io::CodedInputStream* input_{nullptr};
        bool tagged_pending_{false};
        wire::WireTag pending_tag_{};
        std::vector<io::CodedInputStream::Limit> limit_stack_;
    };

}  // namespace shark
