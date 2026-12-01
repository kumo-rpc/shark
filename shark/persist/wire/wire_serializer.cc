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

#include <shark/persist/wire/wire_serializer.h>

#include <shark/message.h>
#include <shark/persist/wire/wire_decide.h>
#include <shark/schema/schema_pool_api.h>

#include <cstring>
#include <limits>
#include <utility>

namespace shark {
namespace {

void store_le16(uint8_t* dest, uint16_t value) {
    dest[0] = static_cast<uint8_t>(value);
    dest[1] = static_cast<uint8_t>(value >> 8);
}

void store_le32(uint8_t* dest, uint32_t value) {
    dest[0] = static_cast<uint8_t>(value);
    dest[1] = static_cast<uint8_t>(value >> 8);
    dest[2] = static_cast<uint8_t>(value >> 16);
    dest[3] = static_cast<uint8_t>(value >> 24);
}

void store_le64(uint8_t* dest, uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        dest[i] = static_cast<uint8_t>(value >> (8 * i));
    }
}

void store_i128(uint8_t* dest, unsigned __int128 value) {
    for (int i = 0; i < 16; ++i) {
        dest[i] = static_cast<uint8_t>(value >> (8 * i));
    }
}

}  // namespace

WireSerializer::WireSerializer(io::CodedOutputStream* output)
    : output_(output) {}

turbo::Result<uint64_t> WireSerializer::measure(const Message* message) {
    if (message == nullptr) {
        return turbo::invalid_argument_error("wire measure message is missing");
    }
    return measure_body(*message);
}

turbo::Result<uint64_t> WireSerializer::measure_body(const Message& message) {
    uint64_t size = 0;
    uint64_t* previous_sink = size_sink_;
    size_sink_ = &size;
    const turbo::Status status = const_cast<Message&>(message).serialize(this);
    size_sink_ = previous_sink;
    if (!status.ok()) {
        return status;
    }
    return size;
}

turbo::Status WireSerializer::emit_raw(const void* data, size_t size) {
    if (measuring()) {
        *size_sink_ += size;
        return turbo::ok_status();
    }
    if (output_ == nullptr) {
        return turbo::failed_precondition_error("wire output is missing");
    }
    if (size > static_cast<size_t>(std::numeric_limits<int>::max())) {
        return turbo::invalid_argument_error("wire payload too large");
    }
    output_->write_raw(data, static_cast<int>(size));
    if (output_->had_error()) {
        return turbo::internal_error("wire write failed");
    }
    return turbo::ok_status();
}

turbo::Status WireSerializer::emit_u32(uint32_t value) {
    uint8_t bytes[4];
    store_le32(bytes, value);
    return emit_raw(bytes, 4);
}

turbo::Status WireSerializer::emit_u64(uint64_t value) {
    uint8_t bytes[8];
    store_le64(bytes, value);
    return emit_raw(bytes, 8);
}

turbo::Status WireSerializer::emit_tag(const wire::WireTag& tag) {
    return emit_u32(tag.pack());
}

turbo::Status WireSerializer::begin_message(const TypeInfo* info) {
    if (info == nullptr) {
        return turbo::invalid_argument_error("wire message type is missing");
    }
    stack_.push_back(Frame{info, 0, false, {}});
    return turbo::ok_status();
}

turbo::Status WireSerializer::end_message() {
    if (stack_.empty()) {
        return turbo::failed_precondition_error("wire end_message without begin_message");
    }
    stack_.pop_back();
    return turbo::ok_status();
}

