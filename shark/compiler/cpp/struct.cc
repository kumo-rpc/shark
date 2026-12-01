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

#include <shark/common/clog.h>
#include <shark/compiler/cpp/constexpr.h>
#include <shark/compiler/cpp/keyword.h>
#include <shark/compiler/cpp/enum.h>
#include <shark/compiler/cpp/struct.h>
#include <shark/schema/constrain.h>
#include <shark/schema/uri.h>
#include <turbo/strings/str_replace.h>
#include <shark/schema/schema_defines.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

namespace shark::compiler::cpp {
namespace {

bool generic_chain(const SchemaStruct* item) {
    for (const SchemaStruct* current = item; current != nullptr; current = current->container()) {
        if (current->generic()) {
            return true;
        }
    }
    return false;
}

std::string alias_type_name(const SchemaType* type) {
    if (type == nullptr) {
        return {};
    }
    const SchemaStruct* defined = type->as_struct();
    if (defined != nullptr && defined->generic()) {
        return spell_type(defined->type_name(), type, nullptr);
    }
    return spell_type(nullptr, type, nullptr);
}

std::string field_type_name(const SchemaField* field) {
    return spell_type(field->type_name(), field->type(), field);
}

std::string escape_printer_text(const std::string& text) {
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

const SchemaType* unwrap_field_type(const SchemaType* type) {
    while (type != nullptr) {
        const SchemaTypeAlias* alias = type->as_alias();
        if (alias == nullptr) {
            return type;
        }
        type = alias->target();
    }
    return nullptr;
}

void emit_write_field(io::Printer& printer, const SchemaField* field, const std::string& access) {
    const SchemaType* type = unwrap_field_type(field == nullptr ? nullptr : field->type());
    std::map<std::string, std::string> vars;
    vars["access"] = escape_printer_text(access);
    if (type != nullptr && (type_is_list(type) || type_is_set(type) || type_is_map(type))) {
        vars["full_name"] = escape_printer_text(type->full_name());
        if (type_is_list(type)) {
            vars["proxy"] = "ListMessage";
        } else if (type_is_set(type)) {
            vars["proxy"] = "SetMessage";
        } else {
            vars["proxy"] = "MapMessage";
        }
        printer.print(vars,
            "{\n"
            "    const ::shark::TypeInfo* container_type = ::shark::generated_type_info(\"$full_name$\");\n"
            "    ::shark::$proxy$<std::decay_t<decltype($access$)>> container_proxy(container_type, &$access$);\n"
            "    status = serializer->write_field(container_proxy);\n"
            "}\n");
        return;
    }
    if (type != nullptr) {
        if (const SchemaStruct* structured = type->as_struct()) {
            if (!structured->is_type()) {
                printer.print(vars, "status = serializer->write_field($access$);\n");
                return;
            }
        }
        if (const SchemaEnum* enumeration = type->as_enum()) {
            const char* cast = "int32_t";
            switch (enumeration->underlying()) {
                case EnumBase::UnderlyingType::INT8:
                    cast = "int8_t";
                    break;
                case EnumBase::UnderlyingType::UINT8:
                    cast = "uint8_t";
                    break;
                case EnumBase::UnderlyingType::INT16:
                    cast = "int16_t";
                    break;
                case EnumBase::UnderlyingType::UINT16:
                    cast = "uint16_t";
                    break;
                case EnumBase::UnderlyingType::UINT32:
                    cast = "uint32_t";
                    break;
                case EnumBase::UnderlyingType::INT32:
                case EnumBase::UnderlyingType::NONE:
                    cast = "int32_t";
                    break;
            }
            vars["cast"] = cast;
            printer.print(vars, "status = serializer->write_field(static_cast<$cast$>($access$));\n");
            return;
        }
        switch (type->phy_type()) {
            case PhysicalType::BOOL:
            case PhysicalType::INT8:
            case PhysicalType::UINT8:
            case PhysicalType::INT16:
            case PhysicalType::UINT16:
            case PhysicalType::INT32:
            case PhysicalType::UINT32:
            case PhysicalType::INT64:
            case PhysicalType::UINT64:
            case PhysicalType::INT128:
            case PhysicalType::UINT128:
            case PhysicalType::FLOAT32:
            case PhysicalType::FLOAT64:
            case PhysicalType::STRING:
                printer.print(vars, "status = serializer->write_field($access$);\n");
                return;
            default:
                break;
        }
    }
    printer.print(vars, "status = serializer->write_field(&$access$);\n");
}

void emit_read_field(io::Printer& printer, const SchemaField* field, const std::string& access) {
    const SchemaType* type = unwrap_field_type(field == nullptr ? nullptr : field->type());
    std::map<std::string, std::string> vars;
    vars["access"] = escape_printer_text(access);
    if (type != nullptr && (type_is_list(type) || type_is_set(type) || type_is_map(type))) {
        vars["full_name"] = escape_printer_text(type->full_name());
        if (type_is_list(type)) {
            vars["proxy"] = "ListMessage";
        } else if (type_is_set(type)) {
            vars["proxy"] = "SetMessage";
        } else {
            vars["proxy"] = "MapMessage";
        }
        printer.print(vars,
            "{\n"
            "    const ::shark::TypeInfo* container_type = ::shark::generated_type_info(\"$full_name$\");\n"
            "    ::shark::$proxy$<std::decay_t<decltype($access$)>> container_proxy(container_type, &$access$);\n"
            "    return in->read_field(static_cast<::shark::Message*>(&container_proxy));\n"
            "}\n");
        return;
    }
    if (type != nullptr) {
        if (const SchemaStruct* structured = type->as_struct()) {
            if (!structured->is_type()) {
                printer.print(vars, "return in->read_field(static_cast<::shark::Message*>(&$access$));\n");
                return;
            }
        }
        if (const SchemaEnum* enumeration = type->as_enum()) {
            const char* cast = "int32_t";
            switch (enumeration->underlying()) {
                case EnumBase::UnderlyingType::INT8:
                    cast = "int8_t";
                    break;
                case EnumBase::UnderlyingType::UINT8:
                    cast = "uint8_t";
                    break;
                case EnumBase::UnderlyingType::INT16:
                    cast = "int16_t";
                    break;
                case EnumBase::UnderlyingType::UINT16:
                    cast = "uint16_t";
                    break;
                case EnumBase::UnderlyingType::UINT32:
                    cast = "uint32_t";
                    break;
                case EnumBase::UnderlyingType::INT32:
                case EnumBase::UnderlyingType::NONE:
                    cast = "int32_t";
                    break;
            }
            vars["cast"] = cast;
            vars["type"] = escape_printer_text(field_type_name(field));
            printer.print(vars,
                "{\n"
                "    $cast$ raw{};\n"
                "    turbo::Status status = in->read_field(&raw);\n"
                "    if (!status.ok()) {\n"
                "        return status;\n"
                "    }\n"
                "    $access$ = static_cast<$type$>(raw);\n"
                "    return turbo::ok_status();\n"
                "}\n");
            return;
        }
        switch (type->phy_type()) {
            case PhysicalType::BOOL:
            case PhysicalType::INT8:
            case PhysicalType::UINT8:
            case PhysicalType::INT16:
            case PhysicalType::UINT16:
            case PhysicalType::INT32:
            case PhysicalType::UINT32:
            case PhysicalType::INT64:
            case PhysicalType::UINT64:
            case PhysicalType::INT128:
            case PhysicalType::UINT128:
            case PhysicalType::FLOAT32:
            case PhysicalType::FLOAT64:
            case PhysicalType::STRING:
                printer.print(vars, "return in->read_field(&$access$);\n");
                return;
            default:
                break;
        }
    }
    printer.print(vars, "return in->read_field(static_cast<::shark::Message*>(&$access$));\n");
}

std::string field_default(const SchemaField* field, const std::string& type) {
    const SchemaConstValue* value = field->default_value();
    if (value == nullptr || value->kind() == SchemaConstValue::Kind::NONE) {
        return {};
    }
    switch (value->kind()) {
        case SchemaConstValue::Kind::BOOL:
            return value->bool_value() ? "true" : "false";
        case SchemaConstValue::Kind::INT:
            return std::to_string(value->int_value());
        case SchemaConstValue::Kind::FLOAT:
            return std::to_string(value->float_value());
        case SchemaConstValue::Kind::STRING: {
            std::string out = "\"";
            for (char c : value->string_value()) {
                if (c == '\\' || c == '"' || c == '$') {
                    out.push_back(c == '$' ? '$' : '\\');
                }
                out.push_back(c);
            }
            out.push_back('"');
            return out;
        }
        case SchemaConstValue::Kind::IDENTIFIER: {
            if (value->identifier_enum() == nullptr || value->identifier_enumerator() == nullptr) {
                shark::common::report_error(field->full_name() + " field default is missing");
                return {};
            }
            if (value->identifier_enum()->is_class()) {
                return type + "::" + value->identifier_enumerator()->name();
            }
            return value->identifier_enumerator()->name();
        }
        default:
            shark::common::report_error(field->full_name() + " field default is not supported");
            return {};
    }
}

void print_leading_comments(io::Printer& printer, const SchemaField* field) {
    for (uint32_t i = 0; i < field->leading_comment_size(); ++i) {
        const SchemaComment* comment = field->leading_comment(i);
        if (comment == nullptr) {
            continue;
        }
        for (uint32_t line = 0; line < comment->comment_size(); ++line) {
            std::map<std::string, std::string> vars;
            vars["text"] = escape_printer_text(comment->comment(line));
            printer.print(vars, "$text$\n");
        }
    }
}

std::string tailing_comment(const SchemaField* field) {
    const SchemaComment* comment = field->tailing_comment();
    if (comment == nullptr) {
        return {};
    }
    std::string tail;
    for (uint32_t line = 0; line < comment->comment_size(); ++line) {
        if (!tail.empty()) {
            tail.push_back(' ');
        }
        tail += escape_printer_text(comment->comment(line));
    }
    return tail;
}

std::vector<const SchemaField*> presence_fields(const SchemaStruct* item) {
    std::vector<const SchemaField*> fields;
    if (item == nullptr) {
        return fields;
    }
    for (uint32_t i = 0; i < item->field_size(); ++i) {
        const SchemaField* field = item->field(i);
        if (field == nullptr || field->name().empty() || field->label() == FieldLabel::CONSTEXPR) {
            continue;
        }
        if (!can_be_member(field->name()) || field_type_name(field).empty()) {
            continue;
        }
        fields.push_back(field);
    }
    return fields;
}

bool field_has_default(const SchemaField* field) {
    const SchemaConstValue* value = field == nullptr ? nullptr : field->default_value();
    if (value == nullptr || value->kind() == SchemaConstValue::Kind::NONE) {
        return false;
    }
    switch (value->kind()) {
        case SchemaConstValue::Kind::BOOL:
        case SchemaConstValue::Kind::INT:
        case SchemaConstValue::Kind::FLOAT:
        case SchemaConstValue::Kind::STRING:
            return true;
        case SchemaConstValue::Kind::IDENTIFIER:
            return value->identifier_enum() != nullptr && value->identifier_enumerator() != nullptr;
        default:
            return false;
    }
}

std::vector<const SchemaStruct*> order_nested(const SchemaStruct* item) {
    std::vector<const SchemaStruct*> structs;
    for (uint32_t i = 0; i < item->nested_type_size(); ++i) {
        const SchemaStruct* nested = item->nested_type(i);
        if (nested != nullptr) {
            structs.push_back(nested);
        }
    }
    const std::size_t count = structs.size();
    std::map<std::string, std::size_t> index;
    for (std::size_t i = 0; i < count; ++i) {
        index.emplace(structs[i]->full_name(), i);
    }
    std::vector<std::vector<std::size_t>> dependents(count);
    std::vector<uint32_t> indegree(count, 0);
    for (std::size_t i = 0; i < count; ++i) {
        std::set<std::size_t> seen;
        for (uint32_t field_index = 0; field_index < structs[i]->field_size(); ++field_index) {
            const SchemaField* field = structs[i]->field(field_index);
            if (field == nullptr || field->type() == nullptr) {
                continue;
            }
            auto found = index.find(field->type()->full_name());
            if (found == index.end() || found->second == i || !seen.insert(found->second).second) {
                continue;
            }
            dependents[found->second].push_back(i);
            indegree[i] += 1;
        }
    }
    std::vector<const SchemaStruct*> ordered;
    std::vector<bool> done(count, false);
    while (ordered.size() < count) {
        std::size_t next = count;
        for (std::size_t i = 0; i < count; ++i) {
            if (!done[i] && indegree[i] == 0) {
                next = i;
                break;
            }
        }
        if (next == count) {
            shark::common::report_error("struct field dependency cycle");
            return structs;
        }
        done[next] = true;
        ordered.push_back(structs[next]);
        for (std::size_t dependent : dependents[next]) {
            indegree[dependent] -= 1;
        }
    }
    return ordered;
}

}  // namespace

std::string template_params(const SchemaStruct* item);

