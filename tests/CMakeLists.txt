cmake_minimum_required(VERSION 3.28)
project(FourierTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)
enable_testing()

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)
add_executable(tests tests.cpp
        ${SRC}/dsp/Decomposer.cpp
        ${SRC}/dsp/Session.cpp
        ${SRC}/io/ProjectData.cpp)
target_include_directories(tests PRIVATE ${SRC})
target_link_libraries(tests PRIVATE Qt6::Core Qt6::Test fftw3)
add_test(NAME tests COMMAND tests)