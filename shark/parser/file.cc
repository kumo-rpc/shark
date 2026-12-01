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

#include <shark/schema/bind.h>
#include <shark/schema/pass_check.h>
#include <shark/parser/alias.h>
#include <shark/parser/builtin.h>
#include <shark/parser/publish.h>
#include <shark/parser/import.h>
#include <shark/parser/enum.h>
#include <shark/parser/field.h>
#include <shark/parser/file.h>
#include <shark/parser/function.h>
#include <shark/parser/pool.h>
#include <shark/parser/primitive.h>
#include <shark/parser/servlet.h>
#include <shark/parser/struct.h>
#include <shark/parser/type_name.h>

#include <turbo/log/logging.h>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>

namespace shark::parser {

    bool FileParser::load(std::string_view absolute_path_in, std::string_view path_in) {
        if (absolute_path_in.empty() || path_in.empty()) {
            report_error(ErrorType::IO, "path and absolute_path must both be non-empty");
            return false;
        }

        absolute_path.assign(absolute_path_in.data(), absolute_path_in.size());
        path.assign(path_in.data(), path_in.size());
        absolute_path_ = absolute_path;
        path_ = path;

        std::error_code ec;
        if (!std::filesystem::is_regular_file(absolute_path, ec)) {
            report_error(ErrorType::IO, "file `%s` does not exist", absolute_path);
            return false;
        }

        std::ifstream in(absolute_path, std::ios::in | std::ios::binary);
        if (!in) {
            report_error(ErrorType::IO, "failed to open `%s`", absolute_path);
            return false;
        }

        const std::istreambuf_iterator<char> begin(in);
        const std::istreambuf_iterator<char> end;
        std::string data(begin, end);
        if (in.bad()) {
            report_error(ErrorType::IO, "failed to read `%s`", absolute_path);
            return false;
        }

        lexer.reset();
        file_data = std::move(data);
        lexer = std::make_unique<Lexer<ExpressionLexer>>(file_data);
        return true;
    }

    bool FileParser::bind_file() {
        if (!assign_names()) {
            return false;
        }
        for (std::size_t i = 0; i < constexprs.size(); ++i) {
            for (std::size_t j = i + 1; j < constexprs.size(); ++j) {
                if (constexprs[i]->id_ != constexprs[j]->id_) {
                    continue;
                }
                constexprs[j]->report_error(ErrorType::SEMANTIC, "constexpr `%s` number `%u` duplicates constexpr `%s`", constexprs[j]->name, static_cast<unsigned>(constexprs[j]->id_), constexprs[i]->name);
                return false;
            }
        }
        // T4: register-all then schema bind (align generated). No Parser WAIT loops.
        if (!register_symbols()) {
            return false;
        }
        if (!bind_aliases()) {
            return false;
        }
        sync_base_identity();
        if (!publish_file(pool->schema_pool(), *this)) {
            return false;
        }
        if (!shark::bind_file(this)) {
            return false;
        }
        if (!resolve_enum_constexprs()) {
            return false;
        }
        if (!bind_annotations()) {
            return false;
        }
        // Schema bind filled type_; mark Parser bind flags for Registry accounting.
        for (PrimitiveParser* node : primitives) {
            node->bind = true;
        }
        for (EnumParser* node : enums) {
            node->bind = true;
            for (EnumValueParser* value : node->values) {
                value->bind = true;
            }
        }
        for (StructParser* node : structs) {
            std::function<void(StructParser*)> mark = [&](StructParser* s) {
                s->bind = true;
                for (FieldParser* field : s->fields) {
                    field->bind = true;
                    field->type_ = field->type_ref_.type_;
                }
                for (EnumParser* child : s->nested_enums) {
                    child->bind = true;
                    for (EnumValueParser* value : child->values) {
                        value->bind = true;
                    }
                }
                for (StructParser* child : s->nested_types) {
                    mark(child);
                }
            };
            mark(node);
        }
        for (FieldParser* node : constexprs) {
            node->bind = true;
            node->type_ = node->type_ref_.type_;
        }
        for (FunctionParser* node : functions) {
            node->bind = true;
            node->ret_type_ = node->return_type_.type_;
            for (FieldParser* param : node->params) {
                param->bind = true;
                param->type_ = param->type_ref_.type_;
            }
        }
        for (ServletParser* node : servlets) {
            node->bind = true;
            for (FunctionParser* method : node->method) {
                method->bind = true;
                method->ret_type_ = method->return_type_.type_;
                for (FieldParser* param : method->params) {
                    param->bind = true;
                    param->type_ = param->type_ref_.type_;
                }
            }
        }
        bind = true;
        is_bind_ = true;
        return shark::run_pass_check(this);
    }

