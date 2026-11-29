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

    class ConstexprGenerator {
    public:
        ConstexprGenerator(const SchemaField* field): _field(field) {
            KCHECK(_field != nullptr);
        }

        /// run first
        /// header declare
        void generate_primitive_constexpr_declare(io::Printer &printer);
        /// header source define if need.
        void generate_primitive_constexpr_define(io::Printer &printer);
        /// run after enum defined
        void generate_enum_constexpr_declare(io::Printer &printer);
        void generate_enum_constexpr_define(io::Printer &printer);

        /// run after struct defined
        void generate_struct_constexpr_declare(io::Printer &printer);
        void generate_struct_constexpr_define(io::Printer &printer);

        /// Struct member whose definition is outside the class. Empty when this field stays inline.
        bool member_constexpr(bool report, std::string* type_name, std::string* init) const;

    private:
        const SchemaField* _field;
    };
}  // namespace shark::compiler::cpp
