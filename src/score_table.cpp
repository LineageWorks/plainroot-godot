#include "services.hpp"

#include <plainroot/games/scores.hpp>

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <string_view>

namespace plainroot::godot_bridge {
namespace {

namespace scores = games::scores;

std::string_view bytes(const godot::CharString& text) {
  return {text.get_data(), static_cast<std::size_t>(text.length())};
}

}  // namespace

godot::Variant PlainrootScoreTable::read(const godot::String& game_id) const {
  const auto id = game_id.utf8();
  if (bytes(id).find('\0') != std::string_view::npos) return {};
  scores::Table table{};
  if (scores::read(id.get_data(), table) != PLAINROOT_GAME_SCORES_OK) return {};

  godot::Array rows;
  for (uint32_t index = 0; index < table.count; ++index) {
    const auto& entry = table.entries[index];
    godot::Dictionary row;
    row["name"] = godot::String::utf8(entry.name);
    row["score"] = entry.score;
    rows.append(row);
  }
  return rows;
}

int PlainrootScoreTable::submit(const godot::String& game_id, const godot::String& name,
                               int64_t score, const godot::String& round_id) const {
  const auto game = game_id.utf8();
  const auto round = round_id.utf8();
  const auto player = name.strip_edges().utf8();
  if (bytes(game).find('\0') != std::string_view::npos ||
      bytes(round).find('\0') != std::string_view::npos)
    return SAVE_FAILED;
  switch (scores::submit(game.get_data(), bytes(player), score, round.get_data())) {
    case PLAINROOT_GAME_SCORES_OK: return SAVED;
    case PLAINROOT_GAME_SCORES_BELOW_CUTOFF: return BELOW_CUTOFF;
    case PLAINROOT_GAME_SCORES_INVALID_NAME: return INVALID_NAME;
    default: return SAVE_FAILED;
  }
}

void PlainrootScoreTable::_bind_methods() {
  godot::ClassDB::bind_method(godot::D_METHOD("read", "game_id"), &PlainrootScoreTable::read);
  godot::ClassDB::bind_method(godot::D_METHOD("submit", "game_id", "name", "score", "round_id"),
                              &PlainrootScoreTable::submit);
  BIND_ENUM_CONSTANT(SAVED);
  BIND_ENUM_CONSTANT(BELOW_CUTOFF);
  BIND_ENUM_CONSTANT(INVALID_NAME);
  BIND_ENUM_CONSTANT(SAVE_FAILED);
}

}  // namespace plainroot::godot_bridge
