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

#include <shark/persist/wire/wire_tag.h>
#include <shark/schema/schema_pool_api.h>

#include <cstdint>

namespace shark::wire {

    enum class WirePayloadKind : uint8_t {
        kInline = 0,
        kFixed = 1,
        kLengthDelimited = 2,
    };

    struct WirePlan {
        WireType type{WireType::kVoid};
        WirePayloadKind kind{WirePayloadKind::kFixed};
        uint8_t fixed_size{0};
        bool inline_flag{false};

        [[nodiscard]] constexpr bool ok() const { return type != WireType::kVoid; }
    };

    [[nodiscard]] inline WirePlan make_inline(WireType type) {
        WirePlan plan;
        plan.type = type;
        plan.kind = WirePayloadKind::kInline;
        plan.fixed_size = 0;
        plan.inline_flag = true;
        return plan;
    }

    [[nodiscard]] inline WirePlan make_fixed(WireType type, uint8_t size) {
        WirePlan plan;
        plan.type = type;
        plan.kind = WirePayloadKind::kFixed;
        plan.fixed_size = size;
        plan.inline_flag = false;
        return plan;
    }

    [[nodiscard]] inline WirePlan make_length_delimited(WireType type) {
        WirePlan plan;
        plan.type = type;
        plan.kind = WirePayloadKind::kLengthDelimited;
        plan.fixed_size = 0;
        plan.inline_flag = false;
        return plan;
    }

    // schema PhysicalType::STRUCT == 15, but wire uses kMessage == 16 (kBytes takes 15).
    [[nodiscard]] inline WirePlan wire_plan_for_physical(PhysicalType phy) {
        switch (phy) {
            case PhysicalType::BOOL:
                return make_inline(WireType::kBool);
            case PhysicalType::INT8:
                return make_inline(WireType::kInt8);
            case PhysicalType::UINT8:
                return make_inline(WireType::kUint8);
            case PhysicalType::INT16:
                return make_fixed(WireType::kInt16, 2);
            case PhysicalType::UINT16:
                return make_fixed(WireType::kUint16, 2);
            case PhysicalType::INT32:
                return make_fixed(WireType::kInt32, 4);
            case PhysicalType::UINT32:
                return make_fixed(WireType::kUint32, 4);
            case PhysicalType::INT64:
                return make_fixed(WireType::kInt64, 8);
            case PhysicalType::UINT64:
                return make_fixed(WireType::kUint64, 8);
            case PhysicalType::INT128:
                return make_fixed(WireType::kInt128, 16);
            case PhysicalType::UINT128:
                return make_fixed(WireType::kUint128, 16);
            case PhysicalType::FLOAT32:
                return make_fixed(WireType::kFloat32, 4);
            case PhysicalType::FLOAT64:
                return make_fixed(WireType::kFloat64, 8);
            case PhysicalType::STRING:
                return make_length_delimited(WireType::kString);
            case PhysicalType::STRUCT:
                return make_length_delimited(WireType::kMessage);
            case PhysicalType::LIST:
                return make_length_delimited(WireType::kList);
            case PhysicalType::SET:
                return make_length_delimited(WireType::kSet);
            case PhysicalType::MAP:
                return make_length_delimited(WireType::kMap);
            case PhysicalType::VOID:
            case PhysicalType::OPTIONAL:
                break;
        }
        return {};
    }

    [[nodiscard]] inline WirePlan wire_plan_for_enum_underlying(EnumBase::UnderlyingType underlying) {
        switch (underlying) {
            case EnumBase::UnderlyingType::INT8:
                return make_inline(WireType::kInt8);
            case EnumBase::UnderlyingType::UINT8:
                return make_inline(WireType::kUint8);
            case EnumBase::UnderlyingType::INT16:
                return make_fixed(WireType::kInt16, 2);
            case EnumBase::UnderlyingType::UINT16:
                return make_fixed(WireType::kUint16, 2);
            case EnumBase::UnderlyingType::UINT32:
                return make_fixed(WireType::kUint32, 4);
            case EnumBase::UnderlyingType::INT32:
            case EnumBase::UnderlyingType::NONE:
                return make_fixed(WireType::kInt32, 4);
        }
        return make_fixed(WireType::kInt32, 4);
    }

    [[nodiscard]] inline const TypeInfo* unwrap_wire_type(const TypeInfo* type) {
        while (type != nullptr && type->symbol_type_ == SymbolType::TYPE_ALIAS) {
            type = static_cast<const TypeAlias*>(type)->target_;
        }
        return type;
    }

    [[nodiscard]] inline WirePlan wire_plan_for_schema_type(const SchemaType* schema_type) {
        while (schema_type != nullptr) {
            if (const SchemaTypeAlias* alias = schema_type->as_alias()) {
                schema_type = alias->target();
                continue;
            }
            break;
        }
        if (schema_type == nullptr) {
            return {};
        }
        if (const SchemaEnum* enumeration = schema_type->as_enum()) {
            return wire_plan_for_enum_underlying(enumeration->underlying());
        }
        if (const SchemaStruct* structured = schema_type->as_struct()) {
            const PhysicalType phy = schema_type->phy_type();
            if (phy == PhysicalType::LIST || phy == PhysicalType::SET || phy == PhysicalType::MAP) {
                return wire_plan_for_physical(phy);
            }
            if (structured->is_type()) {
                return wire_plan_for_physical(phy);
            }
            return make_length_delimited(WireType::kMessage);
        }
        return wire_plan_for_physical(schema_type->phy_type());
    }

    [[nodiscard]] inline WirePlan wire_plan_for_type(const TypeInfo* type) {
        type = unwrap_wire_type(type);
        if (type == nullptr) {
            return {};
        }
        return wire_plan_for_schema_type(SchemaType::from(type));
    }

}  // namespace shark::wire
