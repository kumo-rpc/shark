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

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace shark {

    class JsonDeserializer : public Deserializer {
    public:
        JsonDeserializer() = default;
        explicit JsonDeserializer(std::string_view json);

        turbo::Status reset(std::string_view json);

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

    private:
        struct Frame {
            std::string_view value;
            std::vector<std::string_view> array_elements;
            bool array_parsed { false };
            std::size_t array_cursor { 0 };
        };

        [[nodiscard]] std::string_view current() const;
        turbo::Status ensure_array_elements();
        turbo::Status read_object(Message* msg);

        // JSON array helpers used only to implement container_*.
        [[nodiscard]] bool current_is_array() const;
        [[nodiscard]] std::size_t current_array_size() const;
        turbo::Status push_array_element(std::size_t index);
        void pop_value();

        std::string input_;
        std::vector<Frame> stack_;
    };

} // namespace shark
