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
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

namespace shark {

    class TomlDeserializer final : public Deserializer {
    public:
        TomlDeserializer() = default;
        explicit TomlDeserializer(std::string_view text);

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

    private:
        struct MapEntry {
            std::string key;
            const toml::node* value { nullptr };
        };

        struct Frame {
            const toml::node* node { nullptr };
            std::size_t cursor { 0 };
            bool is_array { false };
            bool is_map_table { false };
            bool is_map_key { false };
            std::string map_key;
            std::vector<MapEntry> map_entries;
        };

        [[nodiscard]] const toml::node* current() const;
        turbo::Status read_table(Message* msg, const toml::table& table);
        turbo::Status push_node(const toml::node* node, bool is_array);
        turbo::Status begin_map_table(const toml::table& table);

        toml::table root_;
        std::vector<Frame> stack_;
    };

} // namespace shark
