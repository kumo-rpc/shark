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

# Generate C++ from .shark IDL via sharkc.
#
# Current sharkc CLI (see generate_descriptor_proto.sh):
#   sharkc -F <file.shark> -I <include> [-I ...] -l cpp -o <outdir>
# Output (relative to -o): <path relative to first matching -I>.sk.h / .sk.cc
#
# shark_schema_generate(<out_sources> <out_headers>
#   SCHEMAS <file.shark>...
#   [LANG cpp]
#   [OUTDIR <dir>]          # default: CMAKE_CURRENT_SOURCE_DIR
#   [PREFIX <dir>]          # strip prefix for OUTPUT paths; default: primary -I root
#   [INCLUDES <dir>...]     # extra -I roots after SHARK_INCLUDE_DIRECTORY
#   [DEPS <targets>...]
#   [SLIENCE]               # suppress generate echo (legacy spelling)
# )

function(shark_schema_generate OUT_FILES OUT_HEADERS)
    set(options
            SLIENCE
    )
    set(args
            LANG
            OUTDIR
            PREFIX
    )
    set(list_args
            SCHEMAS
            DEPS
            INCLUDES
    )

    cmake_parse_arguments(
            PARSE_ARGV 2
            SHARK_SCHEMA_GEN
            "${options}"
            "${args}"
            "${list_args}"
    )

    if (NOT SHARK_SCHEMA_GEN_LANG)
        set(SHARK_SCHEMA_GEN_LANG cpp)
    endif ()

    if (NOT SHARK_SCHEMA_GEN_SCHEMAS)
        message(SEND_ERROR "shark_schema_generate() called without any schema source files.")
        return()
    endif ()

    if (TARGET shark::sharkc)
        if (NOT SHARK_EXECUTABLE)
            set(SHARK_EXECUTABLE $<TARGET_FILE:shark::sharkc>)
        endif ()
        if (NOT SHARK_INCLUDE_DIRECTORY)
            if (DEFINED shark_INCLUDE_DIRECTORY AND shark_INCLUDE_DIRECTORY)
                set(SHARK_INCLUDE_DIRECTORY "${shark_INCLUDE_DIRECTORY}")
            else ()
                set(SHARK_INCLUDE_DIRECTORY "${PROJECT_SOURCE_DIR}")
            endif ()
        endif ()
        list(APPEND SHARK_SCHEMA_GEN_DEPS shark::sharkc)
    endif ()

    if (NOT SHARK_EXECUTABLE)
        message(SEND_ERROR "Could not locate shark executable (SHARK_EXECUTABLE).")
        return()
    endif ()
    if (NOT SHARK_INCLUDE_DIRECTORY)
        message(SEND_ERROR "Could not locate shark include root (SHARK_INCLUDE_DIRECTORY).")
        return()
    endif ()

    if (NOT SHARK_SCHEMA_GEN_OUTDIR)
        set(SHARK_SCHEMA_GEN_OUTDIR "${CMAKE_CURRENT_SOURCE_DIR}")
    endif ()

    # Primary -I first (used as PREFIX default); then PROJECT_SOURCE_DIR if distinct; then INCLUDES.
    set(_include_root "${SHARK_INCLUDE_DIRECTORY}")
    set(_include_args -I "${_include_root}")
    if (NOT "${SHARK_INCLUDE_DIRECTORY}" STREQUAL "${PROJECT_SOURCE_DIR}")
        list(APPEND _include_args -I "${PROJECT_SOURCE_DIR}")
    endif ()
    foreach (_inc IN LISTS SHARK_SCHEMA_GEN_INCLUDES)
        if (NOT "${_inc}" STREQUAL "")
            list(APPEND _include_args -I "${_inc}")
        endif ()
    endforeach ()

    # PREFIX should match the include root that makes schema paths relative (usually first -I).
    if (NOT SHARK_SCHEMA_GEN_PREFIX)
        set(SHARK_SCHEMA_GEN_PREFIX "${_include_root}")
    endif ()

    set(_out_files)
    set(_out_headers)

    foreach (_schema IN LISTS SHARK_SCHEMA_GEN_SCHEMAS)
        get_filename_component(_file_abs "${_schema}" ABSOLUTE)
        if (NOT EXISTS "${_file_abs}")
            message(FATAL_ERROR "shark schema file '${_file_abs}' does not exist!")
        endif ()

        # Relative path under PREFIX must match the path sharkc embeds (include-relative).
        string(LENGTH "${SHARK_SCHEMA_GEN_PREFIX}" _prefix_len)
        string(SUBSTRING "${_file_abs}" 0 ${_prefix_len} _prefix_check)
        if (NOT "${SHARK_SCHEMA_GEN_PREFIX}" STREQUAL "${_prefix_check}")
            message(SEND_ERROR
                    "Could not determine output path for '${_schema}' ('${_file_abs}') "
                    "with source prefix '${SHARK_SCHEMA_GEN_PREFIX}' into '${SHARK_SCHEMA_GEN_OUTDIR}'.")
            continue()
        endif ()

        string(SUBSTRING "${_file_abs}" ${_prefix_len} -1 _rel_path)
        # Drop leading slash from relative segment.
        if (_rel_path MATCHES "^[/\\]")
            string(SUBSTRING "${_rel_path}" 1 -1 _rel_path)
        endif ()
        string(REGEX REPLACE "\\.shark$" "" _rel_stem "${_rel_path}")
        set(_out_cc "${SHARK_SCHEMA_GEN_OUTDIR}/${_rel_stem}.sk.cc")
        set(_out_h "${SHARK_SCHEMA_GEN_OUTDIR}/${_rel_stem}.sk.h")

        set(_echo_cmds)
        if (NOT SHARK_SCHEMA_GEN_SLIENCE)
            set(_echo_cmds
                    COMMAND ${CMAKE_COMMAND} -E cmake_echo_color --switch=ON --blue "generated ${_out_cc}"
                    COMMAND ${CMAKE_COMMAND} -E cmake_echo_color --switch=ON --blue "generated ${_out_h}"
            )
        endif ()

        add_custom_command(
                OUTPUT "${_out_cc}" "${_out_h}"
                COMMAND "${SHARK_EXECUTABLE}"
                        -F "${_file_abs}"
                        ${_include_args}
                        -l "${SHARK_SCHEMA_GEN_LANG}"
                        -o "${SHARK_SCHEMA_GEN_OUTDIR}"
                ${_echo_cmds}
                DEPENDS "${_file_abs}" ${SHARK_SCHEMA_GEN_DEPS}
                COMMENT "Compiling shark schema ${_schema}"
                VERBATIM
        )

        list(APPEND _out_files "${_out_cc}")
        list(APPEND _out_headers "${_out_h}")
    endforeach ()

    set_source_files_properties(${_out_files} ${_out_headers} PROPERTIES GENERATED TRUE)
    set(${OUT_FILES} ${_out_files} PARENT_SCOPE)
    set(${OUT_HEADERS} ${_out_headers} PARENT_SCOPE)
endfunction()
