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
#include <shark/compiler/cpp/servlet.h>
#include <shark/schema/uri.h>
#include <turbo/strings/str_replace.h>

#include <map>
#include <string>

namespace shark::compiler::cpp {

    void ServletGenerator::generate_fwd_declare(io::Printer& printer) {
        if (_servlet->container() != nullptr) {
            return;
        }
        const SchemaTypeName* type_name = _servlet->type_name();
        if (type_name == nullptr || type_name->name().empty() || _servlet->parameter_size() != 0) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        printer.print(vars, "class $name$;\n");
    }

    void ServletGenerator::generate_generic_fwd_declare(io::Printer& printer) {
        if (_servlet->container() != nullptr) {
            return;
        }
        const SchemaTypeName* type_name = _servlet->type_name();
        if (type_name == nullptr || type_name->name().empty() || _servlet->parameter_size() == 0) {
            return;
        }
        std::string params;
        for (uint32_t i = 0; i < _servlet->parameter_size(); ++i) {
            const std::string& argument = _servlet->parameter_name(i);
            if (argument.empty()) {
                return;
            }
            if (!params.empty()) {
                params.append(", ");
            }
            params.append("typename ");
            params.append(argument);
        }
        std::map<std::string, std::string> vars;
        vars["params"] = params;
        vars["name"] = type_name->name();
        printer.print(vars, "template <$params$>\n");
        printer.print(vars, "class $name$;\n");
    }

    void ServletGenerator::generate_define(io::Printer& printer) {
        if (_servlet->container() != nullptr) {
            return;
        }
        const SchemaTypeName* type_name = _servlet->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        if (_servlet->parameter_size() != 0) {
            std::string params;
            for (uint32_t i = 0; i < _servlet->parameter_size(); ++i) {
                const std::string& argument = _servlet->parameter_name(i);
                if (argument.empty()) {
                    return;
                }
                if (!params.empty()) {
                    params.append(", ");
                }
                params.append("typename ");
                params.append(argument);
            }
            vars["params"] = params;
            printer.print(vars, "template <$params$>\n");
        }
        std::string bases;
        const uint32_t base_count = _servlet->base_size();
        for (uint32_t i = 0; i < base_count; ++i) {
            const SchemaServlet* base = _servlet->base(i);
            const SchemaTypeName* defined = base == nullptr ? nullptr : base->type_name();
            const SchemaTypeName* written = i < _servlet->base_name_size() ? _servlet->base_name(i) : nullptr;
            if (defined == nullptr || defined->name().empty()) {
                continue;
            }
            const uint32_t expect = base == nullptr ? 0 : base->parameter_size();
            const uint32_t actual = written == nullptr ? 0 : written->argument_size();
            if (actual != expect) {
                shark::common::report_error(_servlet->full_name() + " servlet base argument count mismatch");
                continue;
            }
            std::string name = defined->name();
            if (actual != 0) {
                std::string args;
                bool missing = false;
                for (uint32_t arg_index = 0; arg_index < actual; ++arg_index) {
                    const SchemaTypeName* argument = written->argument(arg_index);
                    if (argument != nullptr && !argument->is_parameter() && argument->type() == nullptr) {
                        missing = true;
                        break;
                    }
                    const std::string spelled = spell_type(argument, argument == nullptr ? nullptr : argument->type(), nullptr);
                    if (spelled.empty()) {
                        missing = true;
                        break;
                    }
                    if (!args.empty()) {
                        args.append(", ");
                    }
                    args.append(spelled);
                }
                if (missing) {
                    shark::common::report_error(_servlet->full_name() + " base type is missing");
                    continue;
                }
                name.append("<");
                name.append(args);
                name.append(">");
            }
            if (!bases.empty()) {
                bases.append(", ");
            }
            bases.append(name);
        }
        vars["bases"] = bases;
        if (bases.empty()) {
            printer.print(vars, "class $name$ {\n");
        } else {
            printer.print(vars, "class $name$ : $bases$ {\n");
        }
        printer.print("public:\n");
        printer.indent();
        if (_servlet->parameter_size() == 0) {
            printer.print("static const ::shark::TypeInfo* schema();\n");
            printer.print("const ::shark::TypeInfo* get_schema() const;\n");
        }
        for (uint32_t i = 0; i < _servlet->method_size(); ++i) {
            const SchemaFunction* method = _servlet->method(i);
            if (method == nullptr || method->name().empty()) {
                continue;
            }
            const std::string result = spell_type(method->return_type(), method->ret_type(), nullptr);
            if (result.empty()) {
                shark::common::report_error(method->full_name() + " return type is missing");
                continue;
            }
            std::string args;
            bool missing = false;
            for (uint32_t param_index = 0; param_index < method->param_size(); ++param_index) {
                const SchemaField* param = method->param(param_index);
                if (param == nullptr || param->name().empty()) {
                    shark::common::report_error(method->full_name() + " parameter is missing");
                    missing = true;
                    break;
                }
                const std::string param_type = spell_type(param->type_name(), param->type(), param);
                if (param_type.empty()) {
                    shark::common::report_error(method->full_name() + " parameter type is missing");
                    missing = true;
                    break;
                }
                if (!args.empty()) {
                    args.append(", ");
                }
                args.append(param_type);
                args.push_back(' ');
                args.append(param->name());
            }
            if (missing) {
                continue;
            }
            std::map<std::string, std::string> method_vars;
            method_vars["type"] = result;
            method_vars["name"] = method->name();
            method_vars["args"] = args;
            if (method->parameter_size() != 0) {
                std::string params;
                bool bad_parameter = false;
                for (uint32_t param_index = 0; param_index < method->parameter_size(); ++param_index) {
                    const SchemaTypeName* parameter = method->parameter(param_index);
                    if (parameter == nullptr || parameter->name().empty()) {
                        shark::common::report_error(method->full_name() + " type parameter is missing");
                        bad_parameter = true;
                        break;
                    }
                    if (!params.empty()) {
                        params.append(", ");
                    }
                    params.append("typename ");
                    params.append(parameter->name());
                }
                if (bad_parameter) {
                    continue;
                }
                method_vars["params"] = params;
                printer.print(method_vars, "template <$params$>\n$type$ $name$($args$);\n");
                continue;
            }
            printer.print(method_vars, "$type$ $name$($args$);\n");
        }
        printer.outdent();
        printer.print("};\n");
    }

