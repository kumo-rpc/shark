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

#pragma once

#include <tests/persist/md_message.h>

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <qtest/md/md_test.h>

namespace persist_md {

inline std::string join_tag_text(const md_test::MdTagBlock& block) {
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

inline void push_lines(std::string_view text, std::vector<std::string>& out) {
    std::size_t begin = 0;
    while (begin <= text.size()) {
        const std::size_t end = text.find('\n', begin);
        if (end == std::string_view::npos) {
            out.emplace_back(text.substr(begin));
            break;
        }
        out.emplace_back(text.substr(begin, end - begin));
        begin = end + 1;
    }
    while (!out.empty() && out.back().empty()) {
        out.pop_back();
    }
}

inline std::string gtest_param_name(const testing::TestParamInfo<md_test::MdTestParam>& info) {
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

template <typename DeserializeFn, typename SerializeFn>
md_test::TagProcessResult roundtrip_processor(
    const md_test::MdCase& md_case,
    const md_test::MdTagBlock& source,
    DeserializeFn&& deserialize,
    SerializeFn&& serialize) {
    md_test::TagProcessResult result;
    const auto message_opt = md_case.option("message");
    if (!message_opt.has_value() || message_opt->empty()) {
        result.lines.push_back("error: missing - message: option");
        return result;
    }
    auto message = make_message(*message_opt);
    if (message == nullptr) {
        result.lines.push_back("error: unknown message `" + *message_opt + "`");
        return result;
    }

    const std::string input = join_tag_text(source);
    const turbo::Status load = deserialize(input, message.get());
    if (!load.ok()) {
        result.lines.push_back(format_status(load));
        return result;
    }

    std::string encoded;
    const turbo::Status dump = serialize(*message, &encoded);
    if (!dump.ok()) {
        result.lines.push_back(format_status(dump));
        return result;
    }
    push_lines(encoded, result.lines);
    return result;
}

}  // namespace persist_md
