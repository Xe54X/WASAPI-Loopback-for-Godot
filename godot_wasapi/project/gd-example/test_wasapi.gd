extends Node

func _ready() -> void:
	print("WASAPILoopback exists: ", ClassDB.class_exists("WASAPILoopback"))
	if not ClassDB.class_exists("WASAPILoopback"):
		return
	var cap = WASAPILoopback.new()
	print("Sample rate: ", cap.get_sample_rate())
	print("Channels: ", cap.get_channels())
	print("Bits: ", cap.get_bits_per_sample())
	cap.start()
	await get_tree().create_timer(2.0).timeout
	var data: PackedByteArray = cap.get_buffer()
	print("Captured bytes after 2s: ", data.size())
	cap.stop()