    void StructGenerator::generate_fwd_declare(io::Printer& printer) {
        if (_struct->is_type() || _struct->container() != nullptr || _struct->generic()) {
            return;
        }
        const SchemaTypeName* type_name = _struct->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        printer.print(vars, "class $name$;\n");
    }

    void StructGenerator::generate_contained_fwd(io::Printer& printer) {
        if (_struct->is_type()) {
            return;
        }
        const SchemaTypeName* type_name = _struct->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        if (_struct->generic()) {
            const std::string params = template_params(_struct);
            if (params.empty()) {
                return;
            }
            vars["params"] = params;
            printer.print(vars, "template <$params$>\n");
        }
        printer.print(vars, "class $name$;\n");
    }

    void StructGenerator::generate_generic_fwd_declare(io::Printer& printer) {
        if (_struct->is_type() || _struct->container() != nullptr || !_struct->generic()) {
            return;
        }
        const SchemaTypeName* type_name = _struct->type_name();
        const std::string params = template_params(_struct);
        if (type_name == nullptr || type_name->name().empty() || params.empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["params"] = params;
        vars["name"] = type_name->name();
        printer.print(vars, "template <$params$>\n");
        printer.print(vars, "class $name$;\n");
    }

    void StructGenerator::generate_alias_declare(io::Printer& printer) {
        for (uint32_t i = 0; i < _struct->alias_size(); ++i) {
            const SchemaTypeAlias* alias = _struct->alias(i);
            if (alias == nullptr || alias->name().empty()) {
                continue;
            }
            const std::string type = alias_type_name(alias->target());
            if (type.empty()) {
                shark::common::report_error(alias->full_name() + " alias target is missing");
                continue;
            }
            std::map<std::string, std::string> vars;
            vars["name"] = alias->name();
            vars["type"] = type;
            printer.print(vars, alias->is_using() ? "using $name$ = $type$;\n" : "typedef $type$ $name$;\n");
        }
    }

bool brace_init(const SchemaType* type) {
    if (type == nullptr || type_is_list(type) || type_is_set(type) || type_is_map(type)) {
        return false;
    }
    const SchemaStruct* item = type->as_struct();
    return item != nullptr && !item->is_union();
}

std::string upper_name(std::string name) {
    for (char& c : name) {
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }
    return name;
}

std::vector<const SchemaField*> union_fields(const SchemaStruct* item) {
    std::vector<const SchemaField*> fields;
    if (item == nullptr) {
        return fields;
    }
    for (uint32_t i = 0; i < item->field_size(); ++i) {
        const SchemaField* field = item->field(i);
        if (field == nullptr || field->name().empty() || field->label() == FieldLabel::CONSTEXPR) {
            continue;
        }
        if (!can_be_member(field->name()) || field_type_name(field).empty()) {
            continue;
        }
        fields.push_back(field);
    }
    return fields;
}

std::string place_new(const SchemaField* field, const std::string& source) {
    const std::string type = field_type_name(field);
    const std::string name = field->name();
    if (brace_init(field->type())) {
        return "::new (static_cast<void*>(&_data." + name + ")) " + type + "{" + source + "}";
    }
    return "::new (static_cast<void*>(&_data." + name + ")) " + type + "(" + source + ")";
}

void emit_message_field_access(io::Printer& printer, const SchemaStruct* item, bool as_union) {
    const std::vector<const SchemaField*> fields = presence_fields(item);
    printer.print("void* value_ptr(uint16_t field_id) override {\n");
    printer.indent();
    printer.print("switch (field_id) {\n");
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        if (as_union) {
            printer.print(vars, "case $id$: return is_$name$() ? static_cast<void*>(&this->_data.$name$) : nullptr;\n");
        } else {
            printer.print(vars, "case $id$: return &this->$name$;\n");
        }
    }
    printer.print("default: return nullptr;\n");
    printer.print("}\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("void* value_ptr(std::string_view field_name) override {\n");
    printer.indent();
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        printer.print(vars, "if (field_name == \"$name$\") return value_ptr(static_cast<uint16_t>($id$));\n");
    }
    printer.print("return nullptr;\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("void* mark(uint16_t field_id, bool flag) override {\n");
    printer.indent();
    printer.print("switch (field_id) {\n");
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        if (as_union) {
            printer.print(vars, "case $id$: return is_$name$() ? static_cast<void*>(&this->_data.$name$) : nullptr;\n");
        } else {
            printer.print(vars, "case $id$: if (flag) mark_$name$(); else unmark_$name$(); return &this->$name$;\n");
        }
    }
    printer.print("default: return nullptr;\n");
    printer.print("}\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("void* mark(std::string_view field_name, bool flag) override {\n");
    printer.indent();
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        printer.print(vars, "if (field_name == \"$name$\") return mark(static_cast<uint16_t>($id$), flag);\n");
    }
    printer.print("return nullptr;\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("bool has_field(uint16_t field_id) const override {\n");
    printer.indent();
    printer.print("switch (field_id) {\n");
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        if (as_union) {
            printer.print(vars, "case $id$: return is_$name$();\n");
        } else {
            printer.print(vars, "case $id$: return has_$name$();\n");
        }
    }
    printer.print("default: return false;\n");
    printer.print("}\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("bool has_field(std::string_view field_name) const override {\n");
    printer.indent();
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        printer.print(vars, "if (field_name == \"$name$\") return has_field(static_cast<uint16_t>($id$));\n");
    }
    printer.print("return false;\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("turbo::Status serialize(::shark::Serializer* serializer) override {\n");
    printer.indent();
    printer.print("if (serializer == nullptr) {\n");
    printer.indent();
    printer.print("return turbo::ok_status();\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("turbo::Status status = serializer->begin_message(get_schema());\n");
    printer.print("if (!status.ok()) {\n");
    printer.indent();
    printer.print("return status;\n");
    printer.outdent();
    printer.print("}\n");
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        vars["name"] = escape_printer_text(field->name());
        if (as_union) {
            printer.print(vars, "if (is_$name$()) {\n");
            printer.indent();
            printer.print(vars, "status = serializer->begin_field($id$);\n");
            printer.print("if (!status.ok()) {\n");
            printer.indent();
            printer.print("return status;\n");
            printer.outdent();
            printer.print("}\n");
            emit_write_field(printer, field, "_data." + field->name());
            printer.print("if (!status.ok()) {\n");
            printer.indent();
            printer.print("return status;\n");
            printer.outdent();
            printer.print("}\n");
            printer.print("status = serializer->end_field();\n");
            printer.print("if (!status.ok()) {\n");
            printer.indent();
            printer.print("return status;\n");
            printer.outdent();
            printer.print("}\n");
            printer.outdent();
            printer.print("}\n");
        } else {
            printer.print(vars, "if (has_$name$()) {\n");
            printer.indent();
            printer.print(vars, "status = serializer->begin_field($id$);\n");
            printer.print("if (!status.ok()) {\n");
            printer.indent();
            printer.print("return status;\n");
            printer.outdent();
            printer.print("}\n");
            emit_write_field(printer, field, field->name());
            printer.print("if (!status.ok()) {\n");
            printer.indent();
            printer.print("return status;\n");
            printer.outdent();
            printer.print("}\n");
            printer.print("status = serializer->end_field();\n");
            printer.print("if (!status.ok()) {\n");
            printer.indent();
            printer.print("return status;\n");
            printer.outdent();
            printer.print("}\n");
            printer.outdent();
            printer.print("}\n");
        }
    }
    printer.print("status = serializer->write_unknown_fields(unknown_field);\n");
    printer.print("if (!status.ok()) {\n");
    printer.indent();
    printer.print("return status;\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("return serializer->end_message();\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("turbo::Status deserialize(::shark::Deserializer* deserializer) override {\n");
    printer.indent();
    printer.print("if (deserializer == nullptr) {\n");
    printer.indent();
    printer.print("return turbo::ok_status();\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("return deserializer->read(this);\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("turbo::Status deserialize_field(uint16_t field_id, ::shark::Deserializer* in) override {\n");
    printer.indent();
    printer.print("if (in == nullptr) {\n");
    printer.indent();
    printer.print("return turbo::ok_status();\n");
    printer.outdent();
    printer.print("}\n");
    printer.print("switch (field_id) {\n");
    for (const SchemaField* field : fields) {
        std::map<std::string, std::string> vars;
        vars["id"] = std::to_string(field->id());
        printer.print(vars, "case $id$:\n");
        printer.indent();
        if (as_union) {
            vars["name"] = escape_printer_text(field->name());
            vars["type"] = escape_printer_text(field_type_name(field));
            printer.print(vars, "set_$name$($type${});\n");
            emit_read_field(printer, field, "_data." + field->name());
        } else {
            emit_read_field(printer, field, field->name());
        }
        printer.outdent();
    }
    printer.print("default:\n");
    printer.indent();
    printer.print("return turbo::invalid_argument_error(\"deserialize_field id\");\n");
    printer.outdent();
    printer.print("}\n");
    printer.outdent();
    printer.print("}\n");
}

    void StructGenerator::generate_union(io::Printer& printer) {
        const SchemaTypeName* type_name = _struct->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return;
        }
        const std::vector<const SchemaField*> fields = union_fields(_struct);
        std::string params;
        if (_struct->generic()) {
            params = template_params(_struct);
            if (params.empty()) {
                return;
            }
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        vars["type"] = type_name->name() + "Type";
        printer.print(vars, "enum class $type$ : uint8_t {\n");
        printer.indent();
        printer.print("NONE = 0,\n");
        for (std::size_t i = 0; i < fields.size(); ++i) {
            vars["enumerator"] = upper_name(fields[i]->name());
            vars["value"] = std::to_string(i + 1);
            printer.print(vars, "$enumerator$ = $value$,\n");
        }
        printer.outdent();
        printer.print("};\n");
        if (!params.empty()) {
            vars["params"] = params;
            printer.print(vars, "template <$params$>\n");
        }
        if (params.empty() && !generic_chain(_struct)) {
            printer.print(vars, "class $name$ final : public ::shark::Message {\n");
        } else {
            printer.print(vars, "class $name$ final {\n");
        }
        printer.print("public:\n");
        printer.indent();
        if (params.empty() && !generic_chain(_struct)) {
            printer.print("static const ::shark::TypeInfo* schema();\n");
            printer.print("const ::shark::TypeInfo* get_schema() const override;\n");
            emit_message_field_access(printer, _struct, true);
        }
        printer.print(vars, "$name$() = default;\n");
        printer.print(vars, "$name$(const $name$& other) { copy_from(other); }\n");
        printer.print(vars, "$name$& operator=(const $name$& other) {\n");
        printer.indent();
        printer.print("if (this != &other) {\n");
        printer.indent();
        printer.print("clear();\n");
        printer.print("copy_from(other);\n");
        printer.outdent();
        printer.print("}\n");
        printer.print("return *this;\n");
        printer.outdent();
        printer.print("}\n");
        printer.print(vars, "$name$($name$&& other) noexcept { move_from(other); }\n");
        printer.print(vars, "$name$& operator=($name$&& other) noexcept {\n");
        printer.indent();
        printer.print("if (this != &other) {\n");
        printer.indent();
        printer.print("clear();\n");
        printer.print("move_from(other);\n");
        printer.outdent();
        printer.print("}\n");
        printer.print("return *this;\n");
        printer.outdent();
        printer.print("}\n");
        printer.print(vars, "~$name$() { clear(); }\n");
        for (const SchemaField* field : fields) {
            vars["field"] = field->name();
            vars["member"] = escape_printer_text(field_type_name(field));
            vars["enumerator"] = upper_name(field->name());
            printer.print(vars, "bool is_$field$() const { return _type == $type$::$enumerator$; }\n");
            printer.print(vars, "void set_$field$($member$ value) {\n");
            printer.indent();
            printer.print("clear();\n");
            vars["stmt"] = place_new(field, "std::move(value)");
            printer.print(vars, "$stmt$;\n");
            printer.print(vars, "_type = $type$::$enumerator$;\n");
            printer.outdent();
            printer.print("}\n");
            printer.print(vars, "const $member$& $field$() const { return _data.$field$; }\n");
        }
        printer.outdent();
        printer.print("private:\n");
        printer.indent();
        printer.print("void clear() noexcept {\n");
        printer.indent();
        printer.print("switch (_type) {\n");
        for (const SchemaField* field : fields) {
            vars["enumerator"] = upper_name(field->name());
            vars["field"] = field->name();
            printer.print(vars, "case $type$::$enumerator$: std::destroy_at(&_data.$field$); break;\n");
        }
        printer.print("default: break;\n");
        printer.print("}\n");
        printer.print(vars, "_type = $type$::NONE;\n");
        printer.outdent();
        printer.print("}\n");
        printer.print(vars, "void copy_from(const $name$& other) {\n");
        printer.indent();
        printer.print("switch (other._type) {\n");
        for (const SchemaField* field : fields) {
            vars["enumerator"] = upper_name(field->name());
            vars["field"] = field->name();
            printer.print(vars, "case $type$::$enumerator$:\n");
            printer.indent();
            vars["stmt"] = place_new(field, "other._data." + field->name());
            printer.print(vars, "$stmt$;\n");
            printer.print("break;\n");
            printer.outdent();
        }
        printer.print("default: break;\n");
        printer.print("}\n");
        printer.print("_type = other._type;\n");
        printer.outdent();
        printer.print("}\n");
        printer.print(vars, "void move_from($name$& other) noexcept {\n");
        printer.indent();
        printer.print("switch (other._type) {\n");
        for (const SchemaField* field : fields) {
            vars["enumerator"] = upper_name(field->name());
            vars["field"] = field->name();
            printer.print(vars, "case $type$::$enumerator$:\n");
            printer.indent();
            vars["stmt"] = place_new(field, "std::move(other._data." + field->name() + ")");
            printer.print(vars, "$stmt$;\n");
            printer.print(vars, "std::destroy_at(&other._data.$field$);\n");
            printer.print("break;\n");
            printer.outdent();
        }
        printer.print("default: break;\n");
        printer.print("}\n");
        printer.print("_type = other._type;\n");
        printer.print(vars, "other._type = $type$::NONE;\n");
        printer.outdent();
        printer.print("}\n");
        printer.print("union Data {\n");
        printer.indent();
        printer.print("Data() {}\n");
        printer.print("~Data() {}\n");
        for (const SchemaField* field : fields) {
            vars["member"] = escape_printer_text(field_type_name(field));
            vars["field"] = field->name();
            printer.print(vars, "$member$ $field$;\n");
        }
        printer.outdent();
        printer.print("};\n");
        printer.print("Data _data;\n");
        printer.print(vars, "$type$ _type = $type$::NONE;\n");
        printer.outdent();
        printer.print("};\n");
    }

    void StructGenerator::generate_define(io::Printer& printer) {
        if (_struct->is_type()) {
            return;
        }
        const SchemaTypeName* type_name = _struct->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return;
        }
        if (_struct->is_union()) {
            generate_union(printer);
            return;
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        if (_struct->generic()) {
            const std::string params = template_params(_struct);
            if (params.empty()) {
                return;
            }
            vars["params"] = params;
            printer.print(vars, "template <$params$>\n");
        }
        if (!generic_chain(_struct)) {
            printer.print(vars, "class $name$ : public ::shark::Message {\n");
        } else {
            printer.print(vars, "class $name$ {\n");
        }
        if (!_struct->is_union()) {
            printer.print("public:\n");
        }
        printer.indent();
        if (!generic_chain(_struct)) {
            printer.print("static const ::shark::TypeInfo* schema();\n");
            printer.print("const ::shark::TypeInfo* get_schema() const override;\n");
            emit_message_field_access(printer, _struct, false);
        }
        for (uint32_t i = 0; i < _struct->field_size(); ++i) {
            const SchemaField* field = _struct->field(i);
            if (field == nullptr || field->label() != FieldLabel::CONSTEXPR || field->type() == nullptr) {
                continue;
            }
            if (!type_is_primitive(field->type()) || !type_is_constexpr(field->type())) {
                continue;
            }
            ConstexprGenerator generator(field);
            generator.generate_primitive_constexpr_declare(printer);
        }
        for (uint32_t i = 0; i < _struct->nested_enum_size(); ++i) {
            const SchemaEnum* item = _struct->nested_enum(i);
            if (item == nullptr) {
                continue;
            }
            EnumGenerator generator(item);
            generator.generate_nested_declare(printer);
        }
        for (uint32_t i = 0; i < _struct->field_size(); ++i) {
            const SchemaField* field = _struct->field(i);
            if (field == nullptr || field->label() != FieldLabel::CONSTEXPR) {
                continue;
            }
            ConstexprGenerator generator(field);
            generator.generate_enum_constexpr_declare(printer);
        }
        for (uint32_t i = 0; i < _struct->nested_type_size(); ++i) {
            const SchemaStruct* nested = _struct->nested_type(i);
            if (nested == nullptr || nested->generic()) {
                continue;
            }
            StructGenerator generator(nested);
            generator.generate_contained_fwd(printer);
        }
        for (uint32_t i = 0; i < _struct->nested_type_size(); ++i) {
            const SchemaStruct* nested = _struct->nested_type(i);
            if (nested == nullptr || !nested->generic()) {
                continue;
            }
            StructGenerator generator(nested);
            generator.generate_contained_fwd(printer);
        }
        generate_alias_declare(printer);
        for (const SchemaStruct* nested : order_nested(_struct)) {
            StructGenerator generator(nested);
            generator.generate_define(printer);
        }
        for (uint32_t i = 0; i < _struct->field_size(); ++i) {
            const SchemaField* field = _struct->field(i);
            if (field == nullptr || field->label() != FieldLabel::CONSTEXPR) {
                continue;
            }
            ConstexprGenerator generator(field);
            std::string type;
            if (!generator.member_constexpr(true, &type, nullptr)) {
                continue;
            }
            std::map<std::string, std::string> member;
            member["type"] = escape_printer_text(type);
            member["name"] = field->name();
            printer.print(member, "static const $type$ $name$;\n");
        }
        for (uint32_t i = 0; i < _struct->field_size(); ++i) {
            const SchemaField* field = _struct->field(i);
            if (field == nullptr || field->name().empty() || field->label() == FieldLabel::CONSTEXPR) {
                continue;
            }
            if (!can_be_member(field->name())) {
                shark::common::report_error(field->full_name() + " field name is not a C++ member name");
                continue;
            }
            const std::string type = field_type_name(field);
            if (type.empty()) {
                shark::common::report_error(field->full_name() + " field type is missing");
                continue;
            }
            std::map<std::string, std::string> member;
            member["type"] = type;
            member["name"] = field->name();
            const std::string value = field_default(field, type);
            member["id"] = std::to_string(field->id());
            print_leading_comments(printer, field);
            printer.print(member, "/// @$id$\n");
            const std::string tail = tailing_comment(field);
            if (!tail.empty()) {
                member["tail"] = tail;
            }
            if (value.empty()) {
                if (_struct->is_union()) {
                    printer.print(member, tail.empty() ? "std::optional<$type$> $name$;\n" : "std::optional<$type$> $name$; $tail$\n");
                } else {
                    printer.print(member, tail.empty() ? "$type$ $name$;\n" : "$type$ $name$; $tail$\n");
                }
                continue;
            }
            member["value"] = value;
            if (_struct->is_union()) {
                printer.print(member, tail.empty() ? "std::optional<$type$> $name${$value$};\n" : "std::optional<$type$> $name${$value$}; $tail$\n");
            } else {
                printer.print(member, tail.empty() ? "$type$ $name${$value$};\n" : "$type$ $name${$value$}; $tail$\n");
            }
        }
        if (!_struct->is_union()) {
            generate_presence_api(printer);
        }
        printer.outdent();
        if (!_struct->is_union()) {
            generate_presence(printer);
        }
        printer.print("};\n");
        if (_struct->container() == nullptr) {
            generate_constexpr_define(printer, true);
        }
    }

    void StructGenerator::generate_presence_api(io::Printer& printer) {
        const std::vector<const SchemaField*> fields = presence_fields(_struct);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            std::map<std::string, std::string> vars;
            vars["name"] = fields[i]->name();
            vars["index"] = std::to_string(i);
            printer.print(vars, "bool has_$name$() const { return _presence.test($index$); }\n");
            printer.print(vars, "void mark_$name$() { _presence.set($index$); }\n");
            printer.print(vars, "void unmark_$name$() { _presence.reset($index$); }\n");
        }
    }

    void StructGenerator::generate_presence(io::Printer& printer) {
        const std::vector<const SchemaField*> fields = presence_fields(_struct);
        if (fields.empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["count"] = std::to_string(fields.size());
        std::string sets;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (!field_has_default(fields[i])) {
                continue;
            }
            sets.append(".set(");
            sets.append(std::to_string(i));
            sets.append(")");
        }
        printer.print("private:\n");
        printer.indent();
        if (sets.empty()) {
            printer.print(vars, "std::bitset<$count$> _presence;\n");
        } else {
            vars["sets"] = sets;
            printer.print(vars, "std::bitset<$count$> _presence = std::bitset<$count$>()$sets$;\n");
        }
        printer.outdent();
    }

    std::vector<const SchemaStruct*> scope_chain(const SchemaStruct* item) {
        std::vector<const SchemaStruct*> chain;
        for (const SchemaStruct* current = item; current != nullptr; current = current->container()) {
            chain.push_back(current);
        }
        std::reverse(chain.begin(), chain.end());
        return chain;
    }

    std::string template_params(const SchemaStruct* item) {
        if (item == nullptr || item->parameter_size() == 0) {
            return {};
        }
        std::string params;
        for (uint32_t i = 0; i < item->parameter_size(); ++i) {
            const std::string& name = item->parameter_name(i);
            if (name.empty()) {
                return {};
            }
            if (!params.empty()) {
                params.append(", ");
            }
            params.append("typename ");
            params.append(name);
        }
        return params;
    }

    std::string class_name(const SchemaStruct* item) {
        const SchemaTypeName* type_name = item->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return {};
        }
        std::string name = type_name->name();
        if (!item->generic()) {
            return name;
        }
        name.push_back('<');
        for (uint32_t i = 0; i < item->parameter_size(); ++i) {
            const std::string& parameter = item->parameter_name(i);
            if (parameter.empty()) {
                return {};
            }
            if (i != 0) {
                name.append(", ");
            }
            name.append(parameter);
        }
        name.push_back('>');
        return name;
    }

    void StructGenerator::generate_constexpr_define(io::Printer& printer, bool header) {
        if (generic_chain(_struct) == header) {
            std::vector<std::pair<std::string, std::string>> lines;
            std::vector<std::string> names;
            for (uint32_t i = 0; i < _struct->field_size(); ++i) {
                const SchemaField* field = _struct->field(i);
                if (field == nullptr || field->label() != FieldLabel::CONSTEXPR) {
                    continue;
                }
                ConstexprGenerator generator(field);
                std::string type;
                std::string init;
                if (!generator.member_constexpr(false, &type, &init)) {
                    continue;
                }
                names.push_back(field->name());
                lines.emplace_back(type, init);
            }
            if (!lines.empty()) {
                for (const SchemaStruct* item : scope_chain(_struct)) {
                    if (!item->generic()) {
                        continue;
                    }
                    const std::string params = template_params(item);
                    if (!params.empty()) {
                        std::map<std::string, std::string> vars;
                        vars["params"] = params;
                        printer.print(vars, "template <$params$>\n");
                    }
                }
                std::string scope;
                for (const SchemaStruct* item : scope_chain(_struct)) {
                    const std::string name = class_name(item);
                    if (name.empty()) {
                        scope.clear();
                        break;
                    }
                    if (!scope.empty()) {
                        scope.append("::");
                    }
                    scope.append(name);
                }
                if (!scope.empty()) {
                    for (std::size_t i = 0; i < lines.size(); ++i) {
                        std::map<std::string, std::string> vars;
                        vars["type"] = escape_printer_text(lines[i].first);
                        vars["scope"] = scope;
                        vars["name"] = names[i];
                        vars["value"] = escape_printer_text(lines[i].second);
                        printer.print(vars, "const $type$ $scope$::$name$ = $value$;\n");
                    }
                }
            }
        }
        for (uint32_t i = 0; i < _struct->nested_type_size(); ++i) {
            const SchemaStruct* nested = _struct->nested_type(i);
            if (nested == nullptr) {
                continue;
            }
            StructGenerator generator(nested);
            generator.generate_constexpr_define(printer, header);
        }
    }

    void StructGenerator::generate_schema_inline(io::Printer& printer) {
        if (_struct != nullptr && _struct->is_type()) {
            return;
        }
        if (_struct != nullptr && !generic_chain(_struct) && !_struct->full_name().empty()) {
            std::string scope;
            for (const SchemaStruct* item : scope_chain(_struct)) {
                const std::string name = class_name(item);
                if (name.empty()) {
                    scope.clear();
                    break;
                }
                if (!scope.empty()) {
                    scope.append("::");
                }
                scope.append(name);
            }
            if (!scope.empty()) {
                std::map<std::string, std::string> vars;
                vars["scope"] = scope;
                vars["type"] = turbo::StrReplaceAll(_struct->full_name(), {{".", "::"}});
                printer.print(vars,
                    "inline const ::shark::TypeInfo* $scope$::schema() {\n"
                    "    return ::shark::StructTrait<$type$>::schema();\n"
                    "}\n"
                    "inline const ::shark::TypeInfo* $scope$::get_schema() const {\n"
                    "    return schema();\n"
                    "}\n");
            }
        }
        if (_struct == nullptr) {
            return;
        }
        for (uint32_t i = 0; i < _struct->nested_type_size(); ++i) {
            const SchemaStruct* nested = _struct->nested_type(i);
            if (nested == nullptr) {
                continue;
            }
            StructGenerator generator(nested);
            generator.generate_schema_inline(printer);
        }
    }

    void StructGenerator::generate_traits_declare(io::Printer& printer) {
        if (_struct != nullptr && !_struct->is_type() && !_struct->generic() && !_struct->full_name().empty()) {
            std::map<std::string, std::string> vars;
            vars["type"] = turbo::StrReplaceAll(_struct->full_name(), {{".", "::"}});
            printer.print(vars,
                "template <>\n"
                "struct TypeInfoTraitImpl<$type$> {\n"
                "    static const TypeInfo* schema();\n"
                "};\n"
                "\n"
                "template <>\n"
                "struct IsSharkStruct<$type$> : ::std::true_type {};\n");
        }
        if (_struct == nullptr) {
            return;
        }
        for (uint32_t i = 0; i < _struct->nested_type_size(); ++i) {
            const SchemaStruct* nested = _struct->nested_type(i);
            if (nested == nullptr) {
                continue;
            }
            StructGenerator generator(nested);
            generator.generate_traits_declare(printer);
        }
    }

    void StructGenerator::generate_traits_define(io::Printer& printer, const std::string& load_symbol) {
        if (_struct != nullptr && !_struct->is_type() && !_struct->generic() && !_struct->full_name().empty()) {
            std::map<std::string, std::string> vars;
            vars["type"] = turbo::StrReplaceAll(_struct->full_name(), {{".", "::"}});
            vars["full_name"] = escape_printer_text(_struct->full_name());
            vars["load"] = load_symbol;
            printer.print(vars,
                "const TypeInfo* TypeInfoTraitImpl<$type$>::schema() {\n"
                "    shark_schema_load_$load$();\n"
                "    return generated_type_info(\"$full_name$\");\n"
                "}\n");
        }
        if (_struct == nullptr) {
            return;
        }
        for (uint32_t i = 0; i < _struct->nested_type_size(); ++i) {
            const SchemaStruct* nested = _struct->nested_type(i);
            if (nested == nullptr) {
                continue;
            }
            StructGenerator generator(nested);
            generator.generate_traits_define(printer, load_symbol);
        }
    }

}  // namespace shark::compiler::cpp
