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

#include <shark/persist/wire/wire_deserializer.h>

#include <shark/persist/wire/wire_decide.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>

#include <cstring>
#include <limits>

namespace shark {
namespace {

[[nodiscard]] bool is_length_delimited_wire_type(wire::WireType type) {
    switch (type) {
        case wire::WireType::kString:
        case wire::WireType::kBytes:
        case wire::WireType::kMessage:
        case wire::WireType::kList:
        case wire::WireType::kSet:
        case wire::WireType::kMap:
            return true;
        default:
            return false;
    }
}

[[nodiscard]] uint8_t logical_width_of(wire::WireType type) {
    switch (type) {
        case wire::WireType::kBool:
        case wire::WireType::kInt8:
        case wire::WireType::kUint8:
            return 1;
        case wire::WireType::kInt16:
        case wire::WireType::kUint16:
            return 2;
        case wire::WireType::kInt32:
        case wire::WireType::kUint32:
        case wire::WireType::kFloat32:
            return 4;
        case wire::WireType::kInt64:
        case wire::WireType::kUint64:
        case wire::WireType::kFloat64:
            return 8;
        case wire::WireType::kInt128:
        case wire::WireType::kUint128:
            return 16;
        default:
            return 0;
    }
}

[[nodiscard]] int64_t sign_extend_le(const uint8_t* bytes, uint8_t width) {
    uint64_t raw = 0;
    for (uint8_t i = 0; i < width && i < 8; ++i) {
        raw |= static_cast<uint64_t>(bytes[i]) << (8 * i);
    }
    if (width == 0 || width > 8) {
        return static_cast<int64_t>(raw);
    }
    const uint8_t shift = static_cast<uint8_t>(64 - 8 * width);
    return static_cast<int64_t>(raw << shift) >> shift;
}

[[nodiscard]] uint64_t zero_extend_le(const uint8_t* bytes, uint8_t width) {
    uint64_t raw = 0;
    for (uint8_t i = 0; i < width && i < 8; ++i) {
        raw |= static_cast<uint64_t>(bytes[i]) << (8 * i);
    }
    return raw;
}

[[nodiscard]] __int128 sign_extend_le128(const uint8_t* bytes, uint8_t width) {
    unsigned __int128 raw = 0;
    for (uint8_t i = 0; i < width && i < 16; ++i) {
        raw |= static_cast<unsigned __int128>(bytes[i]) << (8 * i);
    }
    if (width == 0 || width >= 16) {
        return static_cast<__int128>(raw);
    }
    const uint8_t shift = static_cast<uint8_t>(128 - 8 * width);
    return static_cast<__int128>(raw << shift) >> shift;
}

[[nodiscard]] unsigned __int128 zero_extend_le128(const uint8_t* bytes, uint8_t width) {
    unsigned __int128 raw = 0;
    for (uint8_t i = 0; i < width && i < 16; ++i) {
        raw |= static_cast<unsigned __int128>(bytes[i]) << (8 * i);
    }
    return raw;
}

[[nodiscard]] const SchemaType* unwrap_schema_type(const SchemaType* type) {
    while (type != nullptr) {
        const SchemaTypeAlias* alias = type->as_alias();
        if (alias == nullptr) {
            return type;
        }
        type = alias->target();
    }
    return nullptr;
}

[[nodiscard]] const SchemaField* find_field_by_id(const SchemaStruct* structured, uint16_t id) {
    if (structured == nullptr) {
        return nullptr;
    }
    for (uint32_t i = 0; i < structured->field_size(); ++i) {
        const SchemaField* field = structured->field(i);
        if (field != nullptr && field->id() == id) {
            return field;
        }
    }
    return nullptr;
}

}  // namespace

WireDeserializer::WireDeserializer(io::CodedInputStream* input) : input_(input) {}

bool WireDeserializer::message_bytes_remain() const {
    if (input_ == nullptr) {
        return false;
    }
    const int until_limit = input_->bytes_until_limit();
    if (until_limit == 0) {
        return false;
    }
    if (until_limit > 0) {
        return true;
    }
    // No limit: EOF ends the message. expect_at_end mutates stream bookkeeping.
    return !const_cast<io::CodedInputStream*>(input_)->expect_at_end();
}

turbo::Status WireDeserializer::read_raw(void* data, int size) {
    if (input_ == nullptr) {
        return turbo::failed_precondition_error("wire input is missing");
    }
    if (size < 0) {
        return turbo::invalid_argument_error("wire read size is negative");
    }
    if (size == 0) {
        return turbo::ok_status();
    }
    if (!input_->read_raw(data, size)) {
        return turbo::invalid_argument_error("wire input truncated");
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_le_u32(uint32_t* value) {
    if (input_ == nullptr || value == nullptr) {
        return turbo::invalid_argument_error("wire u32 read is invalid");
    }
    if (!input_->read_little_endian32(value)) {
        return turbo::invalid_argument_error("wire input truncated");
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_le_u64(uint64_t* value) {
    if (input_ == nullptr || value == nullptr) {
        return turbo::invalid_argument_error("wire u64 read is invalid");
    }
    if (!input_->read_little_endian64(value)) {
        return turbo::invalid_argument_error("wire input truncated");
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_bytes(std::string* out, uint32_t size) {
    if (out == nullptr) {
        return turbo::invalid_argument_error("wire bytes output is missing");
    }
    out->assign(size, '\0');
    if (size == 0) {
        return turbo::ok_status();
    }
    if (size > static_cast<uint32_t>(std::numeric_limits<int>::max())) {
        return turbo::invalid_argument_error("wire bytes too large");
    }
    return read_raw(out->data(), static_cast<int>(size));
}

turbo::Status WireDeserializer::read_tag(wire::WireTag* tag) {
    uint32_t raw = 0;
    turbo::Status status = read_le_u32(&raw);
    if (!status.ok()) {
        return status;
    }
    *tag = wire::WireTag::unpack(raw);
    if (tag->inline_flag && tag->varint) {
        return turbo::invalid_argument_error("wire tag I=1 and V=1 is illegal");
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::expect_type(wire::WireType expected) const {
    if (!tagged_pending_) {
        return turbo::ok_status();
    }
    if (pending_tag_.type != expected) {
        return turbo::invalid_argument_error("wire field type mismatch");
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::enter_length_delimited_child(uint32_t body_len) {
    if (input_ == nullptr) {
        return turbo::failed_precondition_error("wire input is missing");
    }
    if (body_len > static_cast<uint32_t>(std::numeric_limits<int>::max())) {
        return turbo::invalid_argument_error("wire nested body too large");
    }
    limit_stack_.push_back(input_->push_limit(static_cast<int>(body_len)));
    return turbo::ok_status();
}

void WireDeserializer::leave_length_delimited_child() {
    if (input_ == nullptr || limit_stack_.empty()) {
        return;
    }
    input_->pop_limit(limit_stack_.back());
    limit_stack_.pop_back();
}

turbo::Status WireDeserializer::consume_length_delimited_body(uint32_t* body_len) {
    if (body_len == nullptr) {
        return turbo::invalid_argument_error("wire body length output is missing");
    }
    if (tagged_pending_) {
        if (pending_tag_.inline_flag) {
            *body_len = pending_tag_.inline_value;
            tagged_pending_ = false;
            return turbo::ok_status();
        }
        if (pending_tag_.varint) {
            return turbo::invalid_argument_error("wire length-delimited V=1 is unsupported");
        }
        tagged_pending_ = false;
        return read_le_u32(body_len);
    }
    // Untagged element: always u32 + body.
    return read_le_u32(body_len);
}

turbo::Status WireDeserializer::skip_payload(const wire::WireTag& tag, std::string* raw_after_tag) {
    if (!tag.set) {
        if (raw_after_tag != nullptr) {
            raw_after_tag->clear();
        }
        return turbo::ok_status();
    }
    if (tag.inline_flag && tag.varint) {
        return turbo::invalid_argument_error("wire tag I=1 and V=1 is illegal");
    }

    auto append = [&](const void* data, size_t size) {
        if (raw_after_tag == nullptr || size == 0) {
            return;
        }
        raw_after_tag->append(static_cast<const char*>(data), size);
    };

    if (tag.inline_flag) {
        if (is_length_delimited_wire_type(tag.type)) {
            std::string body;
            turbo::Status status = read_bytes(&body, tag.inline_value);
            if (!status.ok()) {
                return status;
            }
            append(body.data(), body.size());
            return turbo::ok_status();
        }
        // Scalar inline: no following payload.
        return turbo::ok_status();
    }

    if (tag.varint) {
        std::string body;
        turbo::Status status = read_bytes(&body, tag.inline_value);
        if (!status.ok()) {
            return status;
        }
        append(body.data(), body.size());
        return turbo::ok_status();
    }

    if (is_length_delimited_wire_type(tag.type)) {
        uint32_t body_len = 0;
        turbo::Status status = read_le_u32(&body_len);
        if (!status.ok()) {
            return status;
        }
        uint8_t len_bytes[4];
        len_bytes[0] = static_cast<uint8_t>(body_len);
        len_bytes[1] = static_cast<uint8_t>(body_len >> 8);
        len_bytes[2] = static_cast<uint8_t>(body_len >> 16);
        len_bytes[3] = static_cast<uint8_t>(body_len >> 24);
        append(len_bytes, 4);
        std::string body;
        status = read_bytes(&body, body_len);
        if (!status.ok()) {
            return status;
        }
        append(body.data(), body.size());
        return turbo::ok_status();
    }

    const uint8_t width = logical_width_of(tag.type);
    if (width == 0) {
        return turbo::invalid_argument_error("wire unknown payload type");
    }
    std::string body;
    turbo::Status status = read_bytes(&body, width);
    if (!status.ok()) {
        return status;
    }
    append(body.data(), body.size());
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_struct(Message* msg) {
    msg->clear_unknown_fields();
    const SchemaType* type = unwrap_schema_type(SchemaType::from(msg->get_schema()));
    const SchemaStruct* structured = type == nullptr ? nullptr : type->as_struct();
    if (structured == nullptr || structured->is_type()) {
        return turbo::invalid_argument_error("wire message is not a struct");
    }

    while (message_bytes_remain()) {
        // Need at least a tag when a limit is active.
        const int until = input_->bytes_until_limit();
        if (until >= 0 && until < 4) {
            if (until == 0) {
                break;
            }
            return turbo::invalid_argument_error("wire struct truncated in tag");
        }

        wire::WireTag tag;
        turbo::Status status = read_tag(&tag);
        if (!status.ok()) {
            return status;
        }

        if (!tag.set) {
            msg->mark(tag.field_number, false);
            continue;
        }

        const SchemaField* field = find_field_by_id(structured, tag.field_number);
        if (field == nullptr || field->type() == nullptr) {
            uint32_t packed = tag.pack();
            std::string raw;
            raw.resize(4);
            raw[0] = static_cast<char>(packed);
            raw[1] = static_cast<char>(packed >> 8);
            raw[2] = static_cast<char>(packed >> 16);
            raw[3] = static_cast<char>(packed >> 24);
            std::string payload;
            status = skip_payload(tag, &payload);
            if (!status.ok()) {
                return status;
            }
            raw.append(payload);
            msg->add_unknown_field(Message::Entity{tag.field_number, std::move(raw)});
            continue;
        }

        const wire::WirePlan plan = wire::wire_plan_for_schema_type(field->type());
        if (!plan.ok() || plan.type != tag.type) {
            return turbo::invalid_argument_error("wire field type mismatch");
        }

        void* ptr = msg->mark(tag.field_number, true);
        if (ptr == nullptr) {
            return turbo::invalid_argument_error("wire field mark failed");
        }

        tagged_pending_ = true;
        pending_tag_ = tag;
        status = msg->deserialize_field(tag.field_number, this);
        tagged_pending_ = false;
        if (!status.ok()) {
            return status;
        }
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_container_message(Message* msg) {
    return msg->deserialize(this);
}

turbo::Status WireDeserializer::read(Message* msg) {
    if (msg == nullptr) {
        return turbo::invalid_argument_error("wire message is missing");
    }
    if (input_ == nullptr) {
        return turbo::failed_precondition_error("wire input is missing");
    }
    const SchemaType* type = unwrap_schema_type(SchemaType::from(msg->get_schema()));
    if (type == nullptr) {
        return turbo::invalid_argument_error("wire message type is missing");
    }
    if (type_is_list(type) || type_is_set(type) || type_is_map(type)) {
        return read_container_message(msg);
    }
    return read_struct(msg);
}

bool WireDeserializer::container_has_more() const {
    if (input_ == nullptr) {
        return false;
    }
    const int until = input_->bytes_until_limit();
    return until > 0;
}

turbo::Status WireDeserializer::container_next() {
    return turbo::ok_status();
}

void WireDeserializer::container_done_element() {}

bool WireDeserializer::current_is_array() const {
    return false;
}

std::size_t WireDeserializer::current_array_size() const {
    return 0;
}

turbo::Status WireDeserializer::push_array_element(std::size_t) {
    return turbo::unimplemented_error("wire does not support indexed arrays");
}

void WireDeserializer::pop_value() {}

turbo::Status WireDeserializer::read_field(bool* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire bool output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(wire::WireType::kBool);
        if (!status.ok()) {
            return status;
        }
        if (!pending_tag_.inline_flag || pending_tag_.varint) {
            return turbo::invalid_argument_error("wire bool must be inline");
        }
        *value = pending_tag_.inline_value != 0;
        tagged_pending_ = false;
        return turbo::ok_status();
    }
    uint8_t byte = 0;
    turbo::Status status = read_raw(&byte, 1);
    if (!status.ok()) {
        return status;
    }
    *value = byte != 0;
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_field(int8_t* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire int8 output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(wire::WireType::kInt8);
        if (!status.ok()) {
            return status;
        }
        if (!pending_tag_.inline_flag || pending_tag_.varint) {
            return turbo::invalid_argument_error("wire int8 must be inline");
        }
        *value = static_cast<int8_t>(pending_tag_.inline_value);
        tagged_pending_ = false;
        return turbo::ok_status();
    }
    return read_raw(value, 1);
}

turbo::Status WireDeserializer::read_field(uint8_t* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire uint8 output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(wire::WireType::kUint8);
        if (!status.ok()) {
            return status;
        }
        if (!pending_tag_.inline_flag || pending_tag_.varint) {
            return turbo::invalid_argument_error("wire uint8 must be inline");
        }
        *value = pending_tag_.inline_value;
        tagged_pending_ = false;
        return turbo::ok_status();
    }
    return read_raw(value, 1);
}

template <typename T>
turbo::Status WireDeserializer::read_signed_integer(T* value, uint8_t logical_width,
                                                     wire::WireType expected) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire integer output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(expected);
        if (!status.ok()) {
            return status;
        }
        if (pending_tag_.inline_flag) {
            *value = static_cast<T>(static_cast<int8_t>(pending_tag_.inline_value));
            tagged_pending_ = false;
            return turbo::ok_status();
        }
        const uint8_t width =
            pending_tag_.varint ? pending_tag_.inline_value : logical_width;
        if (width == 0 || width > logical_width) {
            return turbo::invalid_argument_error("wire integer width is invalid");
        }
        uint8_t bytes[16] = {};
        status = read_raw(bytes, width);
        tagged_pending_ = false;
        if (!status.ok()) {
            return status;
        }
        if (logical_width <= 8) {
            *value = static_cast<T>(sign_extend_le(bytes, width));
        } else {
            *value = static_cast<T>(sign_extend_le128(bytes, width));
        }
        return turbo::ok_status();
    }
    uint8_t bytes[16] = {};
    turbo::Status status = read_raw(bytes, logical_width);
    if (!status.ok()) {
        return status;
    }
    if (logical_width <= 8) {
        *value = static_cast<T>(sign_extend_le(bytes, logical_width));
    } else {
        *value = static_cast<T>(sign_extend_le128(bytes, logical_width));
    }
    return turbo::ok_status();
}

template <typename T>
turbo::Status WireDeserializer::read_unsigned_integer(T* value, uint8_t logical_width,
                                                       wire::WireType expected) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire integer output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(expected);
        if (!status.ok()) {
            return status;
        }
        if (pending_tag_.inline_flag) {
            *value = static_cast<T>(pending_tag_.inline_value);
            tagged_pending_ = false;
            return turbo::ok_status();
        }
        const uint8_t width =
            pending_tag_.varint ? pending_tag_.inline_value : logical_width;
        if (width == 0 || width > logical_width) {
            return turbo::invalid_argument_error("wire integer width is invalid");
        }
        uint8_t bytes[16] = {};
        status = read_raw(bytes, width);
        tagged_pending_ = false;
        if (!status.ok()) {
            return status;
        }
        if (logical_width <= 8) {
            *value = static_cast<T>(zero_extend_le(bytes, width));
        } else {
            *value = static_cast<T>(zero_extend_le128(bytes, width));
        }
        return turbo::ok_status();
    }
    uint8_t bytes[16] = {};
    turbo::Status status = read_raw(bytes, logical_width);
    if (!status.ok()) {
        return status;
    }
    if (logical_width <= 8) {
        *value = static_cast<T>(zero_extend_le(bytes, logical_width));
    } else {
        *value = static_cast<T>(zero_extend_le128(bytes, logical_width));
    }
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_field(int16_t* value) {
    return read_signed_integer(value, 2, wire::WireType::kInt16);
}

turbo::Status WireDeserializer::read_field(uint16_t* value) {
    return read_unsigned_integer(value, 2, wire::WireType::kUint16);
}

turbo::Status WireDeserializer::read_field(int32_t* value) {
    return read_signed_integer(value, 4, wire::WireType::kInt32);
}

turbo::Status WireDeserializer::read_field(uint32_t* value) {
    return read_unsigned_integer(value, 4, wire::WireType::kUint32);
}

turbo::Status WireDeserializer::read_field(int64_t* value) {
    return read_signed_integer(value, 8, wire::WireType::kInt64);
}

turbo::Status WireDeserializer::read_field(uint64_t* value) {
    return read_unsigned_integer(value, 8, wire::WireType::kUint64);
}

turbo::Status WireDeserializer::read_field(__int128* value) {
    return read_signed_integer(value, 16, wire::WireType::kInt128);
}

turbo::Status WireDeserializer::read_field(unsigned __int128* value) {
    return read_unsigned_integer(value, 16, wire::WireType::kUint128);
}

turbo::Status WireDeserializer::read_field(float* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire float output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(wire::WireType::kFloat32);
        if (!status.ok()) {
            return status;
        }
        if (pending_tag_.inline_flag || pending_tag_.varint) {
            return turbo::invalid_argument_error("wire float32 must be fixed");
        }
        tagged_pending_ = false;
    }
    uint32_t bits = 0;
    turbo::Status status = read_le_u32(&bits);
    if (!status.ok()) {
        return status;
    }
    static_assert(sizeof(float) == 4, "float must be 4 bytes");
    std::memcpy(value, &bits, sizeof(bits));
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_field(double* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire double output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(wire::WireType::kFloat64);
        if (!status.ok()) {
            return status;
        }
        if (pending_tag_.inline_flag || pending_tag_.varint) {
            return turbo::invalid_argument_error("wire float64 must be fixed");
        }
        tagged_pending_ = false;
    }
    uint64_t bits = 0;
    turbo::Status status = read_le_u64(&bits);
    if (!status.ok()) {
        return status;
    }
    static_assert(sizeof(double) == 8, "double must be 8 bytes");
    std::memcpy(value, &bits, sizeof(bits));
    return turbo::ok_status();
}

turbo::Status WireDeserializer::read_field(std::string* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire string output is missing");
    }
    if (tagged_pending_) {
        turbo::Status status = expect_type(wire::WireType::kString);
        if (!status.ok()) {
            // bytes also length-delimited; allow kBytes if present.
            if (pending_tag_.type != wire::WireType::kBytes) {
                return status;
            }
        }
    }
    uint32_t body_len = 0;
    turbo::Status status = consume_length_delimited_body(&body_len);
    if (!status.ok()) {
        return status;
    }
    return read_bytes(value, body_len);
}

turbo::Status WireDeserializer::read_field(Message* value) {
    if (value == nullptr) {
        return turbo::invalid_argument_error("wire nested message is missing");
    }
    if (tagged_pending_) {
        const wire::WirePlan plan = wire::wire_plan_for_type(value->get_schema());
        if (plan.ok()) {
            turbo::Status status = expect_type(plan.type);
            if (!status.ok()) {
                return status;
            }
        }
    }
    uint32_t body_len = 0;
    turbo::Status status = consume_length_delimited_body(&body_len);
    if (!status.ok()) {
        return status;
    }
    status = enter_length_delimited_child(body_len);
    if (!status.ok()) {
        return status;
    }
    status = read(value);
    leave_length_delimited_child();
    return status;
}

}  // namespace shark
