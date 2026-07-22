cmake_minimum_required(VERSION 3.16)
project(ScenarioGate CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

add_compile_options(-Wall -Wextra)

add_library(scenariogate_core
    src/csv_reader.cpp
    src/metrics.cpp
    src/json_writer.cpp
    src/gate.cpp
)
target_include_directories(scenariogate_core PUBLIC include)
find_package(Threads REQUIRED)
target_link_libraries(scenariogate_core PUBLIC Threads::Threads)

add_executable(scenariogate src/main.cpp)
target_link_libraries(scenariogate PRIVATE scenariogate_core)

enable_testing()
add_executable(scenariogate_tests tests/test_main.cpp)
target_link_libraries(scenariogate_tests PRIVATE scenariogate_core)
add_test(NAME unit_tests COMMAND scenariogate_tests)
