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
#include <shark/io/lexer.h>
#include <shark/parser/symbol.h>
#include <shark/schema/schema_pool.h>

#include <vector>

namespace shark::parser {

    ////////////////////////////////////////////////
    /// Primitive type declarations. P4: also PrimitiveBase (TypeInfo::phy_type_).
    ////////////////////////////////////////////////
    class PrimitiveParser : public SymbolNode, public shark::PrimitiveBase {
    public:
        friend class RegistryPool;
        PrimitiveParser(const FileParser* f, RegistryPool* pool)
            : SymbolNode(SymbolType::PRIMITIVE, f, pool)
            , PrimitiveBase() {
            symbol_type_ = SymbolType::PRIMITIVE;
        }
        ~PrimitiveParser() override = default;

        bool parse(Lexer<ExpressionLexer>& lexer);

        std::vector<CommentParser*>    leading_comment;
        CommentParser*                 tailing_comment{nullptr};
        std::vector<AnnotationParser*> annotations;
        const StructParser*            container{nullptr};

    private:
        PrimitiveParser() = delete;
    };

}  // namespace shark::parser
