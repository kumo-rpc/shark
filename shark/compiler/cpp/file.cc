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

#include <shark/compiler/cpp/file.h>
#include <shark/compiler/cpp/metadata.h>
#include <shark/common/clog.h>
#include <shark/schema/annotation.h>
#include <shark/schema/schema_defines.h>
#include <shark/schema/uri.h>


#include <map>
#include <set>
#include <string>
#include <vector>

namespace shark::compiler::cpp {
namespace {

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

std::vector<const SchemaStruct*> order_structs(const std::vector<const SchemaStruct*>& structs) {
    const std::size_t count = structs.size();
    std::map<std::string, std::size_t> index;
    for (std::size_t i = 0; i < count; ++i) {
        index.emplace(structs[i]->full_name(), i);
    }
    std::vector<std::vector<std::size_t>> dependents(count);
    std::vector<uint32_t> indegree(count, 0);
    for (std::size_t i = 0; i < count; ++i) {
        const SchemaStruct* item = structs[i];
        std::set<std::size_t> seen;
        for (uint32_t field_index = 0; field_index < item->field_size(); ++field_index) {
            const SchemaField* field = item->field(field_index);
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

std::vector<const SchemaServlet*> order_servlets(const std::vector<const SchemaServlet*>& servlets) {
    const std::size_t count = servlets.size();
    std::map<std::string, std::size_t> index;
    for (std::size_t i = 0; i < count; ++i) {
        index.emplace(servlets[i]->full_name(), i);
    }
    std::vector<std::vector<std::size_t>> dependents(count);
    std::vector<uint32_t> indegree(count, 0);
    for (std::size_t i = 0; i < count; ++i) {
        const SchemaServlet* item = servlets[i];
        std::set<std::size_t> seen;
        for (uint32_t base_index = 0; base_index < item->base_size(); ++base_index) {
            const SchemaServlet* base = item->base(base_index);
            if (base == nullptr) {
                continue;
            }
            auto found = index.find(base->full_name());
            if (found == index.end()) {
                for (std::size_t j = 0; j < count; ++j) {
                    const std::string prefix = servlets[j]->full_name() + "<";
                    if (base->full_name().compare(0, prefix.size(), prefix) == 0) {
                        found = index.find(servlets[j]->full_name());
                        break;
                    }
                }
            }
            if (found == index.end() || found->second == i || !seen.insert(found->second).second) {
                continue;
            }
            dependents[found->second].push_back(i);
            indegree[i] += 1;
        }
    }
    std::vector<const SchemaServlet*> ordered;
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
            shark::common::report_error("servlet base dependency cycle");
            return servlets;
        }
        done[next] = true;
        ordered.push_back(servlets[next]);
        for (std::size_t dependent : dependents[next]) {
            indegree[dependent] -= 1;
        }
    }
    return ordered;
}

void print_banner(io::Printer& printer) {
    printer.print("/// this file is generated by shark, do not edit it\n");
}

void add_include(std::vector<std::string>& headers, std::set<std::string>& seen, const std::string& header) {
    if (seen.insert(header).second) {
        headers.push_back(header);
    }
}

void print_includes(io::Printer& printer, const std::vector<std::string>& headers) {
    std::map<std::string, std::string> vars;
    for (std::size_t i = 0; i < headers.size(); ++i) {
        vars["header"] = headers[i];
        printer.print(vars, i + 1 == headers.size() ? "#include <$header$>\n\n" : "#include <$header$>\n");
    }
}

}  // namespace

namespace {

std::string cpp_type_name(const SchemaPrimitive* primitive) {
    if (primitive == nullptr) {
        return {};
    }
    for (uint32_t i = 0; i < primitive->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = primitive->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != kTypeKey) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value != nullptr && value->kind() == SchemaConstValue::Kind::STRING && !value->string_value().empty()) {
            return value->string_value();
        }
    }
    return {};
}

}  // namespace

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