    bool FileParser::register_enum(EnumParser* node) {
        for (EnumValueParser* value : node->values) {
            if (!value->emit_to_pool()) {
                return false;
            }
        }
        return node->emit_to_pool();
    }

    bool FileParser::register_struct(StructParser* node) {
        for (AnnotationParser* annotation : node->annotations) {
            if (annotation->classify != "builtin" || annotation->key != "phy_type") {
                continue;
            }
            const auto* text = annotation->object == nullptr
                ? nullptr
                : std::get_if<std::string_view>(&annotation->object->value);
            if (text == nullptr || text->size() < 2) {
                node->report_error(ErrorType::SEMANTIC, "struct `%s` physical type is missing", node->name);
                return false;
            }
            std::string_view phy_name = text->substr(1, text->size() - 2);
            std::optional<PhysicalType> phy = physical_type(phy_name);
            if (!phy.has_value()) {
                node->report_error(ErrorType::SEMANTIC, "struct `%s` physical type `%s` is unknown", node->name, phy_name);
                return false;
            }
            node->phy_type_ = *phy;
            node->builtin = true;
        }
        for (std::size_t i = 0; i < node->fields.size(); ++i) {
            for (std::size_t j = i + 1; j < node->fields.size(); ++j) {
                if (node->fields[i]->id_ != node->fields[j]->id_) {
                    continue;
                }
                node->report_error(ErrorType::SEMANTIC, "field `%s` number `%u` duplicates field `%s`", node->fields[j]->name, static_cast<unsigned>(node->fields[j]->id_), node->fields[i]->name);
                return false;
            }
        }
        for (EnumParser* child : node->nested_enums) {
            if (!register_enum(child)) {
                return false;
            }
        }
        for (StructParser* child : node->nested_types) {
            if (!register_struct(child)) {
                return false;
            }
        }
        for (FieldParser* field : node->fields) {
            if (!field->emit_to_pool()) {
                return false;
            }
        }
        // Nested aliases registered in bind_aliases after targets resolve.
        return node->emit_to_pool();
    }

    bool FileParser::register_function(FunctionParser* node) {
        for (FieldParser* param : node->params) {
            if (!param->emit_to_pool()) {
                return false;
            }
        }
        return node->emit_to_pool();
    }

    bool FileParser::register_symbols() {
        for (PrimitiveParser* node : primitives) {
            node->bind = true;
            if (!node->emit_to_pool()) {
                return false;
            }
        }
        for (EnumParser* node : enums) {
            if (!register_enum(node)) {
                return false;
            }
        }
        for (StructParser* node : structs) {
            if (!register_struct(node)) {
                return false;
            }
        }
        for (FieldParser* node : constexprs) {
            if (!node->emit_to_pool()) {
                return false;
            }
        }
        for (FunctionParser* node : functions) {
            if (!register_function(node)) {
                return false;
            }
        }
        for (ServletParser* node : servlets) {
            if (!node->emit_to_pool()) {
                return false;
            }
            for (FunctionParser* method : node->method) {
                if (!register_function(method)) {
                    return false;
                }
            }
        }
        return true;
    }

    bool FileParser::take_package() {
        for (PackageParser* node : packages) {
            if (!node->classify.empty()) {
                continue;
            }
            std::string_view raw = node->package;
            if (raw.size() < 2) {
                report_error(ErrorType::SEMANTIC, "package name is empty");
                return false;
            }
            package.assign(raw.data() + 1, raw.size() - 2);
            package_ = package;
            return true;
        }
        report_error(ErrorType::MISSING, "file `%s` has no package", path);
        return false;
    }

