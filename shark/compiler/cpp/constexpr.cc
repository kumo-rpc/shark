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

#include <shark/compiler/cpp/constexpr.h>
#include <shark/compiler/cpp/keyword.h>
#include <shark/common/clog.h>
#include <shark/schema/constrain.h>
#include <shark/schema/schema_defines.h>
#include <shark/schema/uri.h>

#include <map>
#include <string>

#include <turbo/strings/str_replace.h>

namespace shark::compiler::cpp {
namespace {

bool primitive_const(const SchemaField* field) {
    if (field == nullptr) {
        return false;
    }
    return type_is_primitive(field->type());
}

std::string cpp_type_name(const SchemaType* type) {
    if (type == nullptr) {
        return {};
    }
    for (uint32_t i = 0; i < type->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = type->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != kTypeKey) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value == nullptr || value->kind() != SchemaConstValue::Kind::STRING) {
            continue;
        }
        return value->string_value();
    }
    return {};
}

std::string escape_cpp_string(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '\\' || c == '"') {
            out.push_back('\\');
        }
        out.push_back(c);
    }
    return out;
}

std::string escape_printer(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '$') {
            out.append("$$");
        } else {
            out.push_back(c);
        }
    }
    return out;
}

bool atomic_integer(const SchemaType* type) {
    if (!type_is_integer(type)) {
        return false;
    }
    const PhysicalType phy = type->phy_type();
    return phy != PhysicalType::INT128 && phy != PhysicalType::UINT128;
}

void report_constexpr(bool report, const std::string& where, const char* tail) {
    if (report) {
        shark::common::report_error(where + tail);
    }
}

bool constexpr_elsewhere(const SchemaField* field) {
    return field != nullptr && field->type() != nullptr && (type_is_primitive(field->type()) || type_is_constexpr(field->type()));
}

const SchemaStruct* user_struct(const SchemaType* type) {
    if (type == nullptr || type_is_list(type) || type_is_set(type) || type_is_map(type)) {
        return nullptr;
    }
    const SchemaStruct* item = type->as_struct();
    if (item == nullptr || item->is_union()) {
        return nullptr;
    }
    return item;
}

std::string scalar_literal(const SchemaConstValue* value, const std::string& type) {
    switch (value->kind()) {
        case SchemaConstValue::Kind::BOOL:
            return value->bool_value() ? "true" : "false";
        case SchemaConstValue::Kind::INT:
            return std::to_string(value->int_value());
        case SchemaConstValue::Kind::FLOAT:
            return std::to_string(value->float_value());
        case SchemaConstValue::Kind::STRING:
            return "\"" + escape_cpp_string(value->string_value()) + "\"";
        case SchemaConstValue::Kind::IDENTIFIER:
            if (value->identifier_enum() == nullptr || value->identifier_enumerator() == nullptr) {
                return {};
            }
            if (value->identifier_enum()->is_class()) {
                return type + "::" + value->identifier_enumerator()->name();
            }
            return value->identifier_enumerator()->name();
        default:
            return {};
    }
}

std::string struct_initializer(const SchemaStruct* item, const SchemaConstValue* value, const std::string& where, bool report);
std::string value_text(const SchemaTypeName* written, const SchemaType* type, const SchemaConstValue* value, const SchemaField* field, const std::string& where, bool report);

bool ordered_key(const SchemaType* type) {
    if (type == nullptr || type_is_list(type) || type_is_set(type) || type_is_map(type) || user_struct(type) != nullptr) {
        return false;
    }
    const SchemaStruct* item = type->as_struct();
    if (item != nullptr && item->is_union()) {
        return false;
    }
    return type_is_primitive(type) || type_is_constexpr(type);
}

