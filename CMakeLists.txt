cmake_minimum_required(VERSION 3.5)

project(AlphaBetaTPC VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (WIN32)
    if (MSVC)
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /STACK:2097152")
    endif()
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-stack_size,2097152")
    endif()
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

#set(CMAKE_PREFIX_PATH ${CMAKE_PREFIX_PATH} ${PROJECT_SOURCE_DIR}/Dependencies/root/cmake)
find_package(ROOT REQUIRED)

if(ROOT_qt6web_FOUND)
    find_package(Qt6 COMPONENTS Core WebEngineCore WebEngineWidgets Svg CONFIG)
    set(qt_libs Qt6::Core Qt6::Widgets Qt6::WebEngineCore Qt6::WebEngineWidgets Qt6::Svg)
    set(root_qtlib ROOT::ROOTQt6WebDisplay)
elseif(ROOT_qt5web_FOUND)
    find_package(Qt5 COMPONENTS Widgets REQUIRED WebEngine WebEngineWidgets)
    set(qt_libs Qt5::Core Qt5::Widgets Qt5::WebEngine Qt5::WebEngineWidgets)
    set(root_qtlib ROOT::ROOTQt5WebDisplay)
else()
    error("No matching withqt parameter found, check if qt5web or qt6web components are there")
endif()

include(${ROOT_USE_FILE})

file(GLOB PROJECT_SOURCES
    main.cpp
    ${PROJECT_SOURCE_DIR}/src/*.cpp
    ${PROJECT_SOURCE_DIR}/include/*.h
    ${PROJECT_SOURCE_DIR}/ui/*.ui
    ${PROJECT_SOURCE_DIR}/res/*.rc
    ${PROJECT_SOURCE_DIR}/res/*.qrc
    )

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(AlphaBetaTPC
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
    # Define target properties for Android with Qt 6 as:
    #    set_property(TARGET AlphaBetaTPC APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
    #                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
    # For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(AlphaBetaTPC SHARED
            ${PROJECT_SOURCES}
        )
        # Define properties for Android with Qt 5 after find_package() calls as:
        #    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(AlphaBetaTPC
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(AlphaBetaTPC PRIVATE ${qt_libs} ${ROOT_LIBRARIES} ROOT::ROOTWebDisplay ${root_qtlib} ROOT::Gpad ROOT::WebGui6 ROOT::ROOTGpadv7 ROOT::ROOTCanvasPainter ROOT::Geom ROOT::ROOTBrowserv7 ROOT::ROOTGeomViewer ROOT::TMVA ROOT::TMVAGui)
target_include_directories( AlphaBetaTPC PRIVATE
                            #${CMAKE_BINARY_DIR}/QWDataProcessing_autogen/ui
                            ${PROJECT_SOURCE_DIR}/ui
                            ${PROJECT_SOURCE_DIR}/include
                            #${ROOT_INCLUDE_DIRS}
                            )

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.AlphaBetaTPC)
endif()
set_target_properties(AlphaBetaTPC PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS AlphaBetaTPC
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(AlphaBetaTPC)
endif()

#file(GLOB CMD_FILES ${PROJECT_SOURCE_DIR}/cmd/*.dat)
#make_directory(${PROJECT_BINARY_DIR}/Release/cmd)
#file(COPY ${CMD_FILES} DESTINATION ${PROJECT_BINARY_DIR}/Release/cmd)
