#include "services.hpp"
#include "pause_panel.hpp"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>

namespace plainroot::godot_bridge {
namespace {

void initialize(godot::ModuleInitializationLevel level) {
  if (level != godot::MODULE_INITIALIZATION_LEVEL_SCENE) return;
  GDREGISTER_CLASS(PlainrootGamePreferences);
  GDREGISTER_CLASS(PlainrootScoreTable);
  GDREGISTER_CLASS(PlainrootTheme);
  GDREGISTER_CLASS(PlainrootPausePanel);
}

void terminate(godot::ModuleInitializationLevel) {}

}  // namespace
}  // namespace plainroot::godot_bridge

extern "C" GDExtensionBool GDE_EXPORT plainroot_godot_library_init(
    GDExtensionInterfaceGetProcAddress get_proc_address,
    GDExtensionClassLibraryPtr library,
    GDExtensionInitialization* initialization) {
  godot::GDExtensionBinding::InitObject init(get_proc_address, library, initialization);
  init.register_initializer(plainroot::godot_bridge::initialize);
  init.register_terminator(plainroot::godot_bridge::terminate);
  init.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);
  return init.init();
}
