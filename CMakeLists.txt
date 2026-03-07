cmake_minimum_required(VERSION 3.16)
project(Sudoku)

set(CMAKE_CXX_STANDARD 17)

find_package(SFML 2.5 COMPONENTS graphics window system audio REQUIRED)

add_executable(Sudoku src/Sudoku.cpp)

target_link_libraries(Sudoku sfml-graphics sfml-window sfml-system sfml-audio)