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

    class EnumGenerator {
    public:
        EnumGenerator(const SchemaEnum* e)
            : _enum(e) {
            KCHECK(_enum != nullptr);
        }

        /// run first
        /// header declare
        void generate_global_declare(io::Printer& printer);
        void generate_nested_declare(io::Printer& printer);

        void generate_traits_declare(io::Printer& printer);
        void generate_traits_define(io::Printer& printer, const std::string& load_symbol);

        /// header source define if need.
        void generate_inline_define(io::Printer& printer);
        void generate_source_define(io::Printer& printer);

    private:
        const SchemaEnum* _enum;
    };

} // namespace shark::compiler::cpp
