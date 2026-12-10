cmake_minimum_required(VERSION 3.28)
project(multiform VERSION 0.1.0 LANGUAGES CXX)

option(MULTIFORM_BUILD_TESTS "Build multiform tests" ${PROJECT_IS_TOP_LEVEL})
option(MULTIFORM_BUILD_DEMO "Build multiform demo programs" ${PROJECT_IS_TOP_LEVEL})
option(MULTIFORM_STRICT_ATTRIBUTES "Make an ignored attribute, such as [[mf::property]] written without the equals sign, a compile error for every target that uses multiform" ON)

if(PROJECT_IS_TOP_LEVEL)
	set(CMAKE_CXX_EXTENSIONS OFF)
	set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
	set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

include(cmake/multiform_requirements.cmake)
multiform_require_reflection()

include(cmake/multiform_helpers.cmake)

add_subdirectory(third_party)

if(MULTIFORM_BUILD_TESTS)
	include(cmake/multiform_tests.cmake)
endif()

if(MULTIFORM_BUILD_DEMO)
	include(cmake/multiform_demo.cmake)
endif()

add_subdirectory(src/core)

multiform_add_library(multiform
	PUBLIC multiform::core
)