    bool FileParser::assign_symbol(SymbolNode* symbol, std::string_view scope, std::vector<std::string>& seen) {
        if (scope.empty()) {
            symbol->full_name_without_package.assign(symbol->name.data(), symbol->name.size());
        } else {
            symbol->full_name_without_package.clear();
            symbol->full_name_without_package.append(scope);
            symbol->full_name_without_package.push_back('.');
            symbol->full_name_without_package.append(symbol->name);
        }
        symbol->full_name = package;
        symbol->full_name.push_back('.');
        symbol->full_name += symbol->full_name_without_package;
        symbol->sync_base_identity();

        for (const std::string& existing : seen) {
            if (existing == symbol->full_name) {
                report_error(ErrorType::SEMANTIC, "duplicate symbol `%s`", symbol->full_name);
                return false;
            }
        }
        seen.push_back(symbol->full_name);
        return true;
    }

    bool FileParser::assign_enum(EnumParser* node, std::string_view scope, std::vector<std::string>& seen) {
        if (!assign_symbol(node, scope, seen)) {
            return false;
        }
        std::string_view value_scope = node->is_class_ ? std::string_view(node->full_name_without_package) : scope;
        for (EnumValueParser* value : node->values) {
            if (!assign_symbol(value, value_scope, seen)) {
                return false;
            }
        }
        return true;
    }

    bool FileParser::assign_struct(StructParser* node, std::string_view scope, std::vector<std::string>& seen) {
        if (!assign_symbol(node, scope, seen)) {
            return false;
        }
        std::string_view nested = node->full_name_without_package;
        for (EnumParser* child : node->nested_enums) {
            if (!assign_enum(child, nested, seen)) {
                return false;
            }
        }
        for (StructParser* child : node->nested_types) {
            if (!assign_struct(child, nested, seen)) {
                return false;
            }
        }
        for (FieldParser* field : node->fields) {
            if (!assign_symbol(field, nested, seen)) {
                return false;
            }
        }
        for (AliasParser* alias : node->aliases) {
            if (!assign_symbol(alias, nested, seen)) {
                return false;
            }
        }
        return true;
    }

    void append_signature_type(std::string& out, const TypeName& type, const std::vector<std::string_view>& slots) {
        if (type.arguments_.empty()) {
            for (std::size_t i = 0; i < slots.size(); ++i) {
                if (slots[i] != type.name_) {
                    continue;
                }
                out.push_back('$');
                out += std::to_string(i);
                return;
            }
        }
        out.append(type.name_.data(), type.name_.size());
        if (type.arguments_.empty()) {
            return;
        }
        out.push_back('<');
        for (std::size_t i = 0; i < type.arguments_.size(); ++i) {
            if (i != 0) {
                out.push_back(',');
            }
            append_signature_type(out, type.arguments_[i], slots);
        }
        out.push_back('>');
    }

    bool FileParser::assign_function(FunctionParser* node, std::string_view scope, std::vector<std::string>& seen) {
        std::vector<std::string_view> slots;
        if (node->servlet != nullptr) {
            for (const TypeName& parameter : node->servlet->declared_name.arguments_) {
                slots.push_back(parameter.name_);
            }
        }
        for (const TypeName& parameter : node->parameters) {
            slots.push_back(parameter.name_);
        }

        std::string qualified;
        if (!scope.empty()) {
            qualified.append(scope);
            if (node->servlet != nullptr && !node->servlet->declared_name.arguments_.empty()) {
                qualified.push_back('<');
                for (std::size_t i = 0; i < node->servlet->declared_name.arguments_.size(); ++i) {
                    if (i != 0) {
                        qualified.push_back(',');
                    }
                    qualified.push_back('$');
                    qualified += std::to_string(i);
                }
                qualified.push_back('>');
            }
            qualified.push_back('.');
        }
        qualified.append(node->name.data(), node->name.size());
        qualified.push_back('(');
        for (std::size_t i = 0; i < node->params.size(); ++i) {
            if (i != 0) {
                qualified.push_back(',');
            }
            append_signature_type(qualified, node->params[i]->type_ref_, slots);
        }
        qualified.push_back(')');

        node->full_name_without_package = qualified;
        node->full_name = package;
        node->full_name.push_back('.');
        node->full_name += node->full_name_without_package;
        node->sync_base_identity();
        for (const std::string& existing : seen) {
            if (existing == node->full_name) {
                report_error(ErrorType::SEMANTIC, "duplicate symbol `%s`", node->full_name);
                return false;
            }
        }
        seen.push_back(node->full_name);

        std::string_view nested = node->full_name_without_package;
        for (FieldParser* param : node->params) {
            if (!assign_symbol(param, nested, seen)) {
                return false;
            }
        }
        return true;
    }

