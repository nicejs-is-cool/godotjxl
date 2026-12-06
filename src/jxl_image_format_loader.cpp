#include "jxl_image_format_loader.h"

#include <jxl/codestream_header.h>
#include <jxl/decode.h>
#include <jxl/resizable_parallel_runner.h>
#include <jxl/types.h>
#include <stdint.h>

#include "godot_cpp/variant/packed_byte_array.hpp"
#include "godot_cpp/variant/utility_functions.hpp"

namespace {

// Minimal RAII holder (no std::unique_ptr).
struct DecoderScope {
	JxlDecoder *dec = nullptr;
	void *runner = nullptr;

	~DecoderScope() {
		if (dec) {
			JxlDecoderDestroy(dec);
		}
		if (runner) {
			JxlResizableParallelRunnerDestroy(runner);
		}
	}
};

} // namespace

PackedStringArray JXLImageFormatLoaderExtension::_get_recognized_extensions() const {
	PackedStringArray extensions;
	extensions.push_back("jxl");
	return extensions;
}

Error JXLImageFormatLoaderExtension::_load_image(const Ref<Image> &p_image, const Ref<FileAccess> &p_fileaccess, BitField<ImageFormatLoader::LoaderFlags> p_flags, float p_scale) {
	if (p_image.is_null() || p_fileaccess.is_null()) {
		return ERR_INVALID_PARAMETER;
	}

	// Read the whole file; libjxl then gets all input at once.
	const uint64_t length = p_fileaccess->get_length();
	if (length == 0) {
		return ERR_FILE_CORRUPT;
	}
	PackedByteArray file_data = p_fileaccess->get_buffer((int64_t)length);
	if ((uint64_t)file_data.size() != length) {
		return ERR_FILE_CANT_READ;
	}

	DecoderScope scope;
	scope.dec = JxlDecoderCreate(nullptr);
	scope.runner = JxlResizableParallelRunnerCreate(nullptr);
	if (!scope.dec || !scope.runner) {
		UtilityFunctions::printerr("[GodotJXL] failed to create decoder.");
		return ERR_CANT_CREATE;
	}

	if (JxlDecoderSetParallelRunner(scope.dec, JxlResizableParallelRunner, scope.runner) != JXL_DEC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlDecoderSetParallelRunner failed.");
		return FAILED;
	}
	if (JxlDecoderSubscribeEvents(scope.dec, JXL_DEC_BASIC_INFO | JXL_DEC_FULL_IMAGE) != JXL_DEC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlDecoderSubscribeEvents failed.");
		return FAILED;
	}
	if (JxlDecoderSetInput(scope.dec, file_data.ptr(), (size_t)file_data.size()) != JXL_DEC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlDecoderSetInput failed.");
		return FAILED;
	}
	JxlDecoderCloseInput(scope.dec);

	// Always decode to 8-bit RGBA.
	JxlPixelFormat format;
	format.num_channels = 4;
	format.data_type = JXL_TYPE_UINT8;
	format.endianness = JXL_NATIVE_ENDIAN;
	format.align = 0;

	JxlBasicInfo info;
	bool have_info = false;
	PackedByteArray pixels;

	for (;;) {
		JxlDecoderStatus status = JxlDecoderProcessInput(scope.dec);

		if (status == JXL_DEC_ERROR) {
			UtilityFunctions::printerr("[GodotJXL] decoder error (invalid JXL data?).");
			return ERR_FILE_CORRUPT;
		} else if (status == JXL_DEC_NEED_MORE_INPUT) {
			UtilityFunctions::printerr("[GodotJXL] unexpected end of JXL data.");
			return ERR_FILE_EOF;
		} else if (status == JXL_DEC_BASIC_INFO) {
			if (JxlDecoderGetBasicInfo(scope.dec, &info) != JXL_DEC_SUCCESS) {
				UtilityFunctions::printerr("[GodotJXL] JxlDecoderGetBasicInfo failed.");
				return FAILED;
			}
			have_info = true;
			JxlResizableParallelRunnerSetThreads(scope.runner, JxlResizableParallelRunnerSuggestThreads(info.xsize, info.ysize));
		} else if (status == JXL_DEC_NEED_IMAGE_OUT_BUFFER) {
			if (!have_info) {
				return ERR_FILE_CORRUPT;
			}
			size_t buffer_size = 0;
			if (JxlDecoderImageOutBufferSize(scope.dec, &format, &buffer_size) != JXL_DEC_SUCCESS) {
				UtilityFunctions::printerr("[GodotJXL] JxlDecoderImageOutBufferSize failed.");
				return FAILED;
			}
			if (buffer_size != (size_t)info.xsize * info.ysize * 4) {
				UtilityFunctions::printerr("[GodotJXL] unexpected output buffer size.");
				return FAILED;
			}
			if (pixels.resize((int64_t)buffer_size) != OK) {
				return ERR_OUT_OF_MEMORY;
			}
			if (JxlDecoderSetImageOutBuffer(scope.dec, &format, pixels.ptrw(), buffer_size) != JXL_DEC_SUCCESS) {
				UtilityFunctions::printerr("[GodotJXL] JxlDecoderSetImageOutBuffer failed.");
				return FAILED;
			}
		} else if (status == JXL_DEC_FULL_IMAGE) {
			// First frame is complete. Animations: only the first frame is loaded.
			break;
		} else if (status == JXL_DEC_SUCCESS) {
			break;
		}
		// Other statuses are not subscribed to; keep going.
	}

	if (!have_info || pixels.is_empty()) {
		return ERR_FILE_CORRUPT;
	}

	p_image->set_data((int32_t)info.xsize, (int32_t)info.ysize, false, Image::FORMAT_RGBA8, pixels);
	return OK;
}