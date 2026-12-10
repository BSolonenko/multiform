execute_process(
	COMMAND ${COMPILER} -std=c++26 -freflection -Werror=attributes -fsyntax-only -I ${INCLUDE_DIR} ${SOURCE}
	RESULT_VARIABLE result
	OUTPUT_QUIET
	ERROR_VARIABLE output
)

if(result EQUAL 0)
	message(FATAL_ERROR "${SOURCE} compiles, but it must be rejected with: ${EXPECTED}")
endif()

string(FIND "${output}" "${EXPECTED}" position)
if(position EQUAL -1)
	message(FATAL_ERROR "${SOURCE} is rejected, but not with: ${EXPECTED}\n${output}")
endif()
