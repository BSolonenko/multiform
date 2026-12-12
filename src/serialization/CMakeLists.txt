multiform_add_library(serialization
	PUBLIC multiform::core
	TESTS
		tests/test_value.cpp
		tests/test_write.cpp
		tests/test_read.cpp
		tests/test_collections.cpp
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
		write/enum_with_equal_values "has the same value as the enumerator 'success', so enums::to_string cannot tell which name to return"
		write/nothing_selected "'record': no property is selected, so nothing would be written"
		write/type_without_properties "'record': no property is selected, so nothing would be written"
		write/not_a_class "'int': only a class has properties"
		read/constant_field "'record::id': a const field cannot be read into"
		read/string_view_field "'record::name': a std::string_view does not own its text, so there is nothing to read into"
		read/character_field "'record::letter': a character is either a text or a small number, and serialization does not guess"
		read/long_double_field "'record::ratio': a long double does not fit the real number of serialization::value without a loss"
		read/pointer_field "'record::next': serialization cannot read the type 'record*' yet"
		read/object_without_properties_inside "'record::place': serialization cannot read the type 'point' yet"
		read/nothing_selected_inside "'point': no property is selected, so nothing would be read"
		read/constant_field_inside "'point::x': a const field cannot be read into"
		read/nothing_selected "'record': no property is selected, so nothing would be read"
		read/not_a_class "'int': from_value creates an object of a class"
		read/constant_type "from_value creates an object of a class, written without const or volatile"
		read/no_default_constructor "'record': from_value creates the object before it reads into it, so the type needs a default constructor"
		read/update_of_constant_object "'const record': update_from_value changes an object of a class, and a constant object cannot be changed"
		read/update_of_temporary "cannot bind non-const lvalue reference"
		read/update_without_copy "'record': update_from_value reads into a copy first, so that an error leaves the object as it was"
		read/two_answers_in_one_group "'record::level': the groups of the property disagree on whether it is required"
		write/filter_instead_of_group "no matching function for call to 'to_value"
		write/filter_as_group "no matching function for call to 'to_value<multiform::only_t<multiform::config_t> >"
		write/group_with_data "no matching function for call to 'to_value<version_t>"
		read/filter_instead_of_group "no matching function for call to 'from_value<record>"
		read/filter_as_group "no matching function for call to 'from_value<record, multiform::all_t>"
		read/update_with_filter "no matching function for call to 'update_from_value"
		write/unordered_set_field "'record::ids': the order of the elements of an unordered container is not a part of its value"
		write/unordered_map_inside "'record::groups': the order of the elements of an unordered container is not a part of its value"
		write/priority_queue_field "'record::tasks': a std::priority_queue keeps its elements in an order that depends on how they were added"
		write/characters_in_collection "'record::letters': a character is either a text or a small number, and serialization does not guess"
		write/pointer_in_map "'record::links': serialization cannot write the type 'int*' yet"
		write/object_without_properties_in_collection "'record::points': serialization cannot write the type 'point' yet"
		write/nothing_selected_in_collection "'point': no property is selected, so nothing would be written"
		read/unordered_set_field "'record::ids': the order of the elements of an unordered container is not a part of its value"
		read/unordered_map_inside "'record::groups': the order of the elements of an unordered container is not a part of its value"
		read/priority_queue_field "'record::tasks': a std::priority_queue keeps its elements in an order that depends on how they were added"
		read/characters_in_collection "'record::letters': a character is either a text or a small number, and serialization does not guess"
		read/string_view_in_collection "'record::names': a std::string_view does not own its text"
		read/constant_in_tuple "'record::pair': the type of the property holds 'const int', which cannot be read into"
		read/nothing_selected_in_collection "'point': no property is selected, so nothing would be read"
		read/element_without_default_constructor "'point': serialization creates the object before it reads into it, so the type needs a default constructor"
		read/update_with_throwing_move "'record::ids': update_from_value moves the property into the object after everything is read, and this step must not fail"
		value/from_character "a character is either a text or a small number, and serialization does not guess"
		value/from_long_double "a long double does not fit the real number of serialization::value without a loss"
		value/text_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/array_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/record_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/entries_of_temporary "this would be a view into a temporary value, which is gone at the end of the expression"
		value/from_pointer_to_text "no matching function for call to 'multiform::serialization::value::value(const char*&)'"
	)
endif()