std::string value_text(const SchemaTypeName* written, const SchemaType* type, const SchemaConstValue* value, const SchemaField* field, const std::string& where, bool report) {
    if (value == nullptr || type == nullptr) {
        report_constexpr(report, where, " constexpr value is missing");
        return {};
    }
    const std::string spelled = spell_type(written, type, field);
    if (spelled.empty()) {
        report_constexpr(report, where, " constexpr value is missing");
        return {};
    }
    const SchemaStruct* nested = user_struct(type);
    if (nested != nullptr) {
        if (value->kind() != SchemaConstValue::Kind::STRUCT && value->kind() != SchemaConstValue::Kind::MAP) {
            report_constexpr(report, where, " constexpr value is missing");
            return {};
        }
        const std::string body = struct_initializer(nested, value, where, report);
        if (body.empty()) {
            return {};
        }
        return spelled + body;
    }
    if (type_is_list(type) || type_is_set(type)) {
        if (value->kind() != SchemaConstValue::Kind::LIST) {
            report_constexpr(report, where, " constexpr value is not supported");
            return {};
        }
        const SchemaTypeName* element_name = written == nullptr ? nullptr : written->argument_size() == 0 ? nullptr : written->argument(0);
        const SchemaType* element_type = element_name == nullptr ? nullptr : element_name->type();
        if (type_is_set(type) && !ordered_key(element_type)) {
            report_constexpr(report, where, " constexpr value is not supported");
            return {};
        }
        std::string body;
        for (uint32_t i = 0; i < value->element_size(); ++i) {
            const std::string element = value_text(element_name, element_type, value->element(i), nullptr, where, report);
            if (element.empty()) {
                return {};
            }
            if (!body.empty()) {
                body.append(", ");
            }
            body.append(element);
        }
        return spelled + "{" + body + "}";
    }
    if (type_is_map(type)) {
        if (value->kind() != SchemaConstValue::Kind::MAP) {
            report_constexpr(report, where, " constexpr value is not supported");
            return {};
        }
        const SchemaTypeName* key_name = written == nullptr || written->argument_size() < 2 ? nullptr : written->argument(0);
        const SchemaTypeName* mapped_name = key_name == nullptr ? nullptr : written->argument(1);
        const SchemaType* key_type = key_name == nullptr ? nullptr : key_name->type();
        const SchemaType* mapped_type = mapped_name == nullptr ? nullptr : mapped_name->type();
        if (!ordered_key(key_type)) {
            report_constexpr(report, where, " constexpr value is not supported");
            return {};
        }
        std::string body;
        for (uint32_t i = 0; i < value->entry_size(); ++i) {
            const std::string key = value_text(key_name, key_type, value->entry_key(i), nullptr, where, report);
            const std::string mapped = value_text(mapped_name, mapped_type, value->entry_value(i), nullptr, where, report);
            if (key.empty() || mapped.empty()) {
                return {};
            }
            if (!body.empty()) {
                body.append(", ");
            }
            body.append("{");
            body.append(key);
            body.append(", ");
            body.append(mapped);
            body.append("}");
        }
        return spelled + "{" + body + "}";
    }
    if (type->as_struct() != nullptr) {
        report_constexpr(report, where, " constexpr value is not supported");
        return {};
    }
    const std::string literal = scalar_literal(value, spelled);
    if (literal.empty()) {
        report_constexpr(report, where, " constexpr value is not supported");
        return {};
    }
    return spelled + "{" + literal + "}";
}

std::string member_initializer(const SchemaField* field, const SchemaConstValue* value, const std::string& where, bool report) {
    const SchemaType* type_info = field->type();
    if (field->label() == FieldLabel::ATOMIC && !atomic_integer(type_info)) {
        report_constexpr(report, where, " constexpr value is not supported");
        return {};
    }
    return value_text(field->type_name(), type_info, value, field, where, report);
}

const SchemaField* named_field(const SchemaStruct* item, const SchemaConstValue* key) {
    if (item == nullptr || key == nullptr || key->kind() != SchemaConstValue::Kind::IDENTIFIER) {
        return nullptr;
    }
    const std::string& name = key->identifier_name();
    for (uint32_t i = 0; i < item->field_size(); ++i) {
        const SchemaField* field = item->field(i);
        if (field != nullptr && field->name() == name) {
            return field;
        }
    }
    return nullptr;
}

