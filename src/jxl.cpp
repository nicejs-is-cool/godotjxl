#include "jxl.h"

#include <jxl/codestream_header.h>
#include <jxl/color_encoding.h>
#include <jxl/encode.h>
#include <jxl/thread_parallel_runner.h>
#include <jxl/types.h>
#include <stdint.h>

#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/variant/utility_functions.hpp"

namespace {

// Minimal RAII holder, so we don't need std::unique_ptr (the libjxl C++ wrappers use it).
struct EncoderScope {
	JxlEncoder *enc = nullptr;
	void *runner = nullptr;

	~EncoderScope() {
		if (enc) {
			JxlEncoderDestroy(enc);
		}
		if (runner) {
			JxlThreadParallelRunnerDestroy(runner);
		}
	}
};

} // namespace

void Jxl::_bind_methods() {
	ClassDB::bind_static_method("Jxl", D_METHOD("encode_lossless", "image", "effort"), &Jxl::encode_lossless, DEFVAL(7));
	ClassDB::bind_static_method("Jxl", D_METHOD("encode_lossy", "image", "quality", "effort"), &Jxl::encode_lossy, DEFVAL(90.0f), DEFVAL(7));
}

PackedByteArray Jxl::encode_lossless(const Ref<Image> &p_image, int p_effort) {
	return _encode(p_image, p_effort, true, 100.0f);
}

PackedByteArray Jxl::encode_lossy(const Ref<Image> &p_image, float p_quality, int p_effort) {
	return _encode(p_image, p_effort, false, p_quality);
}

