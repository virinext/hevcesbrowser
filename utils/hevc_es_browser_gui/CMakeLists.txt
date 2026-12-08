set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install prefix" FORCE)

if(CMAKE_VERSION VERSION_LESS "3.7.0")
    set(CMAKE_INCLUDE_CURRENT_DIR ON)
endif()

set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake ${CMAKE_MODULE_PATH})

find_package(Qt5 COMPONENTS Widgets Network concurrent REQUIRED)
find_package(Qwt REQUIRED)

include_directories(
	${CMAKE_CURRENT_SOURCE_DIR}/../../hevcparser/include/ 
	${CMAKE_CURRENT_SOURCE_DIR}/../common/ 
	${CMAKE_CURRENT_SOURCE_DIR}/../../external/QHexView/include/
)

if(MSVC)
    add_compile_options(/permissive-) ## to fix 'OR' in QHexView
endif()

if(WIN32)
    set(PLATFORM_LIBS "legacy_stdio_definitions")
else()
endif()

find_package(Boost REQUIRED COMPONENTS system date_time regex)
find_package(OpenSSL)

set(SOURCES
	main.cpp
	CommonInfoViewer.cpp
	MainWindow.cpp
	CentralWidget.cpp
	SyntaxViewer.cpp
	WarningsViewer.cpp
	StreamInfoViewer.cpp
	HDRInfoViewer.cpp
	ProfileConformanceAnalyzer.cpp
	../common/ConvToString.cpp
	../../external/QHexView/src/QHexView.cpp
)

set(HEADERS
	CommonInfoViewer.h
	MainWindow.h
	CentralWidget.h
	SyntaxViewer.h
	WarningsViewer.h
	StreamInfoViewer.h
	HDRInfoViewer.h
	ProfileConformanceAnalyzer.h
	../common/ConvToString.h
	../../external/QHexView/include/QHexView.h
)

set(EXE_NAME "hevcesbrowser")

set(WIN32_GUI_FLAG "")
if(WIN32)
	set(WIN32_GUI_FLAG "WIN32")
endif()

add_executable(${EXE_NAME} ${WIN32_GUI_FLAG}
	${SOURCES}
	${HEADERS}
)

if(WIN32)
	target_link_options(${EXE_NAME} PRIVATE /ENTRY:mainCRTStartup)
endif()



target_link_libraries(${EXE_NAME} hevcparser Qt5::Widgets Qt5::Concurrent Qwt::Qwt ${PLATFORM_LIBS})

if(Boost_FOUND)
    target_include_directories(${EXE_NAME} PUBLIC ${Boost_INCLUDE_DIRS})
    target_link_libraries(${EXE_NAME} ${Boost_LIBRARIES})
endif()

if (WIN32)
    install(
      TARGETS ${EXE_NAME}
      RUNTIME
      DESTINATION .
      COMPONENT applications
    )

    install(
      DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/install_files/win/
      DESTINATION .
      COMPONENT applications
    )

    set (CPACK_COMPONENT_APPLICATIONS_DESCRIPTION "Application for HEVC/H.265 coded bitstream analysis")

    set (CPACK_GENERATOR NSIS)
    set (CPACK_PACKAGE_NAME "HevcESBrowser")
    set (CPACK_PACKAGE_VENDOR "Virinext")
    set (CPACK_PACKAGE_DESCRIPTION_SUMMARY "Application for HEVC/H.265 coded bitstream analysis")
    set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}")
#    set (CPACK_PACKAGE_VERSION ${VERSION_MAJOR}.${VERSION_MINOR}.${REVISION}.${REVISION_HASH})
#    set (CPACK_PACKAGE_VERSION_MAJOR ${VERSION_MAJOR})
#    set (CPACK_PACKAGE_VERSION_MINOR ${VERSION_MINOR})
#    set (CPACK_PACKAGE_VERSION_PATCH ${REVISION_HASH})
    set (CPACK_PACKAGE_INSTALL_DIRECTORY "Virinext\\\\${CPACK_PACKAGE_NAME}")

    set (CPACK_NSIS_MENU_LINKS ${EXE_NAME} ${CPACK_PACKAGE_NAME})
    set (CPACK_PACKAGE_EXECUTABLES ${EXE_NAME} ${CPACK_PACKAGE_NAME})
    set (CPACK_CREATE_DESKTOP_LINKS ${EXE_NAME})

    SET(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/../../LICENSE)	

    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
        CreateShortCut \\\"$DESKTOP\\\\${CPACK_PACKAGE_NAME}.lnk\\\" \\\"$INSTDIR\\\\${EXE_NAME}.exe\\\"
    ")
    list(APPEND CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
    	ExecWait \\\"$INSTDIR\\\\redistributable\\\\Redistributable_check_and_install.bat\\\"
    ")

    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
        Delete \\\"$DESKTOP\\\\${CPACK_PACKAGE_NAME}.lnk\\\"
    ")

    # Define components and their display names
    set (CPACK_COMPONENT_APPLICATIONS_DISPLAY_NAME "Virinext HevcESBrowser")

endif()

include(CPack)
