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

#include <shark/schema/schema_pool.h>

#include <string>
#include <string_view>

namespace shark::parser {

    class Node;
    class ExpressionLexer;
    template <typename Lex>
    class Lexer;

    // K2/P3: one TypeName — schema owned string as parse→bind transition carrier.
    using TypeName = ::shark::TypeName;
    using TypeConstraint = ::shark::TypeConstraint;
    using ConstraintFunction = ::shark::ConstraintFunction;

    inline std::string_view type_ref_name(const TypeName& ref) {
        return ref.name_;
    }

    std::string format_type_ref(const TypeName& ref);

    // Reads a dotted name, optional <...> arguments, and an optional [constraint].
    bool parse_type_ref(Node& node, Lexer<ExpressionLexer>& lexer, TypeName& out);

}  // namespace shark::parser
