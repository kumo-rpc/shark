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
#include <shark/parser/const_value.h>
#include <shark/io/lexer.h>
#include <shark/parser/type_name.h>
#include <shark/schema/schema_pool.h>
#include <string>
#include <string_view>
#include <vector>

namespace shark::parser {

    class EnumValueParser;
    class FieldParser;
    class SymbolNode;

    ////////////////////////////////////////////////
    /// Annotation declarations. P4: also AnnotationBase.
    /// Parse keeps string_view classify/key; sync to classify_/key_ when owned.
    ////////////////////////////////////////////////
    class AnnotationParser : public Node, public shark::AnnotationBase {
    public:
        AnnotationParser(const FileParser* f, RegistryPool *p)
            : Node(SymbolType::ANNOTATION, f, p)
            , AnnotationBase() {
            symbol_type_ = SymbolType::ANNOTATION;
        }
        ~AnnotationParser() override = default;

        bool parse(Lexer<ExpressionLexer> &lexer);
        bool bind_typed();
        void sync_base();

        CommentParser      *leading_comment;
        CommentParser      *tailing_comment;
        // file_level_ from AnnotationBase
        std::string_view classify;
        std::string_view key;
        /// Set when the key is `key<Type>`.
        bool              typed{false};
        TypeName          type_ref;
        /// The value, typed or untyped. Struct values are rewritten during bind_typed.
        ConstValueParser* object{nullptr};

    private:
        bool parse_typed_value(Lexer<ExpressionLexer>& lexer);
    };
}  // namespace shark::parser
