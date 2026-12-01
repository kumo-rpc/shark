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

#include <qtest/md/md_runner.h>

#include <string>
#include <string_view>
#include <vector>

namespace md_test {

    struct MdSuite {
        std::string name;
        std::vector<std::string_view> type_prefixes;
        std::string default_type;
        bool full_scan{false};
        std::vector<MdComparison> comparisons;
    };

    struct MdTestParam {
        MdCase md_case;
        MdComparison comparison;
        int scan{0};

        std::string gtest_name() const;
    };

    class MdSuiteRegistry {
    public:
        static MdSuiteRegistry &instance();

        void register_suite(MdSuite suite);

        const MdSuite *find_suite(std::string_view name) const;

        std::vector<std::string_view> suite_names() const;

        std::vector<MdTestParam> expand_params(std::string_view suite_name,
                                                const std::vector<MdCase> &cases) const;

    private:
        std::vector<MdSuite> suites_;
    };

    /// Static registration helper.
    bool register_md_suite(MdSuite suite);

#define MD_REGISTER_SUITE(suite_obj) \
    static const bool _md_register_##suite_obj = ::md_test::register_md_suite(suite_obj)

}  // namespace md_test
