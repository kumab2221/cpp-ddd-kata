cmake_minimum_required(VERSION 3.20)
project(cafe_ddd_kata CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 何回目のセッションまでのテストを有効にするか (1-6)
set(SESSION 1 CACHE STRING "Enable tests up to this session (1-6)")
# ON にすると reference/ の模範解答に対してテストを回す（答え合わせ用）
option(USE_REFERENCE "Build against reference solution" OFF)

if(USE_REFERENCE)
  set(CODE_DIR ${CMAKE_SOURCE_DIR}/reference/src)
else()
  set(CODE_DIR ${CMAKE_SOURCE_DIR}/src)
endif()

set(TEST_SOURCES tests/main.cpp)
foreach(i RANGE 1 ${SESSION})
  list(APPEND TEST_SOURCES tests/test_s${i}.cpp)
endforeach()

add_executable(kata_tests ${TEST_SOURCES})
target_include_directories(kata_tests PRIVATE ${CODE_DIR} ${CMAKE_SOURCE_DIR}/tests)

# S6 以降は CLI アプリ本体（コンポジションルート）もビルドする
if(SESSION GREATER_EQUAL 6)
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
