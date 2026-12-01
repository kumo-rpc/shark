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
#include <shark/persist/wire/wire_deserializer.h>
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

turbo::Status deserialize_from_string(std::string_view bytes, Message* message) {
    io::ArrayInputStream raw(reinterpret_cast<const uint8_t*>(bytes.data()),
                             static_cast<int>(bytes.size()));
    io::CodedInputStream coded(&raw);
    WireDeserializer deserializer(&coded);
    return message->deserialize(&deserializer);
}

TEST(WireDeserializer, RoundTripSmallString) {
    schema::Package original;
    original.package = "hi";
    original.mark_package();

    const std::string bytes = serialize_to_string(original);
    schema::Package decoded;
    ASSERT_TRUE(deserialize_from_string(bytes, &decoded).ok());
    EXPECT_TRUE(decoded.has_package());
    EXPECT_EQ(decoded.package, "hi");
}

TEST(WireDeserializer, RoundTripInlineUint16AndBool) {
    schema::Field original;
    original.id = 3;
    original.mark_id();
    original.generic = true;
    original.mark_generic();

    const std::string bytes = serialize_to_string(original);
    schema::Field decoded;
    ASSERT_TRUE(deserialize_from_string(bytes, &decoded).ok());
    EXPECT_TRUE(decoded.has_id());
    EXPECT_EQ(decoded.id, 3);
    EXPECT_TRUE(decoded.has_generic());
    EXPECT_TRUE(decoded.generic);
}

TEST(WireDeserializer, RoundTripWidthDowngradeInt64) {
    schema::ConstValue original;
    original.int_value = 257;
    original.mark_int_value();

    const std::string bytes = serialize_to_string(original);
    ASSERT_EQ(bytes.size(), 6u);

    schema::ConstValue decoded;
    ASSERT_TRUE(deserialize_from_string(bytes, &decoded).ok());
    EXPECT_TRUE(decoded.has_int_value());
    EXPECT_EQ(decoded.int_value, 257);
}

TEST(WireDeserializer, RoundTripNestedMessage) {
    schema::ConstStructField original;
    original.field = "n";
    original.mark_field();
    original.value.string_value = "x";
    original.value.mark_string_value();
    original.mark_value();

    const std::string bytes = serialize_to_string(original);
    schema::ConstStructField decoded;
    ASSERT_TRUE(deserialize_from_string(bytes, &decoded).ok());
    EXPECT_EQ(decoded.field, "n");
    EXPECT_TRUE(decoded.has_value());
    EXPECT_TRUE(decoded.value.has_string_value());
    EXPECT_EQ(decoded.value.string_value, "x");
}

TEST(WireDeserializer, RoundTripListOfStrings) {
    schema::Package original;
    original.leading_comments = {"a", "bc"};
    original.mark_leading_comments();

    const std::string bytes = serialize_to_string(original);
    schema::Package decoded;
    ASSERT_TRUE(deserialize_from_string(bytes, &decoded).ok());
    ASSERT_EQ(decoded.leading_comments.size(), 2u);
    EXPECT_EQ(decoded.leading_comments[0], "a");
    EXPECT_EQ(decoded.leading_comments[1], "bc");
}

TEST(WireDeserializer, EmptyMessage) {
    schema::Package original;
    const std::string bytes = serialize_to_string(original);
    EXPECT_TRUE(bytes.empty());
    schema::Package decoded;
    ASSERT_TRUE(deserialize_from_string(bytes, &decoded).ok());
    EXPECT_FALSE(decoded.has_package());
}

TEST(WireDeserializer, TruncatedTagFails) {
    const std::string bytes("\x01\x02", 2);
    schema::Package decoded;
    EXPECT_FALSE(deserialize_from_string(bytes, &decoded).ok());
}

TEST(WireDeserializer, IllegalInlineAndWidthFails) {
    wire::WireTag bad = wire::WireTag::make_inline(1, wire::WireType::kInt64, 1);
    bad.varint = true;
    const uint32_t raw = bad.pack();
    std::string bytes;
    bytes.push_back(static_cast<char>(raw));
    bytes.push_back(static_cast<char>(raw >> 8));
    bytes.push_back(static_cast<char>(raw >> 16));
    bytes.push_back(static_cast<char>(raw >> 24));

    schema::ConstValue decoded;
    EXPECT_FALSE(deserialize_from_string(bytes, &decoded).ok());
}

}  // namespace
}  // namespace shark
