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

#include <shark/io/coded_stream.h>
#include <shark/io/memory_zero_copy_stream.h>
#include <shark/persist/wire/wire_serializer.h>
#include <shark/persist/wire/wire_tag.h>
#include <shark/schema/schema.sk.h>

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

namespace shark {
namespace {

std::string serialize_to_string(Message& message) {
    std::string buffer;
    io::StringOutputStream raw(&buffer);
    {
        io::CodedOutputStream coded(&raw);
        WireSerializer serializer(&coded);
        const turbo::Status status = message.serialize(&serializer);
        EXPECT_TRUE(status.ok()) << status;
    }
    return buffer;
}

TEST(WireSerializer, MeasureMatchesSerializedSizeString) {
    schema::Package message;
    message.package = "hi";
    message.mark_package();

    WireSerializer measure_only(nullptr);
    const turbo::Result<uint64_t> measured = measure_only.measure(&message);
    ASSERT_TRUE(measured.ok()) << measured.status();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    EXPECT_EQ(bytes.size(), 10u);

    const wire::WireTag tag = wire::WireTag::unpack(
        static_cast<uint32_t>(static_cast<uint8_t>(bytes[0])) |
        (static_cast<uint32_t>(static_cast<uint8_t>(bytes[1])) << 8) |
        (static_cast<uint32_t>(static_cast<uint8_t>(bytes[2])) << 16) |
        (static_cast<uint32_t>(static_cast<uint8_t>(bytes[3])) << 24));
    EXPECT_EQ(tag.field_number, 2);
    EXPECT_EQ(tag.type, wire::WireType::kString);
    EXPECT_TRUE(tag.set);
    EXPECT_FALSE(tag.inline_flag);
    EXPECT_FALSE(tag.varint);
}

TEST(WireSerializer, MeasureMatchesInlineAndFixed) {
    schema::Field message;
    message.generic = true;
    message.mark_generic();
    message.id = 0x1234;
    message.mark_id();

    WireSerializer measure_only(nullptr);
    const turbo::Result<uint64_t> measured = measure_only.measure(&message);
    ASSERT_TRUE(measured.ok()) << measured.status();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    EXPECT_EQ(bytes.size(), 10u);
    EXPECT_TRUE(message.has_field(6));
    EXPECT_TRUE(message.has_field("generic"));
    EXPECT_TRUE(message.has_field(5));
    EXPECT_FALSE(message.has_field(1));
}

TEST(WireSerializer, MeasureMatchesListOfStrings) {
    schema::Package message;
    message.leading_comments = {"a", "bc"};
    message.mark_leading_comments();

    WireSerializer measure_only(nullptr);
    const turbo::Result<uint64_t> measured = measure_only.measure(&message);
    ASSERT_TRUE(measured.ok()) << measured.status();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    // tag(4) + list len(4) + [u32+1 + u32+2] = 19
    EXPECT_EQ(bytes.size(), 19u);
}

TEST(WireSerializer, MeasureMatchesNestedMessage) {
    schema::ConstStructField message;
    message.field = "n";
    message.mark_field();
    message.value.string_value = "x";
    message.value.mark_string_value();
    message.mark_value();

    WireSerializer measure_only(nullptr);
    const turbo::Result<uint64_t> measured = measure_only.measure(&message);
    ASSERT_TRUE(measured.ok()) << measured.status();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    EXPECT_EQ(bytes.size(), 26u);
}

TEST(WireSerializer, EmptyMessageIsZero) {
    schema::Package message;
    WireSerializer measure_only(nullptr);
    const turbo::Result<uint64_t> measured = measure_only.measure(&message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    EXPECT_EQ(*measured, 0u);
    EXPECT_TRUE(serialize_to_string(message).empty());
}

}  // namespace
}  // namespace shark
