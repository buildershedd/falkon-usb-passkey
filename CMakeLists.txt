cmake_minimum_required(VERSION 3.18)
project(FalkonUsbPasskey VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Widgets WebEngineWidgets WebEngineCore)

set(FALKON_SOURCE_DIR "" CACHE PATH "Path to the Falkon 26.12.0 source tree")
set(FALKON_BUILD_DIR "" CACHE PATH "Path to the Falkon 26.12.0 build tree that contains src/config.h")
set(FALKON_INCLUDE_DIR "" CACHE PATH "Directory that contains Falkon plugin headers such as plugininterface.h")
set(FALKON_LIBRARY "" CACHE FILEPATH "Path to libFalkonPrivate")

if(FALKON_SOURCE_DIR)
    if(NOT FALKON_BUILD_DIR)
        set(FALKON_BUILD_DIR "${FALKON_SOURCE_DIR}/build")
    endif()
    set(_falkon_include_hints
        "${FALKON_SOURCE_DIR}/src/lib/plugins"
        "${FALKON_SOURCE_DIR}/src/lib/app"
        "${FALKON_SOURCE_DIR}/src/lib/webengine"
        "${FALKON_SOURCE_DIR}/src/lib/webtab"
        "${FALKON_SOURCE_DIR}/src/lib/tools"
        "${FALKON_SOURCE_DIR}/src/lib/3rdparty"
        "${FALKON_BUILD_DIR}/src"
        "${FALKON_BUILD_DIR}"
    )
endif()

find_path(FALKON_PLUGININTERFACE_H
    NAMES plugininterface.h
    HINTS
        ${FALKON_INCLUDE_DIR}
        ${_falkon_include_hints}
        /usr/include/falkon
        /usr/local/include/falkon
)

if(FALKON_LIBRARY)
    set(FALKONPRIVATE_LIB "${FALKON_LIBRARY}")
else()
    find_library(FALKONPRIVATE_LIB
        NAMES FalkonPrivate
        HINTS
            ${FALKON_BUILD_DIR}/bin
            ${FALKON_BUILD_DIR}/lib
            /usr/lib
            /usr/lib64
            /usr/local/lib
    )
endif()

if(NOT FALKON_PLUGININTERFACE_H OR NOT FALKONPRIVATE_LIB)
    message(FATAL_ERROR
        "Falkon 26.12.0 development files were not found.\n"
        "Pass -DFALKON_SOURCE_DIR=/path/to/falkon-26.12.0 and "
        "-DFALKON_BUILD_DIR=/path/to/falkon-build, or set FALKON_INCLUDE_DIR and FALKON_LIBRARY.")
endif()

get_filename_component(FALKON_LIB_DIR "${FALKONPRIVATE_LIB}" DIRECTORY)

set(FALKON_INCLUDE_DIRS
    ${FALKON_PLUGININTERFACE_H}
    ${_falkon_include_hints}
)

if(FALKON_SOURCE_DIR)
    list(APPEND FALKON_INCLUDE_DIRS
        "${FALKON_SOURCE_DIR}/src/lib/3rdparty"
        "${FALKON_SOURCE_DIR}/src/lib/adblock"
        "${FALKON_SOURCE_DIR}/src/lib/app"
        "${FALKON_SOURCE_DIR}/src/lib/autofill"
        "${FALKON_SOURCE_DIR}/src/lib/bookmarks"
        "${FALKON_SOURCE_DIR}/src/lib/cookies"
        "${FALKON_SOURCE_DIR}/src/lib/downloads"
        "${FALKON_SOURCE_DIR}/src/lib/history"
        "${FALKON_SOURCE_DIR}/src/lib/navigation"
        "${FALKON_SOURCE_DIR}/src/lib/network"
        "${FALKON_SOURCE_DIR}/src/lib/notifications"
        "${FALKON_SOURCE_DIR}/src/lib/opensearch"
        "${FALKON_SOURCE_DIR}/src/lib/other"
        "${FALKON_SOURCE_DIR}/src/lib/plugins"
        "${FALKON_SOURCE_DIR}/src/lib/popupwindow"
        "${FALKON_SOURCE_DIR}/src/lib/preferences"
        "${FALKON_SOURCE_DIR}/src/lib/session"
        "${FALKON_SOURCE_DIR}/src/lib/sidebar"
        "${FALKON_SOURCE_DIR}/src/lib/tabwidget"
        "${FALKON_SOURCE_DIR}/src/lib/tools"
        "${FALKON_SOURCE_DIR}/src/lib/webengine"
        "${FALKON_SOURCE_DIR}/src/lib/webtab"
    )
endif()

if(FALKON_BUILD_DIR)
    list(APPEND FALKON_INCLUDE_DIRS "${FALKON_BUILD_DIR}/src" "${FALKON_BUILD_DIR}")
endif()

add_library(UsbPasskey MODULE
    src/usbpasskeyplugin.cpp
    src/usbpasskeyplugin.h
    src/webauthdialog.cpp
    src/webauthdialog.h
)

target_include_directories(UsbPasskey PRIVATE ${FALKON_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(UsbPasskey PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::WebEngineCore
    Qt6::WebEngineWidgets
    ${FALKONPRIVATE_LIB}
)

set_target_properties(UsbPasskey PROPERTIES
    PREFIX "lib"
    OUTPUT_NAME "UsbPasskey"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

install(TARGETS UsbPasskey DESTINATION plugins)

message(STATUS "Falkon headers: ${FALKON_PLUGININTERFACE_H}")
message(STATUS "Falkon library: ${FALKONPRIVATE_LIB}")
