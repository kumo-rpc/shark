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

#include <shark/schema/constrain.h>
#include <shark/schema/schema_pool_api.h>
#include <shark/common/clog.h>

#include <set>
#include <string>
#include <string_view>
#include <variant>

namespace shark {

    namespace {

        bool has_trait(const TypeInfo* type, std::string_view trait) {
            if (type == nullptr) {
                return false;
            }
            for (AnnotationBase* annotation : type->annotations_) {
                if (annotation == nullptr || annotation->classify_ != "builtin" || annotation->key_ != "traits") {
                    continue;
                }
                if (annotation->value_ == nullptr) {
                    continue;
                }
                if (!std::holds_alternative<ConstValue::List>(annotation->value_->value_)) {
                    continue;
                }
                for (ConstValue* element : std::get<ConstValue::List>(annotation->value_->value_).elements_) {
                    if (element == nullptr) {
                        continue;
                    }
                    if (!std::holds_alternative<std::string>(element->value_)) {
                        continue;
                    }
                    if (std::get<std::string>(element->value_) == trait) {
                        return true;
                    }
                }
            }
            return false;
        }

        const TypeInfo* unwrap_type(const TypeInfo* type) {
            for (int guard = 0; type != nullptr && guard < 32; ++guard) {
                const TypeInfo* next = nullptr;
                if (type->symbol_type_ == SymbolType::TYPE_ALIAS) {
                    next = static_cast<const TypeAlias*>(type)->target_;
                } else {
                    break;
                }
                if (next == nullptr || next == type) {
                    return nullptr;
                }
                type = next;
            }
            if (type != nullptr && type->symbol_type_ == SymbolType::TYPE_ALIAS) {
                return nullptr;
            }
            return type;
        }

        SymbolBase* unwrap_symbol(SymbolBase* symbol) {
            return const_cast<TypeInfo*>(unwrap_type(static_cast<const TypeInfo*>(symbol)));
        }

    }  // namespace

    bool is_integer(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && has_trait(type, "is_integer"); }
    bool is_void(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && has_trait(type, "is_void"); }
    bool is_primitive(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && has_trait(type, "is_primitive"); }
    bool is_pod(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && has_trait(type, "is_pod"); }
    bool is_signed(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && has_trait(type, "is_signed"); }
    bool is_numeric(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && has_trait(type, "is_numeric"); }
    bool is_container(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::STRUCT && has_trait(type, "is_container"); }
    bool is_string(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::PRIMITIVE && type->phy_type_ == PhysicalType::STRING; }
    bool is_constexpr(const TypeInfo *type) { return is_primitive(type) && !is_string(type); }
    bool is_list(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::STRUCT && type->phy_type_ == PhysicalType::LIST; }
    bool is_map(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::STRUCT && type->phy_type_ == PhysicalType::MAP; }
    bool is_set(const TypeInfo *type) { type = unwrap_type(type); return type != nullptr && type->symbol_type_ == SymbolType::STRUCT && type->phy_type_ == PhysicalType::SET; }

    bool type_is_integer(const SchemaType *type) { return is_integer(type); }
    bool type_is_void(const SchemaType *type) { return is_void(type); }
    bool type_is_primitive(const SchemaType *type) { return is_primitive(type); }
    bool type_is_pod(const SchemaType *type) { return is_pod(type); }
    bool type_is_signed(const SchemaType *type) { return is_signed(type); }
    bool type_is_numeric(const SchemaType *type) { return is_numeric(type); }
    bool type_is_container(const SchemaType *type) { return is_container(type); }
    bool type_is_string(const SchemaType *type) { return is_string(type); }
    bool type_is_constexpr(const SchemaType *type) {
        const TypeInfo* underlying = unwrap_type(type);
        if (underlying != nullptr && underlying->symbol_type_ == SymbolType::ENUM) {
            return true;
        }
        return is_constexpr(type);
    }
    bool type_is_list(const SchemaType *type) { return is_list(type); }
    bool type_is_map(const SchemaType *type) { return is_map(type); }
    bool type_is_set(const SchemaType *type) { return is_set(type); }