turbo::Status WireSerializer::begin_field(uint16_t id) {
    if (stack_.empty()) {
        return turbo::failed_precondition_error("wire field outside a message");
    }
    Frame& frame = stack_.back();
    const SchemaType* type = SchemaType::from(frame.info);
    const SchemaStruct* structured = type == nullptr ? nullptr : type->as_struct();
    if (structured == nullptr || structured->is_type()) {
        return turbo::failed_precondition_error("wire field message is not a struct");
    }
    const SchemaField* field = nullptr;
    for (uint32_t i = 0; i < structured->field_size(); ++i) {
        const SchemaField* item = structured->field(i);
        if (item != nullptr && item->id() == id) {
            field = item;
            break;
        }
    }
    if (field == nullptr) {
        return turbo::invalid_argument_error("wire field is missing");
    }
    if (field->type() == nullptr) {
        return turbo::failed_precondition_error("wire field type is unbound");
    }
    wire::WirePlan plan = wire::wire_plan_for_schema_type(field->type());
    if (!plan.ok()) {
        return turbo::invalid_argument_error("wire field type is unsupported");
    }
    frame.field_id = id;
    frame.in_field = true;
    frame.field_plan = plan;
    return turbo::ok_status();
}

turbo::Status WireSerializer::end_field() {
    if (stack_.empty() || !stack_.back().in_field) {
        return turbo::failed_precondition_error("wire end_field without begin_field");
    }
    stack_.back().in_field = false;
    return turbo::ok_status();
}

turbo::Status WireSerializer::write_inline_field(wire::WireType type, uint8_t value) {
    if (!stack_.empty() && stack_.back().in_field) {
        if (!stack_.back().field_plan.ok()) {
            return turbo::failed_precondition_error("wire field type is unbound");
        }
        return emit_tag(wire::WireTag::make_inline(stack_.back().field_id,
                                                    stack_.back().field_plan.type, value));
    }
    (void)type;
    return emit_raw(&value, 1);
}

turbo::Status WireSerializer::write_fixed_field(wire::WireType type, const void* data, size_t size) {
    if (!stack_.empty() && stack_.back().in_field) {
        if (!stack_.back().field_plan.ok()) {
            return turbo::failed_precondition_error("wire field type is unbound");
        }
        turbo::Status status = emit_tag(
            wire::WireTag::make_payload(stack_.back().field_id, stack_.back().field_plan.type));
        if (!status.ok()) {
            return status;
        }
    }
    (void)type;
    return emit_raw(data, size);
}

turbo::Status WireSerializer::write_integer_field(wire::WireType logical_type,
                                                  const wire::IntegerEncodeDecision& decision,
                                                  const void* fixed_bytes) {
    if (!stack_.empty() && stack_.back().in_field) {
        if (!stack_.back().field_plan.ok()) {
            return turbo::failed_precondition_error("wire field type is unbound");
        }
        const wire::WireType tag_type = stack_.back().field_plan.type;
        if (decision.kind == wire::IntegerEncodeKind::kInline) {
            return emit_tag(
                wire::WireTag::make_inline(stack_.back().field_id, tag_type, decision.inline_value));
        }
        if (decision.kind == wire::IntegerEncodeKind::kWidth) {
            turbo::Status status = emit_tag(wire::WireTag::make_width(
                stack_.back().field_id, tag_type, decision.inline_value));
            if (!status.ok()) {
                return status;
            }
            return emit_raw(fixed_bytes, decision.payload_size);
        }
        turbo::Status status =
            emit_tag(wire::WireTag::make_payload(stack_.back().field_id, tag_type));
        if (!status.ok()) {
            return status;
        }
        return emit_raw(fixed_bytes, decision.payload_size);
    }
    if (decision.kind == wire::IntegerEncodeKind::kInline) {
        return emit_raw(&decision.inline_value, 1);
    }
    (void)logical_type;
    // Untagged element: always full logical LE bytes (no V=1 on elements yet).
    return emit_raw(fixed_bytes, decision.logical_width);
}

