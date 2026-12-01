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

#include <shark/persist/wire/wire_plan.h>

#include <gtest/gtest.h>

namespace shark::wire {
namespace {

TEST(WirePlan, PhysicalMappingV1) {
    EXPECT_TRUE(wire_plan_for_physical(PhysicalType::BOOL).inline_flag);
    EXPECT_EQ(wire_plan_for_physical(PhysicalType::BOOL).type, WireType::kBool);

    EXPECT_TRUE(wire_plan_for_physical(PhysicalType::INT8).inline_flag);
    EXPECT_TRUE(wire_plan_for_physical(PhysicalType::UINT8).inline_flag);

    const WirePlan i16 = wire_plan_for_physical(PhysicalType::INT16);
    EXPECT_FALSE(i16.inline_flag);
    EXPECT_EQ(i16.kind, WirePayloadKind::kFixed);
    EXPECT_EQ(i16.fixed_size, 2);
    EXPECT_EQ(i16.type, WireType::kInt16);

    const WirePlan i32 = wire_plan_for_physical(PhysicalType::INT32);
    EXPECT_EQ(i32.fixed_size, 4);
    EXPECT_EQ(i32.type, WireType::kInt32);

    const WirePlan i64 = wire_plan_for_physical(PhysicalType::INT64);
    EXPECT_EQ(i64.fixed_size, 8);

    const WirePlan i128 = wire_plan_for_physical(PhysicalType::INT128);
    EXPECT_EQ(i128.fixed_size, 16);

    const WirePlan str = wire_plan_for_physical(PhysicalType::STRING);
    EXPECT_EQ(str.kind, WirePayloadKind::kLengthDelimited);
    EXPECT_EQ(str.type, WireType::kString);

    // STRUCT physical 15 must map to kMessage (16), not kBytes (15).
    const WirePlan msg = wire_plan_for_physical(PhysicalType::STRUCT);
    EXPECT_EQ(msg.type, WireType::kMessage);
    EXPECT_EQ(msg.kind, WirePayloadKind::kLengthDelimited);

    EXPECT_EQ(wire_plan_for_physical(PhysicalType::LIST).type, WireType::kList);
    EXPECT_EQ(wire_plan_for_physical(PhysicalType::SET).type, WireType::kSet);
    EXPECT_EQ(wire_plan_for_physical(PhysicalType::MAP).type, WireType::kMap);
}

}  // namespace
}  // namespace shark::wire
