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
#include <shark/io/lexer.h>
#include <shark/schema/schema_pool.h>
#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace shark::parser {

    ////////////////////////////////////////////////
    /// edition = "sk2026";
    /// edition = 'sk2026';
    class EditionParser : public Node, public shark::EditionBase {
    public:
        EditionParser(const FileParser* f,  RegistryPool *p)
            : Node(SymbolType::EDITION, f, p)
            , EditionBase() {
            symbol_type_ = SymbolType::EDITION;
        }
        ~EditionParser() override = default;

        bool parse(Lexer<ExpressionLexer> &lexer);

        CommentParser      *leading_comment{nullptr};
        std::string_view edition;
    };
}  // namespace shark::parser