    bool FileParser::assign_servlet(ServletParser* node, std::string_view scope, std::vector<std::string>& seen) {
        if (!assign_symbol(node, scope, seen)) {
            return false;
        }
        std::string_view nested = node->full_name_without_package;
        for (FunctionParser* method : node->method) {
            if (!assign_function(method, nested, seen)) {
                return false;
            }
        }
        return true;
    }

    bool FileParser::assign_names() {
        if (!take_package()) {
            return false;
        }
        std::vector<std::string> seen;
        for (EnumParser* node : enums) {
            if (!assign_enum(node, {}, seen)) {
                return false;
            }
        }
        for (StructParser* node : structs) {
            if (!assign_struct(node, {}, seen)) {
                return false;
            }
        }
        for (PrimitiveParser* node : primitives) {
            if (!assign_symbol(node, {}, seen)) {
                return false;
            }
        }
        for (ServletParser* node : servlets) {
            if (!assign_servlet(node, {}, seen)) {
                return false;
            }
        }
        for (FunctionParser* node : functions) {
            if (!assign_function(node, {}, seen)) {
                return false;
            }
        }
        for (FieldParser* node : constexprs) {
            if (!assign_symbol(node, {}, seen)) {
                return false;
            }
        }
        for (AliasParser* node : aliases) {
            if (!assign_symbol(node, {}, seen)) {
                return false;
            }
        }
        name = path;
        full_name = package;
        full_name_without_package = package;
        sync_base_identity();
        return true;
    }

    namespace {

        bool same_name(const SymbolNode* symbol, std::string_view name) {
            return symbol->full_name == name || symbol->full_name_without_package == name;
        }

        FieldParser* find_constexpr_in(const StructParser* node, std::string_view name) {
            for (FieldParser* field : node->fields) {
                if (field->label_ == FieldLabel::CONSTEXPR && same_name(field, name)) {
                    return field;
                }
            }
            for (StructParser* child : node->nested_types) {
                if (FieldParser* found = find_constexpr_in(child, name)) {
                    return found;
                }
            }
            return nullptr;
        }

        bool is_scalar_type(SymbolNode* node) {
            if (node == nullptr) {
                return false;
            }
            PhysicalType phy = PhysicalType::VOID;
            if (node->node_type == SymbolType::PRIMITIVE) {
                phy = static_cast<PrimitiveParser*>(node)->phy_type_;
            } else if (node->node_type == SymbolType::STRUCT && static_cast<StructParser*>(node)->builtin) {
                phy = static_cast<StructParser*>(node)->phy_type_;
            } else {
                return false;
            }
            switch (phy) {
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
                return true;
            default:
                return false;
            }
        }

    }  // namespace

    SymbolNode* FileParser::find_local_struct(const StructParser* node, std::string_view name) const {
        if (same_name(node, name)) {
            return const_cast<StructParser*>(node);
        }
        for (EnumParser* child : node->nested_enums) {
            if (same_name(child, name)) {
                return child;
            }
        }
        for (StructParser* child : node->nested_types) {
            if (SymbolNode* found = find_local_struct(child, name)) {
                return found;
            }
        }
        for (AliasParser* alias : node->aliases) {
            if (same_name(alias, name)) {
                return alias;
            }
        }
        return nullptr;
    }

