cmake_minimum_required(VERSION 3.24)
project(WiFiBoost VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(NOT WIN32)
    message(FATAL_ERROR "WiFiBoost currently targets Windows 10/11.")
endif()

find_package(Qt6 6.7 REQUIRED COMPONENTS Widgets Network)

add_executable(WiFiBoost WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/WifiScanner.cpp
    src/WifiScanner.h
    src/NetworkDiagnostics.cpp
    src/NetworkDiagnostics.h
)

target_compile_definitions(WiFiBoost PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    WINVER=0x0A00 _WIN32_WINNT=0x0A00
)

target_link_libraries(WiFiBoost PRIVATE
    Qt6::Widgets
    Qt6::Network
    wlanapi
    iphlpapi
    ws2_32
    iphlpapi
)

if(MSVC)
    target_compile_options(WiFiBoost PRIVATE /W4 /permissive- /utf-8)
endif()

set_target_properties(WiFiBoost PROPERTIES
    OUTPUT_NAME "WiFiBoost"
)