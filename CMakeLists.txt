cmake_minimum_required(VERSION 3.30)

project(Reflexer VERSION 0.1.0 LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
  # Generate compile_commands.json in the build tree...
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

  # ...and keep a copy at the project root for tooling that looks there.
  if(NOT CMAKE_BINARY_DIR STREQUAL CMAKE_SOURCE_DIR)
    add_custom_target(
      compile_commands ALL
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
              "${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json"
              "${CMAKE_CURRENT_SOURCE_DIR}/compile_commands.json"
      COMMENT "Copying compile_commands.json to project root"
      VERBATIM)
  endif()
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Header-only library
add_library(reflexer INTERFACE)
add_library(Reflexer::reflexer ALIAS reflexer)

target_compile_features(reflexer INTERFACE cxx_std_26)

target_include_directories(
  reflexer INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

# C++26 reflection requires an explicit flag on GCC.
target_compile_options(
  reflexer INTERFACE $<$<CXX_COMPILER_ID:GNU>:-freflection>)

option(REFLEXER_BUILD_TESTS "Build the Reflexer test suite"
       ${PROJECT_IS_TOP_LEVEL})
option(REFLEXER_BUILD_EXAMPLES "Build the Reflexer examples" OFF)

if(REFLEXER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(REFLEXER_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

# Install rules
install(TARGETS reflexer EXPORT ReflexerTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(
  EXPORT ReflexerTargets
  FILE ReflexerTargets.cmake
  NAMESPACE Reflexer::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Reflexer)

configure_package_config_file(
  cmake/ReflexerConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/ReflexerConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Reflexer)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/ReflexerConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)

install(
  FILES ${CMAKE_CURRENT_BINARY_DIR}/ReflexerConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ReflexerConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Reflexer)
