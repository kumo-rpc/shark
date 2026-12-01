#----------------------------------------------------------------
# Generated CMake target import file for configuration "Debug".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "fermat::fermat_static" for configuration "Debug"
set_property(TARGET fermat::fermat_static APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(fermat::fermat_static PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_DEBUG "CXX"
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/debug/lib/libfermat.a"
  )

list(APPEND _cmake_import_check_targets fermat::fermat_static )
list(APPEND _cmake_import_check_files_for_fermat::fermat_static "${_IMPORT_PREFIX}/debug/lib/libfermat.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
