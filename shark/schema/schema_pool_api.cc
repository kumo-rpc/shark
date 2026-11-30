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

#include <shark/schema/schema_pool_api.h>

namespace shark {

    namespace {

        void append_comment_lines(std::vector<std::string>* dst, const CommentBase* comment) {
            if (comment == nullptr) {
                return;
            }
            const SchemaComment* view = SchemaComment::from(comment);
            for (uint32_t i = 0; i < view->comment_size(); ++i) {
                dst->push_back(view->comment(i));
            }
        }

        void export_comment_list(std::vector<std::string>* dst, const std::vector<CommentBase*>& comments) {
            dst->clear();
            for (const CommentBase* comment : comments) {
                append_comment_lines(dst, comment);
            }
        }

        std::string comment_text(const CommentBase* comment) {
            std::string text;
            if (comment == nullptr) {
                return text;
            }
            const SchemaComment* view = SchemaComment::from(comment);
            for (uint32_t i = 0; i < view->comment_size(); ++i) {
                if (i != 0) {
                    text.push_back('\n');
                }
                text.append(view->comment(i));
            }
            return text;
        }

        void export_type_names(std::vector<::shark::schema::TypeName>* dst, const std::vector<TypeName>& src) {
            dst->clear();
            dst->resize(src.size());
            for (size_t i = 0; i < src.size(); ++i) {
                SchemaTypeName::from(&src[i])->export_to(&(*dst)[i]);
            }
        }

        template <typename View, typename Dst, typename Src>
        void export_ptrs(std::vector<Dst>* dst, const std::vector<Src*>& src) {
            dst->clear();
            dst->reserve(src.size());
            for (Src* item : src) {
                if (item == nullptr) {
                    continue;
                }
                dst->emplace_back();
                View::from(item)->export_to(&dst->back());
            }
        }

        ::shark::schema::FieldLabel cast_label(FieldLabel label) {
            switch (label) {
                case FieldLabel::REQUIRED:
                    return ::shark::schema::FieldLabel::REQUIRED;
                case FieldLabel::OPTIONAL:
                    return ::shark::schema::FieldLabel::OPTIONAL;
                case FieldLabel::CONSTEXPR:
                    return ::shark::schema::FieldLabel::CONSTEXPR;
            }
            return ::shark::schema::FieldLabel::REQUIRED;
        }

        ::shark::schema::PhysicalType cast_phy(PhysicalType phy) {
            return static_cast<::shark::schema::PhysicalType>(static_cast<int>(phy));
        }

        ::shark::schema::EnumUnderlying cast_underlying(EnumBase::UnderlyingType underlying) {
            switch (underlying) {
                case EnumBase::UnderlyingType::NONE:
                    return ::shark::schema::EnumUnderlying::NONE;
                case EnumBase::UnderlyingType::INT8:
                    return ::shark::schema::EnumUnderlying::INT8;
                case EnumBase::UnderlyingType::UINT8:
                    return ::shark::schema::EnumUnderlying::UINT8;
                case EnumBase::UnderlyingType::INT16:
                    return ::shark::schema::EnumUnderlying::INT16;
                case EnumBase::UnderlyingType::UINT16:
                    return ::shark::schema::EnumUnderlying::UINT16;
                case EnumBase::UnderlyingType::INT32:
                    return ::shark::schema::EnumUnderlying::INT32;
                case EnumBase::UnderlyingType::UINT32:
                    return ::shark::schema::EnumUnderlying::UINT32;
            }
            return ::shark::schema::EnumUnderlying::NONE;
        }

        ::shark::schema::ConstraintOp cast_op(TypeConstraint::Op op) {
            switch (op) {
                case TypeConstraint::Op::CALL:
                    return ::shark::schema::ConstraintOp::CALL;
                case TypeConstraint::Op::NOT:
                    return ::shark::schema::ConstraintOp::NOT;
                case TypeConstraint::Op::AND:
                    return ::shark::schema::ConstraintOp::AND;
                case TypeConstraint::Op::OR:
                    return ::shark::schema::ConstraintOp::OR;
            }
            return ::shark::schema::ConstraintOp::CALL;
        }

        void export_resolved_type(::shark::schema::TypeName* out, const TypeInfo* type) {
            if (type == nullptr) {
                return;
            }
            out->resolved_type = SchemaType::from(type)->full_name();
            out->mark_resolved_type();
        }

        void export_generic_param(const GenericParam& in, ::shark::schema::GenericParam* out) {
            if (out == nullptr) {
                return;
            }
            out->name = in.name_;
            out->mark_name();
            if (in.type_ != nullptr && !in.type_->full_name_.empty()) {
                out->type = in.type_->full_name_;
                out->mark_type();
            }
            if (in.constraint_.has_value()) {
                SchemaTypeConstraint::from(&*in.constraint_)->export_to(&out->constraint);
                out->mark_constraint();
            }
            if (!in.subs_.empty()) {
                out->subs.resize(in.subs_.size());
                for (size_t i = 0; i < in.subs_.size(); ++i) {
                    export_generic_param(in.subs_[i], &out->subs[i]);
                }
                out->mark_subs();
            }
        }

    }  // namespace

    void SchemaTypeName::export_to(::shark::schema::TypeName* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->is_parameter = is_parameter_;
        out->mark_is_parameter();
        export_type_names(&out->arguments, arguments_);
        out->mark_arguments();
        if (const SchemaTypeConstraint* node = constraint()) {
            node->export_to(&out->constraint);
            out->mark_constraint();
        }
        export_resolved_type(out, type_);
    }

    void SchemaTypeConstraint::export_to(::shark::schema::TypeConstraint* out) const {
        if (out == nullptr) {
            return;
        }
        out->op = cast_op(op_);
        out->mark_op();
        if (op_ == Op::CALL) {
            out->function.name = function_.name_;
            out->function.mark_name();
            export_type_names(&out->function.arguments, function_.arguments_);
            out->function.mark_arguments();
            out->mark_function();
        }
        out->operands.clear();
        out->operands.resize(operands_.size());
        for (size_t i = 0; i < operands_.size(); ++i) {
            SchemaTypeConstraint::from(&operands_[i])->export_to(&out->operands[i]);
        }
        out->mark_operands();
    }

    void SchemaConstValue::export_to(::shark::schema::ConstValue* out) const {
        if (out == nullptr) {
            return;
        }
        switch (kind()) {
            case Kind::NONE:
                out->kind = ::shark::schema::ConstKind::NONE;
                break;
            case Kind::BOOL:
                out->kind = ::shark::schema::ConstKind::BOOL;
                out->bool_value = bool_value();
                out->mark_bool_value();
                break;
            case Kind::INT:
                out->kind = ::shark::schema::ConstKind::INT64;
                out->int_value = int_value();
                out->mark_int_value();
                break;
            case Kind::FLOAT:
                out->kind = ::shark::schema::ConstKind::FLOAT64;
                out->float_value = float_value();
                out->mark_float_value();
                break;
            case Kind::STRING:
                out->kind = ::shark::schema::ConstKind::STRING;
                out->string_value = string_value();
                out->mark_string_value();
                break;
            case Kind::IDENTIFIER:
                out->kind = ::shark::schema::ConstKind::IDENT;
                out->ident.name = identifier_name();
                out->ident.mark_name();
                if (const SchemaEnum* type = identifier_enum()) {
                    out->ident.enum_type = type->full_name();
                    out->ident.mark_enum_type();
                }
                if (const SchemaEnumValue* value = identifier_enumerator()) {
                    out->ident.enumerator = value->full_name();
                    out->ident.mark_enumerator();
                }
                out->mark_ident();
                break;
            case Kind::LIST:
                out->kind = ::shark::schema::ConstKind::LIST;
                out->elements.clear();
                for (uint32_t i = 0; i < element_size(); ++i) {
                    if (const SchemaConstValue* element = this->element(i)) {
                        out->elements.emplace_back();
                        element->export_to(&out->elements.back());
                    }
                }
                out->mark_elements();
                break;
            case Kind::MAP:
                out->kind = ::shark::schema::ConstKind::MAP;
                out->entries.clear();
                for (uint32_t i = 0; i < entry_size(); ++i) {
                    out->entries.emplace_back();
                    ::shark::schema::ConstMapEntry* entry = &out->entries.back();
                    if (const SchemaConstValue* key = entry_key(i)) {
                        key->export_to(&entry->key);
                        entry->mark_key();
                    }
                    if (const SchemaConstValue* value = entry_value(i)) {
                        value->export_to(&entry->value);
                        entry->mark_value();
                    }
                }
                out->mark_entries();
                break;
            case Kind::STRUCT:
                out->kind = ::shark::schema::ConstKind::STRUCT;
                out->fields.clear();
                for (uint32_t i = 0; i < field_size(); ++i) {
                    out->fields.emplace_back();
                    ::shark::schema::ConstStructField* field = &out->fields.back();
                    if (const SchemaField* source = this->field(i)) {
                        field->field = source->name();
                    }
                    field->mark_field();
                    if (const SchemaConstValue* value = field_value(i)) {
                        value->export_to(&field->value);
                        field->mark_value();
                    }
                }
                out->mark_fields();
                break;
        }
        out->mark_kind();
    }

