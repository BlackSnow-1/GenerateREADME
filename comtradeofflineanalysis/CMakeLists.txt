cmake_minimum_required(VERSION 3.16)
project(comtradeofflineanalysis VERSION 1.0.0.0 LANGUAGES C CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Set up AUTOMOC and some sensible defaults for runtime execution
# When using Qt 6.3, you can replace the code block below with
# qt_standard_project_setup()
set(CMAKE_AUTOMOC ON)
include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS Gui Network PrintSupport Sql WebSockets Widgets)


add_subdirectory(ComtradeOfflineAnalysis)
