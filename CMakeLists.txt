# Tests on the computer for the plain C++ parts of the visualizer (lib/viz_core: settings and renderer). The firmware itself is built with PlatformIO (see README.md).
#   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
# The Sendspin protocol (esp-sendspin-core) comes from a folder next to this one, from -DESP_SENDSPIN_CORE_DIR=..., or is fetched from GitHub.
cmake_minimum_required(VERSION 3.16)
project(esp_musicvisualizer_tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wno-unused-parameter)

set(ESP_SENDSPIN_CORE_DIR "" CACHE PATH "A checkout of esp-sendspin-core")
set(ESP_SENDSPIN_CORE_TAG "479e43a215cd32c8e0a86991f6e2e78a879544e6" CACHE STRING "The branch or tag fetched when there is no checkout")
if(NOT ESP_SENDSPIN_CORE_DIR AND EXISTS ${CMAKE_SOURCE_DIR}/../esp-sendspin-core/src/json.h)
  set(ESP_SENDSPIN_CORE_DIR ${CMAKE_SOURCE_DIR}/../esp-sendspin-core)
endif()
if(NOT ESP_SENDSPIN_CORE_DIR)
  include(FetchContent)
  FetchContent_Declare(core GIT_REPOSITORY https://github.com/tobexyz/esp-sendspin-core.git GIT_TAG ${ESP_SENDSPIN_CORE_TAG})
  FetchContent_Populate(core)
  set(ESP_SENDSPIN_CORE_DIR ${core_SOURCE_DIR})
endif()

file(GLOB CORE_SRC ${ESP_SENDSPIN_CORE_DIR}/src/*.cpp)
add_library(sendspin_core STATIC ${CORE_SRC})
target_include_directories(sendspin_core PUBLIC ${ESP_SENDSPIN_CORE_DIR}/src)

file(GLOB VIZ_SRC ${CMAKE_SOURCE_DIR}/lib/viz_core/src/*.cpp)
add_library(viz_core STATIC ${VIZ_SRC})
target_include_directories(viz_core PUBLIC ${CMAKE_SOURCE_DIR}/lib/viz_core/src)
target_link_libraries(viz_core PUBLIC sendspin_core)

file(GLOB TEST_SRC ${CMAKE_SOURCE_DIR}/test/*.cpp)
add_executable(unit_tests ${TEST_SRC})
target_link_libraries(unit_tests viz_core)
target_include_directories(unit_tests PRIVATE ${CMAKE_SOURCE_DIR}/test)

enable_testing()
add_test(NAME unit_tests COMMAND unit_tests)

if(UNIX)
  add_executable(esp_sim tools/esp_sim.cpp)
  target_link_libraries(esp_sim viz_core)
endif()
