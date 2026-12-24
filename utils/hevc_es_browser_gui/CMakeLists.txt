set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Preserve the historical default install location used by the NSIS packaging.
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install prefix" FORCE)

if(CMAKE_VERSION VERSION_LESS "3.7.0")
	set(CMAKE_INCLUDE_CURRENT_DIR ON)
endif()

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake)

find_package(Qt5 COMPONENTS Widgets REQUIRED)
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
endif()

# Generate version_info.h with CMake instead of verinfo/verinfo.sh.
# Written next to the sources so the quoted include in MainWindow.cpp resolves
# for both the CMake and the (untouched) qmake build.
include(HevcVersion)
hevc_generate_version_header(
	VERSION_FILE ${CMAKE_CURRENT_SOURCE_DIR}/version
	OUTPUT       ${CMAKE_CURRENT_SOURCE_DIR}/version_info.h
)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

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

target_link_libraries(${EXE_NAME} hevcparser Qt5::Widgets Qwt::Qwt ${PLATFORM_LIBS})

# Version metadata for CPack packaging.
set(CPACK_PACKAGE_VERSION "${HEVC_VERSION_STR}")

if(WIN32)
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

	set(CPACK_COMPONENT_APPLICATIONS_DESCRIPTION "Application for HEVC/H.265 coded bitstream analysis")

	set(CPACK_GENERATOR NSIS)
	set(CPACK_PACKAGE_NAME "HevcESBrowser")
	set(CPACK_PACKAGE_VENDOR "Virinext")
	set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Application for HEVC/H.265 coded bitstream analysis")
	set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}")
	set(CPACK_PACKAGE_INSTALL_DIRECTORY "Virinext\\\\${CPACK_PACKAGE_NAME}")

	set(CPACK_NSIS_MENU_LINKS ${EXE_NAME} ${CPACK_PACKAGE_NAME})
	set(CPACK_PACKAGE_EXECUTABLES ${EXE_NAME} ${CPACK_PACKAGE_NAME})
	set(CPACK_CREATE_DESKTOP_LINKS ${EXE_NAME})

	set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/../../LICENSE)

	set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
        CreateShortCut \\\"$DESKTOP\\\\${CPACK_PACKAGE_NAME}.lnk\\\" \\\"$INSTDIR\\\\${EXE_NAME}.exe\\\"
    ")
	list(APPEND CPACK_NSIS_EXTRA_INSTALL_COMMANDS "
    	ExecWait \\\"$INSTDIR\\\\redistributable\\\\Redistributable_check_and_install.bat\\\"
    ")

	set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "
        Delete \\\"$DESKTOP\\\\${CPACK_PACKAGE_NAME}.lnk\\\"
    ")

	set(CPACK_COMPONENT_APPLICATIONS_DISPLAY_NAME "Virinext HevcESBrowser")

	include(CPack)
endif()
