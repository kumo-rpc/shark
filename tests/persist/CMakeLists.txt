# Copyright (C) Kumo inc. and its affiliates.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

include(shark_cc_generate)

# Generate tests/persist/messages.sk.{h,cc} in-tree (gitignored) so IDEs resolve includes.
# Custom commands are directory-scoped, so compile them into a library here
# and link that library from subdirectory tests.
shark_schema_generate(PERSIST_TEST_MESSAGE_SRCS PERSIST_TEST_MESSAGE_HDRS
        SCHEMAS
        ${CMAKE_CURRENT_SOURCE_DIR}/messages.shark
        OUTDIR
        ${PROJECT_SOURCE_DIR}
        PREFIX
        ${PROJECT_SOURCE_DIR}
)

kmcmake_cc_library(
        NAME persist_test_messages
        NAMESPACE shark
        SOURCES
        ${PERSIST_TEST_MESSAGE_SRCS}
        ${PERSIST_TEST_MESSAGE_HDRS}
        CXXOPTS
        ${KMCMAKE_CXX_OPTIONS}
        DEPS
        shark::sharkc
        LINKS
        ${PROJECT_NAME}::shark_static
        ${KMCMAKE_DEPS_LINK}
)

add_subdirectory(wire)
add_subdirectory(toml)
add_subdirectory(text)
add_subdirectory(json)
