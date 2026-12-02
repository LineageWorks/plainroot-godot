#include "services.hpp"

#include <plainroot/ui/theme.h>
#include <godot_cpp/core/class_db.hpp>

namespace plainroot::godot_bridge {

godot::Dictionary PlainrootTheme::get_tokens(bool dark) const {
  plainroot_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v3(dark ? PLAINROOT_UI_THEME_DARK : PLAINROOT_UI_THEME_LIGHT,
                                     &theme) != PLAINROOT_UI_RESULT_OK)
    return {};
  struct Role {
    const char* name;
    plainroot_ui_color_role_v3 index;
  };
  constexpr Role roles[] = {
      {"primary", PLAINROOT_UI_COLOR_PRIMARY_V3},
      {"on_primary", PLAINROOT_UI_COLOR_ON_PRIMARY_V3},
      {"surface", PLAINROOT_UI_COLOR_SURFACE_V3},
      {"surface_container", PLAINROOT_UI_COLOR_SURFACE_CONTAINER_V3},
      {"surface_container_high", PLAINROOT_UI_COLOR_SURFACE_CONTAINER_HIGH_V3},
      {"on_surface", PLAINROOT_UI_COLOR_ON_SURFACE_V3},
      {"outline", PLAINROOT_UI_COLOR_OUTLINE_V3},
      {"error", PLAINROOT_UI_COLOR_ERROR_V3},
  };
  godot::Dictionary tokens;
  for (const auto& [name, index] : roles) {
    const auto* color = theme.colors[index];
    tokens[name] = godot::Color(color[0], color[1], color[2], color[3]);
  }
  tokens["space_3"] = theme.base.spacing[PLAINROOT_UI_SPACE_3];
  tokens["space_6"] = theme.base.spacing[PLAINROOT_UI_SPACE_6];
  return tokens;
}

void PlainrootTheme::_bind_methods() {
  godot::ClassDB::bind_method(godot::D_METHOD("get_tokens", "dark"), &PlainrootTheme::get_tokens);
}

}  // namespace plainroot::godot_bridge
