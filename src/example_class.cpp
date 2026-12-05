#include "example_class.h"
#include <jxl/decode.h>

void ExampleClass::_bind_methods() {
	godot::ClassDB::bind_method(D_METHOD("print_type", "variant"), &ExampleClass::print_type);
}

void ExampleClass::print_type(const Variant &p_variant) const {
	print_line(vformat("Type: %d", p_variant.get_type()));
	UtilityFunctions::print("libjxl version: ", (int64_t)JxlDecoderVersion());
}