    void SchemaPackage::export_to(::shark::schema::Package* out) const {
        if (out == nullptr) {
            return;
        }
        out->classify = classify_;
        out->mark_classify();
        out->package = package_;
        out->mark_package();
        if (leading_comment_ != nullptr) {
            out->leading_comments.clear();
            append_comment_lines(&out->leading_comments, leading_comment_);
            out->mark_leading_comments();
        }
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaAnnotation::export_to(::shark::schema::Annotation* out) const {
        if (out == nullptr) {
            return;
        }
        out->classify = classify_;
        out->mark_classify();
        out->key = key_;
        out->mark_key();
        SchemaTypeName::from(&type_name_)->export_to(&out->type_name);
        out->mark_type_name();
        if (const SchemaConstValue* node = value()) {
            node->export_to(&out->value);
            out->mark_value();
        }
        out->file_level = file_level_;
        out->mark_file_level();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaImport::export_to(::shark::schema::Import* out) const {
        if (out == nullptr) {
            return;
        }
        out->classify = classify_;
        out->mark_classify();
        out->path = path_;
        out->mark_path();
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        if (leading_comment_ != nullptr) {
            out->leading_comments.clear();
            append_comment_lines(&out->leading_comments, leading_comment_);
            out->mark_leading_comments();
        }
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaEnumValue::export_to(::shark::schema::EnumValue* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        out->value = value_;
        out->mark_value();
        if (const SchemaField* field = constexpr_field()) {
            out->constexpr_field = field->full_name();
            out->mark_constexpr_field();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaEnum::export_to(::shark::schema::Enum* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        out->is_class = is_class_;
        out->mark_is_class();
        out->underlying = cast_underlying(underlying_);
        out->mark_underlying();
        out->phy_type = cast_phy(phy_type_);
        out->mark_phy_type();
        export_ptrs<SchemaEnumValue>(&out->values, values_);
        out->mark_values();
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaField::export_to(::shark::schema::Field* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        out->label = cast_label(label_);
        out->mark_label();
        out->id = id_;
        out->mark_id();
        out->generic = generic_;
        out->mark_generic();
        out->static_const = static_const_;
        out->mark_static_const();
        type_name()->export_to(&out->type_ref);
        out->mark_type_ref();
        if (const SchemaType* type = this->type()) {
            out->resolved_type = type->full_name();
            out->mark_resolved_type();
            out->phy_type = cast_phy(type->phy_type());
            out->mark_phy_type();
        }
        if (const SchemaConstValue* value = default_value()) {
            value->export_to(&out->default_value);
            out->mark_default_value();
        }
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        if (const SchemaStruct* node = container()) {
            out->container = node->full_name();
            out->mark_container();
        }
        if (const SchemaFile* node = file()) {
            out->file = node->path();
            out->mark_file();
        }
    }

    void SchemaPrimitive::export_to(::shark::schema::Primitive* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        out->phy_type = cast_phy(phy_type_);
        out->mark_phy_type();
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaTypeAlias::export_to(::shark::schema::TypeAlias* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        if (const SchemaType* type = target()) {
            out->target = type->full_name();
        }
        out->mark_target();
        out->is_using = is_using_;
        out->mark_is_using();
        out->phy_type = cast_phy(phy_type_);
        out->mark_phy_type();
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaFunction::export_to(::shark::schema::Function* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        if (!parameters_.empty()) {
            out->parameters.resize(parameters_.size());
            for (size_t i = 0; i < parameters_.size(); ++i) {
                export_generic_param(parameters_[i], &out->parameters[i]);
            }
            out->mark_parameters();
        }
        return_type()->export_to(&out->return_type);
        out->mark_return_type();
        export_ptrs<SchemaField>(&out->params, params_);
        out->mark_params();
        out->args.clear();
        for (uint32_t i = 0; i < arg_size(); ++i) {
            if (const SchemaStruct* node = arg(i)) {
                out->args.push_back(node->full_name());
            }
        }
        out->mark_args();
        if (const SchemaType* type = ret_type()) {
            out->ret_type = type->full_name();
            out->mark_ret_type();
        }
        if (const SchemaStruct* node = container()) {
            out->container = node->full_name();
            out->mark_container();
        }
        if (const SchemaServlet* node = servlet()) {
            out->servlet = node->full_name();
            out->mark_servlet();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaFunctionAlias::export_to(::shark::schema::FunctionAlias* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        if (const SchemaFunction* node = target()) {
            out->target = node->full_name();
        }
        out->mark_target();
        out->is_using = is_using_;
        out->mark_is_using();
        if (!parameters_.empty()) {
            out->parameters.resize(parameters_.size());
            for (size_t i = 0; i < parameters_.size(); ++i) {
                export_generic_param(parameters_[i], &out->parameters[i]);
            }
            out->mark_parameters();
        }
        SchemaTypeName::from(&return_type_)->export_to(&out->return_type);
        out->mark_return_type();
        if (const SchemaStruct* node = SchemaStruct::from(container_)) {
            out->container = node->full_name();
            out->mark_container();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaServlet::export_to(::shark::schema::Servlet* out) const {
        if (out == nullptr) {
            return;
        }
        type_name()->export_to(&out->name);
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        export_type_names(&out->base_names, base_names_);
        out->mark_base_names();
        out->bases.clear();
        for (uint32_t i = 0; i < base_size(); ++i) {
            if (const SchemaServlet* node = base(i)) {
                out->bases.push_back(node->full_name());
            }
        }
        out->mark_bases();
        export_ptrs<SchemaFunction>(&out->method, method_);
        out->mark_method();
        if (const SchemaStruct* node = container()) {
            out->container = node->full_name();
            out->mark_container();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
        if (!parameters_.empty()) {
            out->parameters.resize(parameters_.size());
            for (size_t i = 0; i < parameters_.size(); ++i) {
                export_generic_param(parameters_[i], &out->parameters[i]);
            }
            out->mark_parameters();
        }
    }

    void SchemaServletAlias::export_to(::shark::schema::ServletAlias* out) const {
        if (out == nullptr) {
            return;
        }
        SchemaTypeName::from(&name_)->export_to(&out->name);
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        if (const SchemaServlet* node = target()) {
            out->target = node->full_name();
        }
        out->mark_target();
        out->is_using = is_using_;
        out->mark_is_using();
        if (const SchemaStruct* node = SchemaStruct::from(container_)) {
            out->container = node->full_name();
            out->mark_container();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
    }

    void SchemaStruct::export_to(::shark::schema::Struct* out) const {
        if (out == nullptr) {
            return;
        }
        type_name()->export_to(&out->name);
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        out->is_union = is_union_;
        out->mark_is_union();
        out->generic = generic_;
        out->mark_generic();
        out->phy_type = cast_phy(phy_type_);
        out->mark_phy_type();
        export_ptrs<SchemaField>(&out->fields, fields_);
        out->mark_fields();
        export_ptrs<SchemaStruct>(&out->nested_types, nested_types_);
        out->mark_nested_types();
        export_ptrs<SchemaEnum>(&out->nested_enums, nested_enums_);
        out->mark_nested_enums();
        export_ptrs<SchemaTypeAlias>(&out->aliases, aliases_);
        out->mark_aliases();
        export_ptrs<SchemaFunctionAlias>(&out->function_aliases, function_aliases_);
        out->mark_function_aliases();
        export_ptrs<SchemaServletAlias>(&out->servlet_aliases, servlet_aliases_);
        out->mark_servlet_aliases();
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
        out->is_type = is_type_;
        out->mark_is_type();
        if (!parameters_.empty()) {
            out->parameters.resize(parameters_.size());
            for (size_t i = 0; i < parameters_.size(); ++i) {
                export_generic_param(parameters_[i], &out->parameters[i]);
            }
            out->mark_parameters();
        }
    }

    void SchemaFile::export_to(::shark::schema::File* out) const {
        if (out == nullptr) {
            return;
        }
        out->name = name_;
        out->mark_name();
        out->full_name = full_name_;
        out->mark_full_name();
        out->full_name_without_package = full_name_without_package_;
        out->mark_full_name_without_package();
        out->path = path_;
        out->mark_path();
        out->absolute_path = absolute_path_;
        out->mark_absolute_path();
        out->package = package_;
        out->mark_package();
        if (const SchemaEdition* edition = SchemaEdition::from(edition_)) {
            out->edition = edition->edition();
            out->mark_edition();
        }
        export_ptrs<SchemaPackage>(&out->packages, packages_);
        out->mark_packages();
        export_ptrs<SchemaImport>(&out->imports, imports_);
        out->mark_imports();
        export_comment_list(&out->leading_comments, leading_comment_);
        out->mark_leading_comments();
        if (tailing_comment_ != nullptr) {
            out->tailing_comment = comment_text(tailing_comment_);
            out->mark_tailing_comment();
        }
        export_ptrs<SchemaAnnotation>(&out->annotations, annotations_);
        out->mark_annotations();
        export_ptrs<SchemaEnum>(&out->enums, enums_);
        out->mark_enums();
        export_ptrs<SchemaStruct>(&out->structs, structs_);
        out->mark_structs();
        export_ptrs<SchemaPrimitive>(&out->primitives, primitives_);
        out->mark_primitives();
        export_ptrs<SchemaServlet>(&out->servlets, servlets_);
        out->mark_servlets();
        export_ptrs<SchemaFunction>(&out->functions, functions_);
        out->mark_functions();
        export_ptrs<SchemaField>(&out->constexprs, constexprs_);
        out->mark_constexprs();
        export_ptrs<SchemaTypeAlias>(&out->aliases, aliases_);
        out->mark_aliases();
        out->dependencies.clear();
        for (const FileBase::Dependency& dependency : dependencies_) {
            out->dependencies.push_back(dependency.path_);
        }
        out->mark_dependencies();
    }

}  // namespace shark
