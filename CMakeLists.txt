cmake_minimum_required(VERSION 3.20)
project(VZShortsMaker VERSION 0.1.0 LANGUAGES CXX)

option(VZ_BUILD_TESTS "Build VZ Shorts Maker unit tests" ON)
option(VZ_BUILD_CLI "Build the command-line prototype" ON)
option(VZ_BUILD_QT_DESKTOP "Build the Qt Widgets desktop shell" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(vz_core
    core/src/json_value.cpp
    core/src/scene_plan.cpp
    core/src/style_pack.cpp
    core/src/fallback_planner.cpp
    core/src/renderer.cpp
    core/render/illustrations.cpp
)
target_include_directories(vz_core PUBLIC core/include PRIVATE core/src)
target_compile_features(vz_core PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(vz_core PRIVATE /W4 /permissive- /utf-8)
else()
  target_compile_options(vz_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(VZ_BUILD_CLI)
  add_executable(vz-shorts tools/cli/main.cpp)
  target_link_libraries(vz-shorts PRIVATE vz_core)
  target_compile_definitions(vz-shorts PRIVATE VZ_VERSION="${PROJECT_VERSION}")
  if(VZ_BUILD_QT_DESKTOP)
    set_target_properties(vz-shorts PROPERTIES OUTPUT_NAME "vz-shorts-cli")
  endif()
  add_executable(vz-scene-validate tools/scene_validator/main.cpp)
  target_link_libraries(vz-scene-validate PRIVATE vz_core)
endif()

if(VZ_BUILD_TESTS)
  enable_testing()
  add_executable(vz-core-tests tests/core_tests.cpp)
  target_link_libraries(vz-core-tests PRIVATE vz_core)
  add_test(NAME vz-core-tests COMMAND vz-core-tests)
  set_tests_properties(vz-core-tests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND AND VZ_BUILD_CLI)
    add_test(NAME vz-cli-smoke COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/cli_smoke.py $<TARGET_FILE:vz-shorts> ${CMAKE_SOURCE_DIR}/styles)
    set_tests_properties(vz-cli-smoke PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" ENVIRONMENT "PYTHONUTF8=1")
  endif()
  if(Python3_Interpreter_FOUND)
    add_test(NAME vz-styles-validate COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/styles_validate.py ${CMAKE_SOURCE_DIR} --build-dir $<TARGET_FILE_DIR:vz-shorts>)
    set_tests_properties(vz-styles-validate PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" ENVIRONMENT "PYTHONUTF8=1")
    add_test(NAME vz-eval-harness COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/eval_harness/evaluate.py ${CMAKE_SOURCE_DIR} $<TARGET_FILE:vz-shorts>)
    set_tests_properties(vz-eval-harness PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" ENVIRONMENT "PYTHONUTF8=1")
    add_test(NAME vz-no-external-assets-network COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/no_external_assets.py)
    set_tests_properties(vz-no-external-assets-network PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" ENVIRONMENT "PYTHONUTF8=1")
    add_test(NAME vz-silma-alignment COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_silma_alignment.py)
    set_tests_properties(vz-silma-alignment PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" ENVIRONMENT "PYTHONUTF8=1")
  endif()
endif()

if(VZ_BUILD_QT_DESKTOP)
  add_subdirectory(desktop)
endif()
