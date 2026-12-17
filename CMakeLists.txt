cmake_minimum_required(VERSION 3.16)
project(itmo-gl-hw-2026 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets OpenGLWidgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets OpenGLWidgets)

set(PROJECT_SOURCES
        main.cpp
        window.cpp
        window.h
        textures/cat.jpg
)

add_executable(itmo-gl-hw-2026
    ${PROJECT_SOURCES}

    models/christmas_village.glb
    models/coliseum.glb
    models/portal_gun.glb
    models/floating_fox.glb
    models/autumn.glb
    models/miyu.glb
    models/stylized_scene.glb
    models/ww2_city.glb

    shaders/template.fs
    shaders/template.vs
    shaders/marker.fs
    shaders/marker.vs
    shaders/quad.vs
    shaders/ssao.vs
    shaders/ssao.fs
    shaders/blur.fs
    shaders/compose.fs

    resources.qrc
    openglwidget.h openglwidget.cpp
)

add_subdirectory(gltfloader)
target_link_libraries(itmo-gl-hw-2026 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::OpenGLWidgets gltfloader)
