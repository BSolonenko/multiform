multiform_add_library(serialization
	PUBLIC multiform::core
	TESTS
		tests/test_value.cpp
		tests/test_write.cpp
	DEMO demo/demo_serialization.cpp
)

if(MULTIFORM_BUILD_TESTS)
	multiform_add_compile_fail_tests(serialization tests/compile_fail
		write/character_field "'record::letter': a character is either a text or a small number, and serialization does not guess"
		write/wide_character_field "'record::letter': a character is either a text or a small number, and serialization does not guess"
		write/long_double_field "'record::ratio': a long double does not fit the real number of serialization::value without a loss"
		write/pointer_field "'record::next': serialization cannot write the type 'record*' yet"
		write/c_string_field "'record::name': serialization cannot write the type 'const char*' yet"
		write/object_without_properties_inside "'record::place': serialization cannot write the type 'point' yet"
		write/nothing_selected_inside "'point': no property is selected, so nothing would be written"
		write/unsupported_field_inside "'point::letter': a character is either a text or a small number, and serialization does not guess"
		write/pointer_to_object_inside "'record::place': serialization cannot write the type 'point*' yet"
		write/optional_field "'record::place': serialization cannot write the type 'std::optional<int>' yet"
		write/container_field "'record::numbers': serialization cannot write the type 'std::vector<int>' yet"
		write/enum_with_equal_values "has the same value as the enumerator 'success', so enums::to_string cannot tell which name to return"
		write/nothing_selected "'record': no property is selected, so nothing would be written"
		write/type_without_properties "'record': no property is selected, so nothing would be written"
		write/not_a_class "'int': only a class has properties"
		write/group_instead_of_filter "a property filter derives from mf::property_filter"
		value/from_character "a character is either a text or a small number, and serialization does not guess"
		value/from_long_double "a long double does not fit the real number of serialization::value without a loss"
		value/text_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/array_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/record_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/entries_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/from_pointer_to_text "no matching function for call to 'multiform::serialization::value::value(const char*&)'"
	)
endif()
