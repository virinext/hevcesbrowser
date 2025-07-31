FIND_PACKAGE(Boost)

include_directories(
	include/
	${Boost_INCLUDE_DIR}
)

set(SOURCES
	src/H264Parser.cpp
	src/H264.cpp
	src/H264ParserImpl.cpp
	src/BitstreamReader.cpp
	src/H264Utils.cpp
)

add_library(h264parser ${SOURCES})

find_package(Boost COMPONENTS system unit_test_framework filesystem REQUIRED)

set(TEST_SOURCES
  tests/main.cpp
  tests/Params.cpp
  tests/Parsing.cpp
)

if(UNIX)
	ADD_DEFINITIONS(-DBOOST_TEST_DYN_LINK)
endif()

add_executable(h264parser_test ${TEST_SOURCES})
target_link_libraries(h264parser_test h264parser ${Boost_LIBRARIES})
add_dependencies(h264parser_test h264parser)

add_test(h264parser_test ${BUILD_DIR}/h264parser_test)
enable_testing()