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

#include <shark/io/printer.h>
#include <shark/schema/schema_pool_api.h>

namespace shark::compiler::cpp {

    void generate_file_metadata_declare(io::Printer& printer, const SchemaFile* file);
    void generate_file_metadata(io::Printer& printer, const SchemaFile* file);
    std::string metadata_symbol(const SchemaFile* file);

}  // namespace shark::compiler::cpp
