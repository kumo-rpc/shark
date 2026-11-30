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

#pragma once

/// Umbrella header for the markdown-driven test framework.
///
/// Typical usage:
///
///   1. Author cases in .md:
///        ## Case name
///        - type: my-protocol
///        - skip: optional reason
///        - compare: input->expect:multiset
///        ```input
///        ...
///        ```
///        ```expect
///        line=1
///        ```
///
///   2. Register a suite (usually in a .cc translation unit):
///        static const md_test::MdSuite kSuite{ ... };
///        MD_REGISTER_SUITE(kSuite);
///
///   3. GTest parameterized test:
///        const auto params = md_test::MdSuiteRegistry::instance()
///            .expand_params("my_suite", md_test::load_md_cases(root, {"sample.md"}, &filter));
///        TEST_P(MyTest, Run) {
///            auto result = md_test::run_comparison(param.md_case, param.comparison, param.scan);
///            md_test::report_run_result_to_gtest(result, {&param.md_case, &param.comparison, param.scan});
///            if (!result.skipped && result.processor_ok && result.report.ok()) {
///                SUCCEED();
///            }
///        }

#include <qtest/md/md_case.h>
#include <qtest/md/md_compare.h>
#include <qtest/md/md_registry.h>
#include <qtest/md/md_runner.h>
#include <qtest/md/md_types.h>