PackedByteArray Jxl::_encode(const Ref<Image> &p_image, int p_effort, bool p_lossless, float p_quality) {
	PackedByteArray result;

	if (p_image.is_null() || p_image->is_empty()) {
		UtilityFunctions::printerr("[GodotJXL] encode: image is null or empty.");
		return result;
	}
	if (p_effort < 1 || p_effort > 10) {
		UtilityFunctions::printerr("[GodotJXL] encode: effort must be between 1 and 10.");
		return result;
	}
	if (!p_lossless && (p_quality < 0.0f || p_quality > 100.0f)) {
		UtilityFunctions::printerr("[GodotJXL] encode_lossy: quality must be between 0 and 100.");
		return result;
	}

	// Work on a copy so the caller's image is never modified.
	Ref<Image> img;
	img.instantiate();
	img->copy_from(p_image);

	if (img->is_compressed()) {
		if (img->decompress() != OK) {
			UtilityFunctions::printerr("[GodotJXL] encode: failed to decompress image.");
			return result;
		}
	}

	uint32_t num_channels = 0;
	switch (img->get_format()) {
		case Image::FORMAT_L8:
			num_channels = 1;
			break;
		case Image::FORMAT_LA8:
			num_channels = 2;
			break;
		case Image::FORMAT_RGB8:
			num_channels = 3;
			break;
		case Image::FORMAT_RGBA8:
			num_channels = 4;
			break;
		default:
			// Anything else (float, 16-bit, packed formats, ...) is converted to 8-bit RGBA.
			img->convert(Image::FORMAT_RGBA8);
			num_channels = 4;
			break;
	}

	const bool is_gray = (num_channels <= 2);
	const bool has_alpha = (num_channels == 2 || num_channels == 4);
	const uint32_t width = (uint32_t)img->get_width();
	const uint32_t height = (uint32_t)img->get_height();

	PackedByteArray pixels = img->get_data();
	const uint64_t expected_size = (uint64_t)width * height * num_channels;
	if ((uint64_t)pixels.size() != expected_size) {
		UtilityFunctions::printerr("[GodotJXL] encode: unexpected pixel buffer size.");
		return result;
	}

	EncoderScope scope;
	scope.enc = JxlEncoderCreate(nullptr);
	if (!scope.enc) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderCreate failed.");
		return result;
	}

	scope.runner = JxlThreadParallelRunnerCreate(nullptr, JxlThreadParallelRunnerDefaultNumWorkerThreads());
	if (!scope.runner) {
		UtilityFunctions::printerr("[GodotJXL] JxlThreadParallelRunnerCreate failed.");
		return result;
	}
	if (JxlEncoderSetParallelRunner(scope.enc, JxlThreadParallelRunner, scope.runner) != JXL_ENC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderSetParallelRunner failed.");
		return result;
	}

	JxlBasicInfo info;
	JxlEncoderInitBasicInfo(&info);
	info.xsize = width;
	info.ysize = height;
	info.bits_per_sample = 8;
	info.exponent_bits_per_sample = 0;
	info.uses_original_profile = p_lossless ? JXL_TRUE : JXL_FALSE; // original profile is required for lossless
	info.num_color_channels = is_gray ? 1 : 3;
	if (has_alpha) {
		info.num_extra_channels = 1;
		info.alpha_bits = 8;
		info.alpha_exponent_bits = 0;
	}
	if (JxlEncoderSetBasicInfo(scope.enc, &info) != JXL_ENC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderSetBasicInfo failed.");
		return result;
	}

	if (has_alpha) {
		JxlExtraChannelInfo channel_info;
		JxlEncoderInitExtraChannelInfo(JXL_CHANNEL_ALPHA, &channel_info);
		channel_info.bits_per_sample = 8;
		channel_info.exponent_bits_per_sample = 0;
		if (JxlEncoderSetExtraChannelInfo(scope.enc, 0, &channel_info) != JXL_ENC_SUCCESS) {
			UtilityFunctions::printerr("[GodotJXL] JxlEncoderSetExtraChannelInfo failed.");
			return result;
		}
	}

	JxlColorEncoding color_encoding;
	JxlColorEncodingSetToSRGB(&color_encoding, is_gray ? JXL_TRUE : JXL_FALSE);
	if (JxlEncoderSetColorEncoding(scope.enc, &color_encoding) != JXL_ENC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderSetColorEncoding failed.");
		return result;
	}

	JxlEncoderFrameSettings *settings = JxlEncoderFrameSettingsCreate(scope.enc, nullptr);
	if (!settings) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderFrameSettingsCreate failed.");
		return result;
	}

	if (p_lossless) {
		if (JxlEncoderSetFrameLossless(settings, JXL_TRUE) != JXL_ENC_SUCCESS) {
			UtilityFunctions::printerr("[GodotJXL] JxlEncoderSetFrameLossless failed.");
			return result;
		}
	} else {
		const float distance = JxlEncoderDistanceFromQuality(p_quality);
		if (JxlEncoderSetFrameDistance(settings, distance) != JXL_ENC_SUCCESS) {
			UtilityFunctions::printerr("[GodotJXL] JxlEncoderSetFrameDistance failed.");
			return result;
		}
	}

	if (JxlEncoderFrameSettingsSetOption(settings, JXL_ENC_FRAME_SETTING_EFFORT, p_effort) != JXL_ENC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] failed to set encoder effort.");
		return result;
	}

	JxlPixelFormat pixel_format;
	pixel_format.num_channels = num_channels;
	pixel_format.data_type = JXL_TYPE_UINT8;
	pixel_format.endianness = JXL_NATIVE_ENDIAN;
	pixel_format.align = 0;

	if (JxlEncoderAddImageFrame(settings, &pixel_format, pixels.ptr(), (size_t)pixels.size()) != JXL_ENC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderAddImageFrame failed.");
		return result;
	}
	JxlEncoderCloseInput(scope.enc);

	// Pull output, growing the buffer as needed.
	PackedByteArray out;
	out.resize(64 * 1024);
	size_t offset = 0;
	JxlEncoderStatus status;
	do {
		uint8_t *next_out = out.ptrw() + offset;
		size_t avail_out = (size_t)out.size() - offset;
		status = JxlEncoderProcessOutput(scope.enc, &next_out, &avail_out);
		offset = (size_t)(next_out - out.ptrw());
		if (status == JXL_ENC_NEED_MORE_OUTPUT) {
			out.resize(out.size() * 2);
		}
	} while (status == JXL_ENC_NEED_MORE_OUTPUT);

	if (status != JXL_ENC_SUCCESS) {
		UtilityFunctions::printerr("[GodotJXL] JxlEncoderProcessOutput failed.");
		return result;
	}

	out.resize((int64_t)offset);
	return out;
}