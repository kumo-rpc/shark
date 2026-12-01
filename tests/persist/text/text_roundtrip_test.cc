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

#include <shark/persist/text/text_deserializer.h>
#include <shark/persist/text/text_serializer.h>
#include <shark/schema/schema.sk.h>

#include <string>

#include <gtest/gtest.h>

namespace shark {
namespace {

std::string serialize_text(Message& message) {
    TextSerializer serializer;
    const turbo::Status status = message.serialize(&serializer);
    EXPECT_TRUE(status.ok()) << status;
    return std::string(serializer.text());
}

turbo::Status deserialize_text(std::string_view text, Message* message) {
    TextDeserializer deserializer;
    turbo::Status status = deserializer.reset(text);
    if (!status.ok()) {
        return status;
    }
    return message->deserialize(&deserializer);
}

TEST(TextPersist, RoundTripPackageScalarsAndStringList) {
    schema::Package original;
    original.package = "demo";
    original.mark_package();
    original.leading_comments = {"a", "bc"};
    original.mark_leading_comments();

    const std::string text = serialize_text(original);
    EXPECT_NE(text.find("package: \"demo\""), std::string::npos);
    EXPECT_NE(text.find("leading_comments: \"a\""), std::string::npos);
    EXPECT_NE(text.find("leading_comments: \"bc\""), std::string::npos);

    schema::Package decoded;
    ASSERT_TRUE(deserialize_text(text, &decoded).ok());
    EXPECT_EQ(decoded.package, "demo");
    ASSERT_EQ(decoded.leading_comments.size(), 2u);
    EXPECT_EQ(decoded.leading_comments[0], "a");
    EXPECT_EQ(decoded.leading_comments[1], "bc");
}

TEST(TextPersist, RoundTripNestedStruct) {
    schema::ConstIdent original;
    original.name = "kRed";
    original.mark_name();
    original.enum_type = "Color";
    original.mark_enum_type();
    original.enumerator = "RED";
    original.mark_enumerator();

    const std::string text = serialize_text(original);
    schema::ConstIdent decoded;
    ASSERT_TRUE(deserialize_text(text, &decoded).ok());
    EXPECT_EQ(decoded.name, "kRed");
    EXPECT_EQ(decoded.enum_type, "Color");
    EXPECT_EQ(decoded.enumerator, "RED");
}

TEST(TextPersist, RoundTripRepeatedMessages) {
    schema::Enum original;
    original.name = "Color";
    original.mark_name();
    schema::EnumValue red;
    red.name = "RED";
    red.mark_name();
    red.full_name = "Color.RED";
    red.mark_full_name();
    red.full_name_without_package = "Color.RED";
    red.mark_full_name_without_package();
    red.value = 1;
    red.mark_value();
    schema::EnumValue blue;
    blue.name = "BLUE";
    blue.mark_name();
    blue.full_name = "Color.BLUE";
    blue.mark_full_name();
    blue.full_name_without_package = "Color.BLUE";
    blue.mark_full_name_without_package();
    blue.value = 2;
    blue.mark_value();
    original.values = {red, blue};
    original.mark_values();

    const std::string text = serialize_text(original);
    EXPECT_NE(text.find("values {"), std::string::npos);

    schema::Enum decoded;
    ASSERT_TRUE(deserialize_text(text, &decoded).ok()) << text;
    ASSERT_EQ(decoded.values.size(), 2u);
    EXPECT_EQ(decoded.values[0].name, "RED");
    EXPECT_EQ(decoded.values[0].value, 1);
    EXPECT_EQ(decoded.values[1].name, "BLUE");
    EXPECT_EQ(decoded.values[1].value, 2);
}

TEST(TextPersist, ShortRepeatedForm) {
    schema::Package decoded;
    ASSERT_TRUE(deserialize_text(
                    "package: \"x\"\nleading_comments: [\"a\", \"b\"]\n", &decoded)
                    .ok());
    EXPECT_EQ(decoded.package, "x");
    ASSERT_EQ(decoded.leading_comments.size(), 2u);
    EXPECT_EQ(decoded.leading_comments[0], "a");
    EXPECT_EQ(decoded.leading_comments[1], "b");
}

TEST(TextPersist, UnknownFieldKept) {
    schema::Package decoded;
    ASSERT_TRUE(deserialize_text("package: \"x\"\nnope: 1\n", &decoded).ok());
    EXPECT_EQ(decoded.package, "x");
    EXPECT_FALSE(decoded.unknown_fields().empty());
}

}  // namespace
}  // namespace shark
