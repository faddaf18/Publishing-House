cmake_minimum_required(VERSION 3.20)
project(PublishingHouse VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_APP "Build the Qt desktop application" ON)
option(BUILD_TESTS "Build core tests without requiring Qt" OFF)

if(BUILD_APP)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
    file(GLOB APP_RESOURCES CONFIGURE_DEPENDS resources/*.qrc)

    add_executable(PublishingHouse ${APP_SOURCES} ${APP_RESOURCES})
    target_include_directories(PublishingHouse PRIVATE src)
    target_link_libraries(PublishingHouse PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

    if(MSVC)
        target_compile_options(PublishingHouse PRIVATE /utf-8)
    endif()
endif()

if(BUILD_TESTS)
    file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS src/core/*.cpp src/core/*.h)
    add_executable(core_tests tests/core_tests.cpp ${CORE_SOURCES})
    target_include_directories(core_tests PRIVATE src)
    if(MSVC)
        target_compile_options(core_tests PRIVATE /utf-8)
    endif()
    enable_testing()
    add_test(NAME core_tests COMMAND core_tests)
endif()
