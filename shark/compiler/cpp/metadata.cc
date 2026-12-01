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

#include <shark/compiler/cpp/metadata.h>
#include <shark/common/clog.h>
#include <turbo/strings/str_replace.h>

#include <charconv>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace shark::compiler::cpp {

    std::string metadata_symbol(const SchemaFile* file) {
        if (file == nullptr) {
            return {};
        }
        return turbo::StrReplaceAll(file->path() + "_" + file->package(), {{"/", "_"}, {".", "_"}});
    }

    namespace {

        using ::shark::schema::Annotation;
        using ::shark::schema::ConstKind;
        using ::shark::schema::ConstMapEntry;
        using ::shark::schema::ConstStructField;
        using ::shark::schema::ConstValue;
        using ::shark::schema::ConstraintOp;
        using ::shark::schema::Enum;
        using ::shark::schema::EnumUnderlying;
        using ::shark::schema::EnumValue;
        using ::shark::schema::Field;
        using ::shark::schema::FieldLabel;
        using ::shark::schema::File;
        using ::shark::schema::Function;
        using ::shark::schema::FunctionAlias;
        using ::shark::schema::GenericParam;
        using ::shark::schema::Import;
        using ::shark::schema::Package;
        using ::shark::schema::PhysicalType;
        using ::shark::schema::Primitive;
        using ::shark::schema::Servlet;
        using ::shark::schema::ServletAlias;
        using ::shark::schema::Struct;
        using ::shark::schema::TypeAlias;
        using ::shark::schema::TypeConstraint;
        using ::shark::schema::TypeName;

        std::string escape_cpp(const std::string& text) {
            std::string out;
            out.reserve(text.size());
            for (unsigned char c : text) {
                switch (c) {
                    case '\\':
                        out.append("\\\\");
                        break;
                    case '"':
                        out.append("\\\"");
                        break;
                    case '\n':
                        out.append("\\n");
                        break;
                    case '\r':
                        out.append("\\r");
                        break;
                    case '\t':
                        out.append("\\t");
                        break;
                    default:
                        out.push_back(static_cast<char>(c));
                        break;
                }
            }
            return out;
        }

        const char* spell_label(FieldLabel label) {
            switch (label) {
                case FieldLabel::REQUIRED:
                    return "::shark::schema::FieldLabel::REQUIRED";
                case FieldLabel::OPTIONAL:
                    return "::shark::schema::FieldLabel::OPTIONAL";
                case FieldLabel::CONSTEXPR:
                    return "::shark::schema::FieldLabel::CONSTEXPR";
            }
            return "::shark::schema::FieldLabel::REQUIRED";
        }

        const char* spell_phy(PhysicalType phy) {
            switch (phy) {
                case PhysicalType::VOID:
                    return "::shark::schema::PhysicalType::VOID";
                case PhysicalType::BOOL:
                    return "::shark::schema::PhysicalType::BOOL";
                case PhysicalType::INT8:
                    return "::shark::schema::PhysicalType::INT8";
                case PhysicalType::UINT8:
                    return "::shark::schema::PhysicalType::UINT8";
                case PhysicalType::INT16:
                    return "::shark::schema::PhysicalType::INT16";
                case PhysicalType::UINT16:
                    return "::shark::schema::PhysicalType::UINT16";
                case PhysicalType::INT32:
                    return "::shark::schema::PhysicalType::INT32";
                case PhysicalType::UINT32:
                    return "::shark::schema::PhysicalType::UINT32";
                case PhysicalType::INT64:
                    return "::shark::schema::PhysicalType::INT64";
                case PhysicalType::UINT64:
                    return "::shark::schema::PhysicalType::UINT64";
                case PhysicalType::INT128:
                    return "::shark::schema::PhysicalType::INT128";
                case PhysicalType::UINT128:
                    return "::shark::schema::PhysicalType::UINT128";
                case PhysicalType::FLOAT32:
                    return "::shark::schema::PhysicalType::FLOAT32";
                case PhysicalType::FLOAT64:
                    return "::shark::schema::PhysicalType::FLOAT64";
                case PhysicalType::STRING:
                    return "::shark::schema::PhysicalType::STRING";
                case PhysicalType::STRUCT:
                    return "::shark::schema::PhysicalType::STRUCT";
                case PhysicalType::LIST:
                    return "::shark::schema::PhysicalType::LIST";
                case PhysicalType::SET:
                    return "::shark::schema::PhysicalType::SET";
                case PhysicalType::MAP:
                    return "::shark::schema::PhysicalType::MAP";
                case PhysicalType::OPTIONAL:
                    return "::shark::schema::PhysicalType::OPTIONAL";
            }
            return "::shark::schema::PhysicalType::VOID";
        }

        const char* spell_underlying(EnumUnderlying underlying) {
            switch (underlying) {
                case EnumUnderlying::NONE:
                    return "::shark::schema::EnumUnderlying::NONE";
                case EnumUnderlying::INT8:
                    return "::shark::schema::EnumUnderlying::INT8";
                case EnumUnderlying::UINT8:
                    return "::shark::schema::EnumUnderlying::UINT8";
                case EnumUnderlying::INT16:
                    return "::shark::schema::EnumUnderlying::INT16";
                case EnumUnderlying::UINT16:
                    return "::shark::schema::EnumUnderlying::UINT16";
                case EnumUnderlying::INT32:
                    return "::shark::schema::EnumUnderlying::INT32";
                case EnumUnderlying::UINT32:
                    return "::shark::schema::EnumUnderlying::UINT32";
            }
            return "::shark::schema::EnumUnderlying::NONE";
        }

        const char* spell_op(ConstraintOp op) {
            switch (op) {
                case ConstraintOp::CALL:
                    return "::shark::schema::ConstraintOp::CALL";
                case ConstraintOp::NOT:
                    return "::shark::schema::ConstraintOp::NOT";
                case ConstraintOp::AND:
                    return "::shark::schema::ConstraintOp::AND";
                case ConstraintOp::OR:
                    return "::shark::schema::ConstraintOp::OR";
            }
            return "::shark::schema::ConstraintOp::CALL";
        }

        const char* spell_kind(ConstKind kind) {
            switch (kind) {
                case ConstKind::NONE:
                    return "::shark::schema::ConstKind::NONE";
                case ConstKind::BOOL:
                    return "::shark::schema::ConstKind::BOOL";
                case ConstKind::INT64:
                    return "::shark::schema::ConstKind::INT64";
                case ConstKind::FLOAT64:
                    return "::shark::schema::ConstKind::FLOAT64";
                case ConstKind::STRING:
                    return "::shark::schema::ConstKind::STRING";
                case ConstKind::IDENT:
                    return "::shark::schema::ConstKind::IDENT";
                case ConstKind::LIST:
                    return "::shark::schema::ConstKind::LIST";
                case ConstKind::MAP:
                    return "::shark::schema::ConstKind::MAP";
                case ConstKind::STRUCT:
                    return "::shark::schema::ConstKind::STRUCT";
            }
            return "::shark::schema::ConstKind::NONE";
        }

        class Emitter {
        public:
            explicit Emitter(io::Printer& printer) : _printer(printer) {}

            void emit_file(const std::string& symbol, const File& file, const std::vector<std::string>& dependencies) {
                const std::string variable = "shark_schema_" + symbol;
                line("namespace shark {");
                indent();
                line("static const ::shark::schema::File " + variable + " = [] {");
                indent();
                line("::shark::schema::File out;");
                emit_file_body("out", file);
                line("return out;");
                outdent();
                line("}();");
                line("const ::shark::schema::File* " + symbol + "() {");
                indent();
                line("return &" + variable + ";");
                outdent();
                line("}");
                line("class FileBase;");
                line("FileBase* load_generated_file(const ::shark::schema::File* file);");
                line("FileBase* shark_schema_load_" + symbol + "();");
                if (dependencies.empty()) {
                    line("extern const FileTable shark_schema_table_" + symbol + " = {nullptr, 0, shark_schema_load_" + symbol + "};");
                } else {
                    for (const std::string& dependency : dependencies) {
                        line("extern const FileTable shark_schema_table_" + dependency + ";");
                    }
                    line("static const FileTable* const shark_schema_deps_" + symbol + "[] = {");
                    indent();
                    for (std::size_t i = 0; i < dependencies.size(); ++i) {
                        const char* comma = i + 1 == dependencies.size() ? "" : ",";
                        line("&shark_schema_table_" + dependencies[i] + comma);
                    }
                    outdent();
                    line("};");
                    line("extern const FileTable shark_schema_table_" + symbol + " = {shark_schema_deps_" + symbol + ", " + std::to_string(dependencies.size()) + ", shark_schema_load_" + symbol + "};");
                }
                line("FileBase* shark_schema_load_" + symbol + "() {");
                indent();
                line("static FileBase* loaded = nullptr;");
                line("if (loaded != nullptr) {");
                indent();
                line("return loaded;");
                outdent();
                line("}");
                line("// Retry until success: other TUs may call us before this File static is constructed.");
                line("if (!" + variable + ".has_path() ||");
                line("    " + variable + ".path.empty()) {");
                indent();
                line("return nullptr;");
                outdent();
                line("}");
                line("static bool in_progress = false;");
                line("if (in_progress) {");
                indent();
                line("return nullptr;");
                outdent();
                line("}");
                line("in_progress = true;");
                line("for (int i = 0; i < shark_schema_table_" + symbol + ".dep_count; ++i) {");
                indent();
                line("shark_schema_table_" + symbol + ".deps[i]->load();");
                outdent();
                line("}");
                line("loaded = load_generated_file(&" + variable + ");");
                line("in_progress = false;");
                line("return loaded;");
                outdent();
                line("}");
                line("static const bool shark_schema_init_" + symbol + " = (shark_schema_load_" + symbol + "(), true);");
                outdent();
                line("}  // namespace shark");
            }

        private:
            void line(const std::string& text) {
                _printer.print_raw(std::string(_indent * 4, ' ') + text + "\n");
            }

            void indent() { ++_indent; }
            void outdent() { --_indent; }

            void assign_string(const std::string& expr, const char* field, const std::string& value) {
                line(expr + "." + field + " = \"" + escape_cpp(value) + "\";");
                line(expr + ".mark_" + field + "();");
            }

            void assign_bool(const std::string& expr, const char* field, bool value) {
                line(expr + "." + field + " = " + (value ? "true" : "false") + ";");
                line(expr + ".mark_" + field + "();");
            }

            void assign_int(const std::string& expr, const char* field, int64_t value) {
                line(expr + "." + field + " = " + std::to_string(value) + ";");
                line(expr + ".mark_" + field + "();");
            }

            void assign_float(const std::string& expr, const char* field, double value) {
                char buffer[64];
                auto result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::general);
                std::string txt(buffer, result.ptr);
                if (txt.find('.') == std::string::npos &&
                    txt.find('e') == std::string::npos && txt.find('E') == std::string::npos) {
                    txt.append(".0");
                }
                line(expr + "." + field + " = " + txt + ";");
                line(expr + ".mark_" + field + "();");
            }

            void assign_token(const std::string& expr, const char* field, const char* token) {
                line(expr + "." + field + " = " + token + ";");
                line(expr + ".mark_" + field + "();");
            }

            template <typename T, typename Emit>
            void emit_vec(const std::string& expr, const char* field, const char* type, const std::vector<T>& items, Emit emit) {
                for (const T& item : items) {
                    const std::string name = "shark_schema_value_" + std::to_string(_value_depth);
                    line("{");
                    indent();
                    line(std::string(type) + " " + name + ";");
                    ++_value_depth;
                    emit(name, item);
                    --_value_depth;
                    line(expr + "." + field + ".push_back(std::move(" + name + "));");
                    outdent();
                    line("}");
                }
                line(expr + ".mark_" + std::string(field) + "();");
            }

            void emit_strings(const std::string& expr, const char* field, const std::vector<std::string>& items) {
                for (const std::string& item : items) {
                    line(expr + "." + field + ".push_back(\"" + escape_cpp(item) + "\");");
                }
                line(expr + ".mark_" + field + "();");
            }

            void emit_type_name(const std::string& expr, const TypeName& value);
            void emit_constraint(const std::string& expr, const TypeConstraint& value);
            void emit_generic_param(const std::string& expr, const GenericParam& value);
            void emit_const(const std::string& expr, const ConstValue& value);
            void emit_annotation(const std::string& expr, const Annotation& value);
            void emit_package(const std::string& expr, const Package& value);
            void emit_import(const std::string& expr, const Import& value);
            void emit_enum_value(const std::string& expr, const EnumValue& value);
            void emit_enum(const std::string& expr, const Enum& value);
            void emit_field(const std::string& expr, const Field& value);
            void emit_primitive(const std::string& expr, const Primitive& value);
            void emit_alias(const std::string& expr, const TypeAlias& value);
            void emit_function(const std::string& expr, const Function& value);
            void emit_function_alias(const std::string& expr, const FunctionAlias& value);
            void emit_servlet(const std::string& expr, const Servlet& value);
            void emit_servlet_alias(const std::string& expr, const ServletAlias& value);
            void emit_struct(const std::string& expr, const Struct& value);
            void emit_file_body(const std::string& expr, const File& value);

            io::Printer& _printer;
            int _indent{0};
            int _value_depth{0};
        };

        void Emitter::emit_type_name(const std::string& expr, const TypeName& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_is_parameter()) {
                assign_bool(expr, "is_parameter", value.is_parameter);
            }
            if (value.has_arguments()) {
                emit_vec(expr, "arguments", "::shark::schema::TypeName", value.arguments, [this](const std::string& item, const TypeName& nested) {
                    emit_type_name(item, nested);
                });
            }
            if (value.has_constraint()) {
                emit_constraint(expr + ".constraint", value.constraint);
                line(expr + ".mark_constraint();");
            }
            if (value.has_resolved_type()) {
                assign_string(expr, "resolved_type", value.resolved_type);
            }
        }

        void Emitter::emit_constraint(const std::string& expr, const TypeConstraint& value) {
            if (value.has_op()) {
                assign_token(expr, "op", spell_op(value.op));
            }
            if (value.has_function()) {
                if (value.function.has_name()) {
                    assign_string(expr + ".function", "name", value.function.name);
                }
                if (value.function.has_arguments()) {
                    emit_vec(expr + ".function", "arguments", "::shark::schema::TypeName", value.function.arguments, [this](const std::string& item, const TypeName& nested) {
                        emit_type_name(item, nested);
                    });
                }
                line(expr + ".mark_function();");
            }
            if (value.has_operands()) {
                emit_vec(expr, "operands", "::shark::schema::TypeConstraint", value.operands, [this](const std::string& item, const TypeConstraint& nested) {
                    emit_constraint(item, nested);
                });
            }
        }

        void Emitter::emit_const(const std::string& expr, const ConstValue& value) {
            if (value.has_kind()) {
                assign_token(expr, "kind", spell_kind(value.kind));
            }
            if (value.has_bool_value()) {
                assign_bool(expr, "bool_value", value.bool_value);
            }
            if (value.has_int_value()) {
                assign_int(expr, "int_value", value.int_value);
            }
            if (value.has_float_value()) {
                assign_float(expr, "float_value", value.float_value);
            }
            if (value.has_string_value()) {
                assign_string(expr, "string_value", value.string_value);
            }
            if (value.has_ident()) {
                if (value.ident.has_name()) {
                    assign_string(expr + ".ident", "name", value.ident.name);
                }
                if (value.ident.has_enum_type()) {
                    assign_string(expr + ".ident", "enum_type", value.ident.enum_type);
                }
                if (value.ident.has_enumerator()) {
                    assign_string(expr + ".ident", "enumerator", value.ident.enumerator);
                }
                line(expr + ".mark_ident();");
            }
            if (value.has_elements()) {
                emit_vec(expr, "elements", "::shark::schema::ConstValue", value.elements, [this](const std::string& item, const ConstValue& nested) {
                    emit_const(item, nested);
                });
            }
            if (value.has_entries()) {
                emit_vec(expr, "entries", "::shark::schema::ConstMapEntry", value.entries, [this](const std::string& item, const ConstMapEntry& nested) {
                    if (nested.has_key()) {
                        emit_const(item + ".key", nested.key);
                        line(item + ".mark_key();");
                    }
                    if (nested.has_value()) {
                        emit_const(item + ".value", nested.value);
                        line(item + ".mark_value();");
                    }
                });
            }
            if (value.has_fields()) {
                emit_vec(expr, "fields", "::shark::schema::ConstStructField", value.fields, [this](const std::string& item, const ConstStructField& nested) {
                    if (nested.has_field()) {
                        assign_string(item, "field", nested.field);
                    }
                    if (nested.has_value()) {
                        emit_const(item + ".value", nested.value);
                        line(item + ".mark_value();");
                    }
                });
            }
        }

        void Emitter::emit_annotation(const std::string& expr, const Annotation& value) {
            if (value.has_classify()) {
                assign_string(expr, "classify", value.classify);
            }
            if (value.has_key()) {
                assign_string(expr, "key", value.key);
            }
            if (value.has_type_name()) {
                emit_type_name(expr + ".type_name", value.type_name);
                line(expr + ".mark_type_name();");
            }
            if (value.has_value()) {
                emit_const(expr + ".value", value.value);
                line(expr + ".mark_value();");
            }
            if (value.has_file_level()) {
                assign_bool(expr, "file_level", value.file_level);
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_package(const std::string& expr, const Package& value) {
            if (value.has_classify()) {
                assign_string(expr, "classify", value.classify);
            }
            if (value.has_package()) {
                assign_string(expr, "package", value.package);
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_import(const std::string& expr, const Import& value) {
            if (value.has_classify()) {
                assign_string(expr, "classify", value.classify);
            }
            if (value.has_path()) {
                assign_string(expr, "path", value.path);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_enum_value(const std::string& expr, const EnumValue& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_value()) {
                assign_int(expr, "value", value.value);
            }
            if (value.has_constexpr_field()) {
                assign_string(expr, "constexpr_field", value.constexpr_field);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_enum(const std::string& expr, const Enum& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_is_class()) {
                assign_bool(expr, "is_class", value.is_class);
            }
            if (value.has_underlying()) {
                assign_token(expr, "underlying", spell_underlying(value.underlying));
            }
            if (value.has_phy_type()) {
                assign_token(expr, "phy_type", spell_phy(value.phy_type));
            }
            if (value.has_values()) {
                emit_vec(expr, "values", "::shark::schema::EnumValue", value.values, [this](const std::string& item, const EnumValue& nested) {
                    emit_enum_value(item, nested);
                });
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_field(const std::string& expr, const Field& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_label()) {
                assign_token(expr, "label", spell_label(value.label));
            }
            if (value.has_id()) {
                assign_int(expr, "id", value.id);
            }
            if (value.has_generic()) {
                assign_bool(expr, "generic", value.generic);
            }
            if (value.has_static_const()) {
                assign_bool(expr, "static_const", value.static_const);
            }
            if (value.has_type_ref()) {
                emit_type_name(expr + ".type_ref", value.type_ref);
                line(expr + ".mark_type_ref();");
            }
            if (value.has_resolved_type()) {
                assign_string(expr, "resolved_type", value.resolved_type);
            }
            if (value.has_phy_type()) {
                assign_token(expr, "phy_type", spell_phy(value.phy_type));
            }
            if (value.has_default_value()) {
                emit_const(expr + ".default_value", value.default_value);
                line(expr + ".mark_default_value();");
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_container()) {
                assign_string(expr, "container", value.container);
            }
            if (value.has_file()) {
                assign_string(expr, "file", value.file);
            }
        }

        void Emitter::emit_primitive(const std::string& expr, const Primitive& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_phy_type()) {
                assign_token(expr, "phy_type", spell_phy(value.phy_type));
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_alias(const std::string& expr, const TypeAlias& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_target()) {
                assign_string(expr, "target", value.target);
            }
            if (value.has_is_using()) {
                assign_bool(expr, "is_using", value.is_using);
            }
            if (value.has_phy_type()) {
                assign_token(expr, "phy_type", spell_phy(value.phy_type));
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_function(const std::string& expr, const Function& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_parameters()) {
                emit_vec(expr, "parameters", "::shark::schema::GenericParam", value.parameters, [this](const std::string& item, const GenericParam& nested) {
                    emit_generic_param(item, nested);
                });
            }
            if (value.has_return_type()) {
                emit_type_name(expr + ".return_type", value.return_type);
                line(expr + ".mark_return_type();");
            }
            if (value.has_params()) {
                emit_vec(expr, "params", "::shark::schema::Field", value.params, [this](const std::string& item, const Field& nested) {
                    emit_field(item, nested);
                });
            }
            if (value.has_args()) {
                emit_strings(expr, "args", value.args);
            }
            if (value.has_ret_type()) {
                assign_string(expr, "ret_type", value.ret_type);
            }
            if (value.has_container()) {
                assign_string(expr, "container", value.container);
            }
            if (value.has_servlet()) {
                assign_string(expr, "servlet", value.servlet);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_function_alias(const std::string& expr, const FunctionAlias& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_target()) {
                assign_string(expr, "target", value.target);
            }
            if (value.has_is_using()) {
                assign_bool(expr, "is_using", value.is_using);
            }
            if (value.has_parameters()) {
                emit_vec(expr, "parameters", "::shark::schema::GenericParam", value.parameters, [this](const std::string& item, const GenericParam& nested) {
                    emit_generic_param(item, nested);
                });
            }
            if (value.has_return_type()) {
                emit_type_name(expr + ".return_type", value.return_type);
                line(expr + ".mark_return_type();");
            }
            if (value.has_container()) {
                assign_string(expr, "container", value.container);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_servlet(const std::string& expr, const Servlet& value) {
            if (value.has_name()) {
                emit_type_name(expr + ".name", value.name);
                line(expr + ".mark_name();");
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_base_names()) {
                emit_vec(expr, "base_names", "::shark::schema::TypeName", value.base_names, [this](const std::string& item, const TypeName& nested) {
                    emit_type_name(item, nested);
                });
            }
            if (value.has_bases()) {
                emit_strings(expr, "bases", value.bases);
            }
            if (value.has_method()) {
                emit_vec(expr, "method", "::shark::schema::Function", value.method, [this](const std::string& item, const Function& nested) {
                    emit_function(item, nested);
                });
            }
            if (value.has_container()) {
                assign_string(expr, "container", value.container);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
            if (value.has_parameters()) {
                emit_vec(expr, "parameters", "::shark::schema::GenericParam", value.parameters, [this](const std::string& item, const GenericParam& nested) {
                    emit_generic_param(item, nested);
                });
            }
        }

        void Emitter::emit_servlet_alias(const std::string& expr, const ServletAlias& value) {
            if (value.has_name()) {
                emit_type_name(expr + ".name", value.name);
                line(expr + ".mark_name();");
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_target()) {
                assign_string(expr, "target", value.target);
            }
            if (value.has_is_using()) {
                assign_bool(expr, "is_using", value.is_using);
            }
            if (value.has_container()) {
                assign_string(expr, "container", value.container);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
        }

        void Emitter::emit_generic_param(const std::string& expr, const GenericParam& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_type()) {
                assign_string(expr, "type", value.type);
            }
            if (value.has_constraint()) {
                emit_constraint(expr + ".constraint", value.constraint);
                line(expr + ".mark_constraint();");
            }
            if (value.has_subs()) {
                emit_vec(expr, "subs", "::shark::schema::GenericParam", value.subs, [this](const std::string& item, const GenericParam& nested) {
                    emit_generic_param(item, nested);
                });
            }
        }

        void Emitter::emit_struct(const std::string& expr, const Struct& value) {
            if (value.has_name()) {
                emit_type_name(expr + ".name", value.name);
                line(expr + ".mark_name();");
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_is_union()) {
                assign_bool(expr, "is_union", value.is_union);
            }
            if (value.has_generic()) {
                assign_bool(expr, "generic", value.generic);
            }
            if (value.has_phy_type()) {
                assign_token(expr, "phy_type", spell_phy(value.phy_type));
            }
            if (value.has_fields()) {
                emit_vec(expr, "fields", "::shark::schema::Field", value.fields, [this](const std::string& item, const Field& nested) {
                    emit_field(item, nested);
                });
            }
            if (value.has_nested_types()) {
                emit_vec(expr, "nested_types", "::shark::schema::Struct", value.nested_types, [this](const std::string& item, const Struct& nested) {
                    emit_struct(item, nested);
                });
            }
            if (value.has_nested_enums()) {
                emit_vec(expr, "nested_enums", "::shark::schema::Enum", value.nested_enums, [this](const std::string& item, const Enum& nested) {
                    emit_enum(item, nested);
                });
            }
            if (value.has_aliases()) {
                emit_vec(expr, "aliases", "::shark::schema::TypeAlias", value.aliases, [this](const std::string& item, const TypeAlias& nested) {
                    emit_alias(item, nested);
                });
            }
            if (value.has_function_aliases()) {
                emit_vec(expr, "function_aliases", "::shark::schema::FunctionAlias", value.function_aliases, [this](const std::string& item, const FunctionAlias& nested) {
                    emit_function_alias(item, nested);
                });
            }
            if (value.has_servlet_aliases()) {
                emit_vec(expr, "servlet_aliases", "::shark::schema::ServletAlias", value.servlet_aliases, [this](const std::string& item, const ServletAlias& nested) {
                    emit_servlet_alias(item, nested);
                });
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
            if (value.has_is_type()) {
                assign_bool(expr, "is_type", value.is_type);
            }
            if (value.has_parameters()) {
                emit_vec(expr, "parameters", "::shark::schema::GenericParam", value.parameters, [this](const std::string& item, const GenericParam& nested) {
                    emit_generic_param(item, nested);
                });
            }
        }

        void Emitter::emit_file_body(const std::string& expr, const File& value) {
            if (value.has_name()) {
                assign_string(expr, "name", value.name);
            }
            if (value.has_full_name()) {
                assign_string(expr, "full_name", value.full_name);
            }
            if (value.has_full_name_without_package()) {
                assign_string(expr, "full_name_without_package", value.full_name_without_package);
            }
            if (value.has_path()) {
                assign_string(expr, "path", value.path);
            }
            if (value.has_absolute_path()) {
                assign_string(expr, "absolute_path", value.absolute_path);
            }
            if (value.has_package()) {
                assign_string(expr, "package", value.package);
            }
            if (value.has_edition()) {
                assign_string(expr, "edition", value.edition);
            }
            if (value.has_packages()) {
                emit_vec(expr, "packages", "::shark::schema::Package", value.packages, [this](const std::string& item, const Package& nested) {
                    emit_package(item, nested);
                });
            }
            if (value.has_imports()) {
                emit_vec(expr, "imports", "::shark::schema::Import", value.imports, [this](const std::string& item, const Import& nested) {
                    emit_import(item, nested);
                });
            }
            if (value.has_leading_comments()) {
                emit_strings(expr, "leading_comments", value.leading_comments);
            }
            if (value.has_tailing_comment()) {
                assign_string(expr, "tailing_comment", value.tailing_comment);
            }
            if (value.has_annotations()) {
                emit_vec(expr, "annotations", "::shark::schema::Annotation", value.annotations, [this](const std::string& item, const Annotation& nested) {
                    emit_annotation(item, nested);
                });
            }
            if (value.has_enums()) {
                emit_vec(expr, "enums", "::shark::schema::Enum", value.enums, [this](const std::string& item, const Enum& nested) {
                    emit_enum(item, nested);
                });
            }
            if (value.has_structs()) {
                emit_vec(expr, "structs", "::shark::schema::Struct", value.structs, [this](const std::string& item, const Struct& nested) {
                    emit_struct(item, nested);
                });
            }
            if (value.has_primitives()) {
                emit_vec(expr, "primitives", "::shark::schema::Primitive", value.primitives, [this](const std::string& item, const Primitive& nested) {
                    emit_primitive(item, nested);
                });
            }
            if (value.has_servlets()) {
                emit_vec(expr, "servlets", "::shark::schema::Servlet", value.servlets, [this](const std::string& item, const Servlet& nested) {
                    emit_servlet(item, nested);
                });
            }
            if (value.has_functions()) {
                emit_vec(expr, "functions", "::shark::schema::Function", value.functions, [this](const std::string& item, const Function& nested) {
                    emit_function(item, nested);
                });
            }
            if (value.has_constexprs()) {
                emit_vec(expr, "constexprs", "::shark::schema::Field", value.constexprs, [this](const std::string& item, const Field& nested) {
                    emit_field(item, nested);
                });
            }
            if (value.has_aliases()) {
                emit_vec(expr, "aliases", "::shark::schema::TypeAlias", value.aliases, [this](const std::string& item, const TypeAlias& nested) {
                    emit_alias(item, nested);
                });
            }
            if (value.has_dependencies()) {
                emit_strings(expr, "dependencies", value.dependencies);
            }
        }

    }  // namespace

    void generate_file_metadata_declare(io::Printer& printer, const SchemaFile* file) {
        if (file == nullptr) {
            return;
        }
        std::map<std::string, std::string> vars;
        vars["symbol"] = metadata_symbol(file);
        printer.print(vars,
            "namespace schema {\n"
            "class File;\n"
            "}\n"
            "const schema::File* $symbol$();\n"
            "class FileBase;\n"
            "FileBase* shark_schema_load_$symbol$();\n");
    }

    void generate_file_metadata(io::Printer& printer, const SchemaFile* file) {
        if (file == nullptr) {
            return;
        }
        ::shark::schema::File metadata;
        file->export_to(&metadata);
        std::vector<std::string> dependencies;
        for (uint32_t i = 0; i < file->import_size(); ++i) {
            const SchemaImport* import = file->import(i);
            if (import == nullptr || !import->classify().empty()) {
                continue;
            }
            const SchemaFile* imported = file->imported_file(i);
            if (imported == nullptr) {
                shark::common::report_error(file->path() + " import `" + import->path() + "` was not loaded");
                continue;
            }
            const std::string dependency = metadata_symbol(imported);
            if (!dependency.empty()) {
                dependencies.push_back(dependency);
            }
        }
        Emitter emitter(printer);
        emitter.emit_file(metadata_symbol(file), metadata, dependencies);
    }

}  // namespace shark::compiler::cpp
