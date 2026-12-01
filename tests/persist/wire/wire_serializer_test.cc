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

uint32_t read_le32(const std::string& bytes, size_t offset = 0) {
    return static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset])) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 1])) << 8) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 2])) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[offset + 3])) << 24);
}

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

turbo::Result<uint64_t> measure_of(Message& message) {
    WireSerializer measure_only(nullptr);
    return measure_only.measure(&message);
}

TEST(WireSerializer, SmallStringUsesInlineLength) {
    schema::Package message;
    message.package = "hi";
    message.mark_package();

    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    // tag(4) + "hi"(2); length in inline_value
    EXPECT_EQ(bytes.size(), 6u);

    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_EQ(tag.field_number, 2);
    EXPECT_EQ(tag.type, wire::WireType::kString);
    EXPECT_TRUE(tag.set);
    EXPECT_TRUE(tag.inline_flag);
    EXPECT_FALSE(tag.varint);
    EXPECT_EQ(tag.inline_value, 2);
    EXPECT_EQ(bytes.substr(4), "hi");
}

TEST(WireSerializer, SmallIntInlinesWideLogicalType) {
    schema::Field message;
    message.id = 3;  // uint16, fits in 8 bits
    message.mark_id();

    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    EXPECT_EQ(bytes.size(), 4u);

    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_EQ(tag.field_number, 5);
    EXPECT_EQ(tag.type, wire::WireType::kUint16);
    EXPECT_TRUE(tag.inline_flag);
    EXPECT_FALSE(tag.varint);
    EXPECT_EQ(tag.inline_value, 3);
}

TEST(WireSerializer, LargeIntKeepsFixed) {
    schema::Field message;
    message.id = 0x1234;  // uint16 > 255; logical width 2 → V=0 fixed
    message.mark_id();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(bytes.size(), 6u);  // tag + 2

    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_FALSE(tag.inline_flag);
    EXPECT_FALSE(tag.varint);
}

TEST(WireSerializer, Int64UsesWidthDowngrade) {
    schema::ConstValue message;
    message.int_value = 257;  // fits int16, not int8
    message.mark_int_value();

    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    EXPECT_EQ(bytes.size(), 6u);  // tag + 2

    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_EQ(tag.field_number, 3);
    EXPECT_EQ(tag.type, wire::WireType::kInt64);
    EXPECT_TRUE(tag.set);
    EXPECT_FALSE(tag.inline_flag);
    EXPECT_TRUE(tag.varint);
    EXPECT_EQ(tag.inline_value, 2);
    EXPECT_EQ(static_cast<uint8_t>(bytes[4]), 0x01);
    EXPECT_EQ(static_cast<uint8_t>(bytes[5]), 0x01);
}

TEST(WireSerializer, Int64UsesWidth4ThenFixed) {
    schema::ConstValue message;
    message.int_value = 100000;  // needs 4 bytes, not 2
    message.mark_int_value();

    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(bytes.size(), 8u);  // tag + 4

    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_TRUE(tag.has_width_payload());
    EXPECT_EQ(tag.inline_value, 4);
}

TEST(WireSerializer, BoolAndSmallUint16Together) {
    schema::Field message;
    message.generic = true;
    message.mark_generic();
    message.id = 0x1234;
    message.mark_id();

    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    // bool inline 4 + uint16 fixed 4+2
    EXPECT_EQ(bytes.size(), 10u);
    EXPECT_TRUE(message.has_field(6));
    EXPECT_TRUE(message.has_field("generic"));
}

TEST(WireSerializer, MeasureMatchesListOfStrings) {
    schema::Package message;
    message.leading_comments = {"a", "bc"};
    message.mark_leading_comments();

    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    // elements still u32+body: 5+6=11; field body 11<=255 → tag+11
    EXPECT_EQ(bytes.size(), 15u);

    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_EQ(tag.type, wire::WireType::kList);
    EXPECT_TRUE(tag.inline_flag);
    EXPECT_EQ(tag.inline_value, 11);
}

TEST(WireSerializer, MeasureMatchesNestedMessage) {
    schema::ConstStructField message;
    message.field = "n";
    message.mark_field();
    message.value.string_value = "x";
    message.value.mark_string_value();
    message.mark_value();

    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(*measured, bytes.size());
    // field "n": 4+1=5; value msg body (string 4+1=5) → 4+5=9; total 14
    EXPECT_EQ(bytes.size(), 14u);
}

TEST(WireSerializer, EmptyMessageIsZero) {
    schema::Package message;
    const turbo::Result<uint64_t> measured = measure_of(message);
    ASSERT_TRUE(measured.ok()) << measured.status();
    EXPECT_EQ(*measured, 0u);
    EXPECT_TRUE(serialize_to_string(message).empty());
}

TEST(WireSerializer, EmptyStringInlineLenZero) {
    schema::Package message;
    message.package = "";
    message.mark_package();
    const std::string bytes = serialize_to_string(message);
    EXPECT_EQ(bytes.size(), 4u);
    const wire::WireTag tag = wire::WireTag::unpack(read_le32(bytes));
    EXPECT_TRUE(tag.inline_flag);
    EXPECT_EQ(tag.inline_value, 0);
}

}  // namespace
}  // namespace shark