    void register_constrain(SchemaPoolBase *pool) {
        pool->add_constrain("is_integer", is_integer);
        pool->add_constrain("is_void", is_void);
        pool->add_constrain("is_primitive", is_primitive);
        pool->add_constrain("is_pod", is_pod);
        pool->add_constrain("is_signed", is_signed);
        pool->add_constrain("is_numeric", is_numeric);
        pool->add_constrain("is_container", is_container);
        pool->add_constrain("is_string", is_string);
        pool->add_constrain("is_constexpr", is_constexpr);
        pool->add_constrain("is_list", is_list);
        pool->add_constrain("is_map", is_map);
        pool->add_constrain("is_set", is_set);
    }

    namespace {

        SymbolBase* lookup_symbol(SchemaPoolBase* pool, const FileBase* file, const TypeName& type) {
            if (pool == nullptr || type.is_parameter_) {
                return nullptr;
            }
            SymbolBase* symbol = nullptr;
            if (!type.resolved_type_.empty()) {
                symbol = pool->get_symbol(type.resolved_type_);
                if (symbol == nullptr) {
                    const std::size_t angle = type.resolved_type_.find('<');
                    if (angle != std::string::npos && angle > 0) {
                        symbol = pool->get_symbol(type.resolved_type_.substr(0, angle));
                    }
                }
            }
            if (symbol == nullptr && !type.name_.empty()) {
                symbol = pool->get_symbol(type.name_);
            }
            if (symbol == nullptr && file != nullptr && !file->package_.empty() && !type.name_.empty()) {
                symbol = pool->get_symbol(file->package_ + "." + type.name_);
            }
            return symbol;
        }

        const StructBase* lookup_struct(SchemaPoolBase* pool, const FileBase* file, const TypeName& type) {
            SymbolBase* symbol = lookup_symbol(pool, file, type);
            if (symbol == nullptr) {
                return nullptr;
            }
            if (symbol->symbol_type_ == SymbolType::TYPE_ALIAS) {
                symbol = unwrap_symbol(symbol);
            }
            if (symbol == nullptr || symbol->symbol_type_ != SymbolType::STRUCT) {
                return nullptr;
            }
            return static_cast<const StructBase*>(symbol);
        }

        const ServletBase* lookup_servlet(SchemaPoolBase* pool, const FileBase* file, const TypeName& type) {
            SymbolBase* symbol = lookup_symbol(pool, file, type);
            if (symbol == nullptr) {
                return nullptr;
            }
            if (symbol->symbol_type_ == SymbolType::TYPE_ALIAS) {
                symbol = unwrap_symbol(symbol);
            }
            if (symbol == nullptr || symbol->symbol_type_ != SymbolType::SERVLET) {
                return nullptr;
            }
            return static_cast<const ServletBase*>(symbol);
        }

        std::string type_key(const TypeName& type) {
            if (type.type_ != nullptr && type.arguments_.empty() && !type.type_->full_name_.empty()) {
                return type.type_->full_name_;
            }
            std::string out = type.name_;
            if (type.arguments_.empty()) {
                return out;
            }
            out.push_back('<');
            for (std::size_t i = 0; i < type.arguments_.size(); ++i) {
                if (i != 0) {
                    out.append(",");
                }
                out.append(type_key(type.arguments_[i]));
            }
            out.push_back('>');
            return out;
        }

        ServletBase* instantiate_servlet(SchemaPoolBase* pool, const ServletBase* generic, const TypeName& use) {
            const std::string suffix = type_key(use).substr(use.name_.size());
            const std::string full_name = generic->full_name_ + suffix;
            if (SymbolBase* existing = pool->get_symbol(full_name)) {
                if (existing->symbol_type_ != SymbolType::SERVLET) {
                    shark::common::report_error("servlet `" + full_name + "` instantiation is not a servlet");
                    return nullptr;
                }
                return static_cast<ServletBase*>(existing);
            }
            ServletBase* instance = pool->create<ServletBase>();
            instance->symbol_type_ = SymbolType::SERVLET;
            instance->source_location_ = generic->source_location_;
            instance->name_ = use;
            instance->name_.name_ = generic->name_.name_;
            instance->full_name_ = full_name;
            instance->full_name_without_package_ = generic->full_name_without_package_ + suffix;
            instance->method_ = generic->method_;
            instance->parameters_ = generic->parameters_;
            instance->container_ = generic->container_;
            if (!pool->add_symbol(instance)) {
                shark::common::report_error("servlet `" + full_name + "` instantiation was not registered");
                return nullptr;
            }
            return instance;
        }

