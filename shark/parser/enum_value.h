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
#include <shark/parser/symbol.h>
#include <shark/io/lexer.h>
#include <shark/parser/annotation.h>
#include <shark/parser/fwd.h>
#include <shark/schema/schema_pool.h>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <functional>

namespace shark::parser {

    ////////////////////////////////////////////////
    /// enum value declarations.
    /// P4: also EnumValueBase — value lives on the base; SymbolNode kept for Registry.
    ////////////////////////////////////////////////
    class EnumValueParser : public SymbolNode, public shark::EnumValueBase {
    public:
        ~EnumValueParser() override = default;

        bool parse(Lexer<ExpressionLexer> &lexer);

        std::vector<CommentParser*>      leading_comment;
        CommentParser                   *tailing_comment{nullptr};
        /// Empty when value_ is an integer literal. Otherwise a constexpr name
        /// viewed from the source buffer. `bind_enum` resolves it into value_
        /// and stores the field in constexpr_field.
        std::string_view              constexpr_ref;
        FieldParser                  *constexpr_field{nullptr};
        std::vector<AnnotationParser*>  annotations;
        const EnumParser *parent_enum{nullptr};

    private:
        friend class RegistryPool;
        EnumValueParser(const FileParser* f, RegistryPool *pool)
            : SymbolNode(SymbolType::ENUM_VALUE, f, pool)
            , EnumValueBase() {
            symbol_type_ = SymbolType::ENUM_VALUE;
        }
        bool parse_leading(Lexer<ExpressionLexer> &lexer);

        bool parse_value(Lexer<ExpressionLexer> &lexer);
    };
}  // namespace shark::parser
