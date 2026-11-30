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

#include <shark/compiler/generator.h>

namespace shark::compiler::cpp {

    class StructGenerator {
    public:
        StructGenerator(const SchemaStruct* item)
            : _struct(item) {
            KCHECK(_struct != nullptr);
        }

        void generate_fwd_declare(io::Printer& printer);
        void generate_generic_fwd_declare(io::Printer& printer);
        void generate_alias_declare(io::Printer& printer);
        void generate_define(io::Printer& printer);
        void generate_traits_declare(io::Printer& printer);
        void generate_traits_define(io::Printer& printer, const std::string& load_symbol);
        void generate_schema_inline(io::Printer& printer);
        void generate_union(io::Printer& printer);
        void generate_presence_api(io::Printer& printer);
        void generate_presence(io::Printer& printer);
        void generate_contained_fwd(io::Printer& printer);
        /// `header` selects definitions of constexpr members on a generic class.
        void generate_constexpr_define(io::Printer& printer, bool header);

    private:
        const SchemaStruct* _struct;
    };

}  // namespace shark::compiler::cpp
