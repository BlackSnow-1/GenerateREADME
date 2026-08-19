cmake_minimum_required(VERSION 3.16)

# 定义子项目名称和 C++ 标准
project(ComtradeOfflineAnalysis VERSION 1.0.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 【新增】：配置头文件，读取 .in 模板，生成到当前二进制构建目录
configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/version.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/version.h"
)


# 开启 Qt MOC/RCC/UIC 自动生成
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 查找所需的 Qt 6 模块
# 根据你的项目文件特征，这里加入了 Network, WebSockets, Sql, PrintSupport 模块
find_package(Qt6 REQUIRED COMPONENTS
        Core
        Gui
        Widgets
        PrintSupport
        Network
        WebSockets
        Sql
        OpenGLWidgets
)

# 自动递归搜索所有源码文件和界面文件
file(GLOB_RECURSE PROJECT_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/*.ui"
)

# 从编译列表中剔除无效文件（例如 Qt Creator 产生的临时文件 autosave）
list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*\\.autosave$")

# 明确指定资源文件
set(PROJECT_RESOURCES
        res.qrc
)

# 【新增配置】：仅在 Windows 平台下编译 .rc 资源文件，防止跨平台报错
if(WIN32)
    list(APPEND PROJECT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/AppIcon.rc")
endif()

# 定义可执行程序
qt_add_executable(ComtradeOfflineAnalysis
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${PROJECT_RESOURCES}
)

# 【修改点 2】：强制该目标在编译时带上开启 OpenGL 的宏
target_compile_definitions(ComtradeOfflineAnalysis PRIVATE QCUSTOMPLOT_USE_OPENGL)

# 添加包含目录，这样你在代码里 include 就不需要写长路径
target_include_directories(ComtradeOfflineAnalysis PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Config
        ${CMAKE_CURRENT_SOURCE_DIR}/ConfigWidgets
        ${CMAKE_CURRENT_SOURCE_DIR}/Database
        ${CMAKE_CURRENT_SOURCE_DIR}/Delegate
        ${CMAKE_CURRENT_SOURCE_DIR}/Dialog
        ${CMAKE_CURRENT_SOURCE_DIR}/lib
        ${CMAKE_CURRENT_SOURCE_DIR}/WebsocketManager
)

# 链接 Qt 核心和扩展库
target_link_libraries(ComtradeOfflineAnalysis PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::PrintSupport
        Qt6::Network
        Qt6::WebSockets
        Qt6::Sql
        Qt6::OpenGLWidgets
)

# 链接 lib 目录下的 FFTW3 静态库
target_link_libraries(ComtradeOfflineAnalysis PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/lib/libfftw3.a
)