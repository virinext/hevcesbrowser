project(videoesbrowser_console)

set(SOURCES
	src/main.cpp
	src/VideoInfoWriter.cpp
	src/H264InfoWriter.cpp
	../hevc_es_browser_console/src/HEVCInfoWriter.cpp
	../common/ConvToString.cpp
)

find_package(Boost COMPONENTS program_options system REQUIRED)

include_directories(
	${Boost_INCLUDE_DIRS}
	${CMAKE_CURRENT_SOURCE_DIR}/../../hevcparser/include/
	${CMAKE_CURRENT_SOURCE_DIR}/../../h264parser/include/
	${CMAKE_CURRENT_SOURCE_DIR}/../common/
	${CMAKE_CURRENT_SOURCE_DIR}/../hevc_es_browser_console/src/
)

set(LIBS
	hevcparser
	h264parser
	${Boost_LIBRARIES}
)

add_executable(videoesbrowser_console ${SOURCES})
target_link_libraries(videoesbrowser_console ${LIBS})
add_dependencies(videoesbrowser_console hevcparser h264parser)