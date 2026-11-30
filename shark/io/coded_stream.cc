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

#include <algorithm>
#include <cstring>

#include <turbo/bits/endian.h>

namespace shark::io {
namespace {

constexpr int kMaxVarintBytes = 10;
constexpr int kMaxVarint32Bytes = 5;

bool next_non_empty(ZeroCopyInputStream* input, const void** data, int* size) {
    bool ok;
    do {
        ok = input->next(data, size);
    } while (ok && *size == 0);
    return ok;
}

std::pair<bool, const uint8_t*> read_varint32_from_array(uint32_t first_byte,
                                                         const uint8_t* buffer,
                                                         uint32_t* value) {
    const uint8_t* ptr = buffer;
    uint32_t b = 0;
    uint32_t result = first_byte - 0x80;
    ++ptr;
    b = *(ptr++);
    result += b << 7;
    if (!(b & 0x80)) {
        goto done;
    }
    result -= 0x80 << 7;
    b = *(ptr++);
    result += b << 14;
    if (!(b & 0x80)) {
        goto done;
    }
    result -= 0x80 << 14;
    b = *(ptr++);
    result += b << 21;
    if (!(b & 0x80)) {
        goto done;
    }
    result -= 0x80 << 21;
    b = *(ptr++);
    result += b << 28;
    if (!(b & 0x80)) {
        goto done;
    }
    for (int i = 0; i < kMaxVarintBytes - kMaxVarint32Bytes; ++i) {
        b = *(ptr++);
        if (!(b & 0x80)) {
            goto done;
        }
    }
    return {false, ptr};

done:
    *value = result;
    return {true, ptr};
}

std::pair<bool, const uint8_t*> read_varint64_from_array(const uint8_t* buffer, uint64_t* value) {
    const uint8_t* ptr = buffer;
    uint64_t result = 0;
    for (int i = 0; i < kMaxVarintBytes; ++i) {
        const uint64_t byte = ptr[i];
        result |= (byte & 0x7fu) << (7 * i);
        if ((byte & 0x80u) == 0) {
            *value = result;
            return {true, ptr + i + 1};
        }
    }
    return {false, ptr + kMaxVarintBytes};
}

}  // namespace

CodedInputStream::CodedInputStream(ZeroCopyInputStream* input)
    : input_(input) {
    (void)refresh();
}

CodedInputStream::CodedInputStream(const uint8_t* data, int size)
    : buffer_(data),
      buffer_end_(data + size),
      input_(nullptr),
      total_bytes_read_(size),
      current_limit_(size) {
}

CodedInputStream::~CodedInputStream() {
    back_up_input_to_current_position();
}

void CodedInputStream::back_up_input_to_current_position() {
    if (input_ == nullptr) {
        return;
    }
    const int backup_bytes = buffer_size() + buffer_size_after_limit_ + overflow_bytes_;
    if (backup_bytes > 0) {
        input_->back_up(backup_bytes);
        total_bytes_read_ -= buffer_size() + buffer_size_after_limit_;
        buffer_end_ = buffer_;
        buffer_size_after_limit_ = 0;
        overflow_bytes_ = 0;
    }
}

void CodedInputStream::recompute_buffer_limits() {
    buffer_end_ += buffer_size_after_limit_;
    const int closest_limit = std::min(current_limit_, total_bytes_limit_);
    if (closest_limit < total_bytes_read_) {
        buffer_size_after_limit_ = total_bytes_read_ - closest_limit;
        buffer_end_ -= buffer_size_after_limit_;
    } else {
        buffer_size_after_limit_ = 0;
    }
}

bool CodedInputStream::refresh() {
    if (input_ == nullptr) {
        // Flat stream: no more underlying data beyond the current window.
        legitimate_message_end_ = buffer_size() == 0;
        return false;
    }
    if (buffer_size_after_limit_ > 0 || overflow_bytes_ > 0 ||
        total_bytes_read_ == current_limit_) {
        legitimate_message_end_ = true;
        return false;
    }

    total_bytes_read_ += buffer_size();
    const void* void_buffer = nullptr;
    int size = 0;
    if (!next_non_empty(input_, &void_buffer, &size)) {
        buffer_ = nullptr;
        buffer_end_ = nullptr;
        legitimate_message_end_ = true;
        return false;
    }
    buffer_ = static_cast<const uint8_t*>(void_buffer);
    buffer_end_ = buffer_ + size;
    total_bytes_read_ += size;

    if (total_bytes_read_ < 0) {
        overflow_bytes_ = total_bytes_read_ - std::numeric_limits<int>::max();
        total_bytes_read_ -= overflow_bytes_;
        buffer_end_ -= overflow_bytes_;
    }

    recompute_buffer_limits();
    return buffer_size() > 0;
}

bool CodedInputStream::get_direct_buffer_pointer(const void** data, int* size) {
    if (buffer_size() == 0 && !refresh()) {
        return false;
    }
    *data = buffer_;
    *size = buffer_size();
    return true;
}

bool CodedInputStream::skip_fallback(int count, int original_buffer_size) {
    if (buffer_size_after_limit_ > 0) {
        advance(original_buffer_size);
        error_ = true;
        return false;
    }
    count -= original_buffer_size;
    buffer_ = nullptr;
    buffer_end_ = buffer_;

    const int closest_limit = std::min(current_limit_, total_bytes_limit_);
    const int bytes_until = closest_limit - total_bytes_read_;
    if (count >= bytes_until) {
        if (input_ != nullptr) {
            (void)input_->skip(bytes_until);
        }
        total_bytes_read_ = closest_limit;
        error_ = true;
        return false;
    }

    if (input_ == nullptr || !input_->skip(count)) {
        error_ = true;
        return false;
    }
    total_bytes_read_ += count;
    return refresh();
}

bool CodedInputStream::read_raw(void* buffer, int size) {
    if (size < 0) {
        error_ = true;
        return false;
    }
    int current = buffer_size();
    while (current < size) {
        std::memcpy(buffer, buffer_, static_cast<size_t>(current));
        buffer = static_cast<uint8_t*>(buffer) + current;
        size -= current;
        advance(current);
        if (!refresh()) {
            return false;
        }
        current = buffer_size();
    }
    std::memcpy(buffer, buffer_, static_cast<size_t>(size));
    advance(size);
    return true;
}

bool CodedInputStream::read_string(std::string* buffer, int size) {
    if (size < 0) {
        error_ = true;
        return false;
    }
    if (size <= buffer_size()) {
        buffer->assign(reinterpret_cast<const char*>(buffer_), static_cast<size_t>(size));
        advance(size);
        return true;
    }
    return read_string_fallback(buffer, size);
}

bool CodedInputStream::read_string_fallback(std::string* buffer, int size) {
    buffer->clear();
    if (size <= 0) {
        return true;
    }
    buffer->reserve(static_cast<size_t>(size));
    int current = buffer_size();
    while (current < size) {
        if (current != 0) {
            buffer->append(reinterpret_cast<const char*>(buffer_), static_cast<size_t>(current));
        }
        size -= current;
        advance(current);
        if (!refresh()) {
            return false;
        }
        current = buffer_size();
    }
    buffer->append(reinterpret_cast<const char*>(buffer_), static_cast<size_t>(size));
    advance(size);
    return true;
}

const uint8_t* CodedInputStream::read_little_endian32_from_array(const uint8_t* buffer,
                                                                uint32_t* value) {
    *value = turbo::little_endian::Load32(buffer);
    return buffer + 4;
}

const uint8_t* CodedInputStream::read_little_endian64_from_array(const uint8_t* buffer,
                                                                uint64_t* value) {
    *value = turbo::little_endian::Load64(buffer);
    return buffer + 8;
}

bool CodedInputStream::read_little_endian32_fallback(uint32_t* value) {
    uint8_t bytes[4];
    if (!read_raw(bytes, 4)) {
        return false;
    }
    *value = turbo::little_endian::Load32(bytes);
    return true;
}

bool CodedInputStream::read_little_endian64_fallback(uint64_t* value) {
    uint8_t bytes[8];
    if (!read_raw(bytes, 8)) {
        return false;
    }
    *value = turbo::little_endian::Load64(bytes);
    return true;
}

int64_t CodedInputStream::read_varint32_fallback(uint32_t first_byte_or_zero) {
    if (buffer_size() >= kMaxVarintBytes ||
        (buffer_end_ > buffer_ && (buffer_end_[-1] & 0x80) == 0)) {
        if (buffer_ >= buffer_end_) {
            return -1;
        }
        uint32_t temp = 0;
        auto parsed = read_varint32_from_array(first_byte_or_zero, buffer_, &temp);
        if (!parsed.first) {
            error_ = true;
            return -1;
        }
        buffer_ = parsed.second;
        return temp;
    }
    uint32_t temp = 0;
    return read_varint32_slow(&temp) ? static_cast<int64_t>(temp) : -1;
}

bool CodedInputStream::read_varint32_slow(uint32_t* value) {
    auto parsed = read_varint64_fallback();
    *value = static_cast<uint32_t>(parsed.first);
    return parsed.second;
}

std::pair<uint64_t, bool> CodedInputStream::read_varint64_fallback() {
    if (buffer_size() >= kMaxVarintBytes ||
        (buffer_end_ > buffer_ && (buffer_end_[-1] & 0x80) == 0)) {
        if (buffer_ >= buffer_end_) {
            error_ = true;
            return {0, false};
        }
        uint64_t temp = 0;
        auto parsed = read_varint64_from_array(buffer_, &temp);
        if (!parsed.first) {
            error_ = true;
            return {0, false};
        }
        buffer_ = parsed.second;
        return {temp, true};
    }
    uint64_t temp = 0;
    const bool ok = read_varint64_slow(&temp);
    return {temp, ok};
}

bool CodedInputStream::read_varint64_slow(uint64_t* value) {
    uint64_t result = 0;
    int count = 0;
    uint32_t b = 0;
    do {
        if (count == kMaxVarintBytes) {
            error_ = true;
            return false;
        }
        while (buffer_ == buffer_end_) {
            if (!refresh()) {
                return false;
            }
        }
        b = *buffer_;
        result |= static_cast<uint64_t>(b & 0x7f) << (7 * count);
        advance(1);
        ++count;
    } while (b & 0x80);
    *value = result;
    return true;
}

int CodedInputStream::read_varint_size_as_int_fallback() {
    if (buffer_size() >= kMaxVarintBytes ||
        (buffer_end_ > buffer_ && (buffer_end_[-1] & 0x80) == 0)) {
        if (buffer_ >= buffer_end_) {
            return -1;
        }
        uint64_t temp = 0;
        auto parsed = read_varint64_from_array(buffer_, &temp);
        if (!parsed.first || temp > static_cast<uint64_t>(std::numeric_limits<int>::max())) {
            error_ = true;
            return -1;
        }
        buffer_ = parsed.second;
        return static_cast<int>(temp);
    }
    return read_varint_size_as_int_slow();
}

int CodedInputStream::read_varint_size_as_int_slow() {
    uint64_t temp = 0;
    if (!read_varint64_slow(&temp) || temp > static_cast<uint64_t>(std::numeric_limits<int>::max())) {
        error_ = true;
        return -1;
    }
    return static_cast<int>(temp);
}

uint32_t CodedInputStream::read_tag_fallback(uint32_t first_byte_or_zero) {
    if (buffer_size() >= kMaxVarintBytes ||
        (buffer_end_ > buffer_ && (buffer_end_[-1] & 0x80) == 0)) {
        if (buffer_ >= buffer_end_) {
            last_tag_ = 0;
            legitimate_message_end_ = true;
            return 0;
        }
        uint32_t tag = 0;
        auto parsed = read_varint32_from_array(first_byte_or_zero, buffer_, &tag);
        if (!parsed.first) {
            error_ = true;
            return 0;
        }
        buffer_ = parsed.second;
        return tag;
    }
    return read_tag_slow();
}

uint32_t CodedInputStream::read_tag_slow() {
    if (buffer_ == buffer_end_) {
        if (!refresh()) {
            last_tag_ = 0;
            legitimate_message_end_ = !error_ || total_bytes_read_ == current_limit_;
            if (legitimate_message_end_) {
                error_ = false;
            }
            return 0;
        }
    }
    uint32_t tag = 0;
    if (!read_varint32_slow(&tag)) {
        return 0;
    }
    return tag;
}

bool CodedInputStream::expect_at_end() {
    if (buffer_size() == 0 && (buffer_size_after_limit_ > 0 || !refresh())) {
        last_tag_ = 0;
        legitimate_message_end_ = true;
        return true;
    }
    return false;
}

CodedInputStream::Limit CodedInputStream::push_limit(int byte_limit) {
    const int current_position = total_bytes_read_ - (buffer_size() + buffer_size_after_limit_);
    Limit old = current_limit_;
    if (byte_limit >= 0 && byte_limit <= std::numeric_limits<int>::max() - current_position) {
        const int new_limit = current_position + byte_limit;
        if (new_limit < current_limit_) {
            current_limit_ = new_limit;
            recompute_buffer_limits();
        }
    }
    return old;
}

void CodedInputStream::pop_limit(Limit limit) {
    current_limit_ = limit;
    recompute_buffer_limits();
    legitimate_message_end_ = false;
}

int CodedInputStream::bytes_until_limit() const {
    if (current_limit_ == std::numeric_limits<int>::max()) {
        return -1;
    }
    const int current_position = total_bytes_read_ - (buffer_size() + buffer_size_after_limit_);
    return current_limit_ - current_position;
}

void CodedInputStream::set_total_bytes_limit(int total_bytes_limit) {
    total_bytes_limit_ = std::max(total_bytes_limit, 0);
    recompute_buffer_limits();
}

int CodedInputStream::bytes_until_total_bytes_limit() const {
    if (total_bytes_limit_ == std::numeric_limits<int>::max()) {
        return -1;
    }
    const int current_position = total_bytes_read_ - (buffer_size() + buffer_size_after_limit_);
    return total_bytes_limit_ - current_position;
}

void CodedInputStream::set_recursion_limit(int limit) {
    recursion_budget_ += limit - recursion_limit_;
    recursion_limit_ = limit;
}

bool CodedInputStream::increment_recursion_depth() {
    --recursion_budget_;
    return recursion_budget_ >= 0;
}

void CodedInputStream::decrement_recursion_depth() {
    if (recursion_budget_ < recursion_limit_) {
        ++recursion_budget_;
    }
}

CodedOutputStream::CodedOutputStream(ZeroCopyOutputStream* output)
    : output_(output) {
    (void)refresh();
}

CodedOutputStream::~CodedOutputStream() {
    trim();
}

void CodedOutputStream::trim() {
    if (buffer_size_ > 0 && output_ != nullptr && !error_) {
        output_->back_up(buffer_size_);
        total_bytes_ -= buffer_size_;
        buffer_size_ = 0;
        buffer_ = nullptr;
    }
}

bool CodedOutputStream::refresh() {
    if (output_ == nullptr || error_) {
        error_ = true;
        return false;
    }
    void* void_buffer = nullptr;
    int size = 0;
    if (!output_->next(&void_buffer, &size) || size < 0) {
        buffer_ = nullptr;
        buffer_size_ = 0;
        error_ = true;
        return false;
    }
    buffer_ = static_cast<uint8_t*>(void_buffer);
    buffer_size_ = size;
    total_bytes_ += size;
    return true;
}

int64_t CodedOutputStream::byte_count() const {
    return total_bytes_ - buffer_size_;
}

uint8_t* CodedOutputStream::get_direct_buffer_for_n_bytes_and_advance(int size) {
    if (buffer_size_ < size) {
        return nullptr;
    }
    uint8_t* result = buffer_;
    advance(size);
    return result;
}

void CodedOutputStream::write_raw_slow(const void* buffer, int size) {
    while (size > buffer_size_) {
        std::memcpy(buffer_, buffer, static_cast<size_t>(buffer_size_));
        const int used = buffer_size_;
        advance(used);
        buffer = static_cast<const uint8_t*>(buffer) + used;
        size -= used;
        if (!refresh()) {
            return;
        }
    }
    std::memcpy(buffer_, buffer, static_cast<size_t>(size));
    advance(size);
}

void CodedOutputStream::write_varint32_slow(uint32_t value) {
    uint8_t bytes[kMaxVarint32Bytes];
    uint8_t* end = write_varint32_to_array(value, bytes);
    write_raw(bytes, static_cast<int>(end - bytes));
}

void CodedOutputStream::write_varint64_slow(uint64_t value) {
    uint8_t bytes[kMaxVarintBytes];
    uint8_t* end = write_varint64_to_array(value, bytes);
    write_raw(bytes, static_cast<int>(end - bytes));
}

uint8_t* CodedOutputStream::write_raw_to_array(const void* buffer, int size, uint8_t* target) {
    std::memcpy(target, buffer, static_cast<size_t>(size));
    return target + size;
}

uint8_t* CodedOutputStream::write_little_endian32_to_array(uint32_t value, uint8_t* target) {
    turbo::little_endian::Store32(target, value);
    return target + 4;
}

uint8_t* CodedOutputStream::write_little_endian64_to_array(uint64_t value, uint8_t* target) {
    turbo::little_endian::Store64(target, value);
    return target + 8;
}

uint8_t* CodedOutputStream::write_varint32_to_array(uint32_t value, uint8_t* target) {
    while (value >= 0x80) {
        *target++ = static_cast<uint8_t>(value | 0x80);
        value >>= 7;
    }
    *target++ = static_cast<uint8_t>(value);
    return target;
}

uint8_t* CodedOutputStream::write_varint64_to_array(uint64_t value, uint8_t* target) {
    while (value >= 0x80) {
        *target++ = static_cast<uint8_t>(value | 0x80);
        value >>= 7;
    }
    *target++ = static_cast<uint8_t>(value);
    return target;
}

}  // namespace shark::io
