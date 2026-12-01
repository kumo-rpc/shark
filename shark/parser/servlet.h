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
#include <string_view>
#include <vector>
#include <optional>
#include <functional>

namespace shark::parser {

    ////////////////////////////////////////////////
    /// Servlet declarations. P4: also ServletBase.
    ////////////////////////////////////////////////
    class ServletParser : public SymbolNode, public shark::ServletBase {
    public:
        friend class RegistryPool;
        ServletParser(const FileParser* f, RegistryPool * pool)
            : SymbolNode(SymbolType::SERVLET, f, pool)
            , ServletBase() {
            symbol_type_ = SymbolType::SERVLET;
        }
        ~ServletParser() override = default;

        bool parse(Lexer<ExpressionLexer> &lexer);

        enum class BindStep {
            DONE,
            WAIT,
            FAIL,
        };

        BindStep bind_servlet();

        std::vector<CommentParser*>    leading_comment;
        CommentParser                  *tailing_comment{nullptr};
        std::vector<AnnotationParser*>  annotations;
        /// Declaration name, including generic arguments. SymbolNode::name stays bare.
        TypeName                        declared_name;
        std::vector<const ServletParser*> bases;
        std::vector<FunctionParser*>    method;
        const StructParser*            container{nullptr};

    private:
        bool skip_gap(Lexer<ExpressionLexer>& lexer);
        bool parse_base_name(Lexer<ExpressionLexer>& lexer);
        bool parse_function(Lexer<ExpressionLexer>& lexer,
            std::vector<CommentParser*>& comments,
            std::vector<AnnotationParser*>& annotations);
    };
}  // namespace shark::parser