namespace {

void generate_type_trait_declare(io::Printer& printer, const SchemaFile* file) {
    if (file == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < file->primitive_size(); ++i) {
        const SchemaPrimitive* primitive = file->primitive_at(i);
        if (primitive == nullptr || !primitive->is_type() || primitive->full_name().empty()) {
            continue;
        }
        const std::string cpp_type = cpp_type_name(primitive);
        if (cpp_type.empty()) {
            shark::common::report_error(primitive->full_name() + " cpp type is missing");
            continue;
        }
        std::map<std::string, std::string> vars;
        vars["cpp_type"] = escape_printer_text(cpp_type);
        printer.print(vars,
            "template <>\n"
            "struct TypeInfoTraitImpl<$cpp_type$> {\n"
            "    static const TypeInfo* schema();\n"
            "};\n");
    }
}

void generate_type_trait_define(io::Printer& printer, const SchemaFile* file) {
    if (file == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < file->primitive_size(); ++i) {
        const SchemaPrimitive* primitive = file->primitive_at(i);
        if (primitive == nullptr || !primitive->is_type() || primitive->full_name().empty()) {
            continue;
        }
        const std::string cpp_type = cpp_type_name(primitive);
        if (cpp_type.empty()) {
            continue;
        }
        std::map<std::string, std::string> vars;
        vars["cpp_type"] = escape_printer_text(cpp_type);
        vars["full_name"] = escape_printer_text(primitive->full_name());
        vars["load"] = metadata_symbol(file);
        printer.print(vars,
            "const TypeInfo* TypeInfoTraitImpl<$cpp_type$>::schema() {\n"
            "    shark_schema_load_$load$();\n"
            "    return generated_type_info(\"$full_name$\");\n"
            "}\n");
    }
}

std::string struct_cpp_type(const SchemaStruct* item) {
    if (item == nullptr) {
        return {};
    }
    for (uint32_t i = 0; i < item->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = item->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != kTypeKey) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value != nullptr && value->kind() == SchemaConstValue::Kind::STRING && !value->string_value().empty()) {
            return value->string_value();
        }
    }
    return {};
}

std::string struct_cpp_include(const SchemaStruct* item) {
    if (item == nullptr) {
        return {};
    }
    for (uint32_t i = 0; i < item->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = item->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != kIncludeKey) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value == nullptr || value->kind() != SchemaConstValue::Kind::STRING) {
            continue;
        }
        return Annotations::normalize_include(value->string_value());
    }
    return {};
}

std::string struct_template_args(const SchemaStruct* item, bool with_typename) {
    std::string args;
    for (uint32_t i = 0; i < item->parameter_size(); ++i) {
        const std::string& name = item->parameter_name(i);
        if (name.empty()) {
            return {};
        }
        if (!args.empty()) {
            args.append(", ");
        }
        if (with_typename) {
            args.append("typename ");
        }
        args.append(name);
    }
    return args;
}

void generate_type_struct_trait_declare(io::Printer& printer, const SchemaFile* file) {
    if (file == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < file->struct_size(); ++i) {
        const SchemaStruct* item = file->struct_at(i);
        if (item == nullptr || !item->is_type() || item->full_name().empty()) {
            continue;
        }
        const std::string cpp_type = struct_cpp_type(item);
        if (cpp_type.empty()) {
            shark::common::report_error(item->full_name() + " cpp type is missing");
            continue;
        }
        std::map<std::string, std::string> vars;
        vars["cpp_type"] = escape_printer_text(cpp_type);
        vars["full_name"] = escape_printer_text(item->full_name());
        vars["load"] = metadata_symbol(file);
        if (item->parameter_size() == 0) {
            printer.print(vars,
                "template <>\n"
                "struct TypeInfoTraitImpl<$cpp_type$> {\n"
                "    static const TypeInfo* schema();\n"
                "};\n");
            continue;
        }
        const std::string params = struct_template_args(item, true);
        const std::string args = struct_template_args(item, false);
        if (params.empty() || args.empty()) {
            shark::common::report_error(item->full_name() + " type parameter name is missing");
            continue;
        }
        vars["params"] = params;
        vars["args"] = args;
        printer.print(vars,
            "template <$params$>\n"
            "struct TypeInfoTraitImpl<$cpp_type$<$args$>> {\n"
            "    static const TypeInfo* schema() {\n"
            "        shark_schema_load_$load$();\n"
            "        return generated_type_info(\"$full_name$\");\n"
            "    }\n"
            "};\n");
    }
}

