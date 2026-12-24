set(SOURCES
	src/main.cpp
	src/HEVCInfoWriter.cpp
	src/HEVCInfoAltWriter.cpp
	../common/ConvToString.cpp
)

find_package(Boost COMPONENTS program_options REQUIRED)

add_executable(hevcesbrowser_console ${SOURCES})

target_include_directories(hevcesbrowser_console PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/../common/
)

target_link_libraries(hevcesbrowser_console
	hevcparser
	${Boost_LIBRARIES}
)

if(Boost_INCLUDE_DIRS)
	target_include_directories(hevcesbrowser_console PRIVATE ${Boost_INCLUDE_DIRS})
endif()