turbo::Status WireSerializer::write_length_delimited_bytes(wire::WireType type,
                                                           std::string_view data) {
    if (data.size() > std::numeric_limits<uint32_t>::max()) {
        return turbo::invalid_argument_error("wire length-delimited value too large");
    }
    const wire::LengthEncodeDecision decision = wire::decide_length_delimited(data.size());
    if (!stack_.empty() && stack_.back().in_field) {
        if (!stack_.back().field_plan.ok()) {
            return turbo::failed_precondition_error("wire field type is unbound");
        }
        const wire::WireType tag_type = stack_.back().field_plan.type;
        if (decision.kind == wire::LengthEncodeKind::kInlineLength) {
            turbo::Status status = emit_tag(wire::WireTag::make_inline(
                stack_.back().field_id, tag_type, static_cast<uint8_t>(decision.body_len)));
            if (!status.ok()) {
                return status;
            }
            return emit_raw(data.data(), data.size());
        }
        turbo::Status status = emit_tag(wire::WireTag::make_payload(stack_.back().field_id, tag_type));
        if (!status.ok()) {
            return status;
        }
        status = emit_u32(static_cast<uint32_t>(data.size()));
        if (!status.ok()) {
            return status;
        }
        return emit_raw(data.data(), data.size());
    }
    (void)type;
    // Untagged element: always u32 + body in this stage.
    turbo::Status status = emit_u32(static_cast<uint32_t>(data.size()));
    if (!status.ok()) {
        return status;
    }
    return emit_raw(data.data(), data.size());
}

turbo::Status WireSerializer::write_field(bool value) {
    return write_inline_field(wire::WireType::kBool, value ? 1 : 0);
}

turbo::Status WireSerializer::write_field(int8_t value) {
    return write_inline_field(wire::WireType::kInt8, static_cast<uint8_t>(value));
}

turbo::Status WireSerializer::write_field(uint8_t value) {
    return write_inline_field(wire::WireType::kUint8, value);
}

turbo::Status WireSerializer::write_field(int16_t value) {
    const wire::IntegerEncodeDecision decision =
        wire::decide_signed_integer(value, /*fixed_width=*/2);
    uint8_t bytes[2];
    store_le16(bytes, static_cast<uint16_t>(value));
    return write_integer_field(wire::WireType::kInt16, decision, bytes);
}

turbo::Status WireSerializer::write_field(uint16_t value) {
    const wire::IntegerEncodeDecision decision =
        wire::decide_unsigned_integer(value, /*fixed_width=*/2);
    uint8_t bytes[2];
    store_le16(bytes, value);
    return write_integer_field(wire::WireType::kUint16, decision, bytes);
}

turbo::Status WireSerializer::write_field(int32_t value) {
    const wire::IntegerEncodeDecision decision =
        wire::decide_signed_integer(value, /*fixed_width=*/4);
    uint8_t bytes[4];
    store_le32(bytes, static_cast<uint32_t>(value));
    return write_integer_field(wire::WireType::kInt32, decision, bytes);
}

turbo::Status WireSerializer::write_field(uint32_t value) {
    const wire::IntegerEncodeDecision decision =
        wire::decide_unsigned_integer(value, /*fixed_width=*/4);
    uint8_t bytes[4];
    store_le32(bytes, value);
    return write_integer_field(wire::WireType::kUint32, decision, bytes);
}

turbo::Status WireSerializer::write_field(int64_t value) {
    const wire::IntegerEncodeDecision decision =
        wire::decide_signed_integer(value, /*fixed_width=*/8);
    uint8_t bytes[8];
    store_le64(bytes, static_cast<uint64_t>(value));
    return write_integer_field(wire::WireType::kInt64, decision, bytes);
}

turbo::Status WireSerializer::write_field(uint64_t value) {
    const wire::IntegerEncodeDecision decision =
        wire::decide_unsigned_integer(value, /*fixed_width=*/8);
    uint8_t bytes[8];
    store_le64(bytes, value);
    return write_integer_field(wire::WireType::kUint64, decision, bytes);
}

