# Plainroot Godot

A shared Linux x86-64 Godot GDExtension for Plainroot Games. The extension
uses the Plainroot API libraries and the Godot editor, export templates,
and godot-cpp revision pinned by the Games workspace.

## Game-facing API

- `PlainrootGamePreferences.read(game_id, defaults)` returns the requested
  keys with values of the same type as their defaults. Missing or unreadable
  preferences fall back to the supplied defaults.
- `PlainrootGamePreferences.write(game_id, fields)` replaces the game
  preferences atomically and returns a success flag. Supported values are
  booleans, integers, finite floats, and strings. Pass the complete set of
  values the game owns. Game IDs and field names accept lowercase ASCII
  letters, digits, underscores, and hyphens. The extension uses the
  Plainroot games configuration directory under `XDG_CONFIG_HOME`, with
  `~/.config` as its fallback.
- `PlainrootScoreTable.read(game_id)` returns an array of name and score pairs
  in rank order, or `null` on a storage error. This class adapts
  `plainroot-game-scores`, the independent C and C++ library for score
  storage and discovery.
- `PlainrootScoreTable.submit(game_id, name, score, round_id)` records a
  nonnegative score under a 32-character lowercase hexadecimal round ID.
  Each game keeps its ten highest scores, with earlier entries first on
  ties. Resubmitting a retained round is idempotent. Scores are stored in
  `plainroot/games/<game_id>/scores.tsv` under `XDG_DATA_HOME`, with
  `~/.local/share` as its fallback. The addon `plainroot_score_rows.gd`
  provides a localized Godot Control for displaying these scores.
- `PlainrootTheme.get_tokens(dark)` returns the built-in Plainroot UI
  palette and spacing tokens. Game Controls, materials, and other game
  code decide how to apply them.
- To follow Plainroot Appearance, call `follow_system_theme()` on the game
  thread, then read `get_system_tokens(fallback_dark)`. Call
  `dispatch_system_theme()` on the same thread to process Settingsd updates.
  It returns true when the theme selection changed. The tokens include the
  light or dark variant, which a game can use to select matching artwork.
  Read `get_theme_target_tokens(target_id)` to use an attached palette as a
  whole or to pick values for specific graphics. An unavailable attachment
  returns an empty dictionary.

The `PlainrootPausePanel` and `pause_overlay.gd` implement a prototype
for comparing a Plainroot widget tree to native Godot Controls. The
adapter supports the draw commands used by the pause menu.

## Build and run

Use `just build-snake-godot` or `just run-godot-demo` from the
Plainroot Games workspace. The same CMake target is built into Snake,
Blocks, and the independent 3D demo. `just stage-godot-demo` stages the Linux
demo export with its runtime libraries. In the demo, toggle Dark mode
to check both palette selection and preference persistence.
Standalone extension builds require the `plainroot-game-scores` pkg-config
package alongside the Plainroot API packages.

## License

The software is licensed under the [GNU General Public License](LICENSE),
version 3 or any later version (`GPL-3.0-or-later`).
