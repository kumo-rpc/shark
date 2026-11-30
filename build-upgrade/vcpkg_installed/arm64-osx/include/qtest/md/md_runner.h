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

#include <qtest/md/md_compare.h>
#include <qtest/md/md_types.h>

#include <functional>
#include <string>
#include <vector>

namespace md_test {

    struct TagProcessResult {
        bool ok{true};
        std::string error;
        std::vector<std::string> lines;
    };

    /// Transform a source tag block into comparable text lines.
    using TagProcessor = std::function<TagProcessResult(const MdCase &md_case, const MdTagBlock &source, int scan)>;

    struct MdComparison {
        std::string name;
        std::string source_tag;
        std::string target_tag;
        TagProcessor processor;
        CompareMode default_mode{CompareMode::kOrdered};
        bool target_required{true};
    };

    struct MdRunContext {
        const MdCase *md_case{nullptr};
        const MdComparison *comparison{nullptr};
        int scan{0};
    };

    struct MdRunResult {
        bool skipped{false};
        std::string skip_reason;
        bool processor_ok{true};
        std::string processor_error;
        int processor_error_md_line{0};
        LineCompareReport report;
    };

    CompareMode resolve_compare_mode(const MdCase &md_case, const MdComparison &comparison);

    std::vector<int> scan_values_for_case(const MdCase &md_case, size_t input_byte_length,
                                          bool full_scan = false);

    MdRunResult run_comparison(const MdCase &md_case, const MdComparison &comparison, int scan);

    /// Emit ADD_FAILURE messages with absolute path:line prefixes for IDE navigation.
    void report_run_result_to_gtest(const MdRunResult &result, const MdRunContext &ctx);

}  // namespace md_test
