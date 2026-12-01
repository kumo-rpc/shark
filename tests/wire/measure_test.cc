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

#include <shark/persist.h>

#include <cstdint>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

namespace shark {
namespace {

class FakeSerializer final : public Serializer {
public:
    turbo::Status begin_message(const TypeInfo*) override { return turbo::ok_status(); }
    turbo::Status end_message() override { return turbo::ok_status(); }
    turbo::Status begin_field(uint16_t) override { return turbo::ok_status(); }
    turbo::Status end_field() override { return turbo::ok_status(); }

    turbo::Status write_field(bool) override { return turbo::ok_status(); }
    turbo::Status write_field(int8_t) override { return turbo::ok_status(); }
    turbo::Status write_field(uint8_t) override { return turbo::ok_status(); }
    turbo::Status write_field(int16_t) override { return turbo::ok_status(); }
    turbo::Status write_field(uint16_t) override { return turbo::ok_status(); }
    turbo::Status write_field(int32_t) override { return turbo::ok_status(); }
    turbo::Status write_field(uint32_t) override { return turbo::ok_status(); }
    turbo::Status write_field(int64_t) override { return turbo::ok_status(); }
    turbo::Status write_field(uint64_t) override { return turbo::ok_status(); }
    turbo::Status write_field(__int128) override { return turbo::ok_status(); }
    turbo::Status write_field(unsigned __int128) override { return turbo::ok_status(); }
    turbo::Status write_field(float) override { return turbo::ok_status(); }
    turbo::Status write_field(double) override { return turbo::ok_status(); }
    turbo::Status write_field(std::string_view) override { return turbo::ok_status(); }
    turbo::Status write_field(const Message&) override { return turbo::ok_status(); }
    turbo::Status write_unknown_fields(const std::vector<Message::Entity>&) override {
        return turbo::ok_status();
    }
};

TEST(SerializerMeasure, DefaultIsUnimplemented) {
    FakeSerializer serializer;
    const auto result = serializer.measure(nullptr);
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(turbo::is_unimplemented(result.status()));
}

}  // namespace
}  // namespace shark
