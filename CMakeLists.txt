cmake_minimum_required(VERSION 3.24)
project(AthonesBodyMenu VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CommonLibSSE CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)

add_commonlibsse_plugin(${PROJECT_NAME}
    AUTHOR "Athones"
    SOURCES
        src/main.cpp
        src/BodyPanel.cpp
        src/BodyApply.cpp
        src/UiHook.cpp)

target_include_directories(${PROJECT_NAME} PRIVATE src)
target_link_libraries(${PROJECT_NAME} PRIVATE imgui::imgui d3d11 dxgi)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
