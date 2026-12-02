#include "services.hpp"

#include <plainroot/config/config.hpp>
#include <plainroot/core/filesystem.hpp>
#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

namespace plainroot::godot_bridge {
namespace {

constexpr std::size_t maximum_fields = 64;
constexpr std::size_t maximum_source = 16384;

std::string utf8(const godot::String& value) {
  const auto bytes = value.utf8();
  return {bytes.get_data(), static_cast<std::size_t>(bytes.length())};
}

bool safe_name(std::string_view name) {
  return !name.empty() && name.size() <= 64 &&
         std::all_of(name.begin(), name.end(), [](unsigned char ch) {
           return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
                  ch == '_' || ch == '-';
         });
}

std::string preferences_path(const godot::String& game_id) {
  const std::string name = utf8(game_id);
  if (!safe_name(name)) return {};
  std::filesystem::path root;
  if (const char* config = std::getenv("XDG_CONFIG_HOME");
      config != nullptr && config[0] == '/')
    root = config;
  else if (const char* home = std::getenv("HOME"); home != nullptr && home[0] == '/')
    root = std::filesystem::path(home) / ".config";
  else
    return {};
  return (root / "plainroot/games" / name / "preferences.lua").string();
}

std::string lua_string(std::string_view value) {
  std::string result = "\"";
  for (unsigned char ch : value) {
    if (ch == '"' || ch == '\\') {
      result.push_back('\\');
      result.push_back(static_cast<char>(ch));
    } else if (ch < 32 || ch == 127) {
      result += {'\\', static_cast<char>('0' + ch / 100),
                 static_cast<char>('0' + (ch / 10) % 10),
                 static_cast<char>('0' + ch % 10)};
    } else {
      result.push_back(static_cast<char>(ch));
    }
  }
  result.push_back('"');
  return result;
}

bool append_value(std::string& output, const godot::Variant& value) {
  using godot::Variant;
  switch (value.get_type()) {
    case Variant::BOOL:
      output += static_cast<bool>(value) ? "true" : "false";
      return true;
    case Variant::INT: {
      const auto number = static_cast<std::int64_t>(value);
      output += number == INT64_MIN ? "(-9223372036854775807 - 1)"
                                   : std::to_string(number);
      return true;
    }
    case Variant::FLOAT: {
      const auto number = static_cast<double>(value);
      if (!std::isfinite(number)) return false;
      char text[64];
      const auto result = std::to_chars(text, text + sizeof(text), number);
      if (result.ec != std::errc{}) return false;
      output.append(text, result.ptr);
      return true;
    }
    case Variant::STRING: {
      const auto text = utf8(static_cast<godot::String>(value));
      if (text.size() > maximum_source || text.find('\0') != std::string::npos)
        return false;
      output += lua_string(text);
      return true;
    }
    default:
      return false;
  }
}

godot::Variant read_value(plainroot::config::ValueView value,
                          const godot::Variant& fallback) {
  if (!value.valid()) return fallback;
  using godot::Variant;
  switch (fallback.get_type()) {
    case Variant::BOOL: {
      bool stored = false;
      if (value.boolean(&stored)) return stored;
      break;
    }
    case Variant::INT: {
      std::int64_t stored = 0;
      if (value.integer(&stored)) return stored;
      break;
    }
    case Variant::FLOAT: {
      double stored = 0;
      if (value.number(&stored) && std::isfinite(stored)) return stored;
      break;
    }
    case Variant::STRING:
      if (value.type() == PLAINROOT_CONFIG_VALUE_STRING) {
        const auto stored = value.string();
        return godot::String::utf8(stored.data(), stored.size());
      }
      break;
    default:
      break;
  }
  return fallback;
}

}  // namespace

godot::Dictionary PlainrootGamePreferences::read(
    const godot::String& game_id, const godot::Dictionary& defaults) const {
  godot::Dictionary result = defaults.duplicate();
  const auto path = preferences_path(game_id);
  if (path.empty() || defaults.size() > maximum_fields) return result;
  core::filesystem::Metadata metadata;
  if (core::filesystem::stat(path, metadata, true) != PLAINROOT_CORE_FS_OK ||
      metadata.kind != PLAINROOT_CORE_FS_ENTRY_REGULAR_FILE)
    return result;
  plainroot_config_load_options_v1 options{};
  options.struct_size = sizeof(options);
  options.max_memory_bytes = 1024 * 1024;
  options.max_instructions = 50000;
  options.max_source_bytes = maximum_source;
  options.max_include_depth = 1;
  config::Document document;
  if (!config::Document::load_lua(path, &document, nullptr, &options)) return result;
  std::int64_t version = 0;
  const auto root = document.root();
  if (!root.get("version").integer(&version) || version != 1) return result;

  const auto keys = defaults.keys();
  for (auto i = 0; i < keys.size(); ++i) {
    const godot::Variant key = keys[i];
    if (key.get_type() != godot::Variant::STRING) continue;
    const auto name = utf8(static_cast<godot::String>(key));
    if (safe_name(name) && name != "version")
      result[key] = read_value(root.get(name), defaults[key]);
  }
  return result;
}

bool PlainrootGamePreferences::write(const godot::String& game_id,
                                     const godot::Dictionary& fields) const {
  const auto path = preferences_path(game_id);
  if (path.empty() || fields.size() > maximum_fields) return false;
  std::string text = "return { version = 1";
  const auto keys = fields.keys();
  for (auto i = 0; i < keys.size(); ++i) {
    const godot::Variant key = keys[i];
    if (key.get_type() != godot::Variant::STRING) return false;
    const auto name = utf8(static_cast<godot::String>(key));
    if (!safe_name(name) || name == "version") return false;
    text += ", [" + lua_string(name) + "] = ";
    if (!append_value(text, fields[key]) || text.size() > maximum_source - 3)
      return false;
  }
  text += " }\n";
  return core::filesystem::write_utf8(
             path, text, {.flags = PLAINROOT_CORE_FS_WRITE_CREATE_PARENTS |
                                   PLAINROOT_CORE_FS_WRITE_DURABLE |
                                   PLAINROOT_CORE_FS_WRITE_REPLACE_SYMLINK}) == PLAINROOT_CORE_FS_OK;
}

void PlainrootGamePreferences::_bind_methods() {
  godot::ClassDB::bind_method(godot::D_METHOD("read", "game_id", "defaults"),
                              &PlainrootGamePreferences::read);
  godot::ClassDB::bind_method(godot::D_METHOD("write", "game_id", "fields"),
                              &PlainrootGamePreferences::write);
}

}  // namespace plainroot::godot_bridge
