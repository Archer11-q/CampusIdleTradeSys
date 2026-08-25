cmake_minimum_required(VERSION 3.16)
project(CampusIdleTradeSys VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(CampusIdleTradeSys
    src/main.cpp
    src/models.cpp
    src/utils.cpp
    src/system.cpp
)

target_include_directories(CampusIdleTradeSys PRIVATE include)

# Windows 控制台程序（可选，保持跨平台）
if(WIN32)
    target_compile_definitions(CampusIdleTradeSys PRIVATE _WIN32_WINNT=0x0601)
endif()
