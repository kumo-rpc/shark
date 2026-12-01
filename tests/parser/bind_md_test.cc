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
#include <shark/parser/alias.h>
#include <shark/parser/annotation.h>
#include <shark/parser/enum.h>
#include <shark/parser/field.h>
#include <shark/parser/file.h>
#include <shark/parser/function.h>
#include <shark/parser/import.h>
#include <shark/parser/package.h>
#include <shark/parser/pool.h>
#include <shark/parser/servlet.h>
#include <shark/parser/struct.h>
#include <shark/parser/type_name.h>
#include <shark/schema/schema_pool.h>
#include <tests/config.h>

#include <cctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <qtest/md/md_test.h>

namespace {

std::string join_tag_text(const md_test::MdTagBlock& block) {
    std::string raw;
    for (size_t i = 0; i < block.lines.size(); ++i) {
        if (i != 0) {
            raw.push_back('\n');
        }
        std::string line = md_test::unescape_wire_input(block.lines[i].text);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        raw += line;
    }
    return raw;
}

std::string_view strip_quotes(std::string_view text) {
    if (text.size() >= 2
        && ((text.front() == '"' && text.back() == '"')
            || (text.front() == '\'' && text.back() == '\''))) {
        return text.substr(1, text.size() - 2);
    }
    return text;
}

std::string type_label(const shark::parser::FieldParser* field) {
    if (field->type_ref_.is_parameter_ || !field->type_ref_.arguments_.empty()) {
        return shark::parser::format_type_ref(field->type_ref_);
    }
    if (field->type_ != nullptr) {
        if (!field->type_->full_name_without_package_.empty()) {
            return field->type_->full_name_without_package_;
        }
        if (!field->type_->full_name_.empty()) {
            return field->type_->full_name_;
        }
    }
    return shark::parser::format_type_ref(field->type_ref_);
}

std::string alias_target_label(const shark::parser::AliasParser* alias) {
    if (alias->target != nullptr) {
        if (!alias->target->full_name.empty()) {
            return std::string(alias->target->full_name);
        }
        return std::string(alias->target->name);
    }
    return std::string(alias->target_name);
}

void dump_annotation(const shark::parser::AnnotationParser* node, std::vector<std::string>& out) {
    std::string line = "annotation";
    if (node->file_level_) {
        line.push_back('@');
    }
    if (!node->classify.empty()) {
        line.push_back('.');
        line.append(node->classify);
    }
    line.push_back(' ');
    line.append(node->key);
    if (node->typed) {
        line.push_back('<');
        line.append(shark::parser::format_type_ref(node->type_ref));
        line.push_back('>');
    }
    out.push_back(std::move(line));
}

void dump_annotations(const std::vector<shark::parser::AnnotationParser*>& annotations,
                      std::vector<std::string>& out) {
    for (const shark::parser::AnnotationParser* annotation : annotations) {
        dump_annotation(annotation, out);
    }
}

void dump_enum(const shark::parser::EnumParser* node, std::string_view scope, std::vector<std::string>& out) {
    dump_annotations(node->annotations, out);
    const std::string qualified = scope.empty()
        ? std::string(node->name)
        : std::string(scope) + "." + std::string(node->name);
    out.push_back("enum " + qualified);
    for (const shark::parser::EnumValueParser* value : node->values) {
        out.push_back("enum_value " + qualified + "." + std::string(value->name));
    }
}

void dump_alias(const shark::parser::AliasParser* node, std::string_view scope, std::vector<std::string>& out) {
    dump_annotations(node->annotations, out);
    const std::string qualified = scope.empty()
        ? std::string(node->name)
        : std::string(scope) + "." + std::string(node->name);
    out.push_back("alias " + qualified + " -> " + alias_target_label(node));
}

std::string struct_name(const shark::parser::StructParser* node) {
    const std::string formatted = shark::parser::format_type_ref(node->declared_name);
    return formatted.empty() ? std::string(node->name) : formatted;
}

void dump_function(const shark::parser::FunctionParser* node, std::string_view scope, std::vector<std::string>& out) {
    dump_annotations(node->annotations, out);
    const std::string qualified = scope.empty()
        ? std::string(node->name)
        : std::string(scope) + "." + std::string(node->name);
    const std::string ret = node->ret_type != nullptr
        ? (node->ret_type->full_name_without_package.empty()
               ? std::string(node->ret_type->name)
               : node->ret_type->full_name_without_package)
        : shark::parser::format_type_ref(node->return_type_);
    out.push_back("function " + ret + " " + qualified);
    for (const shark::parser::FieldParser* param : node->params) {
        out.push_back(
            "param " + qualified + "." + std::string(param->name)
            + " @" + std::to_string(param->id_)
            + " : " + type_label(param));
    }
}

void dump_servlet(const shark::parser::ServletParser* node, std::vector<std::string>& out) {
    dump_annotations(node->annotations, out);
    const std::string bare = [&] {
        const std::string formatted = shark::parser::format_type_ref(node->declared_name);
        return formatted.empty() ? std::string(node->name) : formatted;
    }();
    std::string line = "servlet " + bare;
    if (!node->bases.empty()) {
        line += " :";
        for (size_t i = 0; i < node->bases.size(); ++i) {
            line.push_back(' ');
            line.append(node->bases[i]->name);
            if (i + 1 != node->bases.size()) {
                line.push_back(',');
            }
        }
    } else if (!node->base_names_.empty()) {
        line += " :";
        for (size_t i = 0; i < node->base_names_.size(); ++i) {
            line.push_back(' ');
            line.append(shark::parser::format_type_ref(node->base_names_[i]));
            if (i + 1 != node->base_names_.size()) {
                line.push_back(',');
            }
        }
    }
    out.push_back(std::move(line));
    for (const shark::parser::FunctionParser* method : node->method) {
        dump_function(method, bare, out);
    }
}

void dump_struct(const shark::parser::StructParser* node, std::string_view scope, std::vector<std::string>& out) {
    dump_annotations(node->annotations, out);
    const std::string bare = struct_name(node);
    const std::string qualified = scope.empty() ? bare : std::string(scope) + "." + bare;
    out.push_back(std::string(node->is_union_ ? "union " : "struct ") + qualified);
    for (const shark::parser::FieldParser* field : node->fields) {
        dump_annotations(field->annotations, out);
        out.push_back(
            "field " + qualified + "." + std::string(field->name)
            + " @" + std::to_string(field->id_)
            + " : " + type_label(field));
    }
    for (const shark::parser::EnumParser* nested : node->nested_enums) {
        dump_enum(nested, qualified, out);
    }
    for (const shark::parser::AliasParser* alias : node->aliases) {
        dump_alias(alias, qualified, out);
    }
    for (const shark::parser::StructParser* nested : node->nested_types) {
        dump_struct(nested, qualified, out);
    }
}

std::vector<std::string> dump_outline(const shark::parser::FileParser* file) {
    std::vector<std::string> out;
    if (file->edition != nullptr && !file->edition->edition.empty()) {
        out.push_back("edition " + std::string(strip_quotes(file->edition->edition)));
    }
    for (const shark::parser::PackageParser* package : file->packages) {
        out.push_back("package " + std::string(strip_quotes(package->package)));
    }
    for (const shark::parser::ImportParser* import : file->imports) {
        const std::string_view path = strip_quotes(import->path);
        // Auto-loaded builtins are injected during bind; keep outline user-facing.
        if (path == "shark/schema/std.shark" || path == "shark/schema/types.shark") {
            continue;
        }
        std::string line = "import";
        if (!import->classify.empty()) {
            line.push_back('.');
            line.append(import->classify);
        }
        line.push_back(' ');
        line.append(path);
        out.push_back(std::move(line));
    }
    dump_annotations(file->annotations, out);
    for (const shark::parser::EnumParser* node : file->enums) {
        dump_enum(node, {}, out);
    }
    for (const shark::parser::StructParser* node : file->structs) {
        dump_struct(node, {}, out);
    }
    for (const shark::parser::AliasParser* alias : file->aliases) {
        dump_alias(alias, {}, out);
    }
    for (const shark::parser::FunctionParser* function : file->functions) {
        dump_function(function, {}, out);
    }
    for (const shark::parser::ServletParser* servlet : file->servlets) {
        dump_servlet(servlet, out);
    }
    return out;
}

struct ReportSinkGuard {
    ReportSinkGuard() {
        shark::common::set_report_sink(&lines);
    }
    ~ReportSinkGuard() {
        shark::common::set_report_sink(nullptr);
    }
    std::vector<std::string> lines;
};

md_test::TagProcessResult bind_input(const md_test::MdCase&, const md_test::MdTagBlock& source, int) {
    md_test::TagProcessResult result;
    ReportSinkGuard sink;
    const std::string text = join_tag_text(source);

    auto& pool = shark::parser::RegistryPool::instance();
    pool.reset_for_test();
    pool.add_include(testing::project_source_dir());

    const auto tmp_dir = std::filesystem::temp_directory_path() / "shark_bind_md";
    std::error_code ec;
    std::filesystem::create_directories(tmp_dir, ec);
    const auto tmp_path = tmp_dir / "case.shark";
    {
        std::ofstream out(tmp_path, std::ios::binary | std::ios::trunc);
        out << text;
    }
    pool.add_include(tmp_dir.string());

    shark::parser::FileParser* file = pool.build_file_recursive(tmp_path.string());
    if (file == nullptr) {
        for (const std::string& line : sink.lines) {
            // Drop absolute temp-path prefixes for stable expects: keep trailing "case.shark:..."
            const std::string marker = "case.shark:";
            const auto pos = line.rfind(marker);
            if (pos != std::string::npos) {
                result.lines.push_back(line.substr(pos));
            } else {
                result.lines.push_back(line);
            }
        }
        return result;
    }
    for (std::string& line : dump_outline(file)) {
        result.lines.push_back(std::move(line));
    }
    return result;
}

md_test::MdSuite make_bind_suite() {
    md_test::MdComparison comparison;
    comparison.name = "outline";
    comparison.source_tag = "input";
    comparison.target_tag = "expect";
    comparison.processor = bind_input;
    comparison.default_mode = md_test::CompareMode::kOrdered;
    comparison.target_required = true;

    md_test::MdSuite suite;
    suite.name = "bind";
    suite.type_prefixes = {"shark-bind"};
    suite.default_type = "shark-bind";
    suite.full_scan = false;
    suite.comparisons.push_back(std::move(comparison));
    return suite;
}

const md_test::MdSuite kSuite = make_bind_suite();
MD_REGISTER_SUITE(kSuite);

const std::vector<md_test::MdTestParam> kParams = [] {
    md_test::MdLoadFilter filter;
    filter.type_prefixes = kSuite.type_prefixes;
    filter.default_type = kSuite.default_type;
    const std::vector<md_test::MdCase> cases = md_test::load_md_cases(
        testing::bind_markdown_dir(),
        {"types.md", "alias.md", "containers.md", "nested.md",
         "servlet.md", "import.md", "errors.md"},
        &filter);
    return md_test::MdSuiteRegistry::instance().expand_params(kSuite.name, cases);
}();

std::string bind_param_name(const testing::TestParamInfo<md_test::MdTestParam>& info) {
    std::string name = info.param.gtest_name();
    if (name.empty()) {
        name = "case_" + std::to_string(info.index);
    }
    for (char& c : name) {
        if (std::isalnum(static_cast<unsigned char>(c)) == 0) {
            c = '_';
        }
    }
    return name;
}

class BindMdTest : public testing::TestWithParam<md_test::MdTestParam> { };

TEST_P(BindMdTest, Run) {
    const md_test::MdTestParam& param = GetParam();
    const md_test::MdRunResult result = md_test::run_comparison(param.md_case, param.comparison, param.scan);
    md_test::report_run_result_to_gtest(result, {&param.md_case, &param.comparison, param.scan});
    if (!result.skipped && result.processor_ok && result.report.ok()) {
        SUCCEED();
    }
}

INSTANTIATE_TEST_SUITE_P(Bind, BindMdTest, testing::ValuesIn(kParams), bind_param_name);

}  // namespace
