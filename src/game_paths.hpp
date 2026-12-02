#pragma once

#include <godot_cpp/variant/string.hpp>

#include <algorithm>
#include <string>
#include <string_view>

namespace plainroot::godot_bridge::detail {

inline std::string utf8(const godot::String& value) {
  const auto bytes = value.utf8();
  return {bytes.get_data(), static_cast<std::size_t>(bytes.length())};
}

inline bool safe_name(std::string_view name) {
  return !name.empty() && name.size() <= 64 &&
         std::all_of(name.begin(), name.end(), [](unsigned char ch) {
           return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
                  ch == '_' || ch == '-';
         });
}

}  // namespace plainroot::godot_bridge::detail
