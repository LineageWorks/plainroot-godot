#include "services.hpp"

#include <plainroot/core/filesystem.hpp>
#include <plainroot/ui/theme.h>
#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <string_view>
#include <utility>

namespace plainroot::godot_bridge {
namespace {

godot::Dictionary theme_tokens(const plainroot_ui_theme_v3& theme) {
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
      {"outline_variant", PLAINROOT_UI_COLOR_OUTLINE_VARIANT_V3},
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

std::filesystem::path bundle_path(std::string_view id) {
  if (id.empty() || !std::all_of(id.begin(), id.end(), [](unsigned char ch) {
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
               (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' ||
               ch == '.' || ch == ':';
      }))
    return {};
  std::filesystem::path data;
  if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && xdg[0] == '/')
    data = xdg;
  else if (const char* home = std::getenv("HOME"); home && home[0] == '/')
    data = std::filesystem::path(home) / ".local/share";
  else
    return {};
  return data / "plainroot/appearance/themes" / (std::string(id) + ".json");
}

bool load_theme(std::string_view id, plainroot_ui_theme_variant_v1 variant,
                plainroot_ui_theme_v5& theme, const char* target_id = nullptr) {
  const auto path = bundle_path(id);
  if (path.empty()) return false;
  core::filesystem::Buffer data;
  if (core::filesystem::read_bytes(
          path.native(), data, core::filesystem::ReadOptions{1024U * 1024U}) !=
      PLAINROOT_CORE_FS_OK)
    return false;
  const auto json = data.text();
  theme.struct_size = sizeof(theme);
  if (target_id)
    return plainroot_ui_theme_parse_target_bundle_json_v1(
               json.data(), json.size(), target_id, variant, &theme) == PLAINROOT_UI_RESULT_OK;
  if (variant != PLAINROOT_UI_THEME_VARIANT_FOLLOW_ACTIVE &&
      plainroot_ui_theme_parse_bundle_json_v1(json.data(), json.size(), variant,
                                             &theme) == PLAINROOT_UI_RESULT_OK)
    return true;
  return plainroot_ui_theme_parse_json_v3(json.data(), json.size(), &theme) ==
         PLAINROOT_UI_RESULT_OK;
}

}  // namespace

PlainrootTheme::~PlainrootTheme() {
  if (settings_) plainroot_settings_client_destroy(settings_);
}

godot::Dictionary PlainrootTheme::get_tokens(bool dark) const {
  plainroot_ui_theme_v3 theme{};
  theme.struct_size = sizeof(theme);
  if (plainroot_ui_theme_default_v3(dark ? PLAINROOT_UI_THEME_DARK : PLAINROOT_UI_THEME_LIGHT,
                                     &theme) != PLAINROOT_UI_RESULT_OK)
    return {};
  auto tokens = theme_tokens(theme);
  tokens["dark"] = dark;
  return tokens;
}

void PlainrootTheme::follow_system_theme() {
  if (settings_) return;
  settings_ = plainroot_settings_client_create_v1(nullptr, 0);
  if (!settings_) return;
  if (plainroot_settings_client_subscribe_changes_v1(settings_, on_setting_changed,
                                                     this) != PLAINROOT_SETTINGS_RESULT_OK) {
    plainroot_settings_client_destroy(settings_);
    settings_ = nullptr;
    return;
  }
  std::array<char, 256> theme{}, output{};
  std::array<char, 64> scheme{};
  if (plainroot_settings_client_get_selection_snapshot_v1(
          settings_, theme.data(), theme.size(), scheme.data(), scheme.size(),
          output.data(), output.size(), nullptr, 0) == PLAINROOT_SETTINGS_RESULT_OK) {
    active_theme_ = theme.data();
    color_scheme_ = scheme.data();
  }
}

bool PlainrootTheme::dispatch_system_theme() {
  if (settings_) plainroot_settings_client_dispatch_v1(settings_);
  return std::exchange(changed_, false);
}

plainroot_ui_theme_variant_v1 PlainrootTheme::system_variant() const {
  auto variant = PLAINROOT_UI_THEME_VARIANT_FOLLOW_ACTIVE;
  if (color_scheme_ == "prefer-light") variant = PLAINROOT_UI_THEME_VARIANT_LIGHT;
  if (color_scheme_ == "prefer-dark") variant = PLAINROOT_UI_THEME_VARIANT_DARK;

  return variant;
}

godot::Dictionary PlainrootTheme::get_system_tokens(bool fallback_dark) const {
  const auto variant = system_variant();
  plainroot_ui_theme_v5 theme{};
  if (load_theme(active_theme_, variant, theme)) {
    auto tokens = theme_tokens(theme.base.base);
    const auto surface = static_cast<godot::Color>(tokens["surface"]);
    const auto foreground = static_cast<godot::Color>(tokens["on_surface"]);
    tokens["dark"] = surface.get_luminance() < foreground.get_luminance();
    return tokens;
  }
  return get_tokens(variant == PLAINROOT_UI_THEME_VARIANT_FOLLOW_ACTIVE
                        ? fallback_dark
                        : variant == PLAINROOT_UI_THEME_VARIANT_DARK);
}

godot::Dictionary PlainrootTheme::get_theme_target_tokens(const godot::String& target_id) const {
  const auto id = target_id.utf8();
  plainroot_ui_theme_v5 theme{};
  if (!load_theme(active_theme_, system_variant(), theme, id.get_data())) return {};
  return theme_tokens(theme.base.base);
}

void PlainrootTheme::on_setting_changed(void* data, plainroot_settings_key_v1 key,
                                      const char* value) {
  auto& theme = *static_cast<PlainrootTheme*>(data);
  try {
    switch (key) {
      case PLAINROOT_SETTINGS_KEY_ACTIVE_THEME: theme.active_theme_ = value; break;
      case PLAINROOT_SETTINGS_KEY_COLOR_SCHEME: theme.color_scheme_ = value; break;
      default: return;
    }
    theme.changed_ = true;
  } catch (...) {
    // Keep the last selected value if a notification cannot be stored.
  }
}

void PlainrootTheme::_bind_methods() {
  godot::ClassDB::bind_method(godot::D_METHOD("get_tokens", "dark"), &PlainrootTheme::get_tokens);
  godot::ClassDB::bind_method(godot::D_METHOD("get_theme_target_tokens", "target_id"),
                             &PlainrootTheme::get_theme_target_tokens);
  godot::ClassDB::bind_method(godot::D_METHOD("follow_system_theme"), &PlainrootTheme::follow_system_theme);
  godot::ClassDB::bind_method(godot::D_METHOD("dispatch_system_theme"), &PlainrootTheme::dispatch_system_theme);
  godot::ClassDB::bind_method(godot::D_METHOD("get_system_tokens", "fallback_dark"), &PlainrootTheme::get_system_tokens);
}

}  // namespace plainroot::godot_bridge
