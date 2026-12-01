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

#include <qtest/md/md_types.h>

#include <filesystem>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace md_test {

    /// Unescape wire bytes in fenced input blocks (\r\n, \t, octal, hex, ...).
    std::string unescape_wire_input(std::string input);

    /// Split block text into logical lines (for expect/log tags).
    std::vector<MdSourceLine> split_tag_lines(std::string_view body, int body_start_line);

    struct MdLoadFilter {
        std::vector<std::string_view> type_prefixes;
        std::string default_type;
    };

    /// Parse one markdown file into cases. Options are read from list items
    /// between the case heading and the first fenced block.
    std::vector<MdCase> parse_md_file(const std::filesystem::path &path,
                                      const MdLoadFilter *filter = nullptr);

    std::vector<MdCase> load_md_cases(const std::filesystem::path &root,
                                      std::initializer_list<const char *> files,
                                      const MdLoadFilter *filter = nullptr);

    /// Keep cases that contain a target tag (for a given comparison).
    std::vector<MdCase> filter_cases_with_tag(const std::vector<MdCase> &cases, std::string_view tag);

}  // namespace md_test
