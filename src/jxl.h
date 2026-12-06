#pragma once

#include "godot_cpp/classes/image.hpp"
#include "godot_cpp/classes/ref.hpp"
#include "godot_cpp/classes/ref_counted.hpp"
#include "godot_cpp/classes/wrapped.hpp"
#include "godot_cpp/variant/packed_byte_array.hpp"

using namespace godot;

class Jxl : public RefCounted {
	GDCLASS(Jxl, RefCounted)

protected:
	static void _bind_methods();

private:
	static PackedByteArray _encode(const Ref<Image> &p_image, int p_effort, bool p_lossless, float p_quality);

public:
	Jxl() = default;
	~Jxl() override = default;

	// effort: 1 (fastest) .. 10 (smallest output). Returns an empty array on failure.
	static PackedByteArray encode_lossless(const Ref<Image> &p_image, int p_effort = 7);

	// quality: 0 (worst) .. 100 (visually lossless-ish, same scale as cjxl -q).
	// effort: 1 (fastest) .. 10 (smallest output). Returns an empty array on failure.
	static PackedByteArray encode_lossy(const Ref<Image> &p_image, float p_quality = 90.0f, int p_effort = 7);
};