set(SOURCES
	src/HevcParser.cpp
	src/Hevc.cpp
	src/HevcParserImpl.cpp
	src/BitstreamReader.cpp
	src/HevcUtils.cpp
)

add_library(hevcparser ${SOURCES})

target_include_directories(hevcparser
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WITH_TESTS AND BUILD_TESTING)
	find_package(Boost COMPONENTS unit_test_framework REQUIRED)

	set(TEST_SOURCES
		tests/main.cpp
		tests/Params.cpp
		tests/Parsing.cpp
	)

	add_executable(hevcparser_test ${TEST_SOURCES})
	target_link_libraries(hevcparser_test hevcparser ${Boost_LIBRARIES})
	target_include_directories(hevcparser_test PRIVATE ${Boost_INCLUDE_DIRS})

	# BOOST_TEST_DYN_LINK is required whenever Boost.Test is linked as a shared
	# library (it tells Boost.Test that main() comes from the library). Applies
	# to Linux (shared libboost-test) and to Windows with a dynamic triplet
	# (e.g. vcpkg x64-windows), and must be omitted for static Boost.
	if(NOT Boost_USE_STATIC_LIBS)
		target_compile_definitions(hevcparser_test PRIVATE BOOST_TEST_DYN_LINK)
	endif()

	add_test(NAME hevcparser_test COMMAND hevcparser_test)
endif()