        StructBase* instantiate_struct(SchemaPoolBase* pool, const StructBase* generic, const TypeName& use) {
            const std::string suffix = type_key(use).substr(use.name_.size());
            const std::string full_name = generic->full_name_ + suffix;
            if (SymbolBase* existing = pool->get_symbol(full_name)) {
                if (existing->symbol_type_ != SymbolType::STRUCT) {
                    shark::common::report_error("struct `" + full_name + "` instantiation is not a struct");
                    return nullptr;
                }
                return static_cast<StructBase*>(existing);
            }
            StructBase* instance = pool->create<StructBase>();
            instance->symbol_type_ = SymbolType::STRUCT;
            instance->source_location_ = generic->source_location_;
            instance->name_ = use;
            instance->name_.name_ = generic->name_.name_;
            instance->full_name_ = full_name;
            instance->full_name_without_package_ = generic->full_name_without_package_ + suffix;
            instance->annotations_ = generic->annotations_;
            instance->fields_ = generic->fields_;
            instance->nested_types_ = generic->nested_types_;
            instance->nested_enums_ = generic->nested_enums_;
            instance->aliases_ = generic->aliases_;
            instance->phy_type_ = generic->phy_type_;
            instance->generic_ = generic->generic_;
            instance->is_type_ = generic->is_type_;
            instance->parameters_ = generic->parameters_;
            instance->is_union_ = generic->is_union_;
            instance->container_ = generic->container_;
            if (!pool->add_symbol(instance)) {
                shark::common::report_error("struct `" + full_name + "` instantiation was not registered");
                return nullptr;
            }
            return instance;
        }

        std::string located(const FileBase* file, const SourceLocation& location, std::string_view level, const std::string& message) {
            const std::string path = file == nullptr ? std::string() : file->absolute_path_;
            return path + ":" + std::to_string(location.line) + ":" + std::to_string(location.column) + " [SEMANTIC] " + std::string(level) + ": " + message;
        }

        bool eval_constrain(SchemaPoolBase* pool, const FileBase* file, const SourceLocation& location, const TypeConstraint& constraint, const TypeInfo* type) {
            switch (constraint.op_) {
                case TypeConstraint::Op::CALL: {
                    constrain_func* func = pool->get_constrain(constraint.function_.name_);
                    if (func == nullptr || !(*func)) {
                        shark::common::report_error(located(file, location, "error", "constrain `" + constraint.function_.name_ + "` was not found"));
                        return false;
                    }
                    return (*func)(type);
                }
                case TypeConstraint::Op::NOT:
                    if (constraint.operands_.empty()) {
                        return true;
                    }
                    return !eval_constrain(pool, file, location, constraint.operands_[0], type);
                case TypeConstraint::Op::AND:
                    if (constraint.operands_.size() < 2) {
                        return true;
                    }
                    return eval_constrain(pool, file, location, constraint.operands_[0], type)
                        && eval_constrain(pool, file, location, constraint.operands_[1], type);
                case TypeConstraint::Op::OR:
                    if (constraint.operands_.size() < 2) {
                        return true;
                    }
                    return eval_constrain(pool, file, location, constraint.operands_[0], type)
                        || eval_constrain(pool, file, location, constraint.operands_[1], type);
            }
            return true;
        }

