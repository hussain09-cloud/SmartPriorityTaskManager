cmake_minimum_required(VERSION 3.16)

project(SmartPriorityTaskManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Support Qt 6 (primary) with a clean fallback check for Qt 5 if needed.
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(CORE_SOURCES
    src/Task.h
    src/Task.cpp
    src/PriorityEngine.h
    src/PriorityEngine.cpp
    src/TaskManager.h
    src/TaskManager.cpp
)

add_library(sptm_core STATIC ${CORE_SOURCES})
target_include_directories(sptm_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(sptm_core PUBLIC Qt6::Core)

if(MSVC)
    target_compile_options(sptm_core PUBLIC /W4)
else()
    target_compile_options(sptm_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

set(APP_SOURCES
    src/main.cpp
    src/Theme.h
    src/Theme.cpp
    src/TaskTableModel.h
    src/TaskTableModel.cpp
    src/TaskDelegates.h
    src/TaskDelegates.cpp
    src/StatsChartWidget.h
    src/StatsChartWidget.cpp
    src/TaskDialog.h
    src/TaskDialog.cpp
    src/AlgorithmInspectorDialog.h
    src/AlgorithmInspectorDialog.cpp
    src/FocusTimerWidget.h
    src/FocusTimerWidget.cpp
    src/UrgencyBoardWidgets.h
    src/UrgencyBoardWidgets.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    resources/resources.qrc
)

if(WIN32)
    list(APPEND APP_SOURCES resources/app_icon.rc)
endif()

add_executable(SmartPriorityTaskManager ${APP_SOURCES})
target_link_libraries(SmartPriorityTaskManager PRIVATE sptm_core Qt6::Gui Qt6::Widgets)

set_target_properties(SmartPriorityTaskManager PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Smart Priority Task Manager"
    MACOSX_BUNDLE_GUI_IDENTIFIER "edu.se.smartprioritytaskmanager"
)

# Unit Tests
enable_testing()
add_executable(test_core tests/test_core.cpp)
target_link_libraries(test_core PRIVATE sptm_core Qt6::Core)
add_test(NAME CoreUnitTests COMMAND test_core)
