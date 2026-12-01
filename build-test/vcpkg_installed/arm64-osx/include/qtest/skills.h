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
// AI: Human/AI-readable summary of this library. Prefer this file + README.md
// AI: + docs/MD_TEST.md over scanning every source file.
// AI: Style: triple-slash Doxygen in English.

#pragma once

/// @defgroup project_summary Project Summary
/// @{
/// @brief Markdown-driven C++ test framework on GTest (md_test).
///
/// AI: Purpose: author cases in .md; parse, run TagProcessor, compare lines, report to GTest.
/// AI: Protocol-agnostic: inject TagProcessor; no kumo::Status / Result helpers in this library.
/// AI: Public umbrellas (equivalent):
/// AI:   `#include <qtest/qtest.h>`
/// AI:   `#include <qtest/md/md_test.h>`
/// AI: CMake: qtest::qtest_static; external dep GTest only (gmock used by tests as needed).
/// AI: Markdown parse: vendored libcmark in qtest/cmark/ (not a package).
/// AI: Build: kmcmake 1.7+; `project(qtest CXX C)` required for vendored cmark.
/// AI: Do not edit kmcmake/ casually; do not casually edit qtest/cmark/.
/// @}

/// @defgroup design Design Principles
/// @{
/// @brief md_test
/// AI: Framework only parse / compare / report.
/// AI: Suite registration: MD_REGISTER_SUITE + MdSuiteRegistry::expand_params + TEST_P.
/// AI: report_run_result_to_gtest emits path:line for IDE navigation.
/// @}

/// @defgroup headers Headers And Layout
/// @{
/// @brief Include map
/// AI: `<qtest/qtest.h>`      — umbrella → md/md_test.h
/// AI: `<qtest/md/md_test.h>` — md_case / compare / registry / runner / types
///
/// @brief Directory layout
/// AI: qtest/md/*, qtest/cmark/ (vendored)
/// AI: cmake/ user config; kmcmake/ framework; docs/AI*.md; docs/MD_TEST.md
/// AI: tests/ — GTest (md_framework_test)
/// @}

/// @defgroup md_test Markdown Framework
/// @{
/// @brief Namespace `md_test`
/// AI: TagProcessResult { ok, error, lines }; TagProcessor callback
/// AI: MdComparison { source_tag, target_tag, processor, default_mode }
/// AI: run_comparison / report_run_result_to_gtest / MdSuiteRegistry
/// AI: Case format: ## heading, list meta (- type/skip/compare), fenced ```tag blocks
/// AI: CompareMode: ordered | set | multiset | subset | http_message
/// @}

/// @defgroup build_api CMake Build API
/// @{
/// AI: Targets via kmcmake_cc_*; see docs/AI.md and kmcmake docs for demos.
/// AI: KMCMAKE_CXX_OPTIONS after include(qtest_cxx_config)
/// AI: SHARE on kmcmake_cc_library only when a shared .so/.dll is required
/// AI: find_package(GTest REQUIRED); do not add status/fmt/turbo as library deps.
/// @}

/// @defgroup version_header Generated version.h Macros
/// @{
/// @brief From qtest/version.h.in
/// AI: QTEST_VERSION_* / QTEST_VERSION_STRING
/// AI: QTEST_SIMD_ENABLE_* (0/1), QTEST_SIMD_LEVEL string
/// AI: QTEST_GIT_COMMIT_HASH / QTEST_GIT_VERSION_STRING
/// @}

// AI: End of skills.h — prefer this + README.md + docs/MD_TEST.md.
