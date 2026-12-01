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

#include <shark/persist/toml/toml_deserializer.h>
#include <shark/persist/toml/toml_serializer.h>
#include <tests/config.h>
#include <tests/persist/md_roundtrip.h>

#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <qtest/md/md_test.h>

namespace {

turbo::Status deserialize_toml(std::string_view text, shark::Message* message) {
    shark::TomlDeserializer deserializer;
    turbo::Status status = deserializer.reset(text);
    if (!status.ok()) {
        return status;
    }
    return message->deserialize(&deserializer);
}

turbo::Status serialize_toml(shark::Message& message, std::string* out) {
    shark::TomlSerializer serializer;
    const turbo::Status status = message.serialize(&serializer);
    if (!status.ok()) {
        return status;
    }
    *out = std::string(serializer.toml());
    return turbo::ok_status();
}

md_test::TagProcessResult process_input(const md_test::MdCase& md_case, const md_test::MdTagBlock& source, int) {
    return persist_md::roundtrip_processor(md_case, source, deserialize_toml, serialize_toml);
}

md_test::MdSuite make_suite() {
    md_test::MdComparison comparison;
    comparison.name = "roundtrip";
    comparison.source_tag = "input";
    comparison.target_tag = "expect";
    comparison.processor = process_input;
    comparison.default_mode = md_test::CompareMode::kOrdered;
    comparison.target_required = true;

    md_test::MdSuite suite;
    suite.name = "toml";
    suite.type_prefixes = {"shark-toml"};
    suite.default_type = "shark-toml";
    suite.full_scan = false;
    suite.comparisons.push_back(std::move(comparison));
    return suite;
}

const md_test::MdSuite kSuite = make_suite();
MD_REGISTER_SUITE(kSuite);

const std::vector<md_test::MdTestParam> kParams = [] {
    md_test::MdLoadFilter filter;
    filter.type_prefixes = kSuite.type_prefixes;
    filter.default_type = kSuite.default_type;
    const std::vector<md_test::MdCase> cases = md_test::load_md_cases(
        testing::toml_markdown_dir(),
        {"smoke.md", "package.md", "nested.md", "enum.md", "errors.md", "map.md", "const.md"},
        &filter);
    return md_test::MdSuiteRegistry::instance().expand_params(kSuite.name, cases);
}();

class TomlMdTest : public testing::TestWithParam<md_test::MdTestParam> { };

TEST_P(TomlMdTest, Run) {
    const md_test::MdTestParam& param = GetParam();
    const md_test::MdRunResult result = md_test::run_comparison(param.md_case, param.comparison, param.scan);
    md_test::report_run_result_to_gtest(result, {&param.md_case, &param.comparison, param.scan});
    if (!result.skipped && result.processor_ok && result.report.ok()) {
        SUCCEED();
    }
}

INSTANTIATE_TEST_SUITE_P(Toml, TomlMdTest, testing::ValuesIn(kParams), persist_md::gtest_param_name);

}  // namespace
