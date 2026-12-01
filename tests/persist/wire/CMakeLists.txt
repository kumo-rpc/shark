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

kmcmake_cc_test(
        NAME wire_tag_test
        MODULE wire
        SOURCES
        wire_tag_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        LINKS
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)

kmcmake_cc_test(
        NAME measure_test
        MODULE wire
        SOURCES
        measure_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        LINKS
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)

kmcmake_cc_test(
        NAME wire_plan_test
        MODULE wire
        SOURCES
        wire_plan_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        LINKS
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)

kmcmake_cc_test(
        NAME wire_decide_test
        MODULE wire
        SOURCES
        wire_decide_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        LINKS
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)

kmcmake_cc_test(
        NAME wire_serializer_test
        MODULE wire
        SOURCES
        wire_serializer_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        DEPS
        shark::persist_test_messages_static
        LINKS
        shark::persist_test_messages_static
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)

kmcmake_cc_test(
        NAME generated_pool_bind_test
        MODULE wire
        SOURCES
        generated_pool_bind_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        DEPS
        shark::persist_test_messages_static
        LINKS
        shark::persist_test_messages_static
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)

kmcmake_cc_test(
        NAME wire_deserializer_test
        MODULE wire
        SOURCES
        wire_deserializer_test.cc
        CXXOPTS ${KMCMAKE_CXX_OPTIONS}
        DEPS
        shark::persist_test_messages_static
        LINKS
        shark::persist_test_messages_static
        ${PROJECT_NAME}::shark_static
        GTest::gmock_main
)
