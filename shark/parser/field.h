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


#include <shark/parser/annotation.h>
#include <shark/parser/comment.h>
#include <shark/parser/const_value.h>
#include <shark/io/lexer.h>
#include <shark/parser/symbol.h>
#include <shark/parser/type_name.h>
#include <shark/schema/schema_pool.h>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace shark::parser {

    // required: the field is present and serialized.
    // optional: the field may be absent.
    // constexpr: a public compile-time constant. It is not serialized.
    // These three qualifiers do not combine. `static` is not a field qualifier.
    // P4: also FieldBase — scalar/type_ref live on the base; SymbolNode kept for Registry.
    class FieldParser : public SymbolNode, public shark::FieldBase {
    public:
        friend class RegistryPool;
        FieldParser(const FileParser* f, RegistryPool * pool)
            : SymbolNode(SymbolType::FIELD, f, pool)
            , FieldBase() {
            symbol_type_ = SymbolType::FIELD;
        }
        ~FieldParser() override = default;

        enum class End {
            STATEMENT,
            PARAMETER,
        };

        // STATEMENT consumes `;`. PARAMETER stops at `,` or `)` and leaves that token.
        bool parse(Lexer<ExpressionLexer> &lexer, End end = End::STATEMENT);

        // Parser-owned until CommentParser/AnnotationParser inherit *Base.
        std::vector<CommentParser*>      leading_comment;
        CommentParser                   *tailing_comment{nullptr};
        std::vector<AnnotationParser*>   annotations;
        /// Bound SymbolNode; FieldBase::type_ filled at export/bind.
        SymbolNode*                      type{nullptr};
        /// Set by the caller before parse. nullptr = file-scope field.
        const StructParser*              container{nullptr};
        ConstValueParser*                default_value{nullptr};

    private:
        bool skip_gap(Lexer<ExpressionLexer>& lexer);
        bool parse_type_name(Lexer<ExpressionLexer>& lexer);
    };
}  // namespace shark::parser
