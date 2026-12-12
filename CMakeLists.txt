cmake_minimum_required(VERSION 3.16)
project(OpenGLLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Core Gui Widgets)
find_package(OpenGL REQUIRED)

add_executable(OpenGLLab
    main.cpp
    triangle_widget.h
    triangle_widget.cpp
    triangle_renderer.h
    triangle_renderer.cpp
    mainwindow.h mainwindow.cpp
)

target_link_libraries(OpenGLLab PRIVATE
    Qt5::Core Qt5::Gui Qt5::Widgets OpenGL::GL
)
