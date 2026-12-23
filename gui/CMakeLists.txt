cmake_minimum_required(VERSION 3.21)
project(SentinelGridGUI VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(GUI_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/UiCommon.cpp
    src/GraphLayout.cpp
    src/TraceCollector.cpp
    src/widgets/StatusBadge.cpp
    src/widgets/KpiCard.cpp
    src/widgets/IncidentCard.cpp
    src/widgets/BarChart.cpp
    src/widgets/TopologyMap.cpp
    src/widgets/TraceCanvas.cpp
    src/pages/DashboardPage.cpp
    src/pages/TopologyPage.cpp
    src/pages/EventsPage.cpp
    src/pages/DetectionPage.cpp
    src/pages/AlertsPage.cpp
    src/pages/InvestigationPage.cpp
    src/pages/AnalyticsPage.cpp
    src/pages/DisplaysPage.cpp
    src/pages/SystemPage.cpp
)

add_executable(SentinelGrid
    ${GUI_SOURCES}
    "${CORE_DIR}/trace.cpp"
    "${CORE_DIR}/structures.cpp"
    "${CORE_DIR}/monitor.cpp"
    resources.qrc
)

target_include_directories(SentinelGrid PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/widgets"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/pages"
    "${CORE_DIR}"
)

target_link_libraries(SentinelGrid PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)

if(WIN32)
    set_target_properties(SentinelGrid PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Copy the executable to the project root's gui/ output folder on Windows builds.
set_target_properties(SentinelGrid PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
)
