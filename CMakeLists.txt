cmake_minimum_required(VERSION 3.16)
project(TemperatureVisualizer VERSION 1.0.0 LANGUAGES CXX)

# =========================================================
# C++17 标准
# =========================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt 自动化工具（MOC/RCC/UIC）
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# =========================================================
# 查找 Qt6 模块
# =========================================================
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)

# =========================================================
# 源文件列表
# =========================================================
set(SOURCES
    main.cpp
    MainWindow.cpp
    GLWidget.cpp
    ColorBarWidget.cpp
    HeatMap2DWidget.cpp
    TempHistoryWidget.cpp
    SimSettingsWidget.cpp
    ShipViewWidget.cpp
    CarViewWidget.cpp
    Shader.cpp
)

set(HEADERS
    MainWindow.h
    GLWidget.h
    ColorBarWidget.h
    HeatMap2DWidget.h
    TempHistoryWidget.h
    SimSettingsWidget.h
    ShipViewWidget.h
    CarViewWidget.h
    Shader.h
)

set(RESOURCES
    resources.qrc
)

# =========================================================
# 可执行目标
# =========================================================
qt_add_executable(TemperatureVisualizer
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

# =========================================================
# 链接 Qt6 库
# =========================================================
target_link_libraries(TemperatureVisualizer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)

# =========================================================
# 平台特定的 OpenGL 库链接
# =========================================================
if(APPLE)
    # macOS：链接系统 OpenGL 框架
    target_link_libraries(TemperatureVisualizer PRIVATE "-framework OpenGL")
elseif(WIN32)
    # Windows：链接 OpenGL32
    target_link_libraries(TemperatureVisualizer PRIVATE opengl32)
else()
    # Linux：链接 GL
    find_package(OpenGL REQUIRED)
    target_link_libraries(TemperatureVisualizer PRIVATE OpenGL::GL)
endif()

# =========================================================
# 编译器警告
# =========================================================
if(MSVC)
    target_compile_options(TemperatureVisualizer PRIVATE /W4)
else()
    target_compile_options(TemperatureVisualizer PRIVATE -Wall -Wextra -Wpedantic)
endif()

# =========================================================
# macOS：打包为 .app Bundle（Qt6 会自动生成 Info.plist）
# =========================================================
if(APPLE)
    set_target_properties(TemperatureVisualizer PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME        "TemperatureVisualizer"
        MACOSX_BUNDLE_BUNDLE_VERSION     "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_GUI_IDENTIFIER     "com.demo.temperaturevisualizer"
    )
endif()

message(STATUS "TemperatureVisualizer 配置完成")
message(STATUS "  Qt version: ${Qt6_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
