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

#include <shark/io/zero_copy_stream.h>

#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <utility>

#include <turbo/macros/macros.h>

namespace shark::io {

    [[nodiscard]] inline uint32_t zigzag_encode32(int32_t value) {
        return (static_cast<uint32_t>(value) << 1) ^ static_cast<uint32_t>(value >> 31);
    }

    [[nodiscard]] inline uint64_t zigzag_encode64(int64_t value) {
        return (static_cast<uint64_t>(value) << 1) ^ static_cast<uint64_t>(value >> 63);
    }

    [[nodiscard]] inline int32_t zigzag_decode32(uint32_t value) {
        return static_cast<int32_t>((value >> 1) ^ (~(value & 1u) + 1u));
    }

    [[nodiscard]] inline int64_t zigzag_decode64(uint64_t value) {
        return static_cast<int64_t>((value >> 1) ^ (~(value & 1ull) + 1ull));
    }

    [[nodiscard]] inline int varint_size32(uint32_t value) {
        if (value < (1u << 7)) {
            return 1;
        }
        if (value < (1u << 14)) {
            return 2;
        }
        if (value < (1u << 21)) {
            return 3;
        }
        if (value < (1u << 28)) {
            return 4;
        }
        return 5;
    }

    [[nodiscard]] inline int varint_size64(uint64_t value) {
        if (value < (1ull << 7)) {
            return 1;
        }
        if (value < (1ull << 14)) {
            return 2;
        }
        if (value < (1ull << 21)) {
            return 3;
        }
        if (value < (1ull << 28)) {
            return 4;
        }
        if (value < (1ull << 35)) {
            return 5;
        }
        if (value < (1ull << 42)) {
            return 6;
        }
        if (value < (1ull << 49)) {
            return 7;
        }
        if (value < (1ull << 56)) {
            return 8;
        }
        if (value < (1ull << 63)) {
            return 9;
        }
        return 10;
    }

    class KUMO_DLL CodedInputStream {
    public:
        using Limit = int;

        explicit CodedInputStream(ZeroCopyInputStream* input);
        CodedInputStream(const uint8_t* data, int size);
        ~CodedInputStream();

        CodedInputStream(const CodedInputStream&) = delete;
        CodedInputStream& operator=(const CodedInputStream&) = delete;

        [[nodiscard]] bool is_flat() const { return input_ == nullptr; }
        [[nodiscard]] bool had_error() const { return error_; }

        [[nodiscard]] bool skip(int count);

        [[nodiscard]] bool get_direct_buffer_pointer(const void** data, int* size);
        void get_direct_buffer_pointer_inline(const void** data, int* size);

        [[nodiscard]] bool read_raw(void* buffer, int size);
        [[nodiscard]] bool read_string(std::string* buffer, int size);

        [[nodiscard]] bool read_little_endian32(uint32_t* value);
        [[nodiscard]] bool read_little_endian64(uint64_t* value);

        [[nodiscard]] bool read_varint32(uint32_t* value);
        [[nodiscard]] bool read_varint64(uint64_t* value);
        [[nodiscard]] bool read_varint_size_as_int(int* value);

        [[nodiscard]] uint32_t read_tag();
        [[nodiscard]] bool last_tag_was(uint32_t expected) const { return last_tag_ == expected; }
        void set_last_tag(uint32_t tag) { last_tag_ = tag; }

        [[nodiscard]] bool expect_at_end();
        [[nodiscard]] bool consumed_entire_message() const { return legitimate_message_end_; }

        Limit push_limit(int byte_limit);
        void pop_limit(Limit limit);
        [[nodiscard]] int bytes_until_limit() const;

        void set_total_bytes_limit(int total_bytes_limit);
        [[nodiscard]] int bytes_until_total_bytes_limit() const;

        void set_recursion_limit(int limit);
        [[nodiscard]] int recursion_budget() const { return recursion_budget_; }
        [[nodiscard]] bool increment_recursion_depth();
        void decrement_recursion_depth();

