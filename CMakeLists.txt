cmake_minimum_required(VERSION 3.16)

project(AlphaBetaTPC VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network WebEngineCore WebEngineWidgets Svg)

find_package(ROOT REQUIRED)

if(NOT ROOT_qt6web_FOUND)
    message(FATAL_ERROR "ROOT must be built with Qt6 web support.")
endif()

file(GLOB PROJECT_SOURCES
    main.cpp
    ${PROJECT_SOURCE_DIR}/src/*.cpp
    ${PROJECT_SOURCE_DIR}/include/*.h
    ${PROJECT_SOURCE_DIR}/ui/*.ui
    ${PROJECT_SOURCE_DIR}/res/*.qrc
    )

qt_add_executable(AlphaBetaTPC
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

target_link_libraries(AlphaBetaTPC PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::WebEngineCore
    Qt6::WebEngineWidgets
    Qt6::Svg
    ${ROOT_LIBRARIES}
    ROOT::Hist
    ROOT::ROOTWebDisplay
    ROOT::ROOTQt6WebDisplay
    ROOT::Gpad
    ROOT::WebGui6
    ROOT::ROOTGpadv7
    ROOT::ROOTCanvasPainter
    # ROOT::Geom
    # ROOT::ROOTBrowserv7
    # ROOT::ROOTGeomViewer
)
target_include_directories(AlphaBetaTPC PRIVATE
    ${PROJECT_SOURCE_DIR}/ui
    ${PROJECT_SOURCE_DIR}/include
    ${ROOT_INCLUDE_DIRS}
)

if(WIN32)
    target_sources(AlphaBetaTPC PRIVATE ${PROJECT_SOURCE_DIR}/res/icon.rc)
endif()

if(WIN32)
    target_compile_definitions(AlphaBetaTPC PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

    if(MSVC)
        target_link_options(AlphaBetaTPC PRIVATE /STACK:2097152)
    elseif(MINGW)
        target_link_options(AlphaBetaTPC PRIVATE -Wl,--stack,2097152)
    endif()
endif()

add_custom_command(TARGET AlphaBetaTPC POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${PROJECT_SOURCE_DIR}/cmd"
            "$<TARGET_FILE_DIR:AlphaBetaTPC>/cmd"
    VERBATIM
)

set_target_properties(AlphaBetaTPC PROPERTIES
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS AlphaBetaTPC
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/cmd"
    DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_finalize_executable(AlphaBetaTPC)
