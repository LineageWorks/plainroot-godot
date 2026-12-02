extends Control

signal action_selected(index: int)

enum Event { DOWN = 1, UP, KEY_DOWN, FOCUS_LOST, MOVE, KEY_UP }
const KEYS := {
	KEY_TAB: 1, KEY_ENTER: 2, KEY_KP_ENTER: 2, KEY_SPACE: 3,
	KEY_LEFT: 7, KEY_RIGHT: 8, KEY_UP: 11, KEY_DOWN: 12,
}

var panel := PlainrootPausePanel.new()
var font := FontFile.new()
var last_draw_usec: int
var draw_count: int

func setup(font_path: String, locale: String, rtl: bool, title: String, actions: PackedStringArray) -> bool:
	var data := FileAccess.get_file_as_bytes(font_path)
	if data.is_empty() or not panel.setup(data, locale, rtl, title, actions):
		return false
	font.data = data
	focus_mode = FOCUS_ALL
	resized.connect(queue_redraw)
	focus_exited.connect(func() -> void: _dispatch(Event.FOCUS_LOST))
	mouse_exited.connect(func() -> void: _dispatch(Event.MOVE, Vector2(-1, -1)))
	return true

func _ready() -> void:
	grab_focus()

func _process(delta: float) -> void:
	if panel.advance_animations(delta):
		queue_redraw()

func _draw() -> void:
	var start := Time.get_ticks_usec()
	var text_server := TextServerManager.get_primary_interface()
	var rid := font.get_rids()[0]
	for packet in panel.get_commands(size):
		if packet.has("rect"):
			var style := StyleBoxFlat.new()
			style.bg_color = packet.color
			style.set_corner_radius_all(roundi(packet.radius))
			draw_style_box(style, packet.rect)
		else:
			for i in range(packet.glyphs.size()):
				text_server.font_draw_glyph(rid, get_canvas_item(), packet.font_size,
					packet.positions[i], packet.glyphs[i], packet.color)
	last_draw_usec = Time.get_ticks_usec() - start
	draw_count += 1

func _gui_input(event: InputEvent) -> void:
	var handled := false
	if event is InputEventMouseMotion:
		handled = _dispatch(Event.MOVE, event.position)
	elif event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		handled = _dispatch(Event.DOWN if event.pressed else Event.UP, event.position)
	elif event is InputEventKey and KEYS.has(event.keycode):
		handled = _dispatch(Event.KEY_DOWN if event.pressed else Event.KEY_UP, Vector2.ZERO,
			KEYS[event.keycode], 1 if event.shift_pressed else 0)
	if handled and is_inside_tree():
		accept_event()

func _dispatch(type: int, position := Vector2.ZERO, key := 0, modifiers := 0) -> bool:
	var handled := panel.handle_event(type, key, modifiers, position)
	var action := panel.take_action()
	queue_redraw()
	if action >= 0:
		action_selected.emit.call_deferred(action)
	return handled != 0
