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

#include <shark/persist/wire/wire_tag.h>

#include <gtest/gtest.h>

namespace shark::wire {
namespace {

TEST(WireTag, WireTypeBounds) {
    EXPECT_TRUE(wire_type_ok(WireType::kVoid));
    EXPECT_TRUE(wire_type_ok(WireType::kMap));
    EXPECT_TRUE(wire_type_ok(static_cast<WireType>(31)));
    EXPECT_FALSE(wire_type_ok(static_cast<WireType>(32)));
}

TEST(WireTag, PackUnpackRoundTrip) {
    WireTag original;
    original.field_number = 42;
    original.type = WireType::kInt32;
    original.varint = true;
    original.set = true;
    original.inline_flag = false;
    original.inline_value = 0x5A;

    const uint32_t raw = original.pack();
    const WireTag decoded = WireTag::unpack(raw);

    EXPECT_EQ(decoded.field_number, 42);
    EXPECT_EQ(decoded.type, WireType::kInt32);
    EXPECT_TRUE(decoded.varint);
    EXPECT_TRUE(decoded.set);
    EXPECT_FALSE(decoded.inline_flag);
    EXPECT_EQ(decoded.inline_value, 0x5A);
    EXPECT_TRUE(decoded.has_varint_payload());
}

TEST(WireTag, Factories) {
    const WireTag null_tag = WireTag::make_null(7, WireType::kString);
    EXPECT_EQ(null_tag.field_number, 7);
    EXPECT_EQ(null_tag.type, WireType::kString);
    EXPECT_TRUE(null_tag.is_null());
    EXPECT_FALSE(null_tag.inline_flag);
    EXPECT_FALSE(null_tag.varint);
    EXPECT_EQ(null_tag.inline_value, 0);

    const WireTag inline_tag = WireTag::make_inline(3, WireType::kBool, 1);
    EXPECT_TRUE(inline_tag.set);
    EXPECT_TRUE(inline_tag.has_inline());
    EXPECT_FALSE(inline_tag.varint);
    EXPECT_EQ(inline_tag.inline_value, 1);

    const WireTag width_tag = WireTag::make_width(9, WireType::kInt64, 2);
    EXPECT_TRUE(width_tag.has_width_payload());
    EXPECT_FALSE(width_tag.inline_flag);
    EXPECT_TRUE(width_tag.varint);
    EXPECT_EQ(width_tag.inline_value, 2);

    const WireTag payload_tag = WireTag::make_payload(11, WireType::kMessage);
    EXPECT_TRUE(payload_tag.has_fixed_payload());
    EXPECT_FALSE(payload_tag.varint);
}

TEST(WireTag, BitLayoutMatchesReadme) {
    // field=1, type=kBool(1), V=0, S=1, I=1, inline=1
    const uint32_t raw = WireTag::make_inline(1, WireType::kBool, 1).pack();
    EXPECT_EQ((raw >> 16) & 0xFFFFu, 1u);
    EXPECT_EQ((raw >> 11) & 0x1Fu, static_cast<uint32_t>(WireType::kBool));
    EXPECT_EQ((raw >> 10) & 1u, 0u);
    EXPECT_EQ((raw >> 9) & 1u, 1u);
    EXPECT_EQ((raw >> 8) & 1u, 1u);
    EXPECT_EQ(raw & 0xFFu, 1u);
}

}  // namespace
}  // namespace shark::wire
