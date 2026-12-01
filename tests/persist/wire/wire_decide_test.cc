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

#include <shark/persist/wire/wire_decide.h>

#include <gtest/gtest.h>

namespace shark::wire {
namespace {

TEST(WireDecide, SignedIntegerInlineRange) {
    auto small = decide_signed_integer(3, 4);
    EXPECT_EQ(small.kind, IntegerEncodeKind::kInline);
    EXPECT_EQ(small.inline_value, 3);

    auto neg = decide_signed_integer(-1, 4);
    EXPECT_EQ(neg.kind, IntegerEncodeKind::kInline);
    EXPECT_EQ(neg.inline_value, 0xff);

    auto edge = decide_signed_integer(-128, 4);
    EXPECT_EQ(edge.kind, IntegerEncodeKind::kInline);

    auto needs_width2 = decide_signed_integer(128, 4);
    EXPECT_EQ(needs_width2.kind, IntegerEncodeKind::kWidth);
    EXPECT_EQ(needs_width2.inline_value, 2);
    EXPECT_EQ(needs_width2.payload_size, 2);

    auto mid = decide_signed_integer(1000, 4);
    EXPECT_EQ(mid.kind, IntegerEncodeKind::kWidth);
    EXPECT_EQ(mid.payload_size, 2);

    auto needs_fixed = decide_signed_integer(100000, 4);
    EXPECT_EQ(needs_fixed.kind, IntegerEncodeKind::kFixed);
    EXPECT_EQ(needs_fixed.payload_size, 4);
}

TEST(WireDecide, SignedInteger64WidthLadder) {
    auto w2 = decide_signed_integer(257, 8);
    EXPECT_EQ(w2.kind, IntegerEncodeKind::kWidth);
    EXPECT_EQ(w2.payload_size, 2);

    auto w4 = decide_signed_integer(100000, 8);
    EXPECT_EQ(w4.kind, IntegerEncodeKind::kWidth);
    EXPECT_EQ(w4.payload_size, 4);

    auto fixed = decide_signed_integer(static_cast<int64_t>(1) << 40, 8);
    EXPECT_EQ(fixed.kind, IntegerEncodeKind::kFixed);
    EXPECT_EQ(fixed.payload_size, 8);
}

TEST(WireDecide, UnsignedIntegerInlineAndWidth) {
    auto small = decide_unsigned_integer(255, 2);
    EXPECT_EQ(small.kind, IntegerEncodeKind::kInline);
    EXPECT_EQ(small.inline_value, 255);

    // logical_width=2: cannot downgrade below 2 → fixed
    auto u16 = decide_unsigned_integer(256, 2);
    EXPECT_EQ(u16.kind, IntegerEncodeKind::kFixed);
    EXPECT_EQ(u16.payload_size, 2);

    auto u32 = decide_unsigned_integer(256, 4);
    EXPECT_EQ(u32.kind, IntegerEncodeKind::kWidth);
    EXPECT_EQ(u32.payload_size, 2);
}

TEST(WireDecide, LengthDelimitedInlineThreshold) {
    auto short_body = decide_length_delimited(0);
    EXPECT_EQ(short_body.kind, LengthEncodeKind::kInlineLength);
    EXPECT_EQ(length_delimited_wire_size(short_body), 0u);

    auto mid = decide_length_delimited(255);
    EXPECT_EQ(mid.kind, LengthEncodeKind::kInlineLength);
    EXPECT_EQ(length_delimited_wire_size(mid), 255u);

    auto large = decide_length_delimited(256);
    EXPECT_EQ(large.kind, LengthEncodeKind::kU32Length);
    EXPECT_EQ(length_delimited_wire_size(large), 4u + 256u);
}

}  // namespace
}  // namespace shark::wire