std::string struct_initializer(const SchemaStruct* item, const SchemaConstValue* value, const std::string& where, bool report) {
    std::map<const SchemaField*, const SchemaConstValue*> given;
    if (value->kind() == SchemaConstValue::Kind::STRUCT) {
        for (uint32_t i = 0; i < value->field_size(); ++i) {
            const SchemaField* field = value->field(i);
            const SchemaConstValue* field_value = value->field_value(i);
            if (field == nullptr || field_value == nullptr || field->label() == FieldLabel::CONSTEXPR) {
                report_constexpr(report, where, " constexpr value is not supported");
                return {};
            }
            given.emplace(field, field_value);
        }
    } else if (value->kind() == SchemaConstValue::Kind::MAP) {
        for (uint32_t i = 0; i < value->entry_size(); ++i) {
            const SchemaField* field = named_field(item, value->entry_key(i));
            const SchemaConstValue* field_value = value->entry_value(i);
            if (field == nullptr || field_value == nullptr || field->label() == FieldLabel::CONSTEXPR) {
                report_constexpr(report, where, " constexpr value is not supported");
                return {};
            }
            if (!given.emplace(field, field_value).second) {
                report_constexpr(report, where, " constexpr value is not supported");
                return {};
            }
        }
    } else {
        report_constexpr(report, where, " constexpr value is missing");
        return {};
    }
    std::string body;
    for (uint32_t i = 0; i < item->field_size(); ++i) {
        const SchemaField* field = item->field(i);
        if (field == nullptr || field->label() == FieldLabel::CONSTEXPR) {
            continue;
        }
        if (!can_be_member(field->name())) {
            report_constexpr(report, field->full_name(), " field name is not a C++ member name");
            return {};
        }
        std::string piece = field->label() == FieldLabel::ATOMIC ? "{}" : "std::nullopt";
        if (field->label() == FieldLabel::ATOMIC && !atomic_integer(field->type())) {
            report_constexpr(report, where, " constexpr value is not supported");
            return {};
        }
        const auto found = given.find(field);
        if (found != given.end()) {
            piece = member_initializer(field, found->second, where, report);
            if (piece.empty()) {
                return {};
            }
            given.erase(found);
        }
        if (!body.empty()) {
            body.append(", ");
        }
        body.append(piece);
    }
    if (!given.empty()) {
        report_constexpr(report, where, " constexpr value is not supported");
        return {};
    }
    return "{" + body + "}";
}

std::string const_literal(const SchemaConstValue* value) {
    if (value == nullptr) {
        return {};
    }
    switch (value->kind()) {
        case SchemaConstValue::Kind::BOOL:
            return value->bool_value() ? "true" : "false";
        case SchemaConstValue::Kind::INT:
            return std::to_string(value->int_value());
        case SchemaConstValue::Kind::FLOAT:
            return std::to_string(value->float_value());
        case SchemaConstValue::Kind::STRING:
            return "\"" + escape_cpp_string(value->string_value()) + "\"";
        default:
            return {};
    }
}

std::string struct_constexpr_text(const SchemaField* field, bool report, std::string* type_name) {
    if (constexpr_elsewhere(field)) {
        return {};
    }
    if (field == nullptr || field->type() == nullptr) {
        report_constexpr(report, field == nullptr ? std::string{} : field->full_name(), " constexpr value is missing");
        return {};
    }
    const SchemaConstValue* value = field->default_value();
    if (value == nullptr) {
        report_constexpr(report, field->full_name(), " constexpr value is missing");
        return {};
    }
    if (!can_be_member(field->name())) {
        report_constexpr(report, field->full_name(), " field name is not a C++ member name");
        return {};
    }
    const SchemaStruct* item = user_struct(field->type());
    std::string init;
    if (item != nullptr) {
        init = struct_initializer(item, value, field->full_name(), report);
    } else if (type_is_list(field->type()) || type_is_set(field->type()) || type_is_map(field->type())) {
        init = value_text(field->type_name(), field->type(), value, field, field->full_name(), report);
    } else {
        report_constexpr(report, field->full_name(), " constexpr value is not supported");
        return {};
    }
    if (init.empty()) {
        return {};
    }
    const std::string spelled = spell_type(field->type_name(), field->type(), field);
    if (spelled.empty()) {
        report_constexpr(report, field->full_name(), " constexpr value is missing");
        return {};
    }
    if (type_name != nullptr) {
        *type_name = spelled;
    }
    return init;
}

std::string member_constexpr_text(const SchemaField* field, bool report, std::string* type_name) {
    if (field == nullptr || field->type() == nullptr || type_is_constexpr(field->type())) {
        return {};
    }
    const SchemaConstValue* value = field->default_value();
    if (value == nullptr) {
        report_constexpr(report, field->full_name(), " constexpr value is missing");
        return {};
    }
    if (!can_be_member(field->name())) {
        report_constexpr(report, field->full_name(), " field name is not a C++ member name");
        return {};
    }
    const SchemaStruct* item = user_struct(field->type());
    std::string init;
    if (item != nullptr) {
        init = struct_initializer(item, value, field->full_name(), report);
    } else if (type_is_string(field->type()) || type_is_list(field->type()) || type_is_set(field->type()) || type_is_map(field->type())) {
        init = value_text(field->type_name(), field->type(), value, field, field->full_name(), report);
    } else {
        report_constexpr(report, field->full_name(), " constexpr value is not supported");
        return {};
    }
    if (init.empty()) {
        return {};
    }
    const std::string spelled = spell_type(field->type_name(), field->type(), field);
    if (spelled.empty()) {
        report_constexpr(report, field->full_name(), " constexpr value is missing");
        return {};
    }
    if (type_name != nullptr) {
        *type_name = spelled;
    }
    return init;
}

}  // namespace

