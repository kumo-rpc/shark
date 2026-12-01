# Copyright (C) Kumo inc. and its affiliates.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

include(shark_cc_generate)

# Generate tests/compiler/smoke.sk.{h,cc} in-tree (gitignored) for the smoke test.
shark_schema_generate(COMPILER_SMOKE_SRCS COMPILER_SMOKE_HDRS
        SCHEMAS
        ${CMAKE_CURRENT_SOURCE_DIR}/smoke.shark
        OUTDIR
        ${PROJECT_SOURCE_DIR}
        PREFIX
        ${PROJECT_SOURCE_DIR}
)

kmcmake_cc_test(
        NAME compiler_smoke_test
        MODULE compiler
        SOURCES
        compiler_smoke_test.cc
        ${COMPILER_SMOKE_SRCS}
        ${COMPILER_SMOKE_HDRS}
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        DEPS
        shark::sharkc
        LINKS
        ${PROJECT_NAME}::shark_static
        ${KMCMAKE_DEPS_LINK}
        GTest::gmock_main
)
