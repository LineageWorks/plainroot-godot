#include "pause_panel.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <plainroot/render/text.h>
#include <plainroot/ui/motion.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace plainroot::godot_bridge {
namespace {

using namespace godot;

Color as_color(const float* values) {
  return {values[0], values[1], values[2], values[3]};
}

}  // namespace

bool PlainrootPausePanel::setup(const godot::PackedByteArray& font,
                                const godot::String& locale, bool rtl,
                                const godot::String& title,
                                const godot::PackedStringArray& actions) {
  if (font.is_empty() || actions.size() != static_cast<std::int64_t>(actions_.size()))
    return false;
  auto language = locale.utf8();
  plainroot_ui_context_options_v1 options{};
  options.struct_size = sizeof(options);
  options.font_data = font.ptr();
  options.font_data_size = static_cast<std::size_t>(font.size());
  options.text_direction = rtl ? PLAINROOT_UI_TEXT_RTL : PLAINROOT_UI_TEXT_LTR;
  options.language = language.get_data();
  decltype(context_) context(plainroot_ui_context_create_v1(&options),
                             &plainroot_ui_context_destroy);
  if (!context) return false;

  auto* card = plainroot_ui_padding_create_v1(context.get(), 24, 24, 24, 24, 0);
  auto* rows = plainroot_ui_box_create_v1(context.get(), PLAINROOT_UI_AXIS_VERTICAL, 12, 0);
  const auto title_bytes = title.utf8();
  auto* label = plainroot_ui_label_create_v1(
      context.get(), title_bytes.get_data(), title_bytes.length(),
      PLAINROOT_UI_COLOR_TEXT_PRIMARY, 0);
  if (!card || !rows || !label ||
      plainroot_ui_widget_set_surface_color_role_v1(card, PLAINROOT_UI_COLOR_SURFACE_CONTAINER_V3) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_widget_set_corner_radius_v1(card, 24) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_widget_add_child_v1(card, rows) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_widget_add_child_v1(rows, label) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_context_set_root_v1(context.get(), card) != PLAINROOT_UI_RESULT_OK)
    return false;

  for (std::size_t index = 0; index < actions_.size(); ++index) {
    const auto message = actions[index].utf8();
    actions_[index] = {this, static_cast<int>(index)};
    auto* button = plainroot_ui_button_create_v1(
        context.get(), message.get_data(), message.length(), 0, activated, &actions_[index]);
    if (!button ||
        plainroot_ui_button_set_style_v1(button, index == 0 ? PLAINROOT_UI_BUTTON_STYLE_FILLED : PLAINROOT_UI_BUTTON_STYLE_TEXT) != PLAINROOT_UI_RESULT_OK ||
        plainroot_ui_widget_add_child_v1(rows, button) != PLAINROOT_UI_RESULT_OK)
      return false;
  }
  if (!commands_) commands_.reset(plainroot_render_command_list_v2_create());
  if (!commands_) return false;
  context_ = std::move(context);
  pending_action_ = -1;
  return true;
}

