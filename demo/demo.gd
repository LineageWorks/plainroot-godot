extends Node3D

const GAME_ID := "godot-3d-demo"

var preferences := PlainrootGamePreferences.new()
@onready var cube: MeshInstance3D = $Cube
@onready var margin: MarginContainer = $MenuLayer/Margin
@onready var mode: CheckButton = $MenuLayer/Margin/Top/Mode

func _ready() -> void:
	var stored := preferences.read(GAME_ID, {"dark": true})
	mode.set_pressed_no_signal(stored.dark)
	mode.toggled.connect(_select_theme)
	_apply_theme(stored.dark)
	mode.grab_focus()

func _process(delta: float) -> void:
	cube.rotate_y(delta * 0.7)
	cube.rotate_x(delta * 0.35)

func _select_theme(dark: bool) -> void:
	if preferences.write(GAME_ID, {"dark": dark}):
		_apply_theme(dark)
	else:
		mode.set_pressed_no_signal(not dark)

func _apply_theme(dark: bool) -> void:
	var tokens := PlainrootTheme.new().get_tokens(dark)
	RenderingServer.set_default_clear_color(tokens.surface)
	cube.material_override.albedo_color = tokens.primary
	mode.add_theme_color_override("font_color", tokens.on_surface)
	mode.add_theme_color_override("font_pressed_color", tokens.on_surface)
	mode.add_theme_color_override("font_hover_color", tokens.on_surface)
	mode.add_theme_color_override("font_focus_color", tokens.on_surface)
	for edge in ["left", "top", "right", "bottom"]:
		margin.add_theme_constant_override("margin_" + edge, roundi(tokens.space_6))
