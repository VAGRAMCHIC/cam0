cmake_minimum_required(VERSION 3.25)

project(cam0
    VERSION 0.2.0
    DESCRIPTION "A modular camera application for Linux"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.6 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
)

qt_standard_project_setup(REQUIRES 6.6)

qt_add_executable(cam0
    src/main.cpp
    src/camera/V4L2DeviceInfo.h
    src/camera/V4L2DeviceScanner.h
    src/camera/V4L2DeviceScanner.cpp
    src/camera/V4L2CaptureSession.h
    src/camera/V4L2CaptureSession.cpp
    src/camera/CameraPreviewItem.h
    src/camera/CameraPreviewItem.cpp
    src/camera/CameraListModel.h
    src/camera/CameraListModel.cpp
    src/camera/CameraSourceProxyModel.h
    src/camera/CameraSourceProxyModel.cpp
)

qt_add_qml_module(cam0
    URI Cam0
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_include_directories(cam0 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(cam0 PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

target_compile_definitions(cam0 PRIVATE
    CAM0_VERSION="${PROJECT_VERSION}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cam0 PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wshadow
    )
endif()

install(TARGETS cam0
    RUNTIME DESTINATION bin
)