    namespace {

        std::string servlet_cpp_type(const SchemaServlet* servlet) {
            if (servlet == nullptr || servlet->full_name().empty()) {
                return {};
            }
            std::string type = turbo::StrReplaceAll(servlet->full_name(), {{".", "::"}});
            if (servlet->parameter_size() == 0) {
                return type;
            }
            type.push_back('<');
            for (uint32_t i = 0; i < servlet->parameter_size(); ++i) {
                if (i != 0) {
                    type.append(", ");
                }
                type.append(servlet->parameter_name(i));
            }
            type.push_back('>');
            return type;
        }

        std::string servlet_template_params(const SchemaServlet* servlet) {
            std::string params;
            for (uint32_t i = 0; i < servlet->parameter_size(); ++i) {
                const std::string& name = servlet->parameter_name(i);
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

    }  // namespace

    void ServletGenerator::generate_traits_declare(io::Printer& printer, const std::string& load_symbol) {
        if (_servlet->container() != nullptr || _servlet->full_name().empty()) {
            return;
        }
        const std::string type = servlet_cpp_type(_servlet);
        if (type.empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["type"] = type;
        vars["full_name"] = _servlet->full_name();
        vars["load"] = load_symbol;
        if (_servlet->parameter_size() == 0) {
            printer.print(vars,
                "template <>\n"
                "struct TypeInfoTraitImpl<$type$> {\n"
                "    static const TypeInfo* schema();\n"
                "};\n");
            return;
        }
        const std::string params = servlet_template_params(_servlet);
        if (params.empty()) {
            return;
        }
        vars["params"] = params;
        printer.print(vars,
            "template <$params$>\n"
            "struct TypeInfoTraitImpl<$type$> {\n"
            "    static const TypeInfo* schema() {\n"
            "        shark_schema_load_$load$();\n"
            "        return generated_type_info(\"$full_name$\");\n"
            "    }\n"
            "};\n");
    }

    void ServletGenerator::generate_traits_define(io::Printer& printer, const std::string& load_symbol) {
        if (_servlet->container() != nullptr || _servlet->parameter_size() != 0 || _servlet->full_name().empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["type"] = servlet_cpp_type(_servlet);
        vars["full_name"] = _servlet->full_name();
        vars["load"] = load_symbol;
        printer.print(vars,
            "const TypeInfo* TypeInfoTraitImpl<$type$>::schema() {\n"
            "    shark_schema_load_$load$();\n"
            "    return generated_type_info(\"$full_name$\");\n"
            "}\n");
    }

    void ServletGenerator::generate_schema_inline(io::Printer& printer) {
        if (_servlet->container() != nullptr || _servlet->parameter_size() != 0) {
            return;
        }
        const SchemaTypeName* type_name = _servlet->type_name();
        if (type_name == nullptr || type_name->name().empty()) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["name"] = type_name->name();
        vars["type"] = servlet_cpp_type(_servlet);
        printer.print(vars,
            "inline const ::shark::TypeInfo* $name$::schema() {\n"
            "    return ::shark::TypeInfoTrait<$type$>::schema();\n"
            "}\n"
            "inline const ::shark::TypeInfo* $name$::get_schema() const {\n"
            "    return schema();\n"
            "}\n");
    }

}  // namespace shark::compiler::cpp
