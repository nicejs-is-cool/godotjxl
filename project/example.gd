extends Node

@export var texture: Texture2D

func _ready() -> void:
	var img = texture.get_image()
	img.save_png("res://out.png")
	var bytes := Jxl.encode_lossy(img)
	var f := FileAccess.open("res://out.jxl", FileAccess.WRITE)
	f.store_buffer(bytes)
	f.close()
	var example := ExampleClass.new()
	example.print_type(example)
