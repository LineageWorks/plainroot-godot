#ifndef PLAINROOT_GODOT_SERVICES_HPP
#define PLAINROOT_GODOT_SERVICES_HPP

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace plainroot::godot_bridge {

class PlainrootGamePreferences final : public godot::RefCounted {
  GDCLASS(PlainrootGamePreferences, godot::RefCounted)

 public:
  godot::Dictionary read(const godot::String& game_id,
                         const godot::Dictionary& defaults) const;
  bool write(const godot::String& game_id,
             const godot::Dictionary& fields) const;

 protected:
  static void _bind_methods();
};

class PlainrootTheme final : public godot::RefCounted {
  GDCLASS(PlainrootTheme, godot::RefCounted)

 public:
  godot::Dictionary get_tokens(bool dark) const;

 protected:
  static void _bind_methods();
};

}  // namespace plainroot::godot_bridge

#endif
