#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "shark::shark-parser_static" for configuration "Release"
set_property(TARGET shark::shark-parser_static APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(shark::shark-parser_static PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libshark-parser.a"
  )

list(APPEND _cmake_import_check_targets shark::shark-parser_static )
list(APPEND _cmake_import_check_files_for_shark::shark-parser_static "${_IMPORT_PREFIX}/lib/libshark-parser.a" )

# Import target "shark::sharkc" for configuration "Release"
set_property(TARGET shark::sharkc APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(shark::sharkc PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/bin/sharkc"
  )

list(APPEND _cmake_import_check_targets shark::sharkc )
list(APPEND _cmake_import_check_files_for_shark::sharkc "${_IMPORT_PREFIX}/bin/sharkc" )

# Import target "shark::shark_static" for configuration "Release"
set_property(TARGET shark::shark_static APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(shark::shark_static PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libshark.a"
  )

list(APPEND _cmake_import_check_targets shark::shark_static )
list(APPEND _cmake_import_check_files_for_shark::shark_static "${_IMPORT_PREFIX}/lib/libshark.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
