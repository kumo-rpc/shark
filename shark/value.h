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

#include <turbo/numeric/int128.h>
#include <turbo/types/span.h>

namespace shark {

    enum class ValueType : uint16_t {
        IS_POINT
    };
    class Value {
    public:
    private:
        union Data {
            bool           bool_val;
            int8_t         int8_val;
            uint8_t        uint8_val;
            int16_t        int16_val;
            uint16_t       uint16_val;
            int32_t        int32_val;
            uint32_t       uint32_val;
            int64_t        int64_val;
            uint64_t       uint64_val;
            turbo::int128  int128_val;
            turbo::uint128 uint128_val;
            float          float32_val;
            double         float64_val;
            /// any extral ref data not owned
            turbo::Span<uint8_t> span_val;
        } _data;
    };
}  // namespace shark
