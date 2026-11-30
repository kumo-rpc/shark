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
#include <shark/persist.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool.h>
#include <turbo/status/status.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace shark {

    template <typename Container>
    class ListMessage;

    template <typename Container>
    class SetMessage;

    template <typename Container>
    class MapMessage;

    inline const TypeInfo* unwrap_type_info(const TypeInfo* type) {
        while (type != nullptr && type->symbol_type_ == SymbolType::TYPE_ALIAS) {
            type = static_cast<const TypeAlias*>(type)->target_;
        }
        return type;
    }

    inline const TypeInfo* container_argument_type(const TypeInfo* type, uint32_t index) {
        type = unwrap_type_info(type);
        if (type == nullptr || type->symbol_type_ != SymbolType::STRUCT) {
            return nullptr;
        }
        const StructBase* structured = static_cast<const StructBase*>(type);
        if (index >= structured->name_.arguments_.size()) {
            return nullptr;
        }
        return unwrap_type_info(structured->name_.arguments_[index].type_);
    }

    template <typename T>
    turbo::Status write_element(Serializer* out, const TypeInfo* type, const T& value);

    template <typename Container>
    class ListMessage : public Message {
    public:
        ListMessage(const TypeInfo* type, Container* items)
            : type_(type), items_(items) {}

        const TypeInfo* get_schema() const override { return type_; }

        turbo::Status serialize(Serializer* serializer) override;
        turbo::Status deserialize(const Deserializer*) override { return turbo::ok_status(); }

        void* mark(uint16_t, bool) override { return nullptr; }
        void* mark(std::string_view, bool) override { return nullptr; }
        void* value_ptr(uint16_t) override { return nullptr; }
        void* value_ptr(std::string_view) override { return nullptr; }

    private:
        const TypeInfo* type_{nullptr};
        Container* items_{nullptr};
    };

    template <typename Container>
    class SetMessage : public Message {
    public:
        SetMessage(const TypeInfo* type, Container* items)
            : type_(type), items_(items) {}

        const TypeInfo* get_schema() const override { return type_; }

        turbo::Status serialize(Serializer* serializer) override;
        turbo::Status deserialize(const Deserializer*) override { return turbo::ok_status(); }

        void* mark(uint16_t, bool) override { return nullptr; }
        void* mark(std::string_view, bool) override { return nullptr; }
        void* value_ptr(uint16_t) override { return nullptr; }
        void* value_ptr(std::string_view) override { return nullptr; }

    private:
        const TypeInfo* type_{nullptr};
        Container* items_{nullptr};
    };

    template <typename Container>
    class MapMessage : public Message {
    public:
        MapMessage(const TypeInfo* type, Container* items)
            : type_(type), items_(items) {}

        const TypeInfo* get_schema() const override { return type_; }

        turbo::Status serialize(Serializer* serializer) override;
        turbo::Status deserialize(const Deserializer*) override { return turbo::ok_status(); }

        void* mark(uint16_t, bool) override { return nullptr; }
        void* mark(std::string_view, bool) override { return nullptr; }
        void* value_ptr(uint16_t) override { return nullptr; }
        void* value_ptr(std::string_view) override { return nullptr; }

    private:
        const TypeInfo* type_{nullptr};
        Container* items_{nullptr};
    };

    template <typename T>
    turbo::Status write_element(Serializer* out, const TypeInfo* type, const T& value) {
        if (out == nullptr) {
            return turbo::ok_status();
        }
        type = unwrap_type_info(type);
        if (type == nullptr) {
            return turbo::invalid_argument_error("container element type is missing");
        }
        using Element = std::remove_cv_t<T>;
        if constexpr (std::is_base_of_v<Message, Element>) {
            return out->write_field(static_cast<const Message&>(value));
        } else if constexpr (std::is_same_v<Element, std::string> || std::is_same_v<Element, std::string_view>) {
            return out->write_field(std::string_view(value));
        } else if constexpr (std::is_enum_v<Element>) {
            if (type->symbol_type_ != SymbolType::ENUM) {
                return turbo::invalid_argument_error("container element enum is missing");
            }
            const EnumBase* enumeration = static_cast<const EnumBase*>(type);
            switch (enumeration->underlying_) {
                case EnumBase::UnderlyingType::INT8:
                    return out->write_field(static_cast<int8_t>(value));
                case EnumBase::UnderlyingType::UINT8:
                    return out->write_field(static_cast<uint8_t>(value));
                case EnumBase::UnderlyingType::INT16:
                    return out->write_field(static_cast<int16_t>(value));
                case EnumBase::UnderlyingType::UINT16:
                    return out->write_field(static_cast<uint16_t>(value));
                case EnumBase::UnderlyingType::UINT32:
                    return out->write_field(static_cast<uint32_t>(value));
                case EnumBase::UnderlyingType::INT32:
                case EnumBase::UnderlyingType::NONE:
                    return out->write_field(static_cast<int32_t>(value));
            }
            return turbo::invalid_argument_error("container element enum is missing");
        } else if constexpr (std::is_arithmetic_v<Element> || std::is_same_v<Element, __int128> ||
                             std::is_same_v<Element, unsigned __int128>) {
            return out->write_field(value);
        } else {
            if (is_list(type)) {
                ListMessage<Element> proxy(type, const_cast<Element*>(&value));
                return out->write_field(proxy);
            }
            if (is_set(type)) {
                SetMessage<Element> proxy(type, const_cast<Element*>(&value));
                return out->write_field(proxy);
            }
            if (is_map(type)) {
                MapMessage<Element> proxy(type, const_cast<Element*>(&value));
                return out->write_field(proxy);
            }
            return turbo::invalid_argument_error("container element type is missing");
        }
    }

    template <typename Container>
    turbo::Status ListMessage<Container>::serialize(Serializer* serializer) {
        if (serializer == nullptr || items_ == nullptr) {
            return turbo::ok_status();
        }
        turbo::Status status = serializer->begin_message(type_);
        if (!status.ok()) {
            return status;
        }
        const TypeInfo* element = container_argument_type(type_, 0);
        for (std::size_t i = 0; i < items_->size(); ++i) {
            status = write_element(serializer, element, items_->at(i));
            if (!status.ok()) {
                return status;
            }
        }
        return serializer->end_message();
    }

    template <typename Container>
    turbo::Status SetMessage<Container>::serialize(Serializer* serializer) {
        if (serializer == nullptr || items_ == nullptr) {
            return turbo::ok_status();
        }
        turbo::Status status = serializer->begin_message(type_);
        if (!status.ok()) {
            return status;
        }
        const TypeInfo* element = container_argument_type(type_, 0);
        for (const auto& item : *items_) {
            status = write_element(serializer, element, item);
            if (!status.ok()) {
                return status;
            }
        }
        return serializer->end_message();
    }

    template <typename Container>
    turbo::Status MapMessage<Container>::serialize(Serializer* serializer) {
        if (serializer == nullptr || items_ == nullptr) {
            return turbo::ok_status();
        }
        turbo::Status status = serializer->begin_message(type_);
        if (!status.ok()) {
            return status;
        }
        const TypeInfo* key = container_argument_type(type_, 0);
        const TypeInfo* value = container_argument_type(type_, 1);
        for (const auto& entry : *items_) {
            status = write_element(serializer, key, entry.first);
            if (!status.ok()) {
                return status;
            }
            status = write_element(serializer, value, entry.second);
            if (!status.ok()) {
                return status;
            }
        }
        return serializer->end_message();
    }

}  // namespace shark