void ConstexprGenerator::generate_primitive_constexpr_declare(io::Printer& printer) {
    const SchemaField* field = _field;
    if (!primitive_const(field)) {
        return;
    }
    const std::string type_name = cpp_type_name(field->type());
    const std::string literal = const_literal(field->default_value());
    if (type_name.empty() || literal.empty()) {
        shark::common::report_error(field->full_name() + " constexpr value is missing");
        return;
    }
    std::map<std::string, std::string> vars;
    vars["type"] = type_name;
    vars["name"] = field->name();
    vars["value"] = literal;
    if (type_is_constexpr(field->type())) {
        printer.print(vars, "static constexpr $type$ $name$ = $value$;\n");
        return;
    }
    printer.print(vars, "extern const $type$ $name$;\n");
}

void ConstexprGenerator::generate_primitive_constexpr_define(io::Printer& printer) {
    const SchemaField* field = _field;
    if (!primitive_const(field) || type_is_constexpr(field->type())) {
        return;
    }
    const std::string type_name = cpp_type_name(field->type());
    const std::string literal = const_literal(field->default_value());
    if (type_name.empty() || literal.empty()) {
        shark::common::report_error(field->full_name() + " constexpr value is missing");
        return;
    }
    std::map<std::string, std::string> vars;
    vars["type"] = type_name;
    vars["name"] = field->name();
    vars["value"] = literal;
    printer.print(vars, "const $type$ $name$ = $value$;\n");
}

void ConstexprGenerator::generate_enum_constexpr_declare(io::Printer& printer) {
    const SchemaField* field = _field;
    if (field == nullptr || field->type() == nullptr || type_is_primitive(field->type()) || !type_is_constexpr(field->type())) {
        return;
    }
    const SchemaConstValue* value = field->default_value();
    if (value == nullptr || value->kind() != SchemaConstValue::Kind::IDENTIFIER || value->identifier_enumerator() == nullptr || value->identifier_enum() == nullptr) {
        shark::common::report_error(field->full_name() + " constexpr value is missing");
        return;
    }
    const std::string type_name = turbo::StrReplaceAll(field->type()->full_name_without_package(), {{".", "::"}});
    if (type_name.empty()) {
        shark::common::report_error(field->full_name() + " constexpr value is missing");
        return;
    }
    std::string literal = value->identifier_enumerator()->name();
    if (value->identifier_enum()->is_class()) {
        literal = type_name + "::" + literal;
    }
    std::map<std::string, std::string> vars;
    vars["type"] = type_name;
    vars["name"] = field->name();
    vars["value"] = literal;
    printer.print(vars, "static constexpr $type$ $name$ = $value$;\n");
}

void ConstexprGenerator::generate_enum_constexpr_define(io::Printer&) {}

void ConstexprGenerator::generate_struct_constexpr_declare(io::Printer& printer) {
    std::string type_name;
    if (struct_constexpr_text(_field, true, &type_name).empty()) {
        return;
    }
    std::map<std::string, std::string> vars;
    vars["type"] = escape_printer(type_name);
    vars["name"] = _field->name();
    printer.print(vars, "extern const $type$ $name$;\n");
}

void ConstexprGenerator::generate_struct_constexpr_define(io::Printer& printer) {
    std::string type_name;
    const std::string init = struct_constexpr_text(_field, false, &type_name);
    if (init.empty()) {
        return;
    }
    std::map<std::string, std::string> vars;
    vars["type"] = escape_printer(type_name);
    vars["name"] = _field->name();
    vars["value"] = escape_printer(init);
    printer.print(vars, "const $type$ $name$ = $value$;\n");
}

bool ConstexprGenerator::member_constexpr(bool report, std::string* type_name, std::string* init) const {
    const std::string body = member_constexpr_text(_field, report, type_name);
    if (body.empty()) {
        return false;
    }
    if (init != nullptr) {
        *init = body;
    }
    return true;
}

}  // namespace shark::compiler::cpp
