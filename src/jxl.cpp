#include "jxl.h"

#include <jxl/codestream_header.h>
#include <jxl/color_encoding.h>
#include <jxl/encode.h>
#include <jxl/encode_cxx.h>
#include <jxl/thread_parallel_runner.h>
#include <jxl/thread_parallel_runner_cxx.h>
#include <jxl/types.h>

void Jxl::_bind_methods() {
	godot::ClassDB::bind_method(D_METHOD("encode_lossless", "Image"), &Jxl::encode_lossless);   
}

void Jxl::encode_lossless(Image image) const {
    PackedByteArray imageData = image.get_data();
    Image::Format format = image.get_format();
    if (format != Image::FORMAT_RGBA8) {
        UtilityFunctions::printerr("[GodotJXL] currently only images with format RGBA8 are supported.");
        return;
    }
    unsigned char a = imageData[0];
}