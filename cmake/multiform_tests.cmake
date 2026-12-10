enable_testing()
include(GoogleTest)

function(multiform_add_test name)
	multiform_add_program(test_${name} ${ARGN} PRIVATE GTest::gtest_main)
	gtest_discover_tests(test_${name})
endfunction()