    SymbolNode* FileParser::find_local(std::string_view name) const {
        for (EnumParser* node : enums) {
            if (same_name(node, name)) {
                return node;
            }
        }
        for (PrimitiveParser* node : primitives) {
            if (same_name(node, name)) {
                return node;
            }
        }
        for (StructParser* node : structs) {
            if (SymbolNode* found = find_local_struct(node, name)) {
                return found;
            }
        }
        for (ServletParser* node : servlets) {
            if (same_name(node, name)) {
                return node;
            }
        }
        for (AliasParser* node : aliases) {
            if (same_name(node, name)) {
                return node;
            }
        }
        return nullptr;
    }

    FieldParser* FileParser::find_constexpr(std::string_view name) const {
        for (FieldParser* field : constexprs) {
            if (same_name(field, name)) {
                return field;
            }
        }
        for (const StructParser* node : structs) {
            if (FieldParser* found = find_constexpr_in(node, name)) {
                return found;
            }
        }
        return nullptr;
    }

    SymbolNode* FileParser::find_type(std::string_view name) const {
        SymbolNode* symbol = pool->get_symbol(name);
        if (symbol != nullptr) {
            return symbol;
        }
        return find_local(name);
    }

    namespace {

        const std::vector<TypeName>* generic_parameters(SymbolNode* symbol) {
            if (symbol == nullptr) {
                return nullptr;
            }
            if (symbol->node_type == SymbolType::STRUCT) {
                auto* type = static_cast<StructParser*>(symbol);
                if (!type->generic_) {
                    return nullptr;
                }
                return &type->declared_name.arguments_;
            }
            if (symbol->node_type == SymbolType::SERVLET) {
                auto* type = static_cast<ServletParser*>(symbol);
                if (type->declared_name.arguments_.empty()) {
                    return nullptr;
                }
                return &type->declared_name.arguments_;
            }
            return nullptr;
        }

    }  // namespace

    SymbolNode* FileParser::find_type(const TypeName& type) const {
        SymbolNode* symbol = find_type(type.name_);
        if (symbol == nullptr) {
            return nullptr;
        }
        const std::vector<TypeName>* parameters = generic_parameters(symbol);
        if (type.arguments_.empty()) {
            if (parameters != nullptr) {
                return nullptr;
            }
            return symbol;
        }
        if (parameters == nullptr || parameters->size() != type.arguments_.size()) {
            return nullptr;
        }
        return symbol;
    }

    bool FileParser::bind_alias_struct(StructParser* node, bool& progress, bool& pending) {
        for (StructParser* child : node->nested_types) {
            if (!bind_alias_struct(child, progress, pending)) {
                return false;
            }
        }
        for (AliasParser* alias : node->aliases) {
            if (alias->bind) {
                continue;
            }
            if (!alias->bind_alias()) {
                return false;
            }
            if (alias->bind) {
                progress = true;
            } else {
                pending = true;
            }
        }
        return true;
    }

    bool FileParser::bind_aliases() {
        while (true) {
            bool progress = false;
            bool pending = false;
            if (!bind_alias_struct_list(progress, pending)) {
                return false;
            }
            if (!pending) {
                return true;
            }
            if (!progress) {
                report_error(ErrorType::SEMANTIC, "alias target was not bound in `%s`", path);
                return false;
            }
        }
    }

    bool FileParser::bind_alias_struct_list(bool& progress, bool& pending) {
        for (AliasParser* alias : aliases) {
            if (alias->bind) {
                continue;
            }
            if (!alias->bind_alias()) {
                return false;
            }
            if (alias->bind) {
                progress = true;
            } else {
                pending = true;
            }
        }
        for (StructParser* node : structs) {
            if (!bind_alias_struct(node, progress, pending)) {
                return false;
            }
        }
        return true;
    }

    SymbolNode* FileParser::concrete_type(SymbolNode* symbol) const {
        SymbolNode* current = symbol;
        while (current != nullptr && current->node_type == SymbolType::ALIAS) {
            auto* alias = static_cast<AliasParser*>(current);
            if (!alias->bind || alias->target == nullptr) {
                return current;
            }
            current = const_cast<SymbolNode*>(alias->target);
            if (current == symbol) {
                return symbol;
            }
        }
        return current;
    }

