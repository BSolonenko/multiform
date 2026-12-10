enable_testing()
include(GoogleTest)

function(multiform_add_test name)
	multiform_add_program(test_${name} ${ARGN} PRIVATE GTest::gtest_main)
	gtest_discover_tests(test_${name})
endfunction()

function(multiform_add_compile_fail_test name source expected)
	get_property(directories GLOBAL PROPERTY MULTIFORM_INCLUDE_DIRECTORIES)
	list(JOIN directories "|" directories)
	add_test(
		NAME ${name}
		COMMAND ${CMAKE_COMMAND}
			-DCOMPILER=${CMAKE_CXX_COMPILER}
			-DINCLUDE_DIRECTORIES=${directories}
			-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/${source}
			-DEXPECTED=${expected}
			-P ${PROJECT_SOURCE_DIR}/cmake/multiform_compile_fail.cmake
	)
endfunction()

function(multiform_add_compile_fail_tests name directory)
	list(LENGTH ARGN count)
	math(EXPR remainder "${count} % 2")
	if(NOT remainder EQUAL 0)
		message(FATAL_ERROR "multiform_add_compile_fail_tests(${name}): every case needs a file and the text of the expected error")
	endif()

	set(listed "")
	while(ARGN)
		list(POP_FRONT ARGN case expected)
		list(APPEND listed ${case})
		if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${directory}/${case}.cpp)
			message(FATAL_ERROR "multiform_add_compile_fail_tests(${name}): there is no file ${directory}/${case}.cpp")
		endif()
		string(REPLACE "/" "." test_name ${case})
		multiform_add_compile_fail_test(compile_fail.${name}.${test_name} ${directory}/${case}.cpp "${expected}")
	endwhile()

	file(GLOB_RECURSE found RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/${directory} CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${directory}/*.cpp)
	foreach(file IN LISTS found)
		string(REGEX REPLACE "\\.cpp$" "" case ${file})
		if(NOT case IN_LIST listed AND NOT case MATCHES "^harness/")
			message(FATAL_ERROR "multiform_add_compile_fail_tests(${name}): ${directory}/${file} is not listed, so it would never be checked")
		endif()
	endforeach()
endfunction()
