string(REPLACE "|" ";" directories "${INCLUDE_DIRECTORIES}")
set(includes "")
foreach(directory IN LISTS directories)
	list(APPEND includes -I ${directory})
endforeach()

execute_process(
	COMMAND ${COMPILER} -std=c++26 -freflection -Werror=attributes -fsyntax-only ${includes} ${SOURCE}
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
