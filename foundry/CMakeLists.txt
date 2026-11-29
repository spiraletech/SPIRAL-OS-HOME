cmake_minimum_required(VERSION 3.25)
project(ethertech_home_foundry VERSION 0.1.0 LANGUAGES CXX)
include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(HOME_BUILD_TESTS OFF CACHE BOOL "Build upstream HOME tests")
set(GUFF_BUILD_TESTS OFF CACHE BOOL "Build upstream GUFF tests")
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/.." "${CMAKE_CURRENT_BINARY_DIR}/home")
set(GUFF_SOURCE_DIR "" CACHE PATH "Optional local checkout at the pinned GUFF revision")
if(GUFF_SOURCE_DIR)
  add_subdirectory("${GUFF_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/guff")
else()
  include(FetchContent)
  FetchContent_Declare(guff
    GIT_REPOSITORY https://github.com/spiraletech/GOLF-GUFF.git
    GIT_TAG b17c940cdf43273245301b9d3cd5b350faf62094
    GIT_SHALLOW FALSE)
  FetchContent_MakeAvailable(guff)
endif()
add_executable(ethertech-home-foundry main.cpp)
target_link_libraries(ethertech-home-foundry PRIVATE HOME::Core guff_core)
if(MSVC)
  target_compile_options(ethertech-home-foundry PRIVATE /W4 /permissive-)
else()
  target_compile_options(ethertech-home-foundry PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(BUILD_TESTING)
  find_program(HOME_NODE_EXECUTABLE NAMES node node.exe)
  option(HOME_REQUIRE_CITY_TEST "Require Node for city projection test" OFF)
  if(HOME_NODE_EXECUTABLE)
    add_test(NAME foundry.city COMMAND "${HOME_NODE_EXECUTABLE}"
      "${CMAKE_CURRENT_LIST_DIR}/verify_city.cjs" "$<TARGET_FILE:ethertech-home-foundry>")
  elseif(HOME_REQUIRE_CITY_TEST)
    message(FATAL_ERROR "Node is required for city projection verification")
  endif()
  set(fixture "${CMAKE_CURRENT_LIST_DIR}/fixture.txt")
  foreach(case IN ITEMS match mismatch missing invalid uppercase directory usage denied)
    add_test(NAME foundry.${case}
      COMMAND ${CMAKE_COMMAND}
        "-DPROGRAM=$<TARGET_FILE:ethertech-home-foundry>"
        "-DFIXTURE=${fixture}"
        "-DCASE=${case}"
        -P "${CMAKE_CURRENT_LIST_DIR}/verify.cmake")
  endforeach()
  add_test(NAME foundry.glyph COMMAND ${CMAKE_COMMAND}
    "-DPROGRAM=$<TARGET_FILE:ethertech-home-foundry>"
    "-DFIXTURE=${fixture}" -P "${CMAKE_CURRENT_LIST_DIR}/verify_glyph.cmake")
  add_test(NAME foundry.journal COMMAND ${CMAKE_COMMAND}
    "-DPROGRAM=$<TARGET_FILE:ethertech-home-foundry>"
    "-DFIXTURE=${fixture}"
    "-DJOURNAL=${CMAKE_CURRENT_BINARY_DIR}/foundry-acceptance.journal"
    -P "${CMAKE_CURRENT_LIST_DIR}/verify_journal.cmake")
endif()
