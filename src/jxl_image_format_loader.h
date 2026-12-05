#pragma once

#include "godot_cpp/classes/ref_counted.hpp"
#include "godot_cpp/classes/wrapped.hpp"
#include "godot_cpp/variant/variant.hpp"
#include "godot_cpp/classes/image_format_loader_extension.hpp"
#include "godot_cpp/classes/image.hpp"
#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/core/type_info.hpp"

using namespace godot;

class JXLImageFormatLoaderExtension : public ImageFormatLoaderExtension {
	GDCLASS(JXLImageFormatLoaderExtension, ImageFormatLoaderExtension)

protected:
	static void _bind_methods();

public:
	JXLImageFormatLoaderExtension() = default;
	~JXLImageFormatLoaderExtension() override = default;

	void print_type(const Variant &p_variant) const;
    PackedStringArray _get_recognized_extensions() const;
    Error _load_image(Image image, FileAccess fileaccess, BitField<LoaderFlags> flags, float scale);
};
