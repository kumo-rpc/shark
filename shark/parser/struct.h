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

#pragma once


#include <shark/parser/comment.h>
#include <shark/parser/enum_value.h>
#include <shark/parser/annotation.h>
#include <shark/io/lexer.h>
#include <shark/parser/type_name.h>
#include <shark/schema/schema_pool.h>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace shark::parser {

    ////////////////////////////////////////////////
    /// Struct / union declarations. P4: also StructBase.
    /// Scalar flags / phy_type_ / is_type_ live on StructBase/TypeInfo.
    /// Parser child lists and `declared_name` stay until bind unifies name_.
    ////////////////////////////////////////////////
    class StructParser : public SymbolNode, public shark::StructBase {
    public:
        friend class RegistryPool;
        StructParser(const FileParser* f, RegistryPool * pool)
            : SymbolNode(SymbolType::STRUCT, f, pool)
            , StructBase() {
            symbol_type_ = SymbolType::STRUCT;
        }
        ~StructParser() override = default;

        bool parse(Lexer<ExpressionLexer> &lexer);

        enum class BindStep {
            DONE,
            WAIT,
            FAIL,
        };

        BindStep bind_struct();

        bool is_container_type() const {
            return phy_type_ >= PhysicalType::CONTAINER_MIN &&
                   phy_type_ <= PhysicalType::CONTAINER_MAX;
        }

        std::vector<CommentParser*>     leading_comment;
        CommentParser                  *tailing_comment{nullptr};
        std::vector<AnnotationParser*>  annotations;
        std::vector<FieldParser*>       fields;
        std::vector<StructParser*>      nested_types;
        std::vector<EnumParser*>        nested_enums;
        std::vector<AliasParser*>       aliases;
        const StructParser*             container{nullptr};
        bool                          builtin{false};
        /// Declaration name, including generic arguments. SymbolNode::name stays bare.
        TypeName                      declared_name;

    private:
        bool parse_field(Lexer<ExpressionLexer>& lexer,
            std::vector<CommentParser*>& comments,
            std::vector<AnnotationParser*>& annotations);
        bool parse_nested_enum(Lexer<ExpressionLexer>& lexer,
            std::vector<CommentParser*>& comments,
            std::vector<AnnotationParser*>& annotations);
        bool parse_nested_struct(Lexer<ExpressionLexer>& lexer,
            std::vector<CommentParser*>& comments,
            std::vector<AnnotationParser*>& annotations);
        bool parse_nested_union(Lexer<ExpressionLexer>& lexer,
            std::vector<CommentParser*>& comments,
            std::vector<AnnotationParser*>& annotations);
        bool parse_alias(Lexer<ExpressionLexer>& lexer,
            std::vector<CommentParser*>& comments,
            std::vector<AnnotationParser*>& annotations);
    };
}  // namespace shark::parser
