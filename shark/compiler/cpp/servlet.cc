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

#include <map>
#include <string>

namespace shark::compiler::cpp {

    void ServletGenerator::generate_fwd_declare(io::Printer& printer) {
        if (_servlet->container() != nullptr) {
            return;
        }
        const SchemaTypeName* type_name = _servlet->type_name();
        if (type_name == nullptr || type_name->name().empty() || type_name->argument_size() != 0) {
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
        if (type_name == nullptr || type_name->name().empty() || type_name->argument_size() == 0) {
            return;
        }
        std::string params;
        for (uint32_t i = 0; i < type_name->argument_size(); ++i) {
            const SchemaTypeName* argument = type_name->argument(i);
            if (argument == nullptr || argument->name().empty()) {
                return;
            }
            if (!params.empty()) {
                params.append(", ");
            }
            params.append("typename ");
            params.append(argument->name());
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
        if (type_name->argument_size() != 0) {
            std::string params;
            for (uint32_t i = 0; i < type_name->argument_size(); ++i) {
                const SchemaTypeName* argument = type_name->argument(i);
                if (argument == nullptr || argument->name().empty()) {
                    return;
                }
                if (!params.empty()) {
                    params.append(", ");
                }
                params.append("typename ");
                params.append(argument->name());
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
            const uint32_t expect = defined->argument_size();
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

}  // namespace shark::compiler::cpp