        bool check_type_arguments(SchemaPoolBase* pool, const FileBase* file, const SourceLocation& location, const TypeName& use) {
            if (use.arguments_.empty() || use.is_parameter_) {
                return true;
            }
            const std::vector<TypeName>* parameters = nullptr;
            const StructBase* structured = nullptr;
            if (use.type_ != nullptr && use.type_->symbol_type_ == SymbolType::STRUCT) {
                structured = static_cast<const StructBase*>(use.type_);
            } else {
                structured = lookup_struct(pool, file, use);
            }
            if (structured != nullptr) {
                if (structured->parameters_.size() != use.arguments_.size()) {
                    shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` argument count mismatch"));
                    return false;
                }
                for (std::size_t i = 0; i < structured->parameters_.size(); ++i) {
                    const GenericParam& parameter = structured->parameters_[i];
                    const TypeName& argument = use.arguments_[i];
                    if (argument.is_parameter_ || !parameter.constraint_.has_value()) {
                        continue;
                    }
                    if (argument.type_ == nullptr) {
                        shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` argument `" + argument.name_ + "` was not bound"));
                        return false;
                    }
                    if (!eval_constrain(pool, file, location, *parameter.constraint_, argument.type_)) {
                        std::string detail = "constrain failed `" + use.name_ + "` argument `" + argument.name_ + "`";
                        shark::common::report_error(located(file, location, "error", detail));
                        return false;
                    }
                }
                return true;
            } else if (const ServletBase* servlet = lookup_servlet(pool, file, use)) {
                if (servlet->parameters_.size() != use.arguments_.size()) {
                    shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` argument count mismatch"));
                    return false;
                }
                for (std::size_t i = 0; i < servlet->parameters_.size(); ++i) {
                    const GenericParam& parameter = servlet->parameters_[i];
                    const TypeName& argument = use.arguments_[i];
                    if (argument.is_parameter_ || !parameter.constraint_.has_value()) {
                        continue;
                    }
                    if (argument.type_ == nullptr) {
                        shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` argument `" + argument.name_ + "` was not bound"));
                        return false;
                    }
                    if (!eval_constrain(pool, file, location, *parameter.constraint_, argument.type_)) {
                        shark::common::report_error(located(file, location, "error", "constrain failed `" + use.name_ + "` argument `" + argument.name_ + "`"));
                        return false;
                    }
                }
                return true;
            }
            if (parameters == nullptr) {
                shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` type was not bound"));
                return false;
            }
            if (parameters->size() != use.arguments_.size()) {
                shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` argument count mismatch"));
                return false;
            }
            for (std::size_t i = 0; i < parameters->size(); ++i) {
                const TypeName& parameter = (*parameters)[i];
                const TypeName& argument = use.arguments_[i];
                if (argument.is_parameter_ || !parameter.constraint_.has_value()) {
                    continue;
                }
                if (argument.type_ == nullptr) {
                    shark::common::report_error(located(file, location, "error", "constrain `" + use.name_ + "` argument `" + argument.name_ + "` was not bound"));
                    return false;
                }
                if (!eval_constrain(pool, file, location, *parameter.constraint_, argument.type_)) {
                    std::string detail = "constrain failed `" + use.name_ + "` argument `" + argument.name_
                        + "` type `" + argument.type_->full_name_ + "`";
                    for (const AnnotationBase* annotation : argument.type_->annotations_) {
                        if (annotation == nullptr) {
                            continue;
                        }
                        detail += " annotation `" + annotation->classify_ + "." + annotation->key_ + "`";
                        if (annotation->value_ != nullptr && std::holds_alternative<ConstValue::List>(annotation->value_->value_)) {
                            for (const ConstValue* element : std::get<ConstValue::List>(annotation->value_->value_).elements_) {
                                if (element != nullptr && std::holds_alternative<std::string>(element->value_)) {
                                    detail += " [" + std::get<std::string>(element->value_) + "]";
                                }
                            }
                        }
                    }
                    shark::common::report_debug(located(file, location, "debug", detail));
                    return false;
                }
            }
            return true;
        }

    }  // namespace

    bool check_type_name(SchemaPoolBase* pool, const FileBase* file, const SourceLocation& location, const TypeName& type) {
        if (pool == nullptr || type.arguments_.empty() || type.is_parameter_) {
            return true;
        }
        shark::common::report_debug(located(file, location, "debug", "constrain `" + type.name_ + "` arguments `" + std::to_string(type.arguments_.size()) + "`"));
        if (!check_type_arguments(pool, file, location, type)) {
            return false;
        }
        for (const TypeName& argument : type.arguments_) {
            if (!check_type_name(pool, file, location, argument)) {
                return false;
            }
        }
        return true;
    }

    namespace {

        bool check_struct(SchemaPoolBase* pool, const FileBase* file, const StructBase* node) {
            if (node == nullptr) {
                return true;
            }
            for (const FieldBase* field : node->fields_) {
                if (field != nullptr && !check_type_name(pool, file, field->source_location_, field->type_ref_)) {
                    return false;
                }
            }
            for (const StructBase* nested : node->nested_types_) {
                if (!check_struct(pool, file, nested)) {
                    return false;
                }
            }
            return true;
        }

        const TypeInfo* lookup_type(SchemaPoolBase* pool, const FileBase* file, const TypeName& type) {
            SymbolBase* symbol = lookup_symbol(pool, file, type);
            if (symbol == nullptr) {
                return nullptr;
            }
            if (symbol->symbol_type_ == SymbolType::TYPE_ALIAS) {
                symbol = unwrap_symbol(symbol);
            }
            if (symbol == nullptr) {
                return nullptr;
            }
            if (symbol->symbol_type_ != SymbolType::STRUCT
                && symbol->symbol_type_ != SymbolType::ENUM
                && symbol->symbol_type_ != SymbolType::PRIMITIVE) {
                return nullptr;
            }
            return static_cast<const TypeInfo*>(symbol);
        }

        bool bind_type_name(SchemaPoolBase* pool, const FileBase* file, TypeName& type, const SourceLocation& location) {
            if (!type.is_parameter_) {
                type.type_ = lookup_type(pool, file, type);
                if (type.type_ == nullptr) {
                    const std::string display = !type.resolved_type_.empty()
                        ? type.resolved_type_
                        : (!type.name_.empty() ? type.name_ : "<anonymous>");
                    shark::common::report_error(
                        located(file, location, "error", "type `" + display + "` was not bound"));
                    return false;
                }
            }
            for (TypeName& argument : type.arguments_) {
                if (!bind_type_name(pool, file, argument, location)) {
                    return false;
                }
            }
            if (type.type_ != nullptr && type.type_->symbol_type_ == SymbolType::STRUCT && !type.arguments_.empty()) {
                const StructBase* generic = static_cast<const StructBase*>(type.type_);
                if (generic->generic_) {
                    if (!check_type_arguments(pool, file, location, type)) {
                        return false;
                    }
                    StructBase* instance = instantiate_struct(pool, generic, type);
                    if (instance == nullptr) {
                        return false;
                    }
                    type.type_ = instance;
                }
            }
            return true;
        }

        bool bind_field(SchemaPoolBase* pool, const FileBase* file, FieldBase* field) {
            if (field == nullptr) {
                return true;
            }
            if (!bind_type_name(pool, file, field->type_ref_, field->source_location_)) {
                return false;
            }
            field->type_ = field->type_ref_.type_;
            return true;
        }

        void bind_parameter_refs(TypeName& type, const std::vector<GenericParam>& parameters) {
            // In-place Parser==Base publish may leave is_parameter_ unset; match by name.
            for (const GenericParam& parameter : parameters) {
                if (parameter.name_ == type.name_) {
                    type.is_parameter_ = true;
                    type.type_ = parameter.type_;
                    break;
                }
            }
            for (TypeName& argument : type.arguments_) {
                bind_parameter_refs(argument, parameters);
            }
        }

        bool bind_struct(SchemaPoolBase* pool, const FileBase* file, StructBase* node) {
            if (node == nullptr) {
                return true;
            }
            for (FieldBase* field : node->fields_) {
                if (field != nullptr) {
                    bind_parameter_refs(field->type_ref_, node->parameters_);
                }
            }
            for (FieldBase* field : node->fields_) {
                if (!bind_field(pool, file, field)) {
                    return false;
                }
            }
            for (StructBase* nested : node->nested_types_) {
                if (!bind_struct(pool, file, nested)) {
                    return false;
                }
            }
            return true;
        }

        bool bind_function(SchemaPoolBase* pool, const FileBase* file, FunctionBase* node) {
            if (node == nullptr) {
                return true;
            }
            for (FieldBase* field : node->params_) {
                if (field != nullptr) {
                    bind_parameter_refs(field->type_ref_, node->parameters_);
                }
            }
            bind_parameter_refs(node->return_type_, node->parameters_);
            for (FieldBase* field : node->params_) {
                if (!bind_field(pool, file, field)) {
                    return false;
                }
            }
            if (!bind_type_name(pool, file, node->return_type_, node->source_location_)) {
                return false;
            }
            node->ret_type_ = node->return_type_.type_;
            return true;
        }

        std::string param_type_key(const FieldBase* field) {
            if (field == nullptr) {
                return {};
            }
            if (field->type_ref_.is_parameter_) {
                return field->type_ref_.name_;
            }
            if (field->type_ != nullptr) {
                return field->type_->full_name_;
            }
            return field->type_ref_.name_;
        }

        bool same_method(const FunctionBase* left, const FunctionBase* right) {
            if (left == nullptr || right == nullptr || left->name_ != right->name_ || left->params_.size() != right->params_.size()) {
                return false;
            }
            for (std::size_t i = 0; i < left->params_.size(); ++i) {
                if (param_type_key(left->params_[i]) != param_type_key(right->params_[i])) {
                    return false;
                }
            }
            return true;
        }

        bool method_overrides(const ServletBase* servlet, const FunctionBase* method, std::set<const ServletBase*>& seen) {
            if (servlet == nullptr || !seen.insert(servlet).second) {
                return false;
            }
            for (const ServletBase* base : servlet->bases_) {
                if (base == nullptr) {
                    continue;
                }
                for (const FunctionBase* base_method : base->method_) {
                    if (same_method(method, base_method)) {
                        return true;
                    }
                }
                if (method_overrides(base, method, seen)) {
                    return true;
                }
            }
            return false;
        }

        bool check_servlet_override(const FileBase* file, const ServletBase* servlet) {
            for (const FunctionBase* method : servlet->method_) {
                std::set<const ServletBase*> seen;
                if (!method_overrides(servlet, method, seen)) {
                    continue;
                }
                const SourceLocation location = method == nullptr ? servlet->source_location_ : method->source_location_;
                shark::common::report_error(located(file, location, "error", "servlet method overrides base"));
                return false;
            }
            return true;
        }

        bool check_function(SchemaPoolBase* pool, const FileBase* file, const FunctionBase* node) {
            if (node == nullptr) {
                return true;
            }
            for (const FieldBase* field : node->params_) {
                if (field != nullptr && !check_type_name(pool, file, field->source_location_, field->type_ref_)) {
                    return false;
                }
            }
            return check_type_name(pool, file, node->source_location_, node->return_type_);
        }

    }  // namespace

    bool bind_schema_types(FileBase* file) {
        if (file == nullptr || file->pool_ == nullptr) {
            return false;
        }
        SchemaPoolBase* pool = file->pool_;
        for (StructBase* node : file->structs_) {
            if (!bind_struct(pool, file, node)) {
                return false;
            }
        }
        for (FieldBase* field : file->constexprs_) {
            if (!bind_field(pool, file, field)) {
                return false;
            }
        }
        for (FunctionBase* node : file->functions_) {
            if (!bind_function(pool, file, node)) {
                return false;
            }
        }
        for (ServletBase* servlet : file->servlets_) {
            if (servlet == nullptr) {
                continue;
            }
            for (std::size_t i = 0; i < servlet->base_names_.size(); ++i) {
                TypeName& base_name = servlet->base_names_[i];
                if (!bind_type_name(pool, file, base_name, servlet->source_location_)) {
                    return false;
                }
                if (base_name.arguments_.empty()) {
                    continue;
                }
                const ServletBase* generic = lookup_servlet(pool, file, base_name);
                if (generic == nullptr || generic->parameters_.empty()) {
                    continue;
                }
                if (!check_type_arguments(pool, file, servlet->source_location_, base_name)) {
                    return false;
                }
                ServletBase* instance = instantiate_servlet(pool, generic, base_name);
                if (instance == nullptr) {
                    return false;
                }
                if (i < servlet->bases_.size()) {
                    servlet->bases_[i] = instance;
                }
            }
            for (FunctionBase* node : servlet->method_) {
                if (!bind_function(pool, file, node)) {
                    return false;
                }
            }
        }
        return true;
    }

    bool run_constrain_check(const FileBase *file) {
        if (file == nullptr || file->pool_ == nullptr) {
            shark::common::report_debug("constrain check missing file");
            return false;
        }
        shark::common::report_debug(file->absolute_path_ + " constrain check");
        SchemaPoolBase* pool = file->pool_;
        for (const StructBase* node : file->structs_) {
            if (!check_struct(pool, file, node)) {
                return false;
            }
        }
        for (const FunctionBase* node : file->functions_) {
            if (!check_function(pool, file, node)) {
                return false;
            }
        }
        for (const ServletBase* servlet : file->servlets_) {
            if (servlet == nullptr) {
                continue;
            }
            for (const TypeName& base_name : servlet->base_names_) {
                if (!check_type_name(pool, file, servlet->source_location_, base_name)) {
                    return false;
                }
            }
            for (const FunctionBase* node : servlet->method_) {
                if (!check_function(pool, file, node)) {
                    return false;
                }
            }
            if (!check_servlet_override(file, servlet)) {
                return false;
            }
        }
        shark::common::report_debug(file->absolute_path_ + " constrain check success");
        return true;
    }

}  // namespace shark

