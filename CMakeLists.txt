cmake_minimum_required(VERSION 3.16)

project(fltk_snake LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Если FLTK_DIR не задан, берём локальную сборку
if(NOT FLTK_DIR AND EXISTS "C:/fltk/build/FLTKConfig.cmake")
    set(FLTK_DIR "C:/fltk/build")
endif()

find_package(FLTK REQUIRED)

add_executable(snake WIN32
    main.cpp
    GameLogic.cpp
    GameWidget.cpp
    GameWindow.cpp
    MenuWindow.cpp
)

target_link_libraries(snake PRIVATE fltk::fltk)

add_executable(test_logic
    tests/test_logic.cpp
    GameLogic.cpp
)
target_include_directories(test_logic PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_logic PRIVATE fltk::fltk)
