#include "jxl_image_format_loader.h"
#include <jxl/codestream_header.h>
#include <jxl/decode.h>
#include <jxl/decode_cxx.h>
#include <jxl/resizable_parallel_runner.h>
#include <jxl/resizable_parallel_runner_cxx.h>
#include <jxl/types.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <vector>

void JXLImageFormatLoaderExtension::_bind_methods() {
	godot::ClassDB::bind_method(D_METHOD("_get_recognized_extensions"), &JXLImageFormatLoaderExtension::_get_recognized_extensions);
    godot::ClassDB::bind_method(D_METHOD("_load_image"), &JXLImageFormatLoaderExtension::_load_image);
    
}

PackedStringArray JXLImageFormatLoaderExtension::_get_recognized_extensions() const {
    PackedStringArray extensions {"jxl"};
    return extensions;
}

Error JXLImageFormatLoaderExtension::_load_image(Image image, FileAccess fileaccess, BitField<LoaderFlags> flags, float scale) {
    JxlResizableParallelRunnerPtr runner = JxlResizableParallelRunnerMake(nullptr);
    JxlDecoderPtr dec = JxlDecoderMake(nullptr);
    if (JXL_DEC_SUCCESS != JxlDecoderSubscribeEvents(dec.get(), JXL_DEC_BASIC_INFO | JXL_DEC_COLOR_ENCODING | JXL_DEC_FULL_IMAGE)) {
        UtilityFunctions::printerr("JxlDecoderSubscribeEvents failed");
        return FAILED;
    }
    return OK;
}