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

#include <shark/message.h>
#include <tests/persist/messages.sk.h>

#include <memory>
#include <string>
#include <string_view>

namespace persist_md {

inline std::unique_ptr<shark::Message> make_message(std::string_view name) {
    if (name == "Package") {
        return std::make_unique<shark::test::Package>();
    }
    if (name == "ConstIdent") {
        return std::make_unique<shark::test::ConstIdent>();
    }
    if (name == "Enum") {
        return std::make_unique<shark::test::Enum>();
    }
    if (name == "Field") {
        return std::make_unique<shark::test::Field>();
    }
    if (name == "TypeName") {
        return std::make_unique<shark::test::TypeName>();
    }
    if (name == "Import") {
        return std::make_unique<shark::test::Import>();
    }
    if (name == "ConstValue") {
        return std::make_unique<shark::test::ConstValue>();
    }
    if (name == "ConstMapEntry") {
        return std::make_unique<shark::test::ConstMapEntry>();
    }
    if (name == "ConstStructField") {
        return std::make_unique<shark::test::ConstStructField>();
    }
    if (name == "Tagged") {
        return std::make_unique<shark::test::Tagged>();
    }
    return nullptr;
}

inline std::string format_status(const turbo::Status& status) {
    return std::string("error: ") + std::string(status.message());
}

}  // namespace persist_md
