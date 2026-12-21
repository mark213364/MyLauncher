cmake_minimum_required(VERSION 3.16)
project(MyLauncher VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(MYLAUNCHER_SOURCES
    resources.qrc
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
    src/minecraftlauncher.cpp
    src/minecraftlauncher.h
    src/minecraftinstaller.cpp
    src/minecraftinstaller.h
)

if(ANDROID)
    # Qt 6 is required for the supported CMake-based Android packaging workflow.
    find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Network)
    qt_add_executable(MyLauncher MANUAL_FINALIZATION ${MYLAUNCHER_SOURCES})
    target_link_libraries(MyLauncher PRIVATE Qt6::Widgets Qt6::Network)

    set_target_properties(MyLauncher PROPERTIES
        QT_ANDROID_PACKAGE_NAME "org.mylauncher.launcher"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 35
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
    )
    qt_finalize_executable(MyLauncher)
else()
    # Qt 5.12 is intentionally retained for legacy Windows compatibility,
    # including the planned Windows 7 SP1 x86 build.
    find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets Network)
    add_executable(MyLauncher WIN32 ${MYLAUNCHER_SOURCES})
    target_link_libraries(MyLauncher PRIVATE Qt5::Widgets Qt5::Network)

    if(WIN32)
        target_link_libraries(MyLauncher PRIVATE version)
    endif()

    include(GNUInstallDirs)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/qt-deploy")
    install(TARGETS MyLauncher
        RUNTIME DESTINATION .
        BUNDLE DESTINATION .
    )
    install(DIRECTORY "${CMAKE_BINARY_DIR}/qt-deploy/"
        DESTINATION .
        OPTIONAL
    )

    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(MYLAUNCHER_PACKAGE_ARCH "x64")
    else()
        set(MYLAUNCHER_PACKAGE_ARCH "x86")
    endif()

    set(CPACK_PACKAGE_FILE_NAME "MyLauncher-${PROJECT_VERSION}-${MYLAUNCHER_PACKAGE_ARCH}")
    set(CPACK_PACKAGE_NAME "MyLauncher")
    set(CPACK_PACKAGE_VENDOR "MyLauncher contributors")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Minecraft Java Edition Launcher")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "Games\\MyLauncher")
    set(CPACK_NSIS_INSTALL_ROOT "C:")
    set(CPACK_NSIS_DISPLAY_NAME "MyLauncher")
    set(CPACK_NSIS_PACKAGE_NAME "MyLauncher Setup")
    set(CPACK_NSIS_MENU_LINKS "MyLauncher.exe" "MyLauncher")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_GENERATOR "NSIS;ZIP")
    include(CPack)
endif()
