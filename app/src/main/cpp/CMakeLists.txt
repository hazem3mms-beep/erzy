cmake_minimum_required(VERSION 3.22)
project(erzy CXX)
set(CMAKE_CXX_STANDARD 17)
add_library(erzy SHARED
    overlay_test.cpp
    menu.cpp
    splash.cpp
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/imgui_impl_opengl3.cpp
)
target_include_directories(erzy PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/imgui)
target_link_libraries(erzy log android EGL GLESv3)
