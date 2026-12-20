cmake_minimum_required(VERSION 3.21)

project(calculator LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets QUIET)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(QT_NO_PRIVATE_MODULE_WARNING ON)
set(QT_SKIP_AUTO_PLUGIN_INCLUSION ON)   # applies to static plugin linking

set(CMAKE_AUTOMOC ON)

add_executable(calculator
    main.cpp
    calculator.cpp
    calculator.h
    button.c
    button.h)

set_target_properties(calculator PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)

target_link_libraries(calculator PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)
