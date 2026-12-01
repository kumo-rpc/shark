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

#include <shark/schema/schema.sk.h>
#include <shark/schema/schema_pool_api.h>
#include <shark/type_info_trait.h>

#include <gtest/gtest.h>

namespace shark {
namespace {

const SchemaField* find_field(const SchemaStruct* structured, uint16_t id) {
    for (uint32_t i = 0; i < structured->field_size(); ++i) {
        const SchemaField* field = structured->field(i);
        if (field != nullptr && field->id() == id) {
            return field;
        }
    }
    return nullptr;
}

TEST(GeneratedPoolBind, BuiltinAndListFieldTypesAreBound) {
    ASSERT_NE(TypeInfoTrait<std::string>::schema(), nullptr);
    ASSERT_NE(generated_type_info("shark.__builtin.string"), nullptr);

    const TypeInfo* info = schema::Package::schema();
    ASSERT_NE(info, nullptr);
    const SchemaStruct* structured = SchemaType::from(info)->as_struct();
    ASSERT_NE(structured, nullptr);

    const SchemaField* package = find_field(structured, 2);
    ASSERT_NE(package, nullptr);
    ASSERT_NE(package->type(), nullptr);
    EXPECT_EQ(package->type()->phy_type(), PhysicalType::STRING);

    const SchemaField* comments = find_field(structured, 3);
    ASSERT_NE(comments, nullptr);
    ASSERT_NE(comments->type(), nullptr);
    EXPECT_EQ(comments->type()->phy_type(), PhysicalType::LIST);
}

TEST(GeneratedPoolBind, BoolAndUint16FieldsAreBound) {
    const TypeInfo* info = schema::Field::schema();
    ASSERT_NE(info, nullptr);
    const SchemaStruct* structured = SchemaType::from(info)->as_struct();
    ASSERT_NE(structured, nullptr);

    const SchemaField* generic = find_field(structured, 6);
    ASSERT_NE(generic, nullptr);
    ASSERT_NE(generic->type(), nullptr);
    EXPECT_EQ(generic->type()->phy_type(), PhysicalType::BOOL);

    const SchemaField* id = find_field(structured, 5);
    ASSERT_NE(id, nullptr);
    ASSERT_NE(id->type(), nullptr);
    EXPECT_EQ(id->type()->phy_type(), PhysicalType::UINT16);
}

}  // namespace
}  // namespace shark