    bool FileParser::resolve_enum_constexprs_in(EnumParser* node) {
        for (EnumValueParser* value : node->values) {
            if (value->constexpr_ref.empty()) {
                value->bind = true;
                continue;
            }
            FieldParser* field = find_constexpr(value->constexpr_ref);
            if (field == nullptr) {
                value->report_error(ErrorType::SEMANTIC, "enum value `%s` constexpr `%s` was not found", value->name, value->constexpr_ref);
                return false;
            }
            const TypeInfo* type = field->type_ != nullptr ? field->type_ : field->type_ref_.type_;
            if (type == nullptr || type->symbol_type_ != SymbolType::PRIMITIVE) {
                value->report_error(ErrorType::SEMANTIC, "enum value `%s` constexpr `%s` is not an integer", value->name, value->constexpr_ref);
                return false;
            }
            switch (static_cast<const PrimitiveBase*>(type)->phy_type_) {
                case PhysicalType::INT8:
                case PhysicalType::UINT8:
                case PhysicalType::INT16:
                case PhysicalType::UINT16:
                case PhysicalType::INT32:
                case PhysicalType::UINT32:
                case PhysicalType::INT64:
                case PhysicalType::UINT64:
                    break;
                default:
                    value->report_error(ErrorType::SEMANTIC, "enum value `%s` constexpr `%s` is not an integer", value->name, value->constexpr_ref);
                    return false;
            }
            if (field->default_value == nullptr || !std::holds_alternative<int64_t>(field->default_value->value)) {
                value->report_error(ErrorType::SEMANTIC, "enum value `%s` constexpr `%s` is not an integer constant", value->name, value->constexpr_ref);
                return false;
            }
            value->value_ = std::get<int64_t>(field->default_value->value);
            value->constexpr_field = field;
            value->constexpr_field_ = field;
            value->bind = true;
        }
        node->bind = true;
        return true;
    }

    bool FileParser::resolve_enum_constexprs_in_struct(StructParser* node) {
        for (EnumParser* child : node->nested_enums) {
            if (!resolve_enum_constexprs_in(child)) {
                return false;
            }
        }
        for (StructParser* child : node->nested_types) {
            if (!resolve_enum_constexprs_in_struct(child)) {
                return false;
            }
        }
        return true;
    }

    bool FileParser::resolve_enum_constexprs() {
        for (EnumParser* node : enums) {
            if (!resolve_enum_constexprs_in(node)) {
                return false;
            }
        }
        for (StructParser* node : structs) {
            if (!resolve_enum_constexprs_in_struct(node)) {
                return false;
            }
        }
        return true;
    }

    bool FileParser::bind_annotations() {
        std::function<bool(const std::vector<AnnotationParser*>&)> bind_list;
        std::function<bool(StructParser*)> bind_struct;
        std::function<bool(EnumParser*)> bind_enum;
        std::function<bool(const std::vector<FieldParser*>&)> bind_fields;

        bind_list = [](const std::vector<AnnotationParser*>& list) {
            for (AnnotationParser* node : list) {
                if (node != nullptr && !node->bind_typed()) {
                    return false;
                }
            }
            return true;
        };
        bind_fields = [&](const std::vector<FieldParser*>& fields) {
            for (FieldParser* field : fields) {
                if (!bind_list(field->annotations)) {
                    return false;
                }
            }
            return true;
        };
        bind_enum = [&](EnumParser* node) {
            if (!bind_list(node->annotations)) {
                return false;
            }
            for (EnumValueParser* value : node->values) {
                if (!bind_list(value->annotations)) {
                    return false;
                }
            }
            return true;
        };
        bind_struct = [&](StructParser* node) {
            if (!bind_list(node->annotations)) {
                return false;
            }
            if (!bind_fields(node->fields)) {
                return false;
            }
            for (EnumParser* child : node->nested_enums) {
                if (!bind_enum(child)) {
                    return false;
                }
            }
            for (AliasParser* alias : node->aliases) {
                if (!bind_list(alias->annotations)) {
                    return false;
                }
            }
            for (StructParser* child : node->nested_types) {
                if (!bind_struct(child)) {
                    return false;
                }
            }
            return true;
        };

        if (!bind_list(annotations)) {
            return false;
        }
        for (ImportParser* node : imports) {
            if (!bind_list(node->annotations)) {
                return false;
            }
        }
        for (EnumParser* node : enums) {
            if (!bind_enum(node)) {
                return false;
            }
        }
        for (StructParser* node : structs) {
            if (!bind_struct(node)) {
                return false;
            }
        }
        for (AliasParser* alias : aliases) {
            if (!bind_list(alias->annotations)) {
                return false;
            }
        }
        if (!bind_fields(constexprs)) {
            return false;
        }
        for (FunctionParser* node : functions) {
            if (!bind_list(node->annotations) || !bind_fields(node->params)) {
                return false;
            }
        }
        for (ServletParser* node : servlets) {
            if (!bind_list(node->annotations)) {
                return false;
            }
            for (FunctionParser* method : node->method) {
                if (!bind_list(method->annotations) || !bind_fields(method->params)) {
                    return false;
                }
            }
        }
        return true;
    }