turbo::Status WireSerializer::write_field(__int128 value) {
    const wire::IntegerEncodeDecision decision = wire::decide_signed128(value);
    uint8_t bytes[16];
    store_i128(bytes, static_cast<unsigned __int128>(value));
    return write_integer_field(wire::WireType::kInt128, decision, bytes);
}

turbo::Status WireSerializer::write_field(unsigned __int128 value) {
    const wire::IntegerEncodeDecision decision = wire::decide_unsigned128(value);
    uint8_t bytes[16];
    store_i128(bytes, value);
    return write_integer_field(wire::WireType::kUint128, decision, bytes);
}

turbo::Status WireSerializer::write_field(float value) {
    uint32_t bits = 0;
    static_assert(sizeof(float) == 4, "float must be 4 bytes");
    std::memcpy(&bits, &value, sizeof(bits));
    uint8_t bytes[4];
    store_le32(bytes, bits);
    return write_fixed_field(wire::WireType::kFloat32, bytes, 4);
}

turbo::Status WireSerializer::write_field(double value) {
    uint64_t bits = 0;
    static_assert(sizeof(double) == 8, "double must be 8 bytes");
    std::memcpy(&bits, &value, sizeof(bits));
    uint8_t bytes[8];
    store_le64(bytes, bits);
    return write_fixed_field(wire::WireType::kFloat64, bytes, 8);
}

turbo::Status WireSerializer::write_field(std::string_view value) {
    return write_length_delimited_bytes(wire::WireType::kString, value);
}

turbo::Status WireSerializer::write_field(const Message& value) {
    const bool tagged = !stack_.empty() && stack_.back().in_field;
    if (tagged && !stack_.back().field_plan.ok()) {
        return turbo::failed_precondition_error("wire field type is unbound");
    }
    wire::WireType type = tagged ? stack_.back().field_plan.type : wire::WireType::kMessage;
    if (!tagged) {
        const wire::WirePlan plan = wire::wire_plan_for_type(value.get_schema());
        if (plan.ok()) {
            type = plan.type;
        }
    }

    const turbo::Result<uint64_t> body = measure_body(value);
    if (!body.ok()) {
        return body.status();
    }
    if (*body > std::numeric_limits<uint32_t>::max()) {
        return turbo::invalid_argument_error("wire nested message too large");
    }

    const wire::LengthEncodeDecision decision = wire::decide_length_delimited(*body);

    if (tagged) {
        if (decision.kind == wire::LengthEncodeKind::kInlineLength) {
            turbo::Status status = emit_tag(wire::WireTag::make_inline(
                stack_.back().field_id, type, static_cast<uint8_t>(decision.body_len)));
            if (!status.ok()) {
                return status;
            }
        } else {
            turbo::Status status = emit_tag(wire::WireTag::make_payload(stack_.back().field_id, type));
            if (!status.ok()) {
                return status;
            }
            status = emit_u32(static_cast<uint32_t>(*body));
            if (!status.ok()) {
                return status;
            }
        }
    } else {
        // Untagged element: always u32 + body.
        turbo::Status status = emit_u32(static_cast<uint32_t>(*body));
        if (!status.ok()) {
            return status;
        }
    }

    if (measuring()) {
        *size_sink_ += *body;
        return turbo::ok_status();
    }

    const bool previous_in_field = tagged;
    if (tagged) {
        stack_.back().in_field = false;
    }
    turbo::Status status = const_cast<Message&>(value).serialize(this);
    if (previous_in_field) {
        stack_.back().in_field = true;
    }
    return status;
}

turbo::Status WireSerializer::write_unknown_fields(const std::vector<Message::Entity>& fields) {
    for (const Message::Entity& field : fields) {
        if (field.value.empty()) {
            continue;
        }
        turbo::Status status = emit_raw(field.value.data(), field.value.size());
        if (!status.ok()) {
            return status;
        }
    }
    return turbo::ok_status();
}

}  // namespace shark
