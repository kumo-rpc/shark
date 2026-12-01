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

####### Expanded from @PACKAGE_INIT@ by configure_package_config_file() #######
####### Any changes to this file will be overwritten by the next CMake run ####
####### The input file was shark_config.cmake.in                            ########

get_filename_component(PACKAGE_PREFIX_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../" ABSOLUTE)

macro(set_and_check _var _file)
  set(${_var} "${_file}")
  if(NOT EXISTS "${_file}")
    message(FATAL_ERROR "File or directory ${_file} referenced by variable ${_var} does not exist !")
  endif()
endmacro()

macro(check_required_components _NAME)
  foreach(comp ${${_NAME}_FIND_COMPONENTS})
    if(NOT ${_NAME}_${comp}_FOUND)
      if(${_NAME}_FIND_REQUIRED_${comp})
        set(${_NAME}_FOUND FALSE)
      endif()
    endif()
  endforeach()
endmacro()

####################################################################################
include(CMakeFindDependencyMacro)

# Auto-generated private dependency lookups recorded via:
#   kmcmake_private_find_package(...)
#   kmcmake_private_find_library(...)
find_dependency(Threads REQUIRED)
find_dependency(tomlplusplus CONFIG REQUIRED)


include ("${CMAKE_CURRENT_LIST_DIR}/sharkTargets.cmake")
include_directories(${PACKAGE_PREFIX_DIR}/include)
set(shark_VERSION_MAJOR 0)
set(shark_VERSION_MINOR 0)
set(shark_VERSION_PATCH 5)
set(shark_VERSION 0.0.5)
set(shark_INCLUDE_DIR ${PACKAGE_PREFIX_DIR}/include)

# Do not use global include_directories() here.
# Consumers should get include paths from imported target properties
# (INTERFACE_INCLUDE_DIRECTORIES) via sharkTargets.cmake.

set(shark_ARCH_FLAGS -march=armv8.1-a)

check_required_components("shark")
