#pragma once

#include "godot_cpp/classes/file_access.hpp"
#include "godot_cpp/classes/image.hpp"
#include "godot_cpp/classes/image_format_loader_extension.hpp"
#include "godot_cpp/classes/ref.hpp"
#include "godot_cpp/core/type_info.hpp"
#include "godot_cpp/variant/packed_string_array.hpp"

using namespace godot;

class JXLImageFormatLoaderExtension : public ImageFormatLoaderExtension {
	GDCLASS(JXLImageFormatLoaderExtension, ImageFormatLoaderExtension)

protected:
	static void _bind_methods() {}

public:
	JXLImageFormatLoaderExtension() = default;
	~JXLImageFormatLoaderExtension() override = default;

	PackedStringArray _get_recognized_extensions() const override;
	Error _load_image(const Ref<Image> &p_image, const Ref<FileAccess> &p_fileaccess, BitField<ImageFormatLoader::LoaderFlags> p_flags, float p_scale) override;
};