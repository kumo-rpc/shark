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
#include <limits>

namespace shark::wire {

    // Max body size that can use I=1 with length in inline_value (8 bits).
    inline constexpr uint32_t kMaxInlineLength = 255u;

    enum class IntegerEncodeKind : uint8_t {
        kInline = 0,  // I=1, V=0, value in inline_value
        kWidth = 1,   // I=0, V=1, inline_value=N, N-byte LE payload
        kFixed = 2,   // I=0, V=0, full logical-width LE payload
    };

    struct IntegerEncodeDecision {
        IntegerEncodeKind kind{IntegerEncodeKind::kFixed};
        uint8_t inline_value{0};   // value when kInline; N when kWidth
        uint8_t payload_size{0};   // tagged payload bytes: N / logical / 0
        uint8_t logical_width{0};  // full LE width (also used for untagged elements)
    };

    enum class LengthEncodeKind : uint8_t {
        kInlineLength = 0,  // I=1, inline_value=len, then len bytes
        kU32Length = 1,     // I=0, V=0, u32 len + body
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

    [[nodiscard]] inline bool signed_fits_width(int64_t value, uint8_t width) {
        switch (width) {
            case 1:
                return signed_fits_inline8(value);
            case 2:
                return value >= -32768 && value <= 32767;
            case 4:
                return value >= static_cast<int64_t>(std::numeric_limits<int32_t>::min()) &&
                       value <= static_cast<int64_t>(std::numeric_limits<int32_t>::max());
            case 8:
                return true;
            default:
                return false;
        }
    }

    [[nodiscard]] inline bool unsigned_fits_width(uint64_t value, uint8_t width) {
        switch (width) {
            case 1:
                return unsigned_fits_inline8(value);
            case 2:
                return value <= 0xffffu;
            case 4:
                return value <= 0xffffffffu;
            case 8:
                return true;
            default:
                return false;
        }
    }

    [[nodiscard]] inline bool signed128_fits_width(__int128 value, uint8_t width) {
        switch (width) {
            case 1:
                return signed128_fits_inline8(value);
            case 2:
                return value >= -32768 && value <= 32767;
            case 4:
                return value >= static_cast<__int128>(std::numeric_limits<int32_t>::min()) &&
                       value <= static_cast<__int128>(std::numeric_limits<int32_t>::max());
            case 8:
                return value >= static_cast<__int128>(std::numeric_limits<int64_t>::min()) &&
                       value <= static_cast<__int128>(std::numeric_limits<int64_t>::max());
            case 16:
                return true;
            default:
                return false;
        }
    }

    [[nodiscard]] inline bool unsigned128_fits_width(unsigned __int128 value, uint8_t width) {
        switch (width) {
            case 1:
                return unsigned128_fits_inline8(value);
            case 2:
                return value <= 0xffffu;
            case 4:
                return value <= 0xffffffffu;
            case 8:
                return value <= static_cast<unsigned __int128>(std::numeric_limits<uint64_t>::max());
            case 16:
                return true;
            default:
                return false;
        }
    }

    // Choose I=1 / V=1 width / V=0 fixed for a signed integer with the given logical width.
    [[nodiscard]] inline IntegerEncodeDecision decide_signed_integer(int64_t value,
                                                                     uint8_t logical_width) {
        IntegerEncodeDecision d;
        d.logical_width = logical_width;
        if (signed_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(static_cast<int8_t>(value));
            d.payload_size = 0;
            return d;
        }
        // Prefer smallest N in {2,4,8} with N < logical_width.
        static constexpr uint8_t kCandidates[] = {2, 4, 8};
        for (uint8_t n : kCandidates) {
            if (n < logical_width && signed_fits_width(value, n)) {
                d.kind = IntegerEncodeKind::kWidth;
                d.inline_value = n;
                d.payload_size = n;
                return d;
            }
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.payload_size = logical_width;
        return d;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_unsigned_integer(uint64_t value,
                                                                       uint8_t logical_width) {
        IntegerEncodeDecision d;
        d.logical_width = logical_width;
        if (unsigned_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(value);
            d.payload_size = 0;
            return d;
        }
        static constexpr uint8_t kCandidates[] = {2, 4, 8};
        for (uint8_t n : kCandidates) {
            if (n < logical_width && unsigned_fits_width(value, n)) {
                d.kind = IntegerEncodeKind::kWidth;
                d.inline_value = n;
                d.payload_size = n;
                return d;
            }
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.payload_size = logical_width;
        return d;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_signed128(__int128 value) {
        IntegerEncodeDecision d;
        d.logical_width = 16;
        if (signed128_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(static_cast<int8_t>(value));
            return d;
        }
        static constexpr uint8_t kCandidates[] = {2, 4, 8};
        for (uint8_t n : kCandidates) {
            if (signed128_fits_width(value, n)) {
                d.kind = IntegerEncodeKind::kWidth;
                d.inline_value = n;
                d.payload_size = n;
                return d;
            }
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.payload_size = 16;
        return d;
    }

    [[nodiscard]] inline IntegerEncodeDecision decide_unsigned128(unsigned __int128 value) {
        IntegerEncodeDecision d;
        d.logical_width = 16;
        if (unsigned128_fits_inline8(value)) {
            d.kind = IntegerEncodeKind::kInline;
            d.inline_value = static_cast<uint8_t>(value);
            return d;
        }
        static constexpr uint8_t kCandidates[] = {2, 4, 8};
        for (uint8_t n : kCandidates) {
            if (unsigned128_fits_width(value, n)) {
                d.kind = IntegerEncodeKind::kWidth;
                d.inline_value = n;
                d.payload_size = n;
                return d;
            }
        }
        d.kind = IntegerEncodeKind::kFixed;
        d.payload_size = 16;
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
