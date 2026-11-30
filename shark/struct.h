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

#include <shark/type_info_trait.h>

#include <type_traits>

namespace shark {

    template <typename T>
    struct IsSharkStruct : ::std::false_type {};

    template <typename T>
    constexpr bool is_shark_struct() {
        return IsSharkStruct<T>::value;
    }

    template <typename T>
    struct StructTrait : TypeInfoTrait<T> {
        static_assert(IsSharkStruct<T>::value, "not shark generated struct");
    };

}  // namespace shark
