cmake_minimum_required(VERSION 3.15)
project(solace 
  DESCRIPTION "library of High Reliability and HPC components"
  LANGUAGES CXX
)

set(PROJECT_DESCRIPTION "library of High Reliability and HPC components")

option(COVERAGE "Generate coverage data" OFF)
option(SANITIZE "Enable 'sanitize' compiler flag" OFF)
option(PROFILE "Enable profile information" OFF)
option(PKG_CONFIG "Enable installation of pkgconfig file" OFF)
option(SOLACE_BUILD_TESTS "Build unit tests (requires GTest)" ON)
option(SOLACE_BUILD_EXAMPLES "Build examples" ON)
option(SOLACE_BUILD_FUZZERS "Build libFuzzer fuzz targets (requires Clang)" OFF)

# A shared library on Windows exports every symbol: the sources carry no export annotations.
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# Include common compile flag
include(cmake/compile_flags.cmake)
include(GNUInstallDirs)

# Fuzzing instruments the library too, so that libFuzzer gets coverage feedback from it.
if (SOLACE_BUILD_FUZZERS)
    add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# Configure the project:
configure_file(lib${PROJECT_NAME}.pc.in lib${PROJECT_NAME}.pc @ONLY)

# ---------------------------------
# Build project dependencies
# ---------------------------------
add_subdirectory(src)

# Test and example targets are EXCLUDE_FROM_ALL themselves. Their directories must not be: the Visual Studio
# generator leaves targets of an EXCLUDE_FROM_ALL directory out of the top-level solution, so
# `cmake --build --target test_solace` can not find them.
if (SOLACE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if (SOLACE_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if (SOLACE_BUILD_FUZZERS)
  add_subdirectory(fuzz)
endif()

# Install include headers
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Install pkgconfig descriptor
if(PKG_CONFIG)
  install(FILES ${CMAKE_BINARY_DIR}/lib${PROJECT_NAME}.pc
      DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/pkgconfig)
endif()

# ---------------------------------
# Show build configuration status:
# ---------------------------------
message(STATUS, "BUILD_TYPE: ${CMAKE_BUILD_TYPE}")
message(STATUS, "CXXFLAGS: ${CMAKE_CXX_FLAGS}")
message(STATUS, "SANITIZE: ${SANITIZE}")
message(STATUS, "COVERAGE: ${COVERAGE}")
