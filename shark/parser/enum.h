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
#include <shark/schema/schema_pool.h>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace shark::parser {

    ////////////////////////////////////////////////
    /// Enum declarations. P4: also EnumBase.
    ////////////////////////////////////////////////
    class EnumParser : public SymbolNode, public shark::EnumBase {
    public:
        friend class RegistryPool;
        EnumParser(const FileParser* f, RegistryPool * pool)
            : SymbolNode(SymbolType::ENUM, f, pool)
            , EnumBase() {
            symbol_type_ = SymbolType::ENUM;
        }
        ~EnumParser() override = default;

        using UnderlyingType = shark::EnumBase::UnderlyingType;

        bool parse(Lexer<ExpressionLexer> &lexer);
        bool bind_enum();

        std::vector<CommentParser*>    leading_comment;
        CommentParser                 *tailing_comment{nullptr};
        std::vector<AnnotationParser*> annotations;
        std::vector<EnumValueParser*>  values;
        const StructParser*            container{nullptr};
    private:
        bool parse_underlying(Lexer<ExpressionLexer> &lexer);

    };
}  // namespace shark::parser
