cmake_minimum_required(VERSION 3.21)
project(sabre VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

# 1. Include GNUInstallDirs up front so ${CMAKE_INSTALL_INCLUDEDIR} is defined
include(GNUInstallDirs)

option(sabre_USE_OPENGL "Enable OpenGL support" ON)

find_package(SDL3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED) # 2. Added glm dependency
if(sabre_USE_OPENGL)
  find_package(OpenGL REQUIRED)
  find_package(GLEW REQUIRED)
endif()

add_library(sabre)
add_library(sabre::sabre ALIAS sabre)
add_subdirectory(src)

target_include_directories(sabre PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_compile_features(sabre PUBLIC cxx_std_17)
# 3. Link glm::glm publicly so headers/consumers get GLM automatically
target_link_libraries(sabre PUBLIC SDL3::SDL3 imgui::imgui glm::glm)

if(sabre_USE_OPENGL)
  target_link_libraries(sabre PUBLIC OpenGL::GL GLEW::GLEW)
  target_compile_definitions(sabre PUBLIC sabre_HAS_OPENGL)
  if(APPLE)
    target_compile_options(sabre PRIVATE -Wno-deprecated-declarations)
  endif()
endif()

# ---- build examples ----
option(sabre_BUILD_EXAMPLES "Build examples" ${PROJECT_IS_TOP_LEVEL})
if(sabre_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

# ---- install / find_package support (only when top-level) ----
if(PROJECT_IS_TOP_LEVEL)
  include(CMakePackageConfigHelpers)

  install(TARGETS sabre EXPORT sabreTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

  install(EXPORT sabreTargets
    FILE sabreTargets.cmake
    NAMESPACE sabre::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sabre)

  configure_package_config_file(
    cmake/sabreConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/sabreConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sabre)
  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/sabreConfigVersion.cmake
    COMPATIBILITY SameMajorVersion)

  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/sabreConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/sabreConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sabre)
endif()

