add_subdirectory(hevc_es_browser_console)
add_subdirectory(video_es_browser_console)

# Find Qt5 for GUI application
find_package(Qt5 COMPONENTS Core Widgets QUIET)
if(Qt5_FOUND)
    message(STATUS "Qt5 found, building GUI application")
    add_subdirectory(hevc_es_browser_gui)
else()
    message(STATUS "Qt5 not found, skipping GUI application")
endif()