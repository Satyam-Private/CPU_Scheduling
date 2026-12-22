cmake_minimum_required(VERSION 3.16)
project(cpu_scheduling_simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(scheduler src/scheduler.cpp)
target_include_directories(scheduler PUBLIC include)

if(MSVC)
    target_compile_options(scheduler PRIVATE /W4 /permissive-)
else()
    target_compile_options(scheduler PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(cpu_scheduler src/main.cpp)
target_link_libraries(cpu_scheduler PRIVATE scheduler)

include(CTest)
if(BUILD_TESTING)
    add_executable(scheduler_tests tests/scheduler_tests.cpp)
    target_link_libraries(scheduler_tests PRIVATE scheduler)
    add_test(NAME scheduler_tests COMMAND scheduler_tests)
endif()
