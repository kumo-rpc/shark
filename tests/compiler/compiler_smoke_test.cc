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

#include <shark/schema/schema_defines.h>
#include <shark/schema/schema_pool_api.h>
#include <tests/compiler/smoke.sk.h>

#include <cstdint>
#include <string_view>

#include <gtest/gtest.h>

namespace {

const shark::SchemaStruct* struct_of(const shark::TypeInfo* info) {
    if (info == nullptr) {
        return nullptr;
    }
    return shark::SchemaType::from(info)->as_struct();
}

const shark::SchemaEnum* enum_of(const shark::SchemaType* type) {
    if (type == nullptr) {
        return nullptr;
    }
    return type->as_enum();
}

TEST(CompilerSmoke, StructTraitsBindTypes) {
    const shark::TypeInfo* point = shark::compiler::smoke::Point::schema();
    ASSERT_NE(point, nullptr);
    EXPECT_EQ(point->full_name_, "shark.compiler.smoke.Point");

    const shark::SchemaStruct* structured = struct_of(point);
    ASSERT_NE(structured, nullptr);
    ASSERT_EQ(structured->field_size(), 2u);
    EXPECT_EQ(structured->field(0)->name(), "x");
    EXPECT_EQ(structured->field(0)->id(), 1);
    EXPECT_EQ(structured->field(0)->type()->phy_type(), shark::PhysicalType::INT32);
    EXPECT_EQ(structured->field(1)->name(), "y");
    EXPECT_EQ(structured->field(1)->id(), 2);
}

TEST(CompilerSmoke, HasFieldByNameAndId) {
    shark::compiler::smoke::Bucket bucket;
    bucket.name = "demo";
    bucket.mark_name();
    EXPECT_TRUE(bucket.has_field(1));
    EXPECT_TRUE(bucket.has_field("name"));
    EXPECT_FALSE(bucket.has_field(2));
    EXPECT_FALSE(bucket.has_field("values"));
}

TEST(CompilerSmoke, ContainerAndEnumFieldsBound) {
    const shark::SchemaStruct* structured = struct_of(shark::compiler::smoke::Bucket::schema());
    ASSERT_NE(structured, nullptr);
    ASSERT_EQ(structured->field_size(), 4u);
    EXPECT_EQ(structured->field(0)->type()->phy_type(), shark::PhysicalType::STRING);
    EXPECT_EQ(structured->field(1)->type()->phy_type(), shark::PhysicalType::LIST);
    EXPECT_EQ(structured->field(2)->type()->phy_type(), shark::PhysicalType::MAP);

    const shark::SchemaEnum* color = enum_of(structured->field(3)->type());
    ASSERT_NE(color, nullptr);
    ASSERT_EQ(color->value_size(), 3u);
    EXPECT_EQ(color->value(0)->name(), "RED");
    EXPECT_EQ(color->value(0)->value(), 0);
    EXPECT_EQ(color->value(2)->name(), "BLUE");
    EXPECT_EQ(color->value(2)->value(), 2);
}

TEST(CompilerSmoke, EnumTraitBind) {
    const shark::TypeInfo* info = shark::generated_type_info("shark.compiler.smoke.Color");
    ASSERT_NE(info, nullptr);
    const shark::SchemaEnum* color = enum_of(shark::SchemaType::from(info));
    ASSERT_NE(color, nullptr);
    EXPECT_EQ(color->name(), "Color");
    ASSERT_EQ(color->value_size(), 3u);
}

}  // namespace
