#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "sabre::sabre" for configuration "Release"
set_property(TARGET sabre::sabre APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(sabre::sabre PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libsabre.a"
  )

list(APPEND _cmake_import_check_targets sabre::sabre )
list(APPEND _cmake_import_check_files_for_sabre::sabre "${_IMPORT_PREFIX}/lib/libsabre.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
