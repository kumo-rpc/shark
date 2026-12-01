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

#include <cstdint>

namespace shark::wire {

    // 5-bit logical / physical kind carried in the wire tag (values 0–31).
    // Encoding mode is selected by I / V flags, not by duplicate enum entries.
    enum class WireType : uint8_t {
        kVoid = 0,
        kBool = 1,
        kInt8 = 2,
        kUint8 = 3,
        kInt16 = 4,
        kUint16 = 5,
        kInt32 = 6,
        kUint32 = 7,
        kInt64 = 8,
        kUint64 = 9,
        kInt128 = 10,
        kUint128 = 11,
        kFloat32 = 12,
        kFloat64 = 13,
        kString = 14,
        kBytes = 15,
        kMessage = 16,
        kList = 17,
        kSet = 18,
        kMap = 19,
        // 20–31 reserved
    };

    [[nodiscard]] constexpr bool wire_type_ok(WireType type) {
        return static_cast<uint8_t>(type) <= 31u;
    }

    // Fixed little-endian uint32 tag layout (bit 0 = LSB):
    //   inline_value  [7:0]
    //   I             [8]
    //   S             [9]
    //   V             [10]
    //   type          [15:11]
    //   field_number  [31:16]
    struct WireTag {
        static constexpr uint32_t kInlineValueShift = 0;
        static constexpr uint32_t kInlineValueMask = 0xFFu;
        static constexpr uint32_t kInlineFlagShift = 8;
        static constexpr uint32_t kSetFlagShift = 9;
        static constexpr uint32_t kVarintFlagShift = 10;
        static constexpr uint32_t kTypeShift = 11;
        static constexpr uint32_t kTypeMask = 0x1Fu;
        static constexpr uint32_t kFieldNumberShift = 16;
        static constexpr uint32_t kFieldNumberMask = 0xFFFFu;

        uint16_t field_number{0};
        WireType type{WireType::kVoid};
        // V bit: width mode (payload size in inline_value). Kept name `varint` only as the
        // historical bit field alias; it is not protobuf varint encoding.
        bool varint{false};
        bool set{false};
        bool inline_flag{false};
        uint8_t inline_value{0};

        [[nodiscard]] constexpr bool is_null() const { return !set; }
        [[nodiscard]] constexpr bool has_inline() const { return set && inline_flag; }
        [[nodiscard]] constexpr bool has_width_payload() const {
            return set && !inline_flag && varint;
        }
        [[nodiscard]] constexpr bool has_varint_payload() const { return has_width_payload(); }
        [[nodiscard]] constexpr bool has_fixed_payload() const {
            return set && !inline_flag && !varint;
        }
        [[nodiscard]] constexpr bool has_non_varint_payload() const { return has_fixed_payload(); }

        [[nodiscard]] constexpr uint32_t pack() const {
            return (static_cast<uint32_t>(field_number) << kFieldNumberShift) |
                   ((static_cast<uint32_t>(type) & kTypeMask) << kTypeShift) |
                   (varint ? (1u << kVarintFlagShift) : 0u) |
                   (set ? (1u << kSetFlagShift) : 0u) |
                   (inline_flag ? (1u << kInlineFlagShift) : 0u) |
                   (static_cast<uint32_t>(inline_value) & kInlineValueMask);
        }

        [[nodiscard]] static constexpr WireTag unpack(uint32_t raw) {
            WireTag tag;
            tag.field_number = static_cast<uint16_t>((raw >> kFieldNumberShift) & kFieldNumberMask);
            tag.type = static_cast<WireType>((raw >> kTypeShift) & kTypeMask);
            tag.varint = ((raw >> kVarintFlagShift) & 1u) != 0;
            tag.set = ((raw >> kSetFlagShift) & 1u) != 0;
            tag.inline_flag = ((raw >> kInlineFlagShift) & 1u) != 0;
            tag.inline_value = static_cast<uint8_t>((raw >> kInlineValueShift) & kInlineValueMask);
            return tag;
        }

        [[nodiscard]] static constexpr WireTag make_null(uint16_t field, WireType wire_type) {
            WireTag tag;
            tag.field_number = field;
            tag.type = wire_type;
            tag.set = false;
            tag.inline_flag = false;
            tag.varint = false;
            tag.inline_value = 0;
            return tag;
        }

        [[nodiscard]] static constexpr WireTag make_inline(uint16_t field, WireType wire_type,
                                                           uint8_t value) {
            WireTag tag;
            tag.field_number = field;
            tag.type = wire_type;
            tag.set = true;
            tag.inline_flag = true;
            tag.varint = false;
            tag.inline_value = value;
            return tag;
        }

        // I=0, V=1: inline_value holds payload width N.
        [[nodiscard]] static constexpr WireTag make_width(uint16_t field, WireType wire_type,
                                                          uint8_t payload_width) {
            WireTag tag;
            tag.field_number = field;
            tag.type = wire_type;
            tag.set = true;
            tag.inline_flag = false;
            tag.varint = true;
            tag.inline_value = payload_width;
            return tag;
        }

        [[nodiscard]] static constexpr WireTag make_varint(uint16_t field, WireType wire_type) {
            return make_width(field, wire_type, 0);
        }

        [[nodiscard]] static constexpr WireTag make_payload(uint16_t field, WireType wire_type) {
            WireTag tag;
            tag.field_number = field;
            tag.type = wire_type;
            tag.set = true;
            tag.inline_flag = false;
            tag.varint = false;
            tag.inline_value = 0;
            return tag;
        }
    };

}  // namespace shark::wire
