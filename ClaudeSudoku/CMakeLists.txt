cmake_minimum_required(VERSION 3.10)
project(ClaudeSudoku VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML COMPONENTS System Window Graphics REQUIRED)

add_executable(sudoku
    src/main.cpp
    src/Sudoku.cpp
    src/Sudoku.h
)

target_include_directories(sudoku PRIVATE src)
target_link_libraries(sudoku PRIVATE SFML::System SFML::Window SFML::Graphics)

install(TARGETS sudoku RUNTIME DESTINATION bin)