        static const uint8_t* read_little_endian32_from_array(const uint8_t* buffer, uint32_t* value);
        static const uint8_t* read_little_endian64_from_array(const uint8_t* buffer, uint64_t* value);

    private:
        void advance(int amount);
        void back_up_input_to_current_position();
        void recompute_buffer_limits();
        [[nodiscard]] bool refresh();
        [[nodiscard]] int buffer_size() const;

        [[nodiscard]] bool skip_fallback(int count, int original_buffer_size);
        [[nodiscard]] bool read_string_fallback(std::string* buffer, int size);
        [[nodiscard]] bool read_little_endian32_fallback(uint32_t* value);
        [[nodiscard]] bool read_little_endian64_fallback(uint64_t* value);

        [[nodiscard]] int64_t read_varint32_fallback(uint32_t first_byte_or_zero);
        [[nodiscard]] std::pair<uint64_t, bool> read_varint64_fallback();
        [[nodiscard]] int read_varint_size_as_int_fallback();
        [[nodiscard]] bool read_varint32_slow(uint32_t* value);
        [[nodiscard]] bool read_varint64_slow(uint64_t* value);
        [[nodiscard]] int read_varint_size_as_int_slow();
        [[nodiscard]] uint32_t read_tag_fallback(uint32_t first_byte_or_zero);
        [[nodiscard]] uint32_t read_tag_slow();

        const uint8_t* buffer_{nullptr};
        const uint8_t* buffer_end_{nullptr};
        ZeroCopyInputStream* input_{nullptr};
        int total_bytes_read_{0};
        int overflow_bytes_{0};
        uint32_t last_tag_{0};
        bool legitimate_message_end_{false};
        bool error_{false};

        int current_limit_{std::numeric_limits<int>::max()};
        int buffer_size_after_limit_{0};
        int total_bytes_limit_{std::numeric_limits<int>::max()};
        int recursion_budget_{100};
        int recursion_limit_{100};
    };

    class KUMO_DLL CodedOutputStream {
    public:
        explicit CodedOutputStream(ZeroCopyOutputStream* output);
        ~CodedOutputStream();

        CodedOutputStream(const CodedOutputStream&) = delete;
        CodedOutputStream& operator=(const CodedOutputStream&) = delete;

        [[nodiscard]] bool had_error() const { return error_; }
        void trim();

        [[nodiscard]] uint8_t* get_direct_buffer_for_n_bytes_and_advance(int size);
        [[nodiscard]] int64_t byte_count() const;

        void write_raw(const void* buffer, int size);
        void write_string(std::string_view value);
        void write_little_endian32(uint32_t value);
        void write_little_endian64(uint64_t value);
        void write_varint32(uint32_t value);
        void write_varint64(uint64_t value);

        static uint8_t* write_raw_to_array(const void* buffer, int size, uint8_t* target);
        static uint8_t* write_little_endian32_to_array(uint32_t value, uint8_t* target);
        static uint8_t* write_little_endian64_to_array(uint64_t value, uint8_t* target);
        static uint8_t* write_varint32_to_array(uint32_t value, uint8_t* target);
        static uint8_t* write_varint64_to_array(uint64_t value, uint8_t* target);

        static int varint_size32(uint32_t value) { return ::shark::io::varint_size32(value); }
        static int varint_size64(uint64_t value) { return ::shark::io::varint_size64(value); }

    private:
        [[nodiscard]] bool refresh();
        void advance(int amount);
        void write_raw_slow(const void* buffer, int size);
        void write_varint32_slow(uint32_t value);
        void write_varint64_slow(uint64_t value);

        ZeroCopyOutputStream* output_{nullptr};
        uint8_t* buffer_{nullptr};
        int buffer_size_{0};
        int total_bytes_{0};
        bool error_{false};
    };

    inline void CodedInputStream::get_direct_buffer_pointer_inline(const void** data, int* size) {
        *data = buffer_;
        *size = buffer_size();
    }

    inline int CodedInputStream::buffer_size() const {
        return static_cast<int>(buffer_end_ - buffer_);
    }

    inline void CodedInputStream::advance(int amount) {
        buffer_ += amount;
    }

    inline bool CodedInputStream::read_varint32(uint32_t* value) {
        if (buffer_ < buffer_end_ && *buffer_ < 0x80) {
            *value = *buffer_;
            advance(1);
            return true;
        }
        const int64_t result = read_varint32_fallback(buffer_ < buffer_end_ ? *buffer_ : 0);
        if (result < 0) {
            return false;
        }
        *value = static_cast<uint32_t>(result);
        return true;
    }

    inline bool CodedInputStream::read_varint64(uint64_t* value) {
        if (buffer_ < buffer_end_ && *buffer_ < 0x80) {
            *value = *buffer_;
            advance(1);
            return true;
        }
        const auto result = read_varint64_fallback();
        *value = result.first;
        return result.second;
    }

    inline bool CodedInputStream::read_varint_size_as_int(int* value) {
        if (buffer_ < buffer_end_ && *buffer_ < 0x80) {
            *value = *buffer_;
            advance(1);
            return true;
        }
        const int result = read_varint_size_as_int_fallback();
        if (result < 0) {
            return false;
        }
        *value = result;
        return true;
    }

    inline bool CodedInputStream::read_little_endian32(uint32_t* value) {
        if (buffer_size() >= 4) {
            buffer_ = read_little_endian32_from_array(buffer_, value);
            return true;
        }
        return read_little_endian32_fallback(value);
    }

    inline bool CodedInputStream::read_little_endian64(uint64_t* value) {
        if (buffer_size() >= 8) {
            buffer_ = read_little_endian64_from_array(buffer_, value);
            return true;
        }
        return read_little_endian64_fallback(value);
    }

    inline uint32_t CodedInputStream::read_tag() {
        if (buffer_ < buffer_end_ && *buffer_ < 0x80) {
            last_tag_ = *buffer_;
            advance(1);
            return last_tag_;
        }
        last_tag_ = read_tag_fallback(buffer_ < buffer_end_ ? *buffer_ : 0);
        return last_tag_;
    }

    inline bool CodedInputStream::skip(int count) {
        if (count < 0) {
            error_ = true;
            return false;
        }
        const int original = buffer_size();
        if (count <= original) {
            advance(count);
            return true;
        }
        return skip_fallback(count, original);
    }

    inline void CodedOutputStream::advance(int amount) {
        buffer_ += amount;
        buffer_size_ -= amount;
    }

    inline void CodedOutputStream::write_varint32(uint32_t value) {
        if (buffer_size_ >= 5) {
            uint8_t* target = write_varint32_to_array(value, buffer_);
            advance(static_cast<int>(target - buffer_));
            return;
        }
        write_varint32_slow(value);
    }

    inline void CodedOutputStream::write_varint64(uint64_t value) {
        if (buffer_size_ >= 10) {
            uint8_t* target = write_varint64_to_array(value, buffer_);
            advance(static_cast<int>(target - buffer_));
            return;
        }
        write_varint64_slow(value);
    }

    inline void CodedOutputStream::write_little_endian32(uint32_t value) {
        if (buffer_size_ >= 4) {
            write_little_endian32_to_array(value, buffer_);
            advance(4);
            return;
        }
        uint8_t bytes[4];
        write_little_endian32_to_array(value, bytes);
        write_raw(bytes, 4);
    }

    inline void CodedOutputStream::write_little_endian64(uint64_t value) {
        if (buffer_size_ >= 8) {
            write_little_endian64_to_array(value, buffer_);
            advance(8);
            return;
        }
        uint8_t bytes[8];
        write_little_endian64_to_array(value, bytes);
        write_raw(bytes, 8);
    }

    inline void CodedOutputStream::write_raw(const void* buffer, int size) {
        if (size < 0) {
            error_ = true;
            return;
        }
        if (size <= buffer_size_) {
            write_raw_to_array(buffer, size, buffer_);
            advance(size);
            return;
        }
        write_raw_slow(buffer, size);
    }

    inline void CodedOutputStream::write_string(std::string_view value) {
        write_raw(value.data(), static_cast<int>(value.size()));
    }

}  // namespace shark::io