godot::Array PlainrootPausePanel::get_commands(godot::Vector2 extent) {
  Array packets;
  if (!context_ || extent.x <= 0 || extent.y <= 0) return packets;
  const auto width = std::clamp(extent.x - 32.0F, 1.0F, 340.0F);
  const auto height = std::min(270.0F, extent.y);
  const plainroot_ui_rect_v1 bounds{
      sizeof(bounds), (extent.x - width) / 2, (extent.y - height) / 2, width, height};
  plainroot_render_command_list_v2_clear(commands_.get());
  if (plainroot_ui_context_layout_v1(context_.get(), &bounds) != PLAINROOT_UI_RESULT_OK ||
      plainroot_ui_context_emit_v2(context_.get(), commands_.get(), PLAINROOT_UI_EMIT_NO_SURFACE) != PLAINROOT_UI_RESULT_OK)
    return packets;

  unsupported_commands_ = 0;
  for (std::size_t index = 0; index < plainroot_render_command_list_v2_count(commands_.get()); ++index) {
    plainroot_render_command_v2 command{};
    command.struct_size = sizeof(command);
    if (!plainroot_render_command_list_v2_get(commands_.get(), index, &command)) continue;
    const auto& base = command.base;
    Dictionary packet;
    packet["color"] = as_color(base.color);
    if (base.type == PLAINROOT_RENDER_COMMAND_RECTANGLE) {
      Rect2 bounds_rect(base.x, base.y, base.width, base.height);
      if (base.has_clip) {
        const Rect2 clip(base.clip_x, base.clip_y, base.clip_width, base.clip_height);
        bounds_rect = bounds_rect.intersection(clip);
      }
      if (!bounds_rect.has_area()) continue;
      packet["rect"] = bounds_rect;
      packet["radius"] = base.corner_radius;
    } else if (base.type == PLAINROOT_RENDER_COMMAND_TEXT_LAYOUT) {
      plainroot_render_text_metrics_v1 metrics{};
      metrics.struct_size = sizeof(metrics);
      if (!plainroot_render_text_layout_metrics_v1(command.layout, &metrics) ||
          metrics.font_size <= 0)
        continue;
      PackedVector2Array positions;
      PackedInt32Array indices;
      for (std::size_t glyph_index = 0; glyph_index < plainroot_render_text_layout_glyph_count(command.layout); ++glyph_index) {
        plainroot_render_text_glyph_v1 glyph{};
        glyph.struct_size = sizeof(glyph);
        if (!plainroot_render_text_layout_glyph_v1(command.layout, glyph_index, &glyph)) continue;
        positions.append(Vector2(base.x + glyph.x, base.y + glyph.y));
        indices.append(static_cast<int>(glyph.glyph_id));
      }
      packet["positions"] = positions;
      packet["glyphs"] = indices;
      packet["font_size"] = static_cast<int>(std::round(metrics.font_size));
    } else {
      ++unsupported_commands_;
      continue;
    }
    packets.push_back(packet);
  }
  return packets;
}

int PlainrootPausePanel::handle_event(int type, int key, int modifiers,
                                      godot::Vector2 position) {
  if (!context_) return 0;
  const plainroot_ui_event_v1 event{sizeof(event), static_cast<uint32_t>(type),
      static_cast<uint32_t>(key), static_cast<uint32_t>(modifiers), position.x, position.y};
  uint8_t handled = 0;
  if (plainroot_ui_context_handle_event_v2(context_.get(), &event, &handled) != PLAINROOT_UI_RESULT_OK)
    return 0;
  return handled;
}

bool PlainrootPausePanel::advance_animations(double delta) {
  uint32_t needs_redraw = 0;
  uint32_t active = 0;
  return context_ && plainroot_ui_context_advance_animations_v1(
      context_.get(), static_cast<float>(delta), &needs_redraw, &active) == PLAINROOT_UI_RESULT_OK &&
      needs_redraw != 0;
}

int PlainrootPausePanel::take_action() { return std::exchange(pending_action_, -1); }

void PlainrootPausePanel::activated(void* data, plainroot_ui_widget*) {
  const auto* action = static_cast<Action*>(data);
  action->panel->pending_action_ = action->index;
}

void PlainrootPausePanel::_bind_methods() {
  using godot::ClassDB;
  using godot::D_METHOD;
  ClassDB::bind_method(D_METHOD("setup", "font", "locale", "rtl", "title", "actions"), &PlainrootPausePanel::setup);
  ClassDB::bind_method(D_METHOD("get_commands", "extent"), &PlainrootPausePanel::get_commands);
  ClassDB::bind_method(D_METHOD("handle_event", "type", "key", "modifiers", "position"), &PlainrootPausePanel::handle_event);
  ClassDB::bind_method(D_METHOD("advance_animations", "delta"), &PlainrootPausePanel::advance_animations);
  ClassDB::bind_method(D_METHOD("take_action"), &PlainrootPausePanel::take_action);
  ClassDB::bind_method(D_METHOD("get_unsupported_commands"), &PlainrootPausePanel::get_unsupported_commands);
}

}  // namespace plainroot::godot_bridge
