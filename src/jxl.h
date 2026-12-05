#pragma once

#include "godot_cpp/classes/ref_counted.hpp"
#include "godot_cpp/classes/wrapped.hpp"
#include "godot_cpp/variant/variant.hpp"
#include "godot_cpp/classes/image.hpp"

using namespace godot;

class Jxl : public RefCounted {
	GDCLASS(Jxl, RefCounted)

protected:
	static void _bind_methods();

public:
	Jxl() = default;
	~Jxl() override = default;

	void encode_lossless(Image image) const;
};