void generate_type_struct_trait_define(io::Printer& printer, const SchemaFile* file) {
    if (file == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < file->struct_size(); ++i) {
        const SchemaStruct* item = file->struct_at(i);
        if (item == nullptr || !item->is_type() || item->full_name().empty() || item->parameter_size() != 0) {
            continue;
        }
        const std::string cpp_type = struct_cpp_type(item);
        if (cpp_type.empty()) {
            continue;
        }
        std::map<std::string, std::string> vars;
        vars["cpp_type"] = escape_printer_text(cpp_type);
        vars["full_name"] = escape_printer_text(item->full_name());
        vars["load"] = metadata_symbol(file);
        printer.print(vars,
            "const TypeInfo* TypeInfoTraitImpl<$cpp_type$>::schema() {\n"
            "    shark_schema_load_$load$();\n"
            "    return generated_type_info(\"$full_name$\");\n"
            "}\n");
    }
}

}  // namespace

void print_comment(io::Printer& printer, const SchemaComment* comment, bool last) {
    if (comment == nullptr) {
        return;
    }
    for (uint32_t line = 0; line < comment->comment_size(); ++line) {
        const bool end = last && line + 1 == comment->comment_size();
        std::map<std::string, std::string> vars;
        vars["text"] = escape_printer_text(comment->comment(line));
        printer.print(vars, end ? "$text$\n\n" : "$text$\n");
    }
}

void FileGenerator::generate_file_comment(io::Printer& printer) {
    if (_file == nullptr) {
        return;
    }
    const SchemaEdition* edition = _file->edition();
    const bool edition_last = _file->leading_comment_size() == 0;
    if (edition != nullptr) {
        print_comment(printer, edition->leading_comment(), edition_last);
    }
    for (uint32_t i = 0; i < _file->leading_comment_size(); ++i) {
        print_comment(printer, _file->leading_comment(i), i + 1 == _file->leading_comment_size());
    }
}

bool collect_header_includes(const SchemaFile* file, std::vector<std::string>& headers, std::set<std::string>& seen) {
    add_include(headers, seen, "shark/runtime.h");
    add_include(headers, seen, "shark/persist/container_message.h");
    add_include(headers, seen, "optional");
    add_include(headers, seen, "bitset");
    add_include(headers, seen, "new");
    add_include(headers, seen, "memory");
    add_include(headers, seen, "utility");
    if (file == nullptr) {
        return true;
    }
    for (const std::string& header : Annotations::cpp_includes(file)) {
        add_include(headers, seen, header);
    }
    for (uint32_t i = 0; i < file->struct_size(); ++i) {
        const SchemaStruct* item = file->struct_at(i);
        if (item == nullptr || !item->is_type()) {
            continue;
        }
        const std::string header = struct_cpp_include(item);
        if (!header.empty()) {
            add_include(headers, seen, header);
        }
    }
    for (uint32_t i = 0; i < file->import_size(); ++i) {
        const SchemaImport* import = file->import(i);
        if (import == nullptr) {
            continue;
        }
        turbo::Result<std::string> header = path_to_cpp_file(import->path(), false);
        if (!header.ok()) {
            shark::common::report_error(std::string(header.status().message()));
            return false;
        }
        add_include(headers, seen, *header);
    }
    return true;
}

