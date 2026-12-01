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

#include <shark/persist/wire/wire_plan.h>
#include <shark/persist/wire/wire_tag.h>

#include <cstdint>

namespace shark::wire {

    // Max body size that can use I=1 with length in inline_value (8 bits).
    inline constexpr uint32_t kMaxInlineLength = 255u;

    enum class IntegerEncodeKind : uint8_t {
        kInline = 0,
        kFixed = 1,
    };

    struct IntegerEncodeDecision {
        IntegerEncodeKind kind{IntegerEncodeKind::kFixed};
        uint8_t inline_value{0};
        uint8_t fixed_size{0};
    };

    enum class LengthEncodeKind : uint8_t {
        kInlineLength = 0,  // I=1, inline_value=len, then len bytes
        kU32Length = 1,     // I=0, u32 len + body
    };

    struct LengthEncodeDecision {
        LengthEncodeKind kind{LengthEncodeKind::kU32Length};
        uint32_t body_len{0};
    };

    [[nodiscard]] inline bool signed_fits_inline8(int64_t value) {
        return value >= -128 && value <= 127;
    }

    [[nodiscard]] inline bool unsigned_fits_inline8(uint64_t value) {
        return value <= 255u;
    }

    [[nodiscard]] inline bool signed128_fits_inline8(__int128 value) {
        return value >= -128 && value <= 127;
    }

    [[nodiscard]] inline bool unsigned128_fits_inline8(unsigned __int128 value) {
        return value <= 255u;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_signed_integer(int64_t value,
                                                                     uint8_t fixed_width) {
        IntegerEncodeDecision d;
        if (signed_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(static_cast<int8_t>(value));
            d.fixed_size = 0;
            return d;
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.fixed_size = fixed_width;
        return d;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_unsigned_integer(uint64_t value,
                                                                       uint8_t fixed_width) {
        IntegerEncodeDecision d;
        if (unsigned_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(value);
            d.fixed_size = 0;
            return d;
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.fixed_size = fixed_width;
        return d;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_signed128(__int128 value) {
        IntegerEncodeDecision d;
        if (signed128_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(static_cast<int8_t>(value));
            return d;
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.fixed_size = 16;
        return d;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_unsigned128(unsigned __int128 value) {
        IntegerEncodeDecision d;
        if (unsigned128_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(value);
            return d;
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.fixed_size = 16;
        return d;
    }

    [[nodiscard]] inline LengthEncodeDecision decide_length_delimited(uint64_t body_len) {
        LengthEncodeDecision d;
        d.body_len = static_cast<uint32_t>(body_len > 0xffffffffu ? 0xffffffffu : body_len);
        if (body_len <= kMaxInlineLength) {
            d.kind = LengthEncodeKind::kInlineLength;
        } else {
            d.kind = LengthEncodeKind::kU32Length;
        }
        return d;
    }

    [[nodiscard]] inline uint64_t length_delimited_wire_size(const LengthEncodeDecision& d) {
        // Caller adds the 4-byte tag separately for tagged fields.
        if (d.kind == LengthEncodeKind::kInlineLength) {
            return d.body_len;
        }
        return 4u + static_cast<uint64_t>(d.body_len);
    }

}  // namespace shark::wire
