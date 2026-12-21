cmake_minimum_required(VERSION 3.10)
project(MyLauncher VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets Network)

add_executable(MyLauncher
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/systeminfo.cpp
    src/systeminfo.h
    src/javamanager.cpp
    src/javamanager.h
    src/javaruntimeinstaller.cpp
    src/javaruntimeinstaller.h
    src/minecraftversionmanager.cpp
    src/minecraftversionmanager.h
)

target_link_libraries(MyLauncher PRIVATE Qt5::Widgets Qt5::Network)

if(WIN32)
    target_link_libraries(MyLauncher PRIVATE version)
endif()
