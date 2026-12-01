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

#include <shark/parser/node.h>
#include <shark/parser/fwd.h>
#include <shark/schema/schema_pool.h>
#include <string>

namespace shark::parser {

    class SymbolNode : public Node {
    public:

        bool emit_to_pool();
        /// Copy SymbolNode names / location onto the parallel *Base (P5).
        void sync_base_identity();
        /// *Base view when this parser also inherits a schema *Base; else nullptr.
        shark::SymbolBase* as_schema_symbol();
        /// TypeInfo view for bind targets (struct/enum/primitive/alias/function/servlet).
        shark::TypeInfo* as_type_info();

        mutable std::string      full_name;
        mutable std::string      full_name_without_package;
        bool                     emit{false};
        std::string_view         name;
        bool                     bind{false};

    protected:
        SymbolNode(SymbolType type, const FileParser *f, RegistryPool *pool): Node(type, f, pool) {}
    };

}  // namespace shark::parser
