#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "turbo::turbo_static" for configuration "Release"
set_property(TARGET turbo::turbo_static APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(turbo::turbo_static PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libturbo.a"
  )

list(APPEND _cmake_import_check_targets turbo::turbo_static )
list(APPEND _cmake_import_check_files_for_turbo::turbo_static "${_IMPORT_PREFIX}/lib/libturbo.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
