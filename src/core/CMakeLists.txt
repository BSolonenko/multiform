multiform_add_library(core
	TESTS
		tests/test_annotations.cpp
		tests/test_naming.cpp
		tests/test_properties.cpp
		tests/test_enums.cpp
		tests/test_type_info.cpp
		tests/test_core.cpp
	DEMO demo/demo_core.cpp
)

if(MULTIFORM_BUILD_TESTS)
	multiform_add_compile_fail_tests(core tests/compile_fail
		visitor/takes_by_value "the visitor takes the property 'point::x' by value, so a change made by the visitor would be lost"
		visitor/generic_takes_by_value "the visitor takes the property 'point::x' by value, so a change made by the visitor would be lost"
		visitor/info_visitor_takes_by_value "the visitor takes the property 'point::x' by value, so a change made by the visitor would be lost"
		visitor/converts_value "cannot tell how the visitor takes the property 'point::ratio' of the type double"
		visitor/overloaded_conversion "cannot tell how the visitor takes the property 'point::ratio' of the type double"
		visitor/further_parameters "cannot tell how the visitor takes the property 'point::x' of the type int"
		visitor/reference_wrapper "cannot tell how the visitor takes the property 'point::x' of the type int"
		visitor/returns_value "the visitor returns bool for the property 'point::x', and the result would be ignored"
		visitor/info_visitor_returns_value "the visitor returns int for the property 'point::x', and the result would be ignored"
		visitor/cannot_be_called "the visitor cannot be called with (std::string_view, double&) for the property 'point::ratio'"
		visitor/changes_a_temporary "assignment of read-only reference"
		visitor/changes_a_constant "assignment of read-only reference"
		properties/type_without_properties "'plain' has no properties, so nothing would be visited"
		properties/wrapper_instead_of_object "'std::optional<point>' has no properties, so nothing would be visited"
		properties/not_a_class "'int': only a class has properties"
		properties/only_declared "the class is only declared here"
		properties/private_field_under_properties "'account::password': mf::properties covers public fields only and this field is not public"
		properties/duplicate_names "the property name 'size' is already used by 'box::size'"
		properties/duplicate_name_in_base "the property name 'id' is already used by 'entity::id'"
		properties/bit_field "'flags::ready': a bit-field cannot be a property yet"
		properties/base_reached_twice "its class is a base more than once, so the property is ambiguous"
		properties/member_of_anonymous_union "a member of an anonymous union or struct cannot be a property yet"
		properties/property_info_of_plain_member "mf::property_info describes a property"
		properties/group_used_as_filter "a property group is not a filter"
		properties/filter_with_data "a filter must be an empty type"
		properties/filter_without_accepts "a property filter derives from mf::property_filter and has 'static consteval bool accepts(std::meta::info)'"
		properties/group_with_data_in_only "mf::only selects by the type of the group and ignores its value, so a group cannot have data of its own"
		properties/selecting_by_presence "mf::only and mf::except select by the type of the group and not by whether a property is required"
		properties/excluding_by_presence "mf::only and mf::except select by the type of the group and not by whether a property is required"
		properties/group_of_two_groups_in_only "a group derives from one group: a group with two would have two answers to whether its property is required"
		annotations/group_of_two_groups "'point::x': a group derives from one group: a group with two would have two answers to whether its property is required"
		annotations/presence_alone "'point::x': mf::required and mf::optional are not annotations and would be ignored"
		annotations/group_hides_presence "'point::x': the group declares a member 'needed' of its own, which hides the one that says whether a property is required"
		annotations/group_hides_presence_with_a_field "'point::x': the group declares a member 'needed' of its own, which hides the one that says whether a property is required"
		annotations/presence_out_of_range "'point::x': the group holds a value that is neither mf::presence::required nor mf::presence::optional"
		properties/groups_disagree_on_presence "'point::x': the groups of the property disagree on whether it is required"
		properties/presence_in_another_group "'point::x': the property is not in the group 'multiform::config_t'"
		annotations/missing_equals "'mf::property' scoped attribute directive ignored"
		annotations/rename_twice "'point::x': mf::rename is given twice"
		annotations/type_name_twice "'point': mf::type_name is given twice"
		annotations/empty_name "mf::rename needs a name that is not empty"
		annotations/name_with_zero "mf::type_name needs a name without a zero character"
		annotations/array_without_zero "mf::rename got a character array that does not end with a zero character"
		annotations/type_name_on_field "'point::x': mf::type_name names a class or an enum"
		annotations/rename_on_class "'point': mf::rename renames a property or an enumerator"
		annotations/properties_on_field "'point::x': mf::properties marks a whole class"
		annotations/property_on_class "'point': mf::property and property groups mark a field"
		annotations/property_on_method "only a non-static data member can be a property"
		annotations/rename_without_property "'point::x': mf::rename on a field that is not a property"
		annotations/properties_on_union "a union cannot have properties"
		annotations/annotation_on_alias "an annotation on an alias is ignored"
		annotations/filter_as_annotation "a property filter is not an annotation"
		annotations/annotation_of_several "more than one annotation of the type 'range'"
		naming/template_has_no_name "'box<int>': templates have no type name yet"
		naming/unnamed_namespace "a type in an unnamed namespace has no type name"
		naming/empty_part "the name in mf::type_name is made of parts joined with '.', and a part cannot be empty"
		naming/not_a_class_or_enum "'int': only classes and enums have a type name"
		naming/only_declared "the class is only declared here"
		enums/ambiguous_to_string "'status::ok': has the same value as the enumerator 'success', so enums::to_string cannot tell which name to return"
		enums/duplicate_names "'mode::idle': mf::rename gives the name 'running', which is also the name of the enumerator 'running'"
		enums/not_an_enum "'int': multiform::enums works with enums only"
		enums/only_declared "the enum is only declared here, so its enumerators are not known yet"
		enums/contains_bool "enums::contains<E>(number) takes an integer other than bool"
		enums/contains_another_enum "enums::contains<E>(number) takes an integer other than bool"
		enums/contains_wide_number "enums::contains<E>(number) does not take numbers wider than std::uintmax_t"
		enums/property_on_enumerator "'mode::idle': only a non-static data member can be a property"
		enums/rename_on_enum "'mode': mf::rename renames a property or an enumerator"
		type_info/not_a_class "'mode': info_of describes classes only"
		type_info/constant_type "info_of takes the type without const or volatile"
		type_info/only_declared "the class is only declared here"
		type_info/type_name_on_template "'box<int>': mf::type_name has no effect here"
		type_info/misplaced_annotation_in_base "'entity::id': mf::properties marks a whole class"
		type_info/base_index_out_of_range "std::terminate"
		type_info/copy "use of deleted function"
		visitor/bound_function "cannot tell how the visitor takes the property 'point::x' of the type int"
	)

	multiform_add_compile_fail_test(compile_fail.harness.code_that_compiles_is_reported tests/compile_fail/harness/compiles.cpp "multiform: ")
	multiform_add_compile_fail_test(compile_fail.harness.another_error_is_reported tests/compile_fail/harness/another_error.cpp "multiform: ")
	set_tests_properties(
		compile_fail.harness.code_that_compiles_is_reported
		compile_fail.harness.another_error_is_reported
		PROPERTIES WILL_FAIL TRUE
	)
endif()
