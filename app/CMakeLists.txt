cmake_minimum_required(VERSION 3.29)

# C2y et le defer TS demandent Clang 22+. Sur macOS, utiliser Homebrew LLVM si CC n'est pas defini.
if(APPLE AND NOT CMAKE_C_COMPILER AND NOT DEFINED ENV{CC})
  find_program(ULILLE_HOMEBREW_CLANG clang
    PATHS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin NO_DEFAULT_PATH)
  if(ULILLE_HOMEBREW_CLANG)
    set(CMAKE_C_COMPILER "${ULILLE_HOMEBREW_CLANG}" CACHE FILEPATH "C compiler" FORCE)
    set(CMAKE_OBJC_COMPILER "${ULILLE_HOMEBREW_CLANG}" CACHE FILEPATH "ObjC compiler" FORCE)
  endif()
endif()

project(ulille_studio VERSION 1.0.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(ULILLE_C2Y_FLAGS -std=gnu2y -fdefer-ts)
include(CheckCCompilerFlag)
include(CheckSymbolExists)
check_c_compiler_flag(-fdefer-ts ULILLE_HAS_DEFER)
if(NOT ULILLE_HAS_DEFER)
  message(FATAL_ERROR "ULille Studio requiert C2y avec -fdefer-ts (Clang 22+).")
endif()
if(NOT WIN32)
  check_symbol_exists(posix_spawn_file_actions_addchdir "spawn.h" ULILLE_HAS_SPAWN_ADDCHDIR)
endif()

option(ULILLE_BUILD_STUDIO "Construire l'application graphique civue" ON)
option(ULILLE_BUILD_TESTS "Construire les tests unitaires et d'integration" ON)

include(FetchContent)

# cilo (depuis checkout local optionnel ou FetchContent epingle)
if(NOT TARGET cilo::cilo)
  set(CILO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(cilo
    GIT_REPOSITORY https://code.vexcited.com/ciko/cilo.git
    GIT_TAG 35763eb6ec78994f7327eb688e31eaa208d4dada
    GIT_SHALLOW FALSE)
  FetchContent_MakeAvailable(cilo)
endif()

find_package(Threads REQUIRED)

# Dependances tierces MIT locales (cJSON, miniz)
add_library(ulille_third_party STATIC
  third_party/cjson/cJSON.c
  third_party/miniz/miniz.c)
target_include_directories(ulille_third_party PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cjson
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniz)
target_compile_options(ulille_third_party PRIVATE -O2 -w)

# Bibliotheque metier sans UI
  set(ULILLE_CORE_SOURCES
    src/version.h
    src/state.c
    src/theme.c
    src/studio.c
    src/io/paths.c
    src/io/json.c
    src/io/log.c
    src/io/persist.c
    src/latex/escape.c
    src/latex/generate.c
    src/latex/assets.c
    src/latex/project.c
    src/export/zip.c
    src/build/tectonic.c)

if(WIN32)
  list(APPEND ULILLE_CORE_SOURCES src/platform/windows.c)
else()
  list(APPEND ULILLE_CORE_SOURCES src/platform/posix.c)
endif()

add_library(ulille_core STATIC ${ULILLE_CORE_SOURCES})
target_include_directories(ulille_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(ulille_core PUBLIC ${ULILLE_C2Y_FLAGS})
target_compile_options(ulille_core PRIVATE
  -Wall -Wextra -Wshadow -Wno-unused-parameter)
target_link_libraries(ulille_core PUBLIC
  cilo::cilo
  ulille_third_party
  Threads::Threads)

# Pont C99 plat pour Swift (macOS) et P/Invoke (WinUI 3)
add_library(ulille_capi STATIC src/capi/ulille_capi.c)
target_include_directories(ulille_capi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(ulille_capi PUBLIC ${ULILLE_C2Y_FLAGS})
target_compile_options(ulille_capi PRIVATE -Wall -Wextra -Wshadow -Wno-unused-parameter)
target_link_libraries(ulille_capi PUBLIC ulille_core)

add_library(ulille_core_shared SHARED src/capi/ulille_capi.c)
target_include_directories(ulille_core_shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(ulille_core_shared PUBLIC ${ULILLE_C2Y_FLAGS})
target_compile_options(ulille_core_shared PRIVATE -Wall -Wextra -Wshadow -Wno-unused-parameter)
target_compile_definitions(ulille_core_shared PRIVATE ULILLE_CAPI_BUILD_DLL=1)
set_target_properties(ulille_core_shared PROPERTIES
  OUTPUT_NAME "ulille_core")
if(WIN32)
  set_target_properties(ulille_core_shared PROPERTIES PREFIX "")
endif()
target_link_libraries(ulille_core_shared PRIVATE ulille_core)

if(UNIX AND NOT APPLE)
  target_compile_definitions(ulille_core PRIVATE _GNU_SOURCE)
  target_link_libraries(ulille_core PUBLIC ${CMAKE_DL_LIBS})
endif()
if(ULILLE_HAS_SPAWN_ADDCHDIR)
  target_compile_definitions(ulille_core PRIVATE ULILLE_HAS_SPAWN_ADDCHDIR=1)
endif()
if(WIN32)
  target_compile_definitions(ulille_core PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(ulille_core PUBLIC shell32 ole32)
endif()

# CLI headless
add_executable(ulille-gen src/cli_main.c)
target_compile_options(ulille-gen PRIVATE -Wall -Wextra)
target_link_libraries(ulille-gen PRIVATE ulille_core)

if(ULILLE_BUILD_TESTS)
  enable_testing()

  set(ULILLE_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

  foreach(tname test_escape test_state test_generate test_project_zip test_platform test_capi)
    add_executable(${tname} tests/${tname}.c)
    target_compile_options(${tname} PRIVATE -Wall -Wextra)
    if(tname STREQUAL "test_capi")
      target_link_libraries(${tname} PRIVATE ulille_capi)
    else()
      target_link_libraries(${tname} PRIVATE ulille_core)
    endif()
    target_compile_definitions(${tname} PRIVATE
      ULILLE_SOURCE_ROOT="${ULILLE_REPO_ROOT}")
    add_test(NAME ${tname} COMMAND ${tname})
  endforeach()
endif()

if(ULILLE_BUILD_STUDIO)
  set(CIVUE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  if(NOT TARGET civue::civue)
    FetchContent_Declare(civue
      GIT_REPOSITORY https://code.vexcited.com/ciko/civue.git
      GIT_TAG 87966d6ba2c7c38ffadea97876affb6bd4d8d681
      GIT_SHALLOW FALSE)
    FetchContent_MakeAvailable(civue)
  endif()

  set(ULILLE_STUDIO_SOURCES
    src/main.c
    src/build/job.c
    src/preview/pdfium.c
    src/ui/design.c
    src/ui/components.c
    src/ui/export_ui.c
    src/ui/sidebar.c
    src/ui/shell.c
    src/ui/step_document.c
    src/ui/step_style.c
    src/ui/step_content.c
    src/ui/step_export.c
    src/ui/preview.c
    src/ui/snapshot.c)

  add_executable(ulille-studio ${ULILLE_STUDIO_SOURCES})
  target_link_libraries(ulille-studio PRIVATE ulille_core civue::civue)
  target_compile_options(ulille-studio PRIVATE
    -Wall -Wextra -Wshadow -Wno-unused-parameter)

  include(cmake/pdfium.cmake)
  ulille_attach_pdfium(ulille-studio)

  if(APPLE)
    set_target_properties(ulille-studio PROPERTIES
      BUILD_RPATH "@executable_path;@executable_path/../Frameworks"
      INSTALL_RPATH "@executable_path;@executable_path/../Frameworks")
  endif()

  civue_icons(ulille-studio
    COLLECTIONS lucide=${CMAKE_CURRENT_SOURCE_DIR}/assets/icons
    ICONS
      lucide:panel-left
      lucide:chevron-left
      lucide:chevron-right
      lucide:file-text
      lucide:mail
      lucide:clipboard-list
      lucide:presentation
      lucide:palette
      lucide:type
      lucide:layout-template
      lucide:download
      lucide:folder
      lucide:refresh-cw
      lucide:check
      lucide:triangle-exclamation-point
      lucide:sun
      lucide:moon
      lucide:external-link
      lucide:copy
      lucide:x
      lucide:plus
      lucide:trash
      lucide:zoom-in
      lucide:zoom-out
      lucide:maximize-2
      lucide:circle-question-mark
      lucide:info
      lucide:minus)

  if(UNIX AND NOT APPLE)
    set_target_properties(ulille-studio PROPERTIES
      BUILD_RPATH "$ORIGIN"
      INSTALL_RPATH "$ORIGIN")
  endif()
endif()
