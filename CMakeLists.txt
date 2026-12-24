cmake_minimum_required(VERSION 3.16)

project(hevcesbrowser LANGUAGES CXX)

option(USE_STATIC_BOOST "Use static Boost libraries" OFF)
option(WITH_GUI "Compile GUI application" OFF)
option(WITH_CONSOLE "Compile console application" ON)
option(WITH_TESTS "Compile unit tests" ON)

set(Boost_USE_STATIC_LIBS ${USE_STATIC_BOOST})
set(Boost_USE_STATIC_RUNTIME OFF)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The legacy qmake project (utils/hevc_es_browser_gui/*.pro) links against
# hevcparser from <source>/build (QMAKE_LIBDIR += ../../build, LIBS += -lhevcparser).
# Keep emitting the library there so the untouched qmake GUI build continues to
# work in parallel with this CMake build. Executables go to the binary dir.
set(HEVC_LEGACY_OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build)
if(NOT IS_DIRECTORY ${HEVC_LEGACY_OUTPUT_DIR})
	file(MAKE_DIRECTORY ${HEVC_LEGACY_OUTPUT_DIR})
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${HEVC_LEGACY_OUTPUT_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${HEVC_LEGACY_OUTPUT_DIR})

if(MINGW)
	# Workaround for https://github.com/g-truc/glm/issues/300
	add_definitions(-D__NO_INLINE__)
endif()

if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")
endif()

include(CTest)

add_subdirectory(hevcparser)
add_subdirectory(utils)
