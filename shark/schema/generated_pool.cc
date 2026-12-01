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
#include <shark/struct.h>
#include <shark/schema/constrain.h>
#include <shark/common/clog.h>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace shark {
    namespace {


        CommentBase* make_comment(SchemaPoolBase& pool, const std::vector<std::string>& lines, bool tail) {
            CommentBase* comment = pool.create<CommentBase>();
            comment->symbol_type_ = SymbolType::COMMENT;
            comment->comments_ = lines;
            comment->is_tail_ = tail;
            return comment;
        }

        CommentBase* make_tail(SchemaPoolBase& pool, const std::string& text) {
            std::vector<std::string> lines;
            std::string line;
            for (char ch : text) {
                if (ch == '\n') {
                    lines.push_back(line);
                    line.clear();
                } else {
                    line.push_back(ch);
                }
            }
            lines.push_back(line);
            return make_comment(pool, lines, true);
        }

        void index_symbol(SchemaPoolBase& pool, SymbolBase* symbol) {
            if (symbol == nullptr) {
                return;
            }
            pool.add_symbol(symbol);
        }

        shark::FieldLabel cast_label(::shark::schema::FieldLabel label) {
            switch (label) {
                case ::shark::schema::FieldLabel::REQUIRED:
                    return shark::FieldLabel::REQUIRED;
                case ::shark::schema::FieldLabel::OPTIONAL:
                    return shark::FieldLabel::OPTIONAL;
                case ::shark::schema::FieldLabel::CONSTEXPR:
                    return shark::FieldLabel::CONSTEXPR;
            }
            return shark::FieldLabel::REQUIRED;
        }

        shark::PhysicalType cast_phy(::shark::schema::PhysicalType phy) {
            switch (phy) {
                case ::shark::schema::PhysicalType::VOID:
                    return shark::PhysicalType::VOID;
                case ::shark::schema::PhysicalType::BOOL:
                    return shark::PhysicalType::BOOL;
                case ::shark::schema::PhysicalType::INT8:
                    return shark::PhysicalType::INT8;
                case ::shark::schema::PhysicalType::UINT8:
                    return shark::PhysicalType::UINT8;
                case ::shark::schema::PhysicalType::INT16:
                    return shark::PhysicalType::INT16;
                case ::shark::schema::PhysicalType::UINT16:
                    return shark::PhysicalType::UINT16;
                case ::shark::schema::PhysicalType::INT32:
                    return shark::PhysicalType::INT32;
                case ::shark::schema::PhysicalType::UINT32:
                    return shark::PhysicalType::UINT32;
                case ::shark::schema::PhysicalType::INT64:
                    return shark::PhysicalType::INT64;
                case ::shark::schema::PhysicalType::UINT64:
                    return shark::PhysicalType::UINT64;
                case ::shark::schema::PhysicalType::INT128:
                    return shark::PhysicalType::INT128;
                case ::shark::schema::PhysicalType::UINT128:
                    return shark::PhysicalType::UINT128;
                case ::shark::schema::PhysicalType::FLOAT32:
                    return shark::PhysicalType::FLOAT32;
                case ::shark::schema::PhysicalType::FLOAT64:
                    return shark::PhysicalType::FLOAT64;
                case ::shark::schema::PhysicalType::STRING:
                    return shark::PhysicalType::STRING;
                case ::shark::schema::PhysicalType::STRUCT:
                    return shark::PhysicalType::STRUCT;
                case ::shark::schema::PhysicalType::LIST:
                    return shark::PhysicalType::LIST;
                case ::shark::schema::PhysicalType::SET:
                    return shark::PhysicalType::SET;
                case ::shark::schema::PhysicalType::MAP:
                    return shark::PhysicalType::MAP;
                case ::shark::schema::PhysicalType::OPTIONAL:
                    return shark::PhysicalType::OPTIONAL;
            }
            return shark::PhysicalType::VOID;
        }

        EnumBase::UnderlyingType cast_underlying(::shark::schema::EnumUnderlying underlying) {
            switch (underlying) {
                case ::shark::schema::EnumUnderlying::NONE:
                    return EnumBase::UnderlyingType::NONE;
                case ::shark::schema::EnumUnderlying::INT8:
                    return EnumBase::UnderlyingType::INT8;
                case ::shark::schema::EnumUnderlying::UINT8:
                    return EnumBase::UnderlyingType::UINT8;
                case ::shark::schema::EnumUnderlying::INT16:
                    return EnumBase::UnderlyingType::INT16;
                case ::shark::schema::EnumUnderlying::UINT16:
                    return EnumBase::UnderlyingType::UINT16;
                case ::shark::schema::EnumUnderlying::INT32:
                    return EnumBase::UnderlyingType::INT32;
                case ::shark::schema::EnumUnderlying::UINT32:
                    return EnumBase::UnderlyingType::UINT32;
            }
            return EnumBase::UnderlyingType::NONE;
        }

        shark::TypeConstraint::Op cast_op(::shark::schema::ConstraintOp op) {
            switch (op) {
                case ::shark::schema::ConstraintOp::CALL:
                    return TypeConstraint::Op::CALL;
                case ::shark::schema::ConstraintOp::NOT:
                    return TypeConstraint::Op::NOT;
                case ::shark::schema::ConstraintOp::AND:
                    return TypeConstraint::Op::AND;
                case ::shark::schema::ConstraintOp::OR:
                    return TypeConstraint::Op::OR;
            }
            return TypeConstraint::Op::CALL;
        }

        void load_type_name(shark::TypeName& out, const ::shark::schema::TypeName& in);
        void load_constraint(shark::TypeConstraint& out, const ::shark::schema::TypeConstraint& in);
        void load_generic_param(SchemaPoolBase& pool, GenericParam& out, const ::shark::schema::GenericParam& in);
        shark::ConstValue* load_const(SchemaPoolBase& pool, const ::shark::schema::ConstValue& in);
        AnnotationBase* load_annotation(SchemaPoolBase& pool, const ::shark::schema::Annotation& in);
        FieldBase* load_field(SchemaPoolBase& pool, const ::shark::schema::Field& in);
        EnumBase* load_enum(SchemaPoolBase& pool, const ::shark::schema::Enum& in);
        StructBase* load_struct(SchemaPoolBase& pool, const ::shark::schema::Struct& in);
        PrimitiveBase* load_primitive(SchemaPoolBase& pool, const ::shark::schema::Primitive& in);
        shark::TypeAlias* load_alias(SchemaPoolBase& pool, const ::shark::schema::TypeAlias& in);
        FunctionBase* load_function(SchemaPoolBase& pool, const ::shark::schema::Function& in);
        shark::FunctionAlias* load_function_alias(SchemaPoolBase& pool, const ::shark::schema::FunctionAlias& in);
        ServletBase* load_servlet(SchemaPoolBase& pool, const ::shark::schema::Servlet& in);
        shark::ServletAlias* load_servlet_alias(SchemaPoolBase& pool, const ::shark::schema::ServletAlias& in);

        void load_type_name(shark::TypeName& out, const ::shark::schema::TypeName& in) {
            if (in.has_name()) {
                out.name_ = in.name;
            }
            if (in.has_is_parameter()) {
                out.is_parameter_ = in.is_parameter;
            }
            if (in.has_arguments()) {
                out.arguments_.resize(in.arguments.size());
                for (size_t i = 0; i < in.arguments.size(); ++i) {
                    load_type_name(out.arguments_[i], in.arguments[i]);
                }
            }
            if (in.has_constraint()) {
                out.constraint_ = shark::TypeConstraint{};
                load_constraint(*out.constraint_, in.constraint);
            }
            if (in.has_resolved_type()) {
                out.resolved_type_ = in.resolved_type;
            }
        }

        void load_constraint(shark::TypeConstraint& out, const ::shark::schema::TypeConstraint& in) {
            if (in.has_op()) {
                out.op_ = cast_op(in.op);
            }
            if (in.has_function()) {
                if (in.function.has_name()) {
                    out.function_.name_ = in.function.name;
                }
                if (in.function.has_arguments()) {
                    out.function_.arguments_.resize(in.function.arguments.size());
                    for (size_t i = 0; i < in.function.arguments.size(); ++i) {
                        load_type_name(out.function_.arguments_[i], in.function.arguments[i]);
                    }
                }
            }
            if (in.has_operands()) {
                out.operands_.resize(in.operands.size());
                for (size_t i = 0; i < in.operands.size(); ++i) {
                    load_constraint(out.operands_[i], in.operands[i]);
                }
            }
        }

        shark::ConstValue* load_const(SchemaPoolBase& pool, const ::shark::schema::ConstValue& in) {
            shark::ConstValue* out = pool.create<shark::ConstValue>();
            out->symbol_type_ = SymbolType::CONST;
            if (!in.has_kind()) {
                return out;
            }
            switch (in.kind) {
                case ::shark::schema::ConstKind::NONE:
                    out->value_ = std::monostate{};
                    break;
                case ::shark::schema::ConstKind::BOOL:
                    out->value_ = in.has_bool_value() && in.bool_value;
                    break;
                case ::shark::schema::ConstKind::INT64:
                    out->value_ = in.has_int_value() ? in.int_value : int64_t{0};
                    break;
                case ::shark::schema::ConstKind::FLOAT64:
                    out->value_ = in.has_float_value() ? in.float_value : 0.0;
                    break;
                case ::shark::schema::ConstKind::STRING:
                    out->value_ = in.has_string_value() ? in.string_value : std::string{};
                    break;
                case ::shark::schema::ConstKind::IDENT: {
                    shark::ConstValue::Identifier ident;
                    if (in.has_ident() && in.ident.has_name()) {
                        ident.name_ = in.ident.name;
                    }
                    out->value_ = std::move(ident);
                    break;
                }
                case ::shark::schema::ConstKind::LIST: {
                    shark::ConstValue::List list;
                    if (in.has_elements()) {
                        for (const ::shark::schema::ConstValue& element : in.elements) {
                            list.elements_.push_back(load_const(pool, element));
                        }
                    }
                    out->value_ = std::move(list);
                    break;
                }
                case ::shark::schema::ConstKind::MAP: {
                    shark::ConstValue::Map map;
                    if (in.has_entries()) {
                        for (const ::shark::schema::ConstMapEntry& entry : in.entries) {
                            shark::ConstValue* key = entry.has_key() ? load_const(pool, entry.key) : nullptr;
                            shark::ConstValue* value = entry.has_value() ? load_const(pool, entry.value) : nullptr;
                            map.entries_.emplace_back(key, value);
                        }
                    }
                    out->value_ = std::move(map);
                    break;
                }
                case ::shark::schema::ConstKind::STRUCT: {
                    shark::ConstValue::Struct structure;
                    if (in.has_fields()) {
                        for (const ::shark::schema::ConstStructField& field : in.fields) {
                            shark::ConstValue::StructField item;
                            item.value_ = field.has_value() ? load_const(pool, field.value) : nullptr;
                            structure.fields_.push_back(item);
                        }
                    }
                    out->value_ = std::move(structure);
                    break;
                }
            }
            return out;
        }

        AnnotationBase* load_annotation(SchemaPoolBase& pool, const ::shark::schema::Annotation& in) {
            AnnotationBase* out = pool.create<AnnotationBase>();
            out->symbol_type_ = SymbolType::ANNOTATION;
            if (in.has_classify()) {
                out->classify_ = in.classify;
            }
            if (in.has_key()) {
                out->key_ = in.key;
            }
            if (in.has_type_name()) {
                load_type_name(out->type_name_, in.type_name);
            }
            if (in.has_value()) {
                out->value_ = load_const(pool, in.value);
            }
            if (in.has_file_level()) {
                out->file_level_ = in.file_level;
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            return out;
        }

        std::vector<AnnotationBase*> load_annotations(SchemaPoolBase& pool, const std::vector<::shark::schema::Annotation>& items) {
            std::vector<AnnotationBase*> out;
            out.reserve(items.size());
            for (const ::shark::schema::Annotation& item : items) {
                out.push_back(load_annotation(pool, item));
            }
            return out;
        }

        FieldBase* load_field(SchemaPoolBase& pool, const ::shark::schema::Field& in) {
            FieldBase* out = pool.create<FieldBase>();
            out->symbol_type_ = SymbolType::FIELD;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_label()) {
                out->label_ = cast_label(in.label);
            }
            if (in.has_id()) {
                out->id_ = static_cast<uint16_t>(in.id);
            }
            if (in.has_generic()) {
                out->generic_ = in.generic;
            }
            if (in.has_static_const()) {
                out->static_const_ = in.static_const;
            }
            if (in.has_type_ref()) {
                load_type_name(out->type_ref_, in.type_ref);
            }
            if (in.has_default_value()) {
                out->default_value_ = load_const(pool, in.default_value);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            index_symbol(pool, out);
            return out;
        }

        EnumValueBase* load_enum_value(SchemaPoolBase& pool, const ::shark::schema::EnumValue& in) {
            EnumValueBase* out = pool.create<EnumValueBase>();
            out->symbol_type_ = SymbolType::ENUM_VALUE;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_value()) {
                out->value_ = in.value;
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        EnumBase* load_enum(SchemaPoolBase& pool, const ::shark::schema::Enum& in) {
            EnumBase* out = pool.create<EnumBase>();
            out->symbol_type_ = SymbolType::ENUM;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_is_class()) {
                out->is_class_ = in.is_class;
            }
            if (in.has_underlying()) {
                out->underlying_ = cast_underlying(in.underlying);
            }
            if (in.has_phy_type()) {
                out->phy_type_ = cast_phy(in.phy_type);
            }
            if (in.has_values()) {
                for (const ::shark::schema::EnumValue& value : in.values) {
                    out->values_.push_back(load_enum_value(pool, value));
                }
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        PrimitiveBase* load_primitive(SchemaPoolBase& pool, const ::shark::schema::Primitive& in) {
            PrimitiveBase* out = pool.create<PrimitiveBase>();
            out->symbol_type_ = SymbolType::PRIMITIVE;
            out->is_type_ = true;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_phy_type()) {
                out->phy_type_ = cast_phy(in.phy_type);
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        shark::TypeAlias* load_alias(SchemaPoolBase& pool, const ::shark::schema::TypeAlias& in) {
            shark::TypeAlias* out = pool.create<shark::TypeAlias>();
            out->symbol_type_ = SymbolType::TYPE_ALIAS;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_is_using()) {
                out->is_using_ = in.is_using;
            }
            if (in.has_phy_type()) {
                out->phy_type_ = cast_phy(in.phy_type);
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        FunctionBase* load_function(SchemaPoolBase& pool, const ::shark::schema::Function& in) {
            FunctionBase* out = pool.create<FunctionBase>();
            out->symbol_type_ = SymbolType::FUNCTION;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_parameters()) {
                out->parameters_.resize(in.parameters.size());
                for (size_t i = 0; i < in.parameters.size(); ++i) {
                    load_generic_param(pool, out->parameters_[i], in.parameters[i]);
                }
            }
            if (in.has_return_type()) {
                load_type_name(out->return_type_, in.return_type);
            }
            if (in.has_params()) {
                for (const ::shark::schema::Field& param : in.params) {
                    out->params_.push_back(load_field(pool, param));
                }
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        shark::FunctionAlias* load_function_alias(SchemaPoolBase& pool, const ::shark::schema::FunctionAlias& in) {
            shark::FunctionAlias* out = pool.create<shark::FunctionAlias>();
            out->symbol_type_ = SymbolType::FUNCTION_ALIAS;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_is_using()) {
                out->is_using_ = in.is_using;
            }
            if (in.has_parameters()) {
                out->parameters_.resize(in.parameters.size());
                for (size_t i = 0; i < in.parameters.size(); ++i) {
                    load_generic_param(pool, out->parameters_[i], in.parameters[i]);
                }
            }
            if (in.has_return_type()) {
                load_type_name(out->return_type_, in.return_type);
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        ServletBase* load_servlet(SchemaPoolBase& pool, const ::shark::schema::Servlet& in) {
            ServletBase* out = pool.create<ServletBase>();
            out->symbol_type_ = SymbolType::SERVLET;
            if (in.has_name()) {
                load_type_name(out->name_, in.name);
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_parameters()) {
                out->parameters_.resize(in.parameters.size());
                for (size_t i = 0; i < in.parameters.size(); ++i) {
                    load_generic_param(pool, out->parameters_[i], in.parameters[i]);
                }
            }
            if (in.has_base_names()) {
                out->base_names_.resize(in.base_names.size());
                for (size_t i = 0; i < in.base_names.size(); ++i) {
                    load_type_name(out->base_names_[i], in.base_names[i]);
                }
            }
            if (in.has_method()) {
                for (const ::shark::schema::Function& method : in.method) {
                    out->method_.push_back(load_function(pool, method));
                }
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        shark::ServletAlias* load_servlet_alias(SchemaPoolBase& pool, const ::shark::schema::ServletAlias& in) {
            shark::ServletAlias* out = pool.create<shark::ServletAlias>();
            out->symbol_type_ = SymbolType::SERVLET_ALIAS;
            if (in.has_name()) {
                load_type_name(out->name_, in.name);
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_is_using()) {
                out->is_using_ = in.is_using;
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        void load_generic_param(SchemaPoolBase& pool, GenericParam& out, const ::shark::schema::GenericParam& in) {
            if (in.has_name()) {
                out.name_ = in.name;
            }
            if (in.has_type()) {
                TypeInfo* placeholder = pool.create<TypeInfo>();
                placeholder->symbol_type_ = SymbolType::PLACEHOLDER;
                placeholder->full_name_ = in.type;
                placeholder->full_name_without_package_ = in.type;
                out.type_ = placeholder;
            }
            if (in.has_constraint()) {
                out.constraint_ = shark::TypeConstraint{};
                load_constraint(*out.constraint_, in.constraint);
            }
            if (in.has_subs()) {
                out.subs_.resize(in.subs.size());
                for (size_t i = 0; i < in.subs.size(); ++i) {
                    load_generic_param(pool, out.subs_[i], in.subs[i]);
                }
            }
        }

        StructBase* load_struct(SchemaPoolBase& pool, const ::shark::schema::Struct& in) {
            StructBase* out = pool.create<StructBase>();
            out->symbol_type_ = SymbolType::STRUCT;
            if (in.has_name()) {
                load_type_name(out->name_, in.name);
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_is_union()) {
                out->is_union_ = in.is_union;
            }
            if (in.has_generic()) {
                out->generic_ = in.generic;
            }
            if (in.has_is_type()) {
                out->is_type_ = in.is_type;
            }
            if (in.has_parameters()) {
                out->parameters_.resize(in.parameters.size());
                for (size_t i = 0; i < in.parameters.size(); ++i) {
                    load_generic_param(pool, out->parameters_[i], in.parameters[i]);
                }
            }
            if (in.has_phy_type()) {
                out->phy_type_ = cast_phy(in.phy_type);
            }
            if (in.has_fields()) {
                for (const ::shark::schema::Field& field : in.fields) {
                    out->fields_.push_back(load_field(pool, field));
                }
            }
            if (in.has_nested_types()) {
                for (const ::shark::schema::Struct& nested : in.nested_types) {
                    out->nested_types_.push_back(load_struct(pool, nested));
                }
            }
            if (in.has_nested_enums()) {
                for (const ::shark::schema::Enum& nested : in.nested_enums) {
                    out->nested_enums_.push_back(load_enum(pool, nested));
                }
            }
            if (in.has_aliases()) {
                for (const ::shark::schema::TypeAlias& alias : in.aliases) {
                    out->aliases_.push_back(load_alias(pool, alias));
                }
            }
            if (in.has_function_aliases()) {
                for (const ::shark::schema::FunctionAlias& alias : in.function_aliases) {
                    out->function_aliases_.push_back(load_function_alias(pool, alias));
                }
            }
            if (in.has_servlet_aliases()) {
                for (const ::shark::schema::ServletAlias& alias : in.servlet_aliases) {
                    out->servlet_aliases_.push_back(load_servlet_alias(pool, alias));
                }
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            index_symbol(pool, out);
            return out;
        }

        FileBase* load_file(SchemaPoolBase& pool, const ::shark::schema::File& in) {
            FileBase* out = pool.create<FileBase>();
            out->symbol_type_ = SymbolType::FILE;
            if (in.has_name()) {
                out->name_ = in.name;
            }
            if (in.has_full_name()) {
                out->full_name_ = in.full_name;
            }
            if (in.has_full_name_without_package()) {
                out->full_name_without_package_ = in.full_name_without_package;
            }
            if (in.has_path()) {
                out->path_ = in.path;
            }
            if (in.has_absolute_path()) {
                out->absolute_path_ = in.absolute_path;
            }
            if (in.has_package()) {
                out->package_ = in.package;
            }
            if (in.has_edition()) {
                EditionBase* edition = pool.create<EditionBase>();
                edition->symbol_type_ = SymbolType::EDITION;
                edition->edition_ = in.edition;
                out->edition_ = edition;
            }
            if (in.has_packages()) {
                for (const ::shark::schema::Package& item : in.packages) {
                    PackageBase* package = pool.create<PackageBase>();
                    package->symbol_type_ = SymbolType::PACKAGE;
                    if (item.has_classify()) {
                        package->classify_ = item.classify;
                    }
                    if (item.has_package()) {
                        package->package_ = item.package;
                    }
                    if (item.has_leading_comments()) {
                        package->leading_comment_ = make_comment(pool, item.leading_comments, false);
                    }
                    if (item.has_tailing_comment()) {
                        package->tailing_comment_ = make_tail(pool, item.tailing_comment);
                    }
                    out->packages_.push_back(package);
                }
            }
            if (in.has_imports()) {
                for (const ::shark::schema::Import& item : in.imports) {
                    ImportBase* import_node = pool.create<ImportBase>();
                    import_node->symbol_type_ = SymbolType::IMPORT;
                    if (item.has_classify()) {
                        import_node->classify_ = item.classify;
                    }
                    if (item.has_path()) {
                        import_node->path_ = item.path;
                    }
                    if (item.has_annotations()) {
                        import_node->annotations_ = load_annotations(pool, item.annotations);
                    }
                    if (item.has_leading_comments()) {
                        import_node->leading_comment_ = make_comment(pool, item.leading_comments, false);
                    }
                    if (item.has_tailing_comment()) {
                        import_node->tailing_comment_ = make_tail(pool, item.tailing_comment);
                    }
                    out->imports_.push_back(import_node);
                }
            }
            if (in.has_leading_comments()) {
                out->leading_comment_.push_back(make_comment(pool, in.leading_comments, false));
            }
            if (in.has_tailing_comment()) {
                out->tailing_comment_ = make_tail(pool, in.tailing_comment);
            }
            if (in.has_annotations()) {
                out->annotations_ = load_annotations(pool, in.annotations);
            }
            if (in.has_enums()) {
                for (const ::shark::schema::Enum& item : in.enums) {
                    out->enums_.push_back(load_enum(pool, item));
                }
            }
            if (in.has_structs()) {
                for (const ::shark::schema::Struct& item : in.structs) {
                    out->structs_.push_back(load_struct(pool, item));
                }
            }
            if (in.has_primitives()) {
                for (const ::shark::schema::Primitive& item : in.primitives) {
                    out->primitives_.push_back(load_primitive(pool, item));
                }
            }
            if (in.has_servlets()) {
                for (const ::shark::schema::Servlet& item : in.servlets) {
                    out->servlets_.push_back(load_servlet(pool, item));
                }
            }
            if (in.has_functions()) {
                for (const ::shark::schema::Function& item : in.functions) {
                    out->functions_.push_back(load_function(pool, item));
                }
            }
            if (in.has_constexprs()) {
                for (const ::shark::schema::Field& item : in.constexprs) {
                    out->constexprs_.push_back(load_field(pool, item));
                }
            }
            if (in.has_aliases()) {
                for (const ::shark::schema::TypeAlias& item : in.aliases) {
                    out->aliases_.push_back(load_alias(pool, item));
                }
            }
            for (ImportBase* import_node : out->imports_) {
                if (import_node == nullptr || !import_node->classify_.empty()) {
                    continue;
                }
                FileBase::Dependency dependency;
                dependency.path_ = import_node->path_;
                out->dependencies_.push_back(dependency);
            }
            if (!pool.add_file(out)) {
                return nullptr;
            }
            index_symbol(pool, out);
            return out;
        }

    }  // namespace

    SchemaPoolBase& generated_pool() {
        static SchemaPoolBase pool;
        return pool;
    }

    namespace {

        bool dependency_ready(const FileBase::Dependency& dependency) {
            return dependency.file_ != nullptr && dependency.file_->is_bind_;
        }

        void resolve_dependency_files(SchemaPoolBase& pool) {
            pool.for_each_file([&pool](FileBase* file) {
                if (file == nullptr) {
                    return;
                }
                for (FileBase::Dependency& dependency : file->dependencies_) {
                    if (dependency.file_ != nullptr) {
                        continue;
                    }
                    dependency.file_ = pool.get_file(dependency.path_);
                }
            });
        }

        void bind_ready_files(SchemaPoolBase& pool) {
            bool progressed = true;
            while (progressed) {
                progressed = false;
                pool.for_each_file([&progressed](FileBase* file) {
                    if (file == nullptr || file->is_bind_) {
                        return;
                    }
                    for (const FileBase::Dependency& dependency : file->dependencies_) {
                        if (!dependency_ready(dependency)) {
                            return;
                        }
                    }
                    if (!bind_schema_types(file)) {
                        return;
                    }
                    file->is_bind_ = true;
                    shark::common::report_warn("file `" + file->path_ + "` bind success");
                    progressed = true;
                });
            }
        }

    }  // namespace

    const TypeInfo* generated_type_info(std::string_view full_name) {
        const SymbolBase* symbol = generated_pool().get_symbol(full_name);
        if (symbol == nullptr) {
            return nullptr;
        }
        if (symbol->symbol_type_ == SymbolType::STRUCT) {
            return static_cast<const StructBase*>(symbol);
        }
        if (symbol->symbol_type_ == SymbolType::ENUM) {
            return static_cast<const EnumBase*>(symbol);
        }
        if (symbol->symbol_type_ == SymbolType::PRIMITIVE) {
            return static_cast<const PrimitiveBase*>(symbol);
        }
        if (symbol->symbol_type_ == SymbolType::SERVLET) {
            return static_cast<const ServletBase*>(symbol);
        }
        if (symbol->symbol_type_ == SymbolType::FUNCTION) {
            return static_cast<const FunctionBase*>(symbol);
        }
        return nullptr;
    }

    FileBase* load_generated_file(const ::shark::schema::File* file) {
        if (file == nullptr) {
            return nullptr;
        }
        SchemaPoolBase& pool = generated_pool();
        FileBase* loaded = load_file(pool, *file);
        if (loaded == nullptr) {
            return nullptr;
        }
        resolve_dependency_files(pool);
        bind_ready_files(pool);
        return loaded;
    }

}  // namespace shark
