cmake_minimum_required(VERSION 3.25)
project(bouncy LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra)

find_package(SDL3 REQUIRED)
find_package(OpenGL REQUIRED)

add_library(glad STATIC glad-build/src/gl.c)
target_include_directories(glad PUBLIC glad-build/include)

add_library(core INTERFACE)
target_include_directories(core INTERFACE ${CMAKE_SOURCE_DIR})

add_library(sim STATIC sim/window.cpp sim/renderer.cpp sim/input.cpp sim/scene.cpp)
target_include_directories(sim PUBLIC ${CMAKE_SOURCE_DIR})
target_link_libraries(sim PUBLIC core glad SDL3::SDL3 OpenGL::GL ${CMAKE_DL_LIBS})

add_executable(bouncy main.cpp)
target_link_libraries(bouncy PRIVATE sim)

enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/test_*.cpp)
set(TEST_TARGETS)
foreach(test_source IN LISTS TEST_SOURCES)
  get_filename_component(test_name ${test_source} NAME_WE)
  add_executable(${test_name} EXCLUDE_FROM_ALL ${test_source})
  target_link_libraries(${test_name} PRIVATE core)
  add_test(NAME ${test_name} COMMAND ${test_name})
  list(APPEND TEST_TARGETS ${test_name})
endforeach()
add_custom_target(tests DEPENDS ${TEST_TARGETS})
