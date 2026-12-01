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

# Generate examples/addressbook.sk.{h,cc} under PROJECT_BINARY_DIR.
shark_schema_generate(ADDRESSBOOK_SRCS ADDRESSBOOK_HDRS
        SCHEMAS
        ${CMAKE_CURRENT_SOURCE_DIR}/addressbook.shark
        OUTDIR
        ${PROJECT_BINARY_DIR}
        PREFIX
        ${PROJECT_SOURCE_DIR}
)

kmcmake_cc_binary(
        NAME addressbook
        SOURCES
        addressbook_main.cc
        ${ADDRESSBOOK_SRCS}
        ${ADDRESSBOOK_HDRS}
        CXXOPTS
        ${KMCMAKE_CXX_OPTIONS}
        INCLUDES
        ${PROJECT_BINARY_DIR}
        LINKS
        ${PROJECT_NAME}::shark_static
        DEPS
        shark::sharkc
)
