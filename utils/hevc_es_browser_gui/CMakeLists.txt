project(hevcesbrowser)

find_package(Qt5 REQUIRED COMPONENTS Core Widgets)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(SOURCES
    main.cpp
    MainWindow.cpp
    CentralWidget.cpp
    CommonInfoViewer.cpp
    SyntaxViewer.cpp
    WarningsViewer.cpp
    StreamInfoViewer.cpp
    HDRInfoViewer.cpp
    ProfileConformanceAnalyzer.cpp
    VideoParser.cpp
    UnifiedCommonInfoViewer.cpp
    UnifiedWarningsViewer.cpp
    ../common/ConvToString.cpp
    ../../external/QHexView/src/QHexView.cpp
)

set(HEADERS
    MainWindow.h
    CentralWidget.h
    CommonInfoViewer.h
    SyntaxViewer.h
    WarningsViewer.h
    StreamInfoViewer.h
    HDRInfoViewer.h
    ProfileConformanceAnalyzer.h
    VideoParser.h
    UnifiedCommonInfoViewer.h
    UnifiedWarningsViewer.h
    types.h
    ../common/ConvToString.h
    ../../external/QHexView/include/QHexView.h
)

# Generate version info
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/version_info.h
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/verinfo/verinfo.sh ${CMAKE_CURRENT_SOURCE_DIR}/version ${CMAKE_CURRENT_SOURCE_DIR}/version_info.h
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/version
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating version info"
)

add_custom_target(version_info_target DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/version_info.h)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../hevcparser/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../h264parser/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../common
    ${CMAKE_CURRENT_SOURCE_DIR}/../../external/QHexView/include
)

add_executable(hevcesbrowser WIN32 ${SOURCES} ${HEADERS})
add_dependencies(hevcesbrowser version_info_target)

target_link_libraries(hevcesbrowser
    Qt5::Core
    Qt5::Widgets
    hevcparser
    h264parser
)

add_dependencies(hevcesbrowser hevcparser h264parser)