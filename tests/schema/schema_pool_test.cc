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

#include <shark/schema/constrain.h>
#include <shark/schema/schema_defines.h>
#include <shark/schema/schema_pool.h>

#include <gtest/gtest.h>

namespace shark {
namespace {

TEST(SchemaPool, CreateAndFindSymbol) {
    SchemaPoolBase pool;
    StructBase* node = pool.create<StructBase>();
    node->symbol_type_ = SymbolType::STRUCT;
    node->full_name_ = "demo.Foo";
    node->full_name_without_package_ = "Foo";

    ASSERT_TRUE(pool.add_symbol(node));
    EXPECT_EQ(pool.get_symbol("demo.Foo"), node);
    EXPECT_EQ(pool.get_symbol("missing"), nullptr);
}

TEST(SchemaPool, AddSymbolNameAliasLookup) {
    SchemaPoolBase pool;
    StructBase* node = pool.create<StructBase>();
    node->symbol_type_ = SymbolType::STRUCT;
    node->full_name_ = "demo.Foo";
    ASSERT_TRUE(pool.add_symbol(node));
    ASSERT_TRUE(pool.add_symbol_name("Foo", node));
    EXPECT_EQ(pool.get_symbol("Foo"), node);
}

TEST(SchemaPool, DuplicateSamePointerIsOk) {
    SchemaPoolBase pool;
    StructBase* node = pool.create<StructBase>();
    node->symbol_type_ = SymbolType::STRUCT;
    node->full_name_ = "demo.Foo";
    ASSERT_TRUE(pool.add_symbol(node));
    EXPECT_TRUE(pool.add_symbol(node));
}

TEST(SchemaPool, DuplicateDifferentPointerFails) {
    SchemaPoolBase pool;
    StructBase* first = pool.create<StructBase>();
    first->symbol_type_ = SymbolType::STRUCT;
    first->full_name_ = "demo.Foo";
    ASSERT_TRUE(pool.add_symbol(first));

    StructBase* second = pool.create<StructBase>();
    second->symbol_type_ = SymbolType::STRUCT;
    second->full_name_ = "demo.Foo";
    EXPECT_FALSE(pool.add_symbol(second));
}

TEST(SchemaPool, AddAndGetFile) {
    SchemaPoolBase pool;
    FileBase* file = pool.create<FileBase>();
    file->symbol_type_ = SymbolType::FILE;
    file->path_ = "case.shark";
    file->full_name_ = "case.shark";
    ASSERT_TRUE(pool.add_file(file));
    EXPECT_EQ(pool.get_file("case.shark"), file);
    EXPECT_EQ(pool.get_file("missing.shark"), nullptr);
}

TEST(SchemaPool, BuiltinConstrainsRegistered) {
    SchemaPoolBase pool;
    EXPECT_NE(pool.get_constrain("is_integer"), nullptr);
    EXPECT_NE(pool.get_constrain("is_string"), nullptr);
    EXPECT_NE(pool.get_constrain("is_void"), nullptr);
    EXPECT_EQ(pool.get_constrain("missing_constrain"), nullptr);
}

TEST(SchemaPool, AddConstrainRejectsDuplicateName) {
    SchemaPoolBase pool;
    EXPECT_FALSE(pool.add_constrain("is_integer", [](const TypeInfo*) { return true; }));
}

TEST(SchemaPool, ClearReregistersConstrains) {
    SchemaPoolBase pool;
    StructBase* node = pool.create<StructBase>();
    node->symbol_type_ = SymbolType::STRUCT;
    node->full_name_ = "demo.Foo";
    ASSERT_TRUE(pool.add_symbol(node));

    FileBase* file = pool.create<FileBase>();
    file->path_ = "case.shark";
    ASSERT_TRUE(pool.add_file(file));

    pool.clear();
    EXPECT_EQ(pool.get_symbol("demo.Foo"), nullptr);
    EXPECT_EQ(pool.get_file("case.shark"), nullptr);
    EXPECT_NE(pool.get_constrain("is_integer"), nullptr);
}

TEST(SchemaPool, IsIntegerTrait) {
    SchemaPoolBase pool;
    PrimitiveBase* integer = pool.create<PrimitiveBase>();
    integer->symbol_type_ = SymbolType::PRIMITIVE;
    integer->full_name_ = "shark.__builtin.int32";
    integer->phy_type_ = PhysicalType::INT32;
    // Trait check goes through annotations; without traits is_integer is false.
    EXPECT_FALSE(is_integer(integer));

    PrimitiveBase* text = pool.create<PrimitiveBase>();
    text->symbol_type_ = SymbolType::PRIMITIVE;
    text->full_name_ = "shark.__builtin.string";
    text->phy_type_ = PhysicalType::STRING;
    EXPECT_TRUE(is_string(text));
}

}  // namespace
}  // namespace shark