    /// The file must start with edition. Package is a top-level element.
    bool FileParser::parse_header() {
        if (!lexer) {
            report_error(ErrorType::INTERNAL, "lexer is null");
            return false;
        }

        lexer->consume_white_space(true);
        edition = pool->create_node<EditionParser>(this);
        auto* edition_leading = pool->create_node<CommentParser>(this);
        if (!edition_leading->parse_leading(*lexer)) {
            return false;
        }
        if (!edition_leading->empty()) {
            edition->leading_comment = edition_leading;
        }
        return edition->parse(*lexer);
    }

    bool FileParser::parse_leading(std::vector<CommentParser*>& comments, std::vector<AnnotationParser*>& annotations) {
        while (true) {
            auto* comment = pool->create_node<CommentParser>(this);
            if (!comment->parse_leading(*lexer)) {
                return false;
            }
            if (!comment->empty()) {
                comments.push_back(comment);
            }

            auto t = lexer->look_at();
            if (t.is_error()) {
                report_error(ErrorType::SYNTAX, "%s", get_error_token_description(t.type));
                return false;
            }
            if (t.type == TokenType::EndOfStream) {
                return true;
            }
            if (t.type == TokenType::BareWord && t == "annotation") {
                auto* annotation = pool->create_node<AnnotationParser>(this);
                if (!annotation->parse(*lexer)) {
                    return false;
                }
                if (annotation->file_level_) {
                    this->annotations.push_back(annotation);
                } else {
                    annotations.push_back(annotation);
                }
                continue;
            }
            return true;
        }
    }

    bool FileParser::parse() {
        if (!parse_header()) {
            return false;
        }

        while (true) {
            lexer->consume_white_space(true);
            std::vector<CommentParser*> comments;
            std::vector<AnnotationParser*> annotations;
            if (!parse_leading(comments, annotations)) {
                return false;
            }

            auto t = lexer->look_at();
            if (t.type == TokenType::EndOfStream) {
                return true;
            }
            if (t.is_error()) {
                report_error(ErrorType::SYNTAX, "%s", get_error_token_description(t.type));
                return false;
            }
            if (t.type == TokenType::BareWord && t == "package") {
                auto* package = pool->create_node<PackageParser>(this);
                if (!comments.empty()) {
                    package->leading_comment = comments.front();
                }
                if (!package->parse(*lexer)) {
                    return false;
                }
                packages.push_back(package);
                packages_.push_back(package);
                continue;
            }
            if (t.type == TokenType::BareWord && t == "enum") {
                auto* enum_node = pool->create_symbol<EnumParser>(this);
                enum_node->leading_comment = std::move(comments);
                enum_node->annotations = std::move(annotations);
                if (!enum_node->parse(*lexer)) {
                    return false;
                }
                enums.push_back(enum_node);
                enums_.push_back(enum_node);
                continue;
            }
            if (t.type == TokenType::BareWord && t == kTypeKey) {
                const SourceLocation type_location = {t.line, t.column};
                lexer->consume();
                lexer->consume_white_space(true);
                const Token& next = lexer->look_at();
                if (next.is_error()) {
                    report_error(ErrorType::SYNTAX, "%s", get_error_token_description(next.type));
                    return false;
                }
                if (next.type == TokenType::BareWord && next == kStructKey) {
                    auto* struct_node = pool->create_symbol<StructParser>(this);
                    struct_node->leading_comment = std::move(comments);
                    struct_node->annotations = std::move(annotations);
                    struct_node->is_type_ = true;
                    struct_node->start_location = type_location;
                    if (!struct_node->parse(*lexer)) {
                        return false;
                    }
                    struct_node->start_location = type_location;
                    structs.push_back(struct_node);
                    structs_.push_back(struct_node);
                    continue;
                }
                if (next.type == TokenType::BareWord && next == kUnionKey) {
                    report_error(ErrorType::SYNTAX, "expected a type name, but got `%s`", next.view());
                    return false;
                }
                auto* primitive = pool->create_symbol<PrimitiveParser>(this);
                primitive->leading_comment = std::move(comments);
                primitive->annotations = std::move(annotations);
                primitive->start_location = type_location;
                if (!primitive->parse(*lexer)) {
                    return false;
                }
                primitives.push_back(primitive);
                primitives_.push_back(primitive);
                continue;
            }
            if (t.type == TokenType::BareWord && (t == kStructKey || t == kUnionKey)) {
                auto* struct_node = pool->create_symbol<StructParser>(this);
                struct_node->leading_comment = std::move(comments);
                struct_node->annotations = std::move(annotations);
                if (!struct_node->parse(*lexer)) {
                    return false;
                }
                structs.push_back(struct_node);
                structs_.push_back(struct_node);
                continue;
            }
            if (t.type == TokenType::BareWord && t == kConstExprKey) {
                auto* constant = pool->create_symbol<FieldParser>(this);
                constant->leading_comment = std::move(comments);
                constant->annotations = std::move(annotations);
                if (!constant->parse(*lexer)) {
                    return false;
                }
                constexprs.push_back(constant);
                constexprs_.push_back(constant);
                continue;
            }
            if (t.type == TokenType::BareWord && t == kFunctionKey) {
                auto* function = pool->create_symbol<FunctionParser>(this);
                function->leading_comment = std::move(comments);
                function->annotations = std::move(annotations);
                if (!function->parse(*lexer)) {
                    return false;
                }
                functions.push_back(function);
                functions_.push_back(function);
                continue;
            }
            if (t.type == TokenType::BareWord && t == kServletKey) {
                auto* servlet = pool->create_symbol<ServletParser>(this);
                servlet->leading_comment = std::move(comments);
                servlet->annotations = std::move(annotations);
                if (!servlet->parse(*lexer)) {
                    return false;
                }
                servlets.push_back(servlet);
                servlets_.push_back(servlet);
                continue;
            }
            if (t.type == TokenType::BareWord && (t == kUsingKey || t == kTypeDefKey)) {
                auto* alias = pool->create_symbol<AliasParser>(this);
                alias->leading_comment = std::move(comments);
                alias->annotations = std::move(annotations);
                if (!alias->parse(*lexer)) {
                    return false;
                }
                aliases.push_back(alias);
                aliases_.push_back(alias);
                continue;
            }
            if (t.type == TokenType::BareWord && t == kImportKey) {
                auto* import_node = pool->create_node<ImportParser>(this);
                if (!comments.empty()) {
                    import_node->leading_comment = comments.front();
                }
                import_node->annotations = std::move(annotations);
                if (!import_node->parse(*lexer)) {
                    return false;
                }
                imports.push_back(import_node);
                imports_.push_back(import_node);
                continue;
            }

            report_error(ErrorType::SYNTAX, "expected `package`, `enum`, `struct`, `union`, `servlet`, `function`, `constexpr`, `using`, `typedef` or `import`, but got `%s`", t.view());
            return false;
        }
    }
}  // namespace shark::parser

