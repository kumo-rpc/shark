#----------------------------------------------------------------
# Generated CMake target import file for configuration "Debug".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "qtest::qtest_static" for configuration "Debug"
set_property(TARGET qtest::qtest_static APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(qtest::qtest_static PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_DEBUG "C;CXX"
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/debug/lib/libqtest.a"
  )

list(APPEND _cmake_import_check_targets qtest::qtest_static )
list(APPEND _cmake_import_check_files_for_qtest::qtest_static "${_IMPORT_PREFIX}/debug/lib/libqtest.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
