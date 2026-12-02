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
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

namespace shark {

    class TomlSerializer final : public Serializer {
    public:
        TomlSerializer();

        [[nodiscard]] std::string_view toml() const;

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
            kTable = 0,
            kArray = 1,
            kArrayOfTables = 2,
            kMapTable = 3,
        };

        struct Frame {
            const TypeInfo* info { nullptr };
            FrameKind kind { FrameKind::kTable };
            toml::table* table { nullptr };
            toml::array* array { nullptr };
            uint16_t field_id { 0 };
            bool in_field { false };
            std::string pending_key;
            std::string pending_map_key;
            // True while serializing an element of a top-level array-of-tables.
            bool in_array_of_tables_element { false };
        };

        turbo::Status ensure_in_field() const;
        template <typename T>
        turbo::Status insert_value(T&& value);
        turbo::Status reject_if_nested_container(const TypeInfo* type) const;
        [[nodiscard]] static bool is_struct_list(const TypeInfo* type);

        toml::table root_;
        std::string text_;
        std::vector<Frame> stack_;
        // Counts active list/set/map frames (for nesting rejection).
        int container_depth_ { 0 };
        bool array_of_tables_active_ { false };
    };

    template <typename T>
    turbo::Status TomlSerializer::insert_value(T&& value) {
        if (stack_.empty()) {
            return turbo::failed_precondition_error("toml write without message frame");
        }
        Frame& frame = stack_.back();
        if (frame.kind == FrameKind::kArray || frame.kind == FrameKind::kArrayOfTables) {
            if (frame.array == nullptr) {
                return turbo::failed_precondition_error("toml array frame is missing");
            }
            frame.array->push_back(std::forward<T>(value));
            return turbo::ok_status();
        }
        if (frame.kind == FrameKind::kMapTable) {
            if (frame.pending_map_key.empty() || frame.table == nullptr) {
                return turbo::failed_precondition_error("toml map value without key");
            }
            frame.table->insert_or_assign(frame.pending_map_key, std::forward<T>(value));
            frame.pending_map_key.clear();
            return turbo::ok_status();
        }
        if (!frame.in_field || frame.pending_key.empty()) {
            return turbo::failed_precondition_error("toml table write without key");
        }
        if (frame.table == nullptr) {
            return turbo::failed_precondition_error("toml table frame is missing");
        }
        frame.table->insert_or_assign(frame.pending_key, std::forward<T>(value));
        return turbo::ok_status();
    }

} // namespace shark
