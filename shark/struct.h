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

#include <string_view>
#include <type_traits>

namespace shark {

    class TypeInfo;

    const TypeInfo* generated_type_info(std::string_view full_name);

    template <typename T>
    struct StructTraitImpl {
        static constexpr bool has_schema = false;

        static inline const TypeInfo* schema() {
            return nullptr;
        }
    };

    template <typename T>
    struct StructTrait {
        static_assert(StructTraitImpl<T>::has_schema, "not shark generated struct");

        static inline const TypeInfo* schema() {
            return StructTraitImpl<T>::schema();
        }
    };

    template <typename T>
    struct IsSharkStruct : ::std::false_type {};

    template <typename T>
    constexpr bool is_shark_struct() {
        return IsSharkStruct<T>::value;
    }

}  // namespace shark
