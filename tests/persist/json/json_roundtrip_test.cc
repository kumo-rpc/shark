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

#include <shark/persist/json/json_deserializer.h>
#include <shark/persist/json/json_serializer.h>
#include <tests/persist/messages.sk.h>

#include <string>

#include <gtest/gtest.h>

namespace shark {
namespace {

std::string serialize_json(Message& message) {
    JsonSerializer serializer;
    const turbo::Status status = message.serialize(&serializer);
    EXPECT_TRUE(status.ok()) << status;
    return std::string(serializer.json());
}

turbo::Status deserialize_json(std::string_view text, Message* message) {
    JsonDeserializer deserializer;
    turbo::Status status = deserializer.reset(text);
    if (!status.ok()) {
        return status;
    }
    return message->deserialize(&deserializer);
}

TEST(JsonPersist, RoundTripPackageScalarsAndStringList) {
    test::Package original;
    original.package = "demo";
    original.mark_package();
    original.leading_comments = {"a", "bc"};
    original.mark_leading_comments();

    const std::string json = serialize_json(original);
    EXPECT_NE(json.find("\"package\""), std::string::npos);
    EXPECT_NE(json.find("\"leading_comments\""), std::string::npos);

    test::Package decoded;
    ASSERT_TRUE(deserialize_json(json, &decoded).ok()) << json;
    EXPECT_EQ(decoded.package, "demo");
    ASSERT_EQ(decoded.leading_comments.size(), 2u);
    EXPECT_EQ(decoded.leading_comments[0], "a");
    EXPECT_EQ(decoded.leading_comments[1], "bc");
}

TEST(JsonPersist, RoundTripNestedStruct) {
    test::ConstIdent original;
    original.name = "kRed";
    original.mark_name();
    original.enum_type = "Color";
    original.mark_enum_type();
    original.enumerator = "RED";
    original.mark_enumerator();

    const std::string json = serialize_json(original);
    test::ConstIdent decoded;
    ASSERT_TRUE(deserialize_json(json, &decoded).ok()) << json;
    EXPECT_EQ(decoded.name, "kRed");
    EXPECT_EQ(decoded.enum_type, "Color");
    EXPECT_EQ(decoded.enumerator, "RED");
}

TEST(JsonPersist, RoundTripRepeatedMessages) {
    test::Enum original;
    original.name = "Color";
    original.mark_name();
    test::EnumValue red;
    red.name = "RED";
    red.mark_name();
    red.value = 1;
    red.mark_value();
    test::EnumValue blue;
    blue.name = "BLUE";
    blue.mark_name();
    blue.value = 2;
    blue.mark_value();
    original.values = {red, blue};
    original.mark_values();

    const std::string json = serialize_json(original);
    EXPECT_NE(json.find("\"values\""), std::string::npos);

    test::Enum decoded;
    ASSERT_TRUE(deserialize_json(json, &decoded).ok()) << json;
    ASSERT_EQ(decoded.values.size(), 2u);
    EXPECT_EQ(decoded.values[0].name, "RED");
    EXPECT_EQ(decoded.values[0].value, 1);
    EXPECT_EQ(decoded.values[1].name, "BLUE");
    EXPECT_EQ(decoded.values[1].value, 2);
}

TEST(JsonPersist, RoundTripMapFields) {
    test::Tagged original;
    original.labels = {{"env", "prod"}, {"zone", "a"}};
    original.mark_labels();
    original.scores = {{"a", 1}, {"b", 2}};
    original.mark_scores();

    const std::string json = serialize_json(original);
    EXPECT_NE(json.find("\"labels\""), std::string::npos);
    EXPECT_NE(json.find("\"scores\""), std::string::npos);

    test::Tagged decoded;
    ASSERT_TRUE(deserialize_json(json, &decoded).ok()) << json;
    ASSERT_EQ(decoded.labels.size(), 2u);
    EXPECT_EQ(decoded.labels.at("env"), "prod");
    EXPECT_EQ(decoded.labels.at("zone"), "a");
    ASSERT_EQ(decoded.scores.size(), 2u);
    EXPECT_EQ(decoded.scores.at("a"), 1);
    EXPECT_EQ(decoded.scores.at("b"), 2);
}

TEST(JsonPersist, RoundTripDeepConstValue) {
    test::ConstValue original;
    original.kind = test::ConstKind::MAP;
    original.mark_kind();
    test::ConstMapEntry entry;
    test::ConstValue key;
    key.kind = test::ConstKind::STRING;
    key.mark_kind();
    key.string_value = "limit";
    key.mark_string_value();
    test::ConstValue value;
    value.kind = test::ConstKind::INT64;
    value.mark_kind();
    value.int_value = 64;
    value.mark_int_value();
    entry.key = key;
    entry.value = value;
    entry.mark_key();
    entry.mark_value();
    original.entries = {entry};
    original.mark_entries();

    const std::string json = serialize_json(original);
    test::ConstValue decoded;
    ASSERT_TRUE(deserialize_json(json, &decoded).ok()) << json;
    EXPECT_EQ(decoded.kind, test::ConstKind::MAP);
    ASSERT_EQ(decoded.entries.size(), 1u);
    EXPECT_EQ(decoded.entries[0].key.string_value, "limit");
    EXPECT_EQ(decoded.entries[0].value.int_value, 64);
}

}  // namespace
}  // namespace shark
