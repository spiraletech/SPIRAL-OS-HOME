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
# R07 uses the existing dependency-free HAKUI movement implementation.
include(FetchContent)
set(HAKUI_SOURCE_DIR "" CACHE PATH "Local checkout of the pinned HAKUI gameplay lineage")
if(NOT HAKUI_SOURCE_DIR)
  FetchContent_Declare(hakui_lineage
    GIT_REPOSITORY https://github.com/spiraletech/spiral-ether-tech.git
    GIT_TAG d967d3e1002b69cbc81f9b75c97f1a9d139b1c44
    GIT_SHALLOW FALSE
    GIT_SUBMODULES ""
    SOURCE_SUBDIR foundry-no-upstream-configure)
  FetchContent_MakeAvailable(hakui_lineage)
  set(HAKUI_SOURCE_DIR "${hakui_lineage_SOURCE_DIR}")
endif()
add_executable(ethertech-home-campus campus.cpp
  "${HAKUI_SOURCE_DIR}/src/player/PlayerMovementController.cpp")
target_include_directories(ethertech-home-campus PRIVATE "${HAKUI_SOURCE_DIR}/src")
target_link_libraries(ethertech-home-campus PRIVATE HOME::Core)
if(MSVC)
  target_compile_options(ethertech-home-campus PRIVATE /W4 /permissive-)
else()
  target_compile_options(ethertech-home-campus PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(ethertech-home-foundry main.cpp)
target_link_libraries(ethertech-home-foundry PRIVATE HOME::Core guff_core)
if(MSVC)
  target_compile_options(ethertech-home-foundry PRIVATE /W4 /permissive-)
else()
  target_compile_options(ethertech-home-foundry PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(BUILD_TESTING)
  add_test(NAME foundry.campus COMMAND ethertech-home-campus --self-test)
  find_program(HOME_NODE_EXECUTABLE NAMES node node.exe)
  option(HOME_REQUIRE_CITY_TEST "Require Node for city projection test" OFF)
  if(HOME_NODE_EXECUTABLE)
    add_test(NAME foundry.staff COMMAND "${HOME_NODE_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/verify_staff.cjs")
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
