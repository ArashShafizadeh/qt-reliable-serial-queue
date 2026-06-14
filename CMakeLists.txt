cmake_minimum_required(VERSION 3.21)

project(qt_reliable_serial_queue
    VERSION 1.0.0
    DESCRIPTION "Reliable ACK-based serial command queue for Qt and C++"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(QRSQ_BUILD_QT_DEMO "Build the Qt Widgets serial queue demo" ON)
option(QRSQ_BUILD_TESTS "Build core tests" ON)

add_library(reliable_serial_core STATIC
    src/core/reliablequeue.cpp
    src/core/reliablequeue.h
    src/core/protocol.cpp
    src/core/protocol.h
)

target_include_directories(reliable_serial_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(reliable_serial_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(reliable_serial_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(reliable_serial_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(QRSQ_BUILD_QT_DEMO)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTORCC ON)

    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets SerialPort)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets SerialPort)

    add_library(reliable_serial_qt STATIC
        src/qt/abstracttransport.h
        src/qt/serialtransport.cpp
        src/qt/serialtransport.h
        src/qt/mocktransport.cpp
        src/qt/mocktransport.h
        src/qt/reliableserialcontroller.cpp
        src/qt/reliableserialcontroller.h
    )

    target_include_directories(reliable_serial_qt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(reliable_serial_qt
        PUBLIC
            reliable_serial_core
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::SerialPort
    )

    add_executable(reliable_serial_demo
        src/demo/main.cpp
        src/demo/mainwindow.cpp
        src/demo/mainwindow.h
    )

    target_link_libraries(reliable_serial_demo
        PRIVATE
            reliable_serial_qt
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::SerialPort
    )

    if(WIN32)
        set_target_properties(reliable_serial_demo PROPERTIES WIN32_EXECUTABLE TRUE)
    endif()
endif()

if(QRSQ_BUILD_TESTS)
    enable_testing()
    add_executable(reliable_serial_tests tests/test_core.cpp)
    target_link_libraries(reliable_serial_tests PRIVATE reliable_serial_core)
    add_test(NAME reliable_serial_tests COMMAND reliable_serial_tests)
endif()
