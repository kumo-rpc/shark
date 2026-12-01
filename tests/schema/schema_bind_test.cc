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

#include <shark/common/clog.h>
#include <shark/parser/file.h>
#include <shark/parser/pool.h>
#include <shark/schema/schema_defines.h>
#include <shark/schema/schema_pool.h>
#include <tests/config.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

namespace shark {
namespace {

struct ReportSinkGuard {
    ReportSinkGuard() {
        common::set_report_sink(&lines);
    }
    ~ReportSinkGuard() {
        common::set_report_sink(nullptr);
    }
    std::vector<std::string> lines;
};

parser::FileParser* build_from_shark(std::string_view text) {
    auto& pool = parser::RegistryPool::instance();
    pool.reset_for_test();
    pool.add_include(testing::project_source_dir());

    const auto dir = std::filesystem::temp_directory_path() / "shark_schema_ut";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    const auto path = dir / "case.shark";
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << text;
    }
    pool.add_include(dir.string());
    return pool.build_file_recursive(path.string());
}

const FieldBase* find_field(const StructBase* structured, uint16_t id) {
    for (const FieldBase* field : structured->fields_) {
        if (field != nullptr && field->id_ == id) {
            return field;
        }
    }
    return nullptr;
}

TEST(SchemaBind, PublishesStructAndFields) {
    parser::FileParser* file = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Foo {
    required int32 x @ 1;
}
)");
    ASSERT_NE(file, nullptr);

    SchemaPoolBase& schema = parser::RegistryPool::instance().schema_pool();
    SymbolBase* symbol = schema.get_symbol("demo.Foo");
    ASSERT_NE(symbol, nullptr);
    ASSERT_EQ(symbol->symbol_type_, SymbolType::STRUCT);

    auto* structured = static_cast<StructBase*>(symbol);
    ASSERT_EQ(structured->fields_.size(), 1u);
    EXPECT_EQ(structured->fields_[0]->name_, "x");
    EXPECT_EQ(structured->fields_[0]->id_, 1);

    EXPECT_NE(schema.get_file("case.shark"), nullptr);
    EXPECT_NE(schema.get_symbol("shark.__builtin.int32"), nullptr);
}

TEST(SchemaBind, ResolvesBuiltinFieldTypes) {
    parser::FileParser* file = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Foo {
    required int32 x @ 1;
    optional string name @ 2;
}
)");
    ASSERT_NE(file, nullptr);

    SchemaPoolBase& schema = parser::RegistryPool::instance().schema_pool();
    auto* structured = static_cast<StructBase*>(schema.get_symbol("demo.Foo"));
    ASSERT_NE(structured, nullptr);

    const FieldBase* x = find_field(structured, 1);
    ASSERT_NE(x, nullptr);
    ASSERT_NE(x->type_, nullptr);
    EXPECT_EQ(x->type_->phy_type_, PhysicalType::INT32);

    const FieldBase* name = find_field(structured, 2);
    ASSERT_NE(name, nullptr);
    ASSERT_NE(name->type_, nullptr);
    EXPECT_EQ(name->type_->phy_type_, PhysicalType::STRING);
}

TEST(SchemaBind, ConstrainSuccessSlotInt32) {
    parser::FileParser* file = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Slot<T[is_integer]> {
    optional T n @ 1;
}
struct Holder {
    optional Slot<int32> slot @ 1;
}
)");
    ASSERT_NE(file, nullptr);
    SchemaPoolBase& schema = parser::RegistryPool::instance().schema_pool();
    EXPECT_NE(schema.get_symbol("demo.Holder"), nullptr);
}

TEST(SchemaBind, ConstrainFailSlotString) {
    ReportSinkGuard sink;
    parser::FileParser* file = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Slot<T[is_integer]> {
    optional T n @ 1;
}
struct Holder {
    optional Slot<string> slot @ 1;
}
)");
    EXPECT_EQ(file, nullptr);

    bool saw_constrain = false;
    for (const std::string& line : sink.lines) {
        if (line.find("constrain failed") != std::string::npos) {
            saw_constrain = true;
            break;
        }
    }
    EXPECT_TRUE(saw_constrain) << (sink.lines.empty() ? "(no reports)" : sink.lines.front());
}

TEST(SchemaBind, DuplicateTopLevelSymbolFails) {
    ReportSinkGuard sink;
    parser::FileParser* file = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Foo {
    required int32 x @ 1;
}
struct Foo {
    required int32 y @ 1;
}
)");
    EXPECT_EQ(file, nullptr);

    bool saw_duplicate = false;
    for (const std::string& line : sink.lines) {
        if (line.find("duplicate symbol") != std::string::npos) {
            saw_duplicate = true;
            break;
        }
    }
    EXPECT_TRUE(saw_duplicate);
}

TEST(SchemaBind, IdempotentResetBetweenCases) {
    parser::FileParser* first = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Foo {
    required int32 x @ 1;
}
)");
    ASSERT_NE(first, nullptr);

    parser::FileParser* second = build_from_shark(R"(
edition = "sk2026";
package "demo";
struct Bar {
    required string name @ 1;
}
)");
    ASSERT_NE(second, nullptr);

    SchemaPoolBase& schema = parser::RegistryPool::instance().schema_pool();
    EXPECT_EQ(schema.get_symbol("demo.Foo"), nullptr);
    EXPECT_NE(schema.get_symbol("demo.Bar"), nullptr);
}

}  // namespace
}  // namespace shark
