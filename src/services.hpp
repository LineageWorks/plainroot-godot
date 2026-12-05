#ifndef PLAINROOT_GODOT_SERVICES_HPP
#define PLAINROOT_GODOT_SERVICES_HPP

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <plainroot/settings/client.h>
#include <plainroot/ui/theme.h>

#include <string>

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

class PlainrootScoreTable final : public godot::RefCounted {
  GDCLASS(PlainrootScoreTable, godot::RefCounted)

 public:
  enum SubmitResult { SAVED, BELOW_CUTOFF, INVALID_NAME, SAVE_FAILED };

  godot::Variant read(const godot::String& game_id) const;
  int submit(const godot::String& game_id, const godot::String& name, int64_t score,
             const godot::String& round_id) const;

 protected:
  static void _bind_methods();
};

class PlainrootTheme final : public godot::RefCounted {
  GDCLASS(PlainrootTheme, godot::RefCounted)

 public:
  ~PlainrootTheme() override;
  godot::Dictionary get_tokens(bool dark) const;
  void follow_system_theme();
  bool dispatch_system_theme();
  godot::Dictionary get_system_tokens(bool fallback_dark) const;
  godot::Dictionary get_theme_target_tokens(const godot::String& target_id) const;

 protected:
  static void _bind_methods();

 private:
  plainroot_ui_theme_variant_v1 system_variant() const;
  static void on_setting_changed(void* data, plainroot_settings_key_v1 key,
                                 const char* value);

  plainroot_settings_client* settings_ = nullptr;
  std::string active_theme_;
  std::string color_scheme_;
  bool changed_ = false;
};

}  // namespace plainroot::godot_bridge

VARIANT_ENUM_CAST(plainroot::godot_bridge::PlainrootScoreTable::SubmitResult);

#endif
