#ifndef PLAINROOT_GODOT_PAUSE_PANEL_HPP
#define PLAINROOT_GODOT_PAUSE_PANEL_HPP

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <plainroot/ui/widgets.h>

#include <array>
#include <memory>

namespace plainroot::godot_bridge {

class PlainrootPausePanel final : public godot::RefCounted {
  GDCLASS(PlainrootPausePanel, godot::RefCounted)

 public:
  bool setup(const godot::PackedByteArray& font, const godot::String& locale,
             bool rtl, const godot::String& title,
             const godot::PackedStringArray& actions);
  godot::Array get_commands(godot::Vector2 extent);
  int handle_event(int type, int key, int modifiers, godot::Vector2 position);
  bool advance_animations(double delta);
  int take_action();
  int get_unsupported_commands() const { return unsupported_commands_; }

 protected:
  static void _bind_methods();

 private:
  struct Action {
    PlainrootPausePanel* panel;
    int index;
  };
  static void activated(void* data, plainroot_ui_widget*);
  std::unique_ptr<plainroot_ui_context, decltype(&plainroot_ui_context_destroy)>
      context_{nullptr, &plainroot_ui_context_destroy};
  std::unique_ptr<plainroot_render_command_list_v2,
                  decltype(&plainroot_render_command_list_v2_destroy)>
      commands_{nullptr, &plainroot_render_command_list_v2_destroy};
  std::array<Action, 3> actions_{};
  int pending_action_ = -1;
  int unsupported_commands_ = 0;
};

}  // namespace plainroot::godot_bridge

#endif
