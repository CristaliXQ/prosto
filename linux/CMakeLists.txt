cmake_minimum_required(VERSION 3.16)
project(prosto VERSION 2.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Try Qt6 first, fallback to Qt5
find_package(Qt6 COMPONENTS Widgets Core Gui Network QUIET)
if (Qt6_FOUND)
    message(STATUS "Building Prosto with Qt6")
    set(QT_LIBRARIES Qt6::Widgets Qt6::Core Qt6::Gui Qt6::Network)
else()
    find_package(Qt5 COMPONENTS Widgets Core Gui Network REQUIRED)
    message(STATUS "Building Prosto with Qt5")
    set(QT_LIBRARIES Qt5::Widgets Qt5::Core Qt5::Gui Qt5::Network)
endif()

set(SOURCES
    src/main.cpp
    src/app_window.cpp
    src/overlay_widget.cpp
    src/settings_dialog.cpp
    src/capture_manager.cpp
    src/config_manager.cpp
)

set(HEADERS
    src/app_window.h
    src/overlay_widget.h
    src/settings_dialog.h
    src/capture_manager.h
    src/config_manager.h
    src/i18n.h
    src/icon_helper.h
)

add_executable(prosto ${SOURCES} ${HEADERS})
target_link_libraries(prosto PRIVATE ${QT_LIBRARIES})

# Installation
include(GNUInstallDirs)
install(TARGETS prosto DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES prosto.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/prosto.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps OPTIONAL)