void FileGenerator::generate_header_include(io::Printer& printer) {
    std::vector<std::string> headers;
    std::set<std::string> seen;
    if (!collect_header_includes(_file, headers, seen)) {
        return;
    }
    print_includes(printer, headers);
}

void FileGenerator::generate_source_include(io::Printer& printer) {
    std::vector<std::string> headers;
    std::set<std::string> seen;
    if (!collect_header_includes(_file, headers, seen)) {
        headers.clear();
        seen.clear();
    }
    if (_file != nullptr) {
        turbo::Result<std::string> self_header = path_to_cpp_file(_file->path(), false);
        if (!self_header.ok()) {
            shark::common::report_error(std::string(self_header.status().message()));
        } else {
            add_include(headers, seen, *self_header);
        }
    }
    add_include(headers, seen, "shark/schema/schema.sk.h");
    print_includes(printer, headers);
}

void FileGenerator::generate_namespace_start(io::Printer& printer) {
    if (_file == nullptr || _file->package().empty()) {
        return;
    }
    std::map<std::string, std::string> vars;
    vars["name"] = package_to_cpp_namespace(_file->package());
    printer.print(vars, "namespace $name${\n");
}

void FileGenerator::generate_namespace_end(io::Printer& printer) {
    if (_file == nullptr || _file->package().empty()) {
        return;
    }
    std::map<std::string, std::string> vars;
    vars["name"] = package_to_cpp_namespace(_file->package());
    printer.print(vars, "}  // namespace $name$\n");
}

void FileGenerator::initialize() {
    _constexpr_generators.clear();
    _enum_generators.clear();
    _struct_generators.clear();
    _servlet_generators.clear();
    _function_generators.clear();
    if (_file == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < _file->enum_size(); ++i) {
        const SchemaEnum* item = _file->enum_at(i);
        if (item == nullptr) {
            continue;
        }
        _enum_generators.emplace_back(item);
    }
    std::vector<const SchemaStruct*> structs;
    for (uint32_t i = 0; i < _file->struct_size(); ++i) {
        const SchemaStruct* item = _file->struct_at(i);
        if (item == nullptr) {
            continue;
        }
        structs.push_back(item);
    }
    for (const SchemaStruct* item : order_structs(structs)) {
        _struct_generators.emplace_back(item);
    }
    std::vector<const SchemaServlet*> servlets;
    for (uint32_t i = 0; i < _file->servlet_size(); ++i) {
        const SchemaServlet* item = _file->servlet(i);
        if (item == nullptr) {
            continue;
        }
        servlets.push_back(item);
    }
    for (const SchemaServlet* item : order_servlets(servlets)) {
        _servlet_generators.emplace_back(item);
    }
    for (uint32_t i = 0; i < _file->function_size(); ++i) {
        const SchemaFunction* item = _file->function(i);
        if (item == nullptr) {
            continue;
        }
        _function_generators.emplace_back(item);
    }
    for (uint32_t i = 0; i < _file->constexpr_size(); ++i) {
        const SchemaField* field = _file->constexpr_at(i);
        if (field == nullptr) {
            continue;
        }
        _constexpr_generators.emplace_back(field);
    }
}

void FileGenerator::generate_header(io::Printer& printer) {
    initialize();
    print_banner(printer);
    generate_file_comment(printer);

    printer.print("#pragma once\n\n");

    generate_header_include(printer);
    generate_namespace_start(printer);
    printer.print("\n\n");
    printer.indent();
    //////////////////////////////////////////////////////////////////////////////
    {
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// primitive constexpr scope\n");
        for (auto &it : _constexpr_generators) {
            it.generate_primitive_constexpr_declare(printer);
        }
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// enum scope\n");
        for (auto &it : _enum_generators) {
            it.generate_global_declare(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// enum constexprs\n");
        for (auto &it : _constexpr_generators) {
            it.generate_enum_constexpr_declare(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// structs declare\n");
        for (auto &it : _struct_generators) {
            it.generate_fwd_declare(printer);
        }
        for (auto &it : _struct_generators) {
            it.generate_generic_fwd_declare(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// servlet declare\n");
        for (auto &it : _servlet_generators) {
            it.generate_fwd_declare(printer);
        }
        for (auto &it : _servlet_generators) {
            it.generate_generic_fwd_declare(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// alias declare\n");
        if (_file != nullptr) {
            for (uint32_t i = 0; i < _file->alias_size(); ++i) {
                const SchemaTypeAlias* alias = _file->alias(i);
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
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// functions declare\n");
        for (auto &it : _function_generators) {
            it.generate_declare(printer);
        }
        for (auto &it : _function_generators) {
            it.generate_generic_declare(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// structs define\n");
        for (auto &it : _struct_generators) {
            it.generate_define(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// struct constexprs\n");
        for (auto &it : _constexpr_generators) {
            it.generate_struct_constexpr_declare(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// servlets define\n");
        for (auto &it : _servlet_generators) {
            it.generate_define(printer);
        }
        printer.print("\n");
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// alias declare\n");

    }
    //////////////////////////////////////////////////////////////////////////////
    printer.outdent();
    generate_namespace_end(printer);
    //////////////////////////////////////////////////////////////////////////////
    printer.print("namespace shark {\n\n");
    printer.indent();
    {

        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// enum scope\n");
        for (auto &it : _enum_generators) {
            it.generate_traits_declare(printer);
        }
        for (auto &it : _struct_generators) {
            it.generate_traits_declare(printer);
        }
        generate_file_metadata_declare(printer, _file);
        for (auto &it : _servlet_generators) {
            it.generate_traits_declare(printer, metadata_symbol(_file));
        }
        generate_type_trait_declare(printer, _file);
        generate_type_struct_trait_declare(printer, _file);

    }
    printer.outdent();
    printer.print("}  // namespace shark \n\n");
    generate_namespace_start(printer);
    printer.indent();
    printer.print("//////////////////////////////////////////////////////////////////////////////\n");
    printer.print("/// inline\n");
    for (auto &it : _struct_generators) {
        it.generate_schema_inline(printer);
    }
    for (auto &it : _servlet_generators) {
        it.generate_schema_inline(printer);
    }
    printer.outdent();
    generate_namespace_end(printer);

}

void FileGenerator::generate_source(io::Printer& printer) {
    initialize();
    print_banner(printer);
    generate_file_comment(printer);
    generate_source_include(printer);
    generate_namespace_start(printer);
    printer.print("\n\n");
    printer.indent();

    //////////////////////////////////////////////////////////////////////////////
    {
        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// constexpr scope\n");
        for (auto &it : _constexpr_generators) {
            it.generate_primitive_constexpr_define(printer);
        }
        for (auto &it : _constexpr_generators) {
            it.generate_struct_constexpr_define(printer);
        }
        for (auto &it : _struct_generators) {
            it.generate_constexpr_define(printer, false);
        }

        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// enum scope\n");
    }
    //////////////////////////////////////////////////////////////////////////////
    printer.outdent();
    generate_namespace_end(printer);
    //////////////////////////////////////////////////////////////////////////////
    printer.print("namespace shark {\n\n");
    printer.indent();
    {

        printer.print("//////////////////////////////////////////////////////////////////////////////\n");
        printer.print("/// enum scope\n");
        for (auto &it : _enum_generators) {
            it.generate_traits_define(printer, metadata_symbol(_file));
        }
        for (auto &it : _struct_generators) {
            it.generate_traits_define(printer, metadata_symbol(_file));
        }
        for (auto &it : _servlet_generators) {
            it.generate_traits_define(printer, metadata_symbol(_file));
        }
        generate_type_trait_define(printer, _file);
        generate_type_struct_trait_define(printer, _file);


    }
    printer.outdent();
    printer.print("}  // namespace shark \n\n");
    generate_file_metadata(printer, _file);
}

}  // namespace shark::compiler::cpp
