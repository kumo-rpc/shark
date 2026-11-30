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

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace shark::io {
namespace {

std::string EncodeVarints(const std::vector<uint64_t>& values) {
    std::string out;
    StringOutputStream raw(&out);
    CodedOutputStream coded(&raw);
    for (uint64_t value : values) {
        coded.write_varint64(value);
    }
    EXPECT_FALSE(coded.had_error());
    return out;
}

TEST(CodedStream, VarintSizeBoundaries) {
    EXPECT_EQ(varint_size32(0), 1);
    EXPECT_EQ(varint_size32(127), 1);
    EXPECT_EQ(varint_size32(128), 2);
    EXPECT_EQ(varint_size32((1u << 14) - 1), 2);
    EXPECT_EQ(varint_size32(1u << 14), 3);
    EXPECT_EQ(varint_size64((1ull << 63) - 1), 9);
    EXPECT_EQ(varint_size64(std::numeric_limits<uint64_t>::max()), 10);
}

TEST(CodedStream, VarintRoundTrip) {
    const std::vector<uint64_t> values = {
        0, 1, 127, 128, 300, (1ull << 28) - 1, 1ull << 28,
        (1ull << 63) - 1, std::numeric_limits<uint64_t>::max(),
    };
    const std::string bytes = EncodeVarints(values);

    ArrayInputStream input(bytes.data(), static_cast<int>(bytes.size()));
    CodedInputStream coded(&input);
    for (uint64_t expected : values) {
        uint64_t actual = 0;
        ASSERT_TRUE(coded.read_varint64(&actual));
        EXPECT_EQ(actual, expected);
    }
    EXPECT_TRUE(coded.expect_at_end());
    EXPECT_FALSE(coded.had_error());
}

TEST(CodedStream, FixedAndRawRoundTrip) {
    std::string out;
    {
        StringOutputStream raw(&out);
        CodedOutputStream coded(&raw);
        coded.write_little_endian32(0x01020304u);
        coded.write_little_endian64(0x0807060504030201ull);
        coded.write_string("shark");
        ASSERT_FALSE(coded.had_error());
        EXPECT_EQ(coded.byte_count(), 4 + 8 + 5);
    }

    ArrayInputStream input(out.data(), static_cast<int>(out.size()));
    CodedInputStream coded(&input);
    uint32_t u32 = 0;
    uint64_t u64 = 0;
    std::string text;
    ASSERT_TRUE(coded.read_little_endian32(&u32));
    ASSERT_TRUE(coded.read_little_endian64(&u64));
    ASSERT_TRUE(coded.read_string(&text, 5));
    EXPECT_EQ(u32, 0x01020304u);
    EXPECT_EQ(u64, 0x0807060504030201ull);
    EXPECT_EQ(text, "shark");
}

TEST(CodedStream, CrossBlockVarint) {
    std::string payload;
    {
        StringOutputStream raw(&payload);
        CodedOutputStream coded(&raw);
        coded.write_varint32(300);  // two bytes: 0xAC 0x02
        coded.write_varint64(300);
    }

    ArrayInputStream input(payload.data(), static_cast<int>(payload.size()), /*block_size=*/1);
    CodedInputStream coded(&input);
    uint32_t v32 = 0;
    uint64_t v64 = 0;
    ASSERT_TRUE(coded.read_varint32(&v32));
    ASSERT_TRUE(coded.read_varint64(&v64));
    EXPECT_EQ(v32, 300u);
    EXPECT_EQ(v64, 300u);
}

TEST(CodedStream, PushLimitStopsRead) {
    std::string payload;
    {
        StringOutputStream raw(&payload);
        CodedOutputStream coded(&raw);
        coded.write_varint32(1);
        coded.write_varint32(2);
        coded.write_varint32(3);
    }

    ArrayInputStream input(payload.data(), static_cast<int>(payload.size()));
    CodedInputStream coded(&input);
    // Each of 1/2/3 is a one-byte varint; allow only the first byte.
    const auto limit = coded.push_limit(1);
    uint32_t first = 0;
    ASSERT_TRUE(coded.read_varint32(&first));
    EXPECT_EQ(first, 1u);
    uint32_t blocked = 0;
    EXPECT_FALSE(coded.read_varint32(&blocked));
    coded.pop_limit(limit);

    uint32_t second = 0;
    uint32_t third = 0;
    ASSERT_TRUE(coded.read_varint32(&second));
    ASSERT_TRUE(coded.read_varint32(&third));
    EXPECT_EQ(second, 2u);
    EXPECT_EQ(third, 3u);
}

TEST(CodedStream, FlatConstructor) {
    uint8_t bytes[3];
    uint8_t* p = CodedOutputStream::write_varint32_to_array(150, bytes);
    const int size = static_cast<int>(p - bytes);

    CodedInputStream coded(bytes, size);
    EXPECT_TRUE(coded.is_flat());
    uint32_t value = 0;
    ASSERT_TRUE(coded.read_varint32(&value));
    EXPECT_EQ(value, 150u);
    EXPECT_TRUE(coded.expect_at_end());
}

TEST(CodedStream, ZigZagHelpers) {
    EXPECT_EQ(zigzag_encode32(0), 0u);
    EXPECT_EQ(zigzag_encode32(-1), 1u);
    EXPECT_EQ(zigzag_encode32(1), 2u);
    EXPECT_EQ(zigzag_decode32(1), -1);
    EXPECT_EQ(zigzag_decode32(2), 1);
}

TEST(CodedStream, DirectBufferWrite) {
    std::string out;
    out.reserve(64);
    StringOutputStream raw(&out);
    CodedOutputStream coded(&raw);
    const int need = CodedOutputStream::varint_size32(999) + 4;
    uint8_t* dest = coded.get_direct_buffer_for_n_bytes_and_advance(need);
    ASSERT_NE(dest, nullptr);
    dest = CodedOutputStream::write_varint32_to_array(999, dest);
    dest = CodedOutputStream::write_little_endian32_to_array(0x11223344u, dest);
    (void)dest;
    coded.trim();

    ArrayInputStream input(out.data(), static_cast<int>(out.size()));
    CodedInputStream reader(&input);
    uint32_t varint = 0;
    uint32_t fixed = 0;
    ASSERT_TRUE(reader.read_varint32(&varint));
    ASSERT_TRUE(reader.read_little_endian32(&fixed));
    EXPECT_EQ(varint, 999u);
    EXPECT_EQ(fixed, 0x11223344u);
}

}  // namespace
}  // namespace shark::io
