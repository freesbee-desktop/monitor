cmake_minimum_required(VERSION 3.21)
project(freesbee-monitor VERSION 0.45.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

# ---------------------------------------------------------------- Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- Core sampler library
set(MONITOR_SAMPLER_SOURCES
    src/monitor_types.h
    src/monitor_format.h
    src/monitor_format.cpp
    src/sampler/system_sampler.h
    src/sampler/demo_sampler.h
    src/sampler/demo_sampler.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    list(APPEND MONITOR_SAMPLER_SOURCES
        src/sampler/freebsd_sampler.h
        src/sampler/freebsd_sampler.cpp
    )
    find_library(JAIL_LIBRARY jail)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND MONITOR_SAMPLER_SOURCES
        src/sampler/linux_sampler.h
        src/sampler/linux_sampler.cpp
    )
endif()

add_library(monitor_core STATIC ${MONITOR_SAMPLER_SOURCES})
target_include_directories(monitor_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(monitor_core PUBLIC
    Qt6::Core
    $<$<BOOL:${JAIL_LIBRARY}>:${JAIL_LIBRARY}>
)

if(BUILD_TESTING)
    add_executable(test_monitor tests/test_monitor.cpp)
    target_link_libraries(test_monitor PRIVATE monitor_core)
    add_test(NAME monitor_core COMMAND test_monitor)
endif()

# ---------------------------------------------------------------- FreesbeeUI
# An installed Freesbee first (its port installs FreesbeeUI's package, so a
# port of this app downloads nothing while building); without one, fetch
# freesbee and build FreesbeeUI into this app.
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    find_package(FreesbeeUI 0.45 QUIET)
endif()
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git"
        CACHE STRING "Freesbee git repository")
    set(FREESBEE_GIT_TAG "v0.45.0"
        CACHE STRING "Freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

# ---------------------------------------------------------------- Application
qt_add_executable(freesbee-monitor
    src/main.cpp
    src/monitor_controller.h
    src/monitor_controller.cpp
    src/sparkline_item.h
    src/sparkline_item.cpp
)

set(MONITOR_QML_FILES
    qml/Main.qml
    qml/MonitorView.qml
    qml/ResourcesView.qml
    qml/ProcessesView.qml
    qml/FileSystemsView.qml
    qml/AboutDialog.qml
)
foreach(_qml IN LISTS MONITOR_QML_FILES)
    get_filename_component(_qml_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

# The QML modules this app's QML imports: the targets when FreesbeeUI is
# built here, the installed modules (by URI) otherwise.
if(TARGET FreesbeeUI)
    set(_freesbee_qml_dependencies TARGET FreesbeeUI TARGET Mahina)
else()
    set(_freesbee_qml_dependencies Freesbee.UI Mahina)
endif()
qt_add_qml_module(freesbee-monitor
    URI Freesbee.Monitor
    VERSION 1.0
    DEPENDENCIES ${_freesbee_qml_dependencies}
    QML_FILES ${MONITOR_QML_FILES}
    RESOURCES
        assets/icons/freesbee-monitor.svg
)

target_include_directories(freesbee-monitor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(freesbee-monitor PRIVATE
    MONITOR_VERSION="${PROJECT_VERSION}"
    MONITOR_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    MONITOR_INSTALL_TRANSLATIONS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee-monitor/translations"
)

target_link_libraries(freesbee-monitor PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    FreesbeeUI::FreesbeeUI
    monitor_core
)

add_subdirectory(translations)

# ---------------------------------------------------------------- Install
install(TARGETS freesbee-monitor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-monitor.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icons/freesbee-monitor.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/help/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
