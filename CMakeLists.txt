cmake_minimum_required(VERSION 3.20)
project(cafe_ddd_kata_c2 CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 何回目のセッションまでのテストを有効にするか (0-6)。0 は回帰テストだけ。
set(SESSION 0 CACHE STRING "Enable tests up to this session (0-6)")
# ON にすると reference/ の模範解答に対してテストを回す（答え合わせ用）
option(USE_REFERENCE "Build against reference solution" OFF)

if(USE_REFERENCE)
  set(CODE_DIR ${CMAKE_SOURCE_DIR}/reference/src)
else()
  set(CODE_DIR ${CMAKE_SOURCE_DIR}/src)
endif()

# 前サイクルまでのテスト（回帰）は SESSION に関係なく常にビルドする
file(GLOB REGRESSION_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/regression_*.cpp)
set(TEST_SOURCES tests/main.cpp ${REGRESSION_SOURCES})
if(SESSION GREATER_EQUAL 1)
  foreach(i RANGE 1 ${SESSION})
    list(APPEND TEST_SOURCES tests/test_s${i}.cpp)
  endforeach()
endif()

add_executable(kata_tests ${TEST_SOURCES})
target_include_directories(kata_tests PRIVATE ${CODE_DIR} ${CMAKE_SOURCE_DIR}/tests)

# CLI アプリ本体（前サイクルの main.cpp）も常にビルドして、壊していないことを確かめる
if(EXISTS ${CODE_DIR}/main.cpp)
  add_executable(cafe ${CODE_DIR}/main.cpp)
  target_include_directories(cafe PRIVATE ${CODE_DIR})
endif()

foreach(t kata_tests cafe)
  if(TARGET ${t})
    if(MSVC)
      target_compile_options(${t} PRIVATE /W4 /utf-8 /permissive-)
    else()
      target_compile_options(${t} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
  endif()
endforeach()

enable_testing()
add_test(NAME kata COMMAND kata_tests)
