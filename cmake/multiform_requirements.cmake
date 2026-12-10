include(CheckCXXSourceCompiles)

function(multiform_require_reflection)
	unset(MULTIFORM_HAS_REFLECTION CACHE)
	set(CMAKE_REQUIRED_QUIET ON)
	set(CMAKE_CXX_STANDARD 26)
	set(CMAKE_CXX_STANDARD_REQUIRED ON)
	if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
		set(CMAKE_REQUIRED_FLAGS "-freflection")
	endif()
	check_cxx_source_compiles("
		#include <meta>
		struct probe { int value; };
		static_assert(std::meta::nonstatic_data_members_of(^^probe, std::meta::access_context::unchecked()).size() == 1);
		int main() { return 0; }
	" MULTIFORM_HAS_REFLECTION)
	if(NOT MULTIFORM_HAS_REFLECTION)
		message(FATAL_ERROR
			"multiform needs C++26 static reflection (the <meta> header and the ^^ operator).\n"
			"This compiler cannot build it: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} (${CMAKE_CXX_COMPILER}).\n"
			"Use GCC 16 or newer; multiform passes -std=c++26 -freflection itself."
		)
	endif()
endfunction()
