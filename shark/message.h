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

#include <turbo/status/status.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace shark {

    class Serializer;
    class Deserializer;
    class TypeInfo;

    class Message {
    public:
        virtual ~Message() = default;

        virtual const TypeInfo* get_schema() const = 0;

        virtual turbo::Status serialize(Serializer* serializer) = 0;
        virtual turbo::Status deserialize(Deserializer* deserializer) = 0;

        // Typed field fill used by input-driven deserializers (containers need generated proxies).
        virtual turbo::Status deserialize_field(uint16_t field_id, Deserializer* deserializer) {
            (void)field_id;
            (void)deserializer;
            return turbo::unimplemented_error("deserialize_field");
        }

        virtual void* mark(uint16_t field_id, bool flag) = 0;
        virtual void* mark(std::string_view field_name, bool flag) = 0;

        [[nodiscard]] virtual bool has_field(uint16_t field_id) const {
            (void)field_id;
            return false;
        }
        [[nodiscard]] virtual bool has_field(std::string_view field_name) const {
            (void)field_name;
            return false;
        }

        virtual void* value_ptr(uint16_t field_id) = 0;
        virtual void* value_ptr(std::string_view field_name) = 0;

        [[nodiscard]] const void* value_ptr(uint16_t field_id) const {
            return const_cast<Message*>(this)->value_ptr(field_id);
        }
        [[nodiscard]] const void* value_ptr(std::string_view field_name) const {
            return const_cast<Message*>(this)->value_ptr(field_name);
        }

        struct Entity {
            std::variant<std::string, uint16_t> identify;
            std::string value;
        };

        void add_unknown_field(Entity field) {
            unknown_field.push_back(std::move(field));
        }

        void clear_unknown_fields() {
            unknown_field.clear();
        }

        [[nodiscard]] const std::vector<Entity>& unknown_fields() const {
            return unknown_field;
        }

       [[nodiscard]] virtual bool is_dynamic() const {
            return false;
        }
    protected:
        std::vector<Entity> unknown_field;
    };

}  // namespace shark
