cmake_minimum_required(VERSION 3.20)

project(Ishidatami VERSION 0.3.0 LANGUAGES C)

include(GNUInstallDirs)

# Tests and examples default to ON only when Ishidatami is the top-level project, so a
# consumer that fetches Ishidatami builds just the library.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(ISHIDATAMI_IS_TOP_LEVEL ON)
else()
  set(ISHIDATAMI_IS_TOP_LEVEL OFF)
endif()

option(ISHIDATAMI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(ISHIDATAMI_BUILD_TESTS "Build the Ishidatami tests" ${ISHIDATAMI_IS_TOP_LEVEL})
option(ISHIDATAMI_BUILD_EXAMPLES "Build the Ishidatami examples" ${ISHIDATAMI_IS_TOP_LEVEL})

# --- version: include/ishidatami/ishidatami.h must agree with project(VERSION) ----------
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/ishidatami/ishidatami.h" _ishi_ver_lines
     REGEX "^#define ISHIDATAMI_VERSION_(MAJOR|MINOR|PATCH) [0-9]+")
foreach(_part MAJOR MINOR PATCH)
  set(_hdr_${_part} "")
  foreach(_line IN LISTS _ishi_ver_lines)
    if(_line MATCHES "^#define ISHIDATAMI_VERSION_${_part} ([0-9]+)")
      set(_hdr_${_part} "${CMAKE_MATCH_1}")
    endif()
  endforeach()
endforeach()
if(NOT "${_hdr_MAJOR}.${_hdr_MINOR}.${_hdr_PATCH}" STREQUAL "${PROJECT_VERSION}")
  message(FATAL_ERROR
    "ISHIDATAMI_VERSION_* in include/ishidatami/ishidatami.h (${_hdr_MAJOR}.${_hdr_MINOR}.${_hdr_PATCH}) "
    "does not match project(VERSION ${PROJECT_VERSION}) in CMakeLists.txt")
endif()

# --- dependencies (Irodori, Chakai and, through Chakai, Kuchi) fetched by git tag --------
include(cmake/Dependencies.cmake)

# C17 where CMake knows it (3.21+); CMake 3.20 only knows up to C11.
if(CMAKE_VERSION VERSION_LESS 3.21)
  set(ISHIDATAMI_C_STANDARD 11)
else()
  set(ISHIDATAMI_C_STANDARD 17)
endif()

# Standard and warnings, applied per target and never leaked to consumers.
function(ishidatami_configure_target tgt)
  set_target_properties(${tgt} PROPERTIES
    C_STANDARD ${ISHIDATAMI_C_STANDARD}
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(${tgt} PRIVATE /W4)
    target_compile_definitions(${tgt} PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(ISHIDATAMI_WARNINGS_AS_ERRORS)
      target_compile_options(${tgt} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic)
    if(ISHIDATAMI_WARNINGS_AS_ERRORS)
      target_compile_options(${tgt} PRIVATE -Werror)
    endif()
  endif()
endfunction()

# --- library ------------------------------------------------------------------------------
add_library(ishidatami STATIC
  src/list.c
  src/confirm.c
  src/input.c
  src/viewport.c
  src/progress.c
  src/spinner.c)
add_library(Ishidatami::ishidatami ALIAS ishidatami)
target_include_directories(ishidatami
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(ishidatami PUBLIC Chakai::chakai Irodori::irodori)
ishidatami_configure_target(ishidatami)

# --- install ------------------------------------------------------------------------------
install(TARGETS ishidatami
  EXPORT IshidatamiTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT IshidatamiTargets
  NAMESPACE Ishidatami::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Ishidatami)

# --- examples -----------------------------------------------------------------------------
if(ISHIDATAMI_BUILD_EXAMPLES)
  add_executable(settings_screen examples/settings_screen.c)
  target_link_libraries(settings_screen PRIVATE ishidatami)
  ishidatami_configure_target(settings_screen)

  add_executable(notes_screen examples/notes_screen.c)
  target_link_libraries(notes_screen PRIVATE ishidatami)
  ishidatami_configure_target(notes_screen)

  add_executable(settings_all examples/settings_all.c)
  target_link_libraries(settings_all PRIVATE ishidatami)
  ishidatami_configure_target(settings_all)
endif()

# --- tests --------------------------------------------------------------------------------
if(ISHIDATAMI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
