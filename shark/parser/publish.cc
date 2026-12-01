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

#include <shark/parser/publish.h>

#include <shark/parser/alias.h>
#include <shark/parser/annotation.h>
#include <shark/parser/comment.h>
#include <shark/parser/const_value.h>
#include <shark/parser/edition.h>
#include <shark/parser/enum.h>
#include <shark/parser/enum_value.h>
#include <shark/parser/field.h>
#include <shark/parser/file.h>
#include <shark/parser/function.h>
#include <shark/parser/import.h>
#include <shark/parser/package.h>
#include <shark/parser/primitive.h>
#include <shark/parser/servlet.h>
#include <shark/parser/struct.h>
#include <shark/schema/schema_pool.h>
#include <turbo/strings/escaping.h>

#include <optional>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace shark::parser {

    namespace {

        bool unescape_literal(std::string_view raw, std::string* out) {
            if (raw.size() >= 2 && (raw.front() == '"' || raw.front() == '\'' || raw.front() == '`') && raw.back() == raw.front()) {
                raw = raw.substr(1, raw.size() - 2);
            }
            return turbo::c_unescape(raw, out);
        }

        class Publisher {
        public:
            explicit Publisher(SchemaPoolBase& destination) : destination_(destination) {}

            bool run(FileParser& file);
            bool register_symbol(SymbolBase* out, SymbolNode* node);

        private:
            template <typename Parser, typename Schema>
            Schema* make(Parser* node, SymbolType type);

            void copy_type(shark::TypeName& out, const TypeName& in);
            void copy_constraint(shark::TypeConstraint& out, const TypeConstraint& in);
            void copy_parameters(std::vector<shark::GenericParam>& out, const std::vector<TypeName>& in, const std::string& owner);
            CommentBase* copy_comment(CommentParser* node);
            AnnotationBase* copy_annotation(AnnotationParser* node);
            ConstValue* copy_value(ConstValueParser* node);
            void copy_symbol_name(std::string& name, std::string& full, std::string& bare, const SymbolNode& node);

            bool create_struct(StructParser* node);
            bool create_alias(AliasParser* alias);
            bool create_enum(EnumParser* node);
            bool create_primitive(PrimitiveParser* node);
            bool create_function(FunctionParser* node);
            bool fill_struct(StructParser* node);
            bool fill_enum(EnumParser* node);
            bool fill_primitive(PrimitiveParser* node);
            bool fill_function(FunctionParser* node);
            bool fill_field(FieldParser* node);

            SchemaPoolBase& destination_;
            FileBase* file_{nullptr};
            std::unordered_map<const void*, SymbolBase*> made_;
        };

        template <typename Parser, typename Schema>
        Schema* Publisher::make(Parser* node, SymbolType type) {
            if (node == nullptr) {
                return nullptr;
            }
            auto found = made_.find(node);
            if (found != made_.end()) {
                return static_cast<Schema*>(found->second);
            }
            Schema* out = nullptr;
            if constexpr (std::is_base_of_v<Schema, Parser>) {
                // P6: Parser already is the *Base — publish in place (no deep copy).
                out = static_cast<Schema*>(node);
                out->symbol_type_ = type;
                out->source_location_ = {node->start_location.line, node->start_location.column};
                out->pool_ = &destination_;
            } else {
                out = destination_.create<Schema>();
                out->symbol_type_ = type;
                out->source_location_ = {node->start_location.line, node->start_location.column};
            }
            made_[node] = out;
            return out;
        }

        template <typename Schema, typename Parser>
        bool same_object(Schema* schema, Parser* parser) {
            if (schema == nullptr || parser == nullptr) {
                return false;
            }
            // Compare as Schema* — Parser also inherits SymbolNode/Node, so void* of
            // the complete object is not the same address as the *Base subobject.
            if constexpr (std::is_base_of_v<Schema, Parser>) {
                return schema == static_cast<Schema*>(parser);
            }
            return false;
        }

        void Publisher::copy_constraint(shark::TypeConstraint& out, const TypeConstraint& in) {
            out = in;
        }

        void Publisher::copy_parameters(std::vector<shark::GenericParam>& out, const std::vector<TypeName>& in, const std::string& owner) {
            out.resize(in.size());
            for (std::size_t i = 0; i < in.size(); ++i) {
                shark::GenericParam& param = out[i];
                param.name_ = in[i].name_;
                shark::TypeInfo* placeholder = destination_.create<shark::TypeInfo>();
                placeholder->symbol_type_ = SymbolType::PLACEHOLDER;
                placeholder->full_name_ = owner.empty() ? param.name_ : owner + "." + param.name_;
                placeholder->full_name_without_package_ = placeholder->full_name_;
                param.type_ = placeholder;
                if (in[i].constraint_.has_value()) {
                    param.constraint_ = in[i].constraint_;
                }
                copy_parameters(param.subs_, in[i].arguments_, placeholder->full_name_);
            }
        }

        void Publisher::copy_type(shark::TypeName& out, const TypeName& in) {
            out = in;
            out.type_ = nullptr;
            out.resolved_type_.clear();
        }

        void Publisher::copy_symbol_name(std::string& name, std::string& full, std::string& bare, const SymbolNode& node) {
            name.assign(node.name.data(), node.name.size());
            full = node.full_name;
            bare = node.full_name_without_package;
        }

        CommentBase* Publisher::copy_comment(CommentParser* node) {
            if (node == nullptr) {
                return nullptr;
            }
            node->sync_base();
            return make<CommentParser, CommentBase>(node, SymbolType::COMMENT);
        }

        ConstValue* Publisher::copy_value(ConstValueParser* node) {
            if (node == nullptr) {
                return nullptr;
            }
            ConstValue* out = make<ConstValueParser, ConstValue>(node, SymbolType::CONST);
            // Already published (inplace re-entry), or empty parser value.
            if (out == nullptr) {
                return nullptr;
            }
            if (!std::holds_alternative<std::monostate>(out->value_)) {
                return out;
            }
            if (std::holds_alternative<std::monostate>(node->value)) {
                return out;
            }
            if (const auto* item = std::get_if<bool>(&node->value)) {
                out->value_ = *item;
            } else if (const auto* item = std::get_if<int64_t>(&node->value)) {
                out->value_ = *item;
            } else if (const auto* item = std::get_if<double>(&node->value)) {
                out->value_ = *item;
            } else if (const auto* item = std::get_if<std::string_view>(&node->value)) {
                std::string unescaped;
                if (!unescape_literal(*item, &unescaped)) {
                    return nullptr;
                }
                out->value_ = std::move(unescaped);
            } else if (const auto* item = std::get_if<ConstValueParser::Identifier>(&node->value)) {
                ConstValue::Identifier id;
                id.name_.assign(item->name.data(), item->name.size());
                id.enum_type_ = static_cast<const EnumBase*>(made_[item->enum_type]);
                id.enumerator_ = static_cast<const EnumValueBase*>(made_[item->enumerator]);
                out->value_ = std::move(id);
            } else if (const auto* item = std::get_if<ConstValueParser::List>(&node->value)) {
                ConstValue::List list;
                for (ConstValueParser* element : item->elements) {
                    list.elements_.push_back(copy_value(element));
                }
                out->value_ = std::move(list);
            } else if (const auto* item = std::get_if<ConstValueParser::Map>(&node->value)) {
                ConstValue::Map map;
                for (const auto& entry : item->entries) {
                    map.entries_.emplace_back(copy_value(entry.first), copy_value(entry.second));
                }
                out->value_ = std::move(map);
            } else if (const auto* item = std::get_if<ConstValueParser::Struct>(&node->value)) {
                ConstValue::Struct body;
                for (const auto& field : item->fields) {
                    ConstValue::StructField copied;
                    copied.field_ = static_cast<const FieldBase*>(made_[field.field]);
                    copied.value_ = copy_value(field.value);
                    body.fields_.push_back(copied);
                }
                out->value_ = std::move(body);
            }
            return out;
        }

        AnnotationBase* Publisher::copy_annotation(AnnotationParser* node) {
            if (node == nullptr) {
                return nullptr;
            }
            AnnotationBase* out = make<AnnotationParser, AnnotationBase>(node, SymbolType::ANNOTATION);
            if (out == nullptr) {
                return nullptr;
            }
            node->sync_base();
            if (out->leading_comment_.empty()) {
                if (CommentBase* comment = copy_comment(node->leading_comment)) {
                    out->leading_comment_.push_back(comment);
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(node->tailing_comment);
            }
            if (out->value_ == nullptr) {
                out->value_ = copy_value(node->object);
            }
            return out;
        }

        namespace {

            const std::vector<AnnotationParser*>* own_annotations(SymbolNode* node) {
                switch (node->node_type) {
                    case SymbolType::STRUCT:
                        return &static_cast<StructParser*>(node)->annotations;
                    case SymbolType::PRIMITIVE:
                        return &static_cast<PrimitiveParser*>(node)->annotations;
                    case SymbolType::ENUM:
                        return &static_cast<EnumParser*>(node)->annotations;
                    case SymbolType::ENUM_VALUE:
                        return &static_cast<EnumValueParser*>(node)->annotations;
                    case SymbolType::FIELD:
                        return &static_cast<FieldParser*>(node)->annotations;
                    case SymbolType::FUNCTION:
                        return &static_cast<FunctionParser*>(node)->annotations;
                    case SymbolType::SERVLET:
                        return &static_cast<ServletParser*>(node)->annotations;
                    case SymbolType::ALIAS:
                        return &static_cast<AliasParser*>(node)->annotations;
                    default:
                        return nullptr;
                }
            }

            std::optional<bool> export_flag(const std::vector<AnnotationParser*>* annotations, std::string_view key) {
                if (annotations == nullptr) {
                    return std::nullopt;
                }
                for (AnnotationParser* annotation : *annotations) {
                    if (annotation->classify != "export" || annotation->key != key || annotation->object == nullptr) {
                        continue;
                    }
                    if (const bool* value = std::get_if<bool>(&annotation->object->value)) {
                        return *value;
                    }
                }
                return std::nullopt;
            }

            bool export_setting(SymbolNode* node, std::string_view key, bool fallback) {
                if (std::optional<bool> own = export_flag(own_annotations(node), key)) {
                    return *own;
                }
                if (node->file != nullptr) {
                    if (std::optional<bool> file_level_ = export_flag(&node->file->annotations, key)) {
                        return *file_level_;
                    }
                }
                return fallback;
            }

        }  // namespace

        bool Publisher::register_symbol(SymbolBase* out, SymbolNode* node) {
            const bool type_name = node->node_type == SymbolType::STRUCT
                || node->node_type == SymbolType::ENUM
                || node->node_type == SymbolType::PRIMITIVE
                || node->node_type == SymbolType::ALIAS
                || node->node_type == SymbolType::SERVLET;
            if (type_name && node->node_type != SymbolType::PRIMITIVE) {
                SymbolBase* existing = destination_.get_symbol(node->name);
                if (existing != nullptr && existing->symbol_type_ == SymbolType::PRIMITIVE) {
                    node->report_error(ErrorType::SEMANTIC, "type `%s` duplicates builtin type", node->name);
                    return false;
                }
            }
            const bool include_package = export_setting(node, "include_package", true);
            const bool exclude_package = export_setting(node, "exclude_package", false);
            if (include_package && !destination_.add_symbol(out)) {
                return false;
            }
            if (exclude_package && node->full_name_without_package != node->full_name) {
                return destination_.add_symbol_name(node->full_name_without_package, out);
            }
            return true;
        }

        bool Publisher::create_enum(EnumParser* node) {
            EnumBase* out = make<EnumParser, EnumBase>(node, SymbolType::ENUM);
            if (out == nullptr) {
                return false;
            }
            copy_symbol_name(out->name_, out->full_name_, out->full_name_without_package_, *node);
            for (EnumValueParser* value : node->values) {
                EnumValueBase* copied = make<EnumValueParser, EnumValueBase>(value, SymbolType::ENUM_VALUE);
                copy_symbol_name(copied->name_, copied->full_name_, copied->full_name_without_package_, *value);
            }
            return register_symbol(out, node);
        }

        bool Publisher::create_primitive(PrimitiveParser* node) {
            PrimitiveBase* out = make<PrimitiveParser, PrimitiveBase>(node, SymbolType::PRIMITIVE);
            if (out == nullptr) {
                return false;
            }
            copy_symbol_name(out->name_, out->full_name_, out->full_name_without_package_, *node);
            out->is_type_ = true;
            return register_symbol(out, node);
        }

        bool Publisher::create_function(FunctionParser* node) {
            FunctionBase* out = make<FunctionParser, FunctionBase>(node, SymbolType::FUNCTION);
            if (out == nullptr) {
                return false;
            }
            copy_symbol_name(out->name_, out->full_name_, out->full_name_without_package_, *node);
            for (FieldParser* param : node->params) {
                FieldBase* copied = make<FieldParser, FieldBase>(param, SymbolType::FIELD);
                copy_symbol_name(copied->name_, copied->full_name_, copied->full_name_without_package_, *param);
            }
            if (!register_symbol(out, node)) {
                return false;
            }
            for (FieldParser* param : node->params) {
                if (!register_symbol(static_cast<FieldBase*>(made_[param]), param)) {
                    return false;
                }
            }
            return true;
        }

        bool Publisher::create_alias(AliasParser* alias) {
            SymbolNode* concrete = alias->file->concrete_type(const_cast<SymbolNode*>(alias->target));
            // K6: one TypeAlias : TypeInfo for type/function/servlet targets.
            if (concrete != nullptr
                && (concrete->node_type == SymbolType::STRUCT
                    || concrete->node_type == SymbolType::ENUM
                    || concrete->node_type == SymbolType::PRIMITIVE
                    || concrete->node_type == SymbolType::FUNCTION
                    || concrete->node_type == SymbolType::SERVLET)) {
                TypeAlias* copied = make<AliasParser, TypeAlias>(alias, SymbolType::TYPE_ALIAS);
                copy_symbol_name(copied->name_, copied->full_name_, copied->full_name_without_package_, *alias);
                return register_symbol(copied, alias);
            }
            alias->report_error(ErrorType::SEMANTIC, "alias `%s` target `%s` was not bound", alias->name, alias->target_name);
            return false;
        }

        bool Publisher::create_struct(StructParser* node) {
            StructBase* out = make<StructParser, StructBase>(node, SymbolType::STRUCT);
            if (out == nullptr) {
                return false;
            }
            out->full_name_ = node->full_name;
            out->full_name_without_package_ = node->full_name_without_package;
            for (EnumParser* child : node->nested_enums) {
                if (!create_enum(child)) {
                    return false;
                }
            }
            for (StructParser* child : node->nested_types) {
                if (!create_struct(child)) {
                    return false;
                }
            }
            for (FieldParser* field : node->fields) {
                FieldBase* copied = make<FieldParser, FieldBase>(field, SymbolType::FIELD);
                copy_symbol_name(copied->name_, copied->full_name_, copied->full_name_without_package_, *field);
                if (!register_symbol(copied, field)) {
                    return false;
                }
            }
            for (AliasParser* alias : node->aliases) {
                if (!create_alias(alias)) {
                    return false;
                }
            }
            copy_type(out->name_, node->declared_name);
            copy_parameters(out->parameters_, node->declared_name.arguments_, node->full_name);
            out->name_.arguments_.clear();
            out->generic_ = node->generic_;
            out->is_type_ = node->is_type_;
            return register_symbol(out, node);
        }

        bool Publisher::fill_field(FieldParser* node) {
            FieldBase* out = static_cast<FieldBase*>(made_[node]);
            if (out == nullptr) {
                return true;
            }
            const bool inplace = same_object(out, node);
            if (out->leading_comment_.empty()) {
                for (CommentParser* comment : node->leading_comment) {
                    out->leading_comment_.push_back(copy_comment(comment));
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(node->tailing_comment);
            }
            if (out->annotations_.empty()) {
                for (AnnotationParser* annotation : node->annotations) {
                    out->annotations_.push_back(copy_annotation(annotation));
                }
            }
            if (!inplace) {
                out->label_ = node->label_;
                copy_type(out->type_ref_, node->type_ref_);
                out->generic_ = node->generic_;
                out->id_ = node->id_;
                out->static_const_ = node->static_const_;
            }
            out->type_ = static_cast<const TypeInfo*>(made_[node->type]);
            out->container_ = static_cast<const StructBase*>(made_[node->container]);
            if (out->default_value_ == nullptr) {
                out->default_value_ = copy_value(node->default_value);
            }
            out->file_ = file_;
            return true;
        }

        bool Publisher::fill_enum(EnumParser* node) {
            EnumBase* out = static_cast<EnumBase*>(made_[node]);
            const bool inplace = same_object(out, node);
            if (out->leading_comment_.empty()) {
                for (CommentParser* comment : node->leading_comment) {
                    out->leading_comment_.push_back(copy_comment(comment));
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(node->tailing_comment);
            }
            if (out->annotations_.empty()) {
                for (AnnotationParser* annotation : node->annotations) {
                    out->annotations_.push_back(copy_annotation(annotation));
                }
            }
            out->is_class_ = node->is_class_;
            out->underlying_ = static_cast<EnumBase::UnderlyingType>(node->underlying_);
            out->container_ = static_cast<const StructBase*>(made_[node->container]);
            for (EnumValueParser* value : node->values) {
                EnumValueBase* copied = static_cast<EnumValueBase*>(made_[value]);
                if (copied->leading_comment_.empty()) {
                    for (CommentParser* comment : value->leading_comment) {
                        copied->leading_comment_.push_back(copy_comment(comment));
                    }
                }
                if (copied->tailing_comment_ == nullptr) {
                    copied->tailing_comment_ = copy_comment(value->tailing_comment);
                }
                copied->value_ = value->value_;
                copied->constexpr_field_ = static_cast<const FieldBase*>(made_[value->constexpr_field]);
                if (copied->annotations_.empty()) {
                    for (AnnotationParser* annotation : value->annotations) {
                        copied->annotations_.push_back(copy_annotation(annotation));
                    }
                }
                copied->parent_enum_ = out;
                if (!inplace) {
                    out->values_.push_back(copied);
                }
                if (!register_symbol(copied, value)) {
                    return false;
                }
            }
            return true;
        }

        bool Publisher::fill_function(FunctionParser* node) {
            FunctionBase* out = static_cast<FunctionBase*>(made_[node]);
            const bool inplace = same_object(out, node);
            if (out->leading_comment_.empty()) {
                for (CommentParser* comment : node->leading_comment) {
                    out->leading_comment_.push_back(copy_comment(comment));
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(node->tailing_comment);
            }
            if (out->annotations_.empty()) {
                for (AnnotationParser* annotation : node->annotations) {
                    out->annotations_.push_back(copy_annotation(annotation));
                }
            }
            if (out->parameters_.empty()) {
                copy_parameters(out->parameters_, node->parameters, node->full_name);
            }
            if (!inplace) {
                copy_type(out->return_type_, node->return_type_);
            }
            for (FieldParser* param : node->params) {
                if (!fill_field(param)) {
                    return false;
                }
                if (!inplace) {
                    out->params_.push_back(static_cast<FieldBase*>(made_[param]));
                }
            }
            out->ret_type_ = static_cast<const TypeInfo*>(made_[node->ret_type]);
            out->container_ = static_cast<const StructBase*>(made_[node->container]);
            out->servlet_ = static_cast<const ServletBase*>(made_[node->servlet]);
            return true;
        }

        bool Publisher::fill_struct(StructParser* node) {
            StructBase* out = static_cast<StructBase*>(made_[node]);
            const bool inplace = same_object(out, node);
            if (out->leading_comment_.empty()) {
                for (CommentParser* comment : node->leading_comment) {
                    out->leading_comment_.push_back(copy_comment(comment));
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(node->tailing_comment);
            }
            if (out->annotations_.empty()) {
                for (AnnotationParser* annotation : node->annotations) {
                    out->annotations_.push_back(copy_annotation(annotation));
                }
            }
            if (out->name_.name_.empty()) {
                copy_type(out->name_, node->declared_name);
                out->name_.arguments_.clear();
            } else if (inplace && !out->name_.arguments_.empty()) {
                out->name_.arguments_.clear();
            }
            if (out->parameters_.empty()) {
                copy_parameters(out->parameters_, node->declared_name.arguments_, node->full_name);
            }
            out->is_union_ = node->is_union_;
            out->generic_ = node->generic_;
            out->phy_type_ = node->phy_type_;
            out->container_ = static_cast<const StructBase*>(made_[node->container]);
            for (EnumParser* child : node->nested_enums) {
                if (!fill_enum(child)) {
                    return false;
                }
                if (!inplace) {
                    out->nested_enums_.push_back(static_cast<EnumBase*>(made_[child]));
                }
            }
            for (StructParser* child : node->nested_types) {
                if (!fill_struct(child)) {
                    return false;
                }
                if (!inplace) {
                    out->nested_types_.push_back(static_cast<StructBase*>(made_[child]));
                }
            }
            for (FieldParser* field : node->fields) {
                if (!fill_field(field)) {
                    return false;
                }
                if (!inplace) {
                    out->fields_.push_back(static_cast<FieldBase*>(made_[field]));
                }
            }
            for (AliasParser* alias : node->aliases) {
                SymbolBase* copied = made_[alias];
                SymbolBase* target = made_[alias->target];
                if (copied == nullptr || copied->symbol_type_ != SymbolType::TYPE_ALIAS) {
                    alias->report_error(ErrorType::SEMANTIC, "alias `%s` target `%s` was not bound", alias->name, alias->target_name);
                    return false;
                }
                TypeAlias* type_alias = static_cast<TypeAlias*>(copied);
                if (type_alias->leading_comment_.empty()) {
                    for (CommentParser* comment : alias->leading_comment) {
                        type_alias->leading_comment_.push_back(copy_comment(comment));
                    }
                }
                if (type_alias->tailing_comment_ == nullptr) {
                    type_alias->tailing_comment_ = copy_comment(alias->tailing_comment);
                }
                if (type_alias->annotations_.empty()) {
                    for (AnnotationParser* annotation : alias->annotations) {
                        type_alias->annotations_.push_back(copy_annotation(annotation));
                    }
                }
                type_alias->target_ = static_cast<const TypeInfo*>(target);
                type_alias->container_ = out;
                type_alias->is_using_ = alias->is_using_;
                if (!inplace) {
                    out->aliases_.push_back(type_alias);
                }
            }
            return true;
        }

        bool Publisher::fill_primitive(PrimitiveParser* node) {
            PrimitiveBase* out = static_cast<PrimitiveBase*>(made_[node]);
            if (out->leading_comment_.empty()) {
                for (CommentParser* comment : node->leading_comment) {
                    out->leading_comment_.push_back(copy_comment(comment));
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(node->tailing_comment);
            }
            if (out->annotations_.empty()) {
                for (AnnotationParser* annotation : node->annotations) {
                    out->annotations_.push_back(copy_annotation(annotation));
                }
            }
            out->phy_type_ = node->phy_type_;
            out->container_ = static_cast<const StructBase*>(made_[node->container]);
            return true;
        }

        bool Publisher::run(FileParser& file) {
            FileBase* out = make<FileParser, FileBase>(&file, SymbolType::FILE);
            const bool inplace = same_object(out, &file);
            out->name_.assign(file.name.data(), file.name.size());
            out->full_name_ = file.full_name;
            out->full_name_without_package_ = file.full_name_without_package;
            out->path_ = file.path;
            out->absolute_path_ = file.absolute_path;
            out->package_ = file.package;
            if (!destination_.add_file(out)) {
                return false;
            }
            file_ = out;

            for (EnumParser* node : file.enums) {
                if (!create_enum(node)) {
                    return false;
                }
            }
            for (StructParser* node : file.structs) {
                if (!create_struct(node)) {
                    return false;
                }
            }
            for (PrimitiveParser* node : file.primitives) {
                if (!create_primitive(node)) {
                    return false;
                }
            }
            for (FieldParser* node : file.constexprs) {
                FieldBase* copied = make<FieldParser, FieldBase>(node, SymbolType::FIELD);
                copy_symbol_name(copied->name_, copied->full_name_, copied->full_name_without_package_, *node);
                if (!register_symbol(copied, node)) {
                    return false;
                }
            }
            for (FunctionParser* node : file.functions) {
                if (!create_function(node)) {
                    return false;
                }
            }
            for (AliasParser* alias : file.aliases) {
                if (!create_alias(alias)) {
                    return false;
                }
            }
            for (ServletParser* node : file.servlets) {
                ServletBase* copied = make<ServletParser, ServletBase>(node, SymbolType::SERVLET);
                copied->full_name_ = node->full_name;
                copied->full_name_without_package_ = node->full_name_without_package;
                if (!register_symbol(copied, node)) {
                    return false;
                }
                for (FunctionParser* method : node->method) {
                    if (!create_function(method)) {
                        return false;
                    }
                }
            }

            if (file.edition != nullptr) {
                EditionBase* edition = make<EditionParser, EditionBase>(file.edition, SymbolType::EDITION);
                if (edition->leading_comment_ == nullptr) {
                    edition->leading_comment_ = copy_comment(file.edition->leading_comment);
                }
                edition->edition_.assign(file.edition->edition.data(), file.edition->edition.size());
                out->edition_ = edition;
            }
            for (PackageParser* node : file.packages) {
                PackageBase* copied = make<PackageParser, PackageBase>(node, SymbolType::PACKAGE);
                if (copied->leading_comment_ == nullptr) {
                    copied->leading_comment_ = copy_comment(node->leading_comment);
                }
                if (copied->tailing_comment_ == nullptr) {
                    copied->tailing_comment_ = copy_comment(node->tailing_comment);
                }
                copied->classify_.assign(node->classify.data(), node->classify.size());
                copied->package_.assign(node->package.data(), node->package.size());
                if (!inplace) {
                    out->packages_.push_back(copied);
                }
            }
            for (ImportParser* node : file.imports) {
                ImportBase* copied = make<ImportParser, ImportBase>(node, SymbolType::IMPORT);
                if (copied->leading_comment_ == nullptr) {
                    copied->leading_comment_ = copy_comment(node->leading_comment);
                }
                if (copied->tailing_comment_ == nullptr) {
                    copied->tailing_comment_ = copy_comment(node->tailing_comment);
                }
                if (copied->annotations_.empty()) {
                    for (AnnotationParser* annotation : node->annotations) {
                        copied->annotations_.push_back(copy_annotation(annotation));
                    }
                }
                copied->classify_.assign(node->classify.data(), node->classify.size());
                if (copied->path_.empty() && !unescape_literal(node->path, &copied->path_)) {
                    return false;
                }
                if (!inplace) {
                    out->imports_.push_back(copied);
                }
            }
            if (out->leading_comment_.empty()) {
                for (CommentParser* comment : file.leading_comment) {
                    out->leading_comment_.push_back(copy_comment(comment));
                }
            }
            if (out->tailing_comment_ == nullptr) {
                out->tailing_comment_ = copy_comment(file.tailing_comment);
            }
            if (out->annotations_.empty()) {
                for (AnnotationParser* annotation : file.annotations) {
                    out->annotations_.push_back(copy_annotation(annotation));
                }
            }
            for (EnumParser* node : file.enums) {
                if (!fill_enum(node)) {
                    return false;
                }
                if (!inplace) {
                    out->enums_.push_back(static_cast<EnumBase*>(made_[node]));
                }
            }
            for (StructParser* node : file.structs) {
                if (!fill_struct(node)) {
                    return false;
                }
                if (!inplace) {
                    out->structs_.push_back(static_cast<StructBase*>(made_[node]));
                }
            }
            for (PrimitiveParser* node : file.primitives) {
                if (!fill_primitive(node)) {
                    return false;
                }
                if (!inplace) {
                    out->primitives_.push_back(static_cast<PrimitiveBase*>(made_[node]));
                }
            }
            for (AliasParser* alias : file.aliases) {
                SymbolBase* copied = made_[alias];
                SymbolBase* target = made_[alias->target];
                if (copied == nullptr || copied->symbol_type_ != SymbolType::TYPE_ALIAS) {
                    alias->report_error(ErrorType::SEMANTIC, "alias `%s` target `%s` was not bound", alias->name, alias->target_name);
                    return false;
                }
                TypeAlias* type_alias = static_cast<TypeAlias*>(copied);
                if (type_alias->leading_comment_.empty()) {
                    for (CommentParser* comment : alias->leading_comment) {
                        type_alias->leading_comment_.push_back(copy_comment(comment));
                    }
                }
                if (type_alias->tailing_comment_ == nullptr) {
                    type_alias->tailing_comment_ = copy_comment(alias->tailing_comment);
                }
                if (type_alias->annotations_.empty()) {
                    for (AnnotationParser* annotation : alias->annotations) {
                        type_alias->annotations_.push_back(copy_annotation(annotation));
                    }
                }
                type_alias->target_ = static_cast<const TypeInfo*>(target);
                type_alias->is_using_ = alias->is_using_;
                if (!inplace) {
                    out->aliases_.push_back(type_alias);
                }
            }
            for (FieldParser* node : file.constexprs) {
                if (!fill_field(node)) {
                    return false;
                }
                if (!inplace) {
                    out->constexprs_.push_back(static_cast<FieldBase*>(made_[node]));
                }
            }
            for (FunctionParser* node : file.functions) {
                if (!fill_function(node)) {
                    return false;
                }
                if (!inplace) {
                    out->functions_.push_back(static_cast<FunctionBase*>(made_[node]));
                }
            }
            for (ServletParser* node : file.servlets) {
                ServletBase* copied = static_cast<ServletBase*>(made_[node]);
                const bool servlet_inplace = same_object(copied, node);
                if (copied->leading_comment_.empty()) {
                    for (CommentParser* comment : node->leading_comment) {
                        copied->leading_comment_.push_back(copy_comment(comment));
                    }
                }
                if (copied->tailing_comment_ == nullptr) {
                    copied->tailing_comment_ = copy_comment(node->tailing_comment);
                }
                if (copied->annotations_.empty()) {
                    for (AnnotationParser* annotation : node->annotations) {
                        copied->annotations_.push_back(copy_annotation(annotation));
                    }
                }
                if (!servlet_inplace) {
                    copy_type(copied->name_, node->declared_name);
                } else if (copied->name_.name_.empty()) {
                    copy_type(copied->name_, node->declared_name);
                }
                if (copied->parameters_.empty()) {
                    copy_parameters(copied->parameters_, node->declared_name.arguments_, node->full_name);
                }
                copied->name_.arguments_.clear();
                if (!servlet_inplace) {
                    copied->base_names_.resize(node->base_names_.size());
                    for (std::size_t i = 0; i < node->base_names_.size(); ++i) {
                        copy_type(copied->base_names_[i], node->base_names_[i]);
                    }
                    for (const ServletParser* base : node->bases) {
                        copied->bases_.push_back(static_cast<const ServletBase*>(made_[base]));
                    }
                }
                for (FunctionParser* method : node->method) {
                    if (!fill_function(method)) {
                        return false;
                    }
                    if (!servlet_inplace) {
                        copied->method_.push_back(static_cast<FunctionBase*>(made_[method]));
                    }
                }
                if (!inplace) {
                    out->servlets_.push_back(copied);
                }
            }
            return true;
        }

    }  // namespace

    bool publish_file(SchemaPoolBase& destination, FileParser& file) {
        Publisher publisher(destination);
        return publisher.run(file);
    }

}  // namespace shark::parser
