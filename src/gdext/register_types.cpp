#include <gdextension_interface.h>

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>

#include "gdext/gf_match.hpp"
#include "gdext/pes_hud.hpp"
#include "gdext/pes_match.hpp"
#include "gdext/pes_animation.hpp"
#include "gdext/pes_audio.hpp"
#include "gdext/pes_audience.hpp"
#include "gdext/pes_broadcast_camera.hpp"
#include "gdext/pes_cutscene_camera.hpp"
#include "gdext/pes_character.hpp"
#include "gdext/pes_effects.hpp"
#include "gdext/pes_library.hpp"
#include "gdext/pes_movie.hpp"
#include "gdext/pes_motion.hpp"
#include "gdext/pes_model.hpp"
#include "gdext/pes_turf.hpp"
#include "gdext/pes_lighting.hpp"

using namespace godot;

class GFInfo : public Object {
  GDCLASS(GFInfo, Object)

 protected:
  static void _bind_methods() { ClassDB::bind_static_method("GFInfo", D_METHOD("version"), &GFInfo::version); }

 public:
  static String version() { return "0.1.0"; }
};

static void initialize_module(ModuleInitializationLevel level) {
  if (level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
  GDREGISTER_CLASS(GFInfo);
  GDREGISTER_CLASS(PesLibrary);
  GDREGISTER_CLASS(PesCharacterBuilder);
  GDREGISTER_CLASS(PesAnimation);
  GDREGISTER_CLASS(GfMatch);
  GDREGISTER_CLASS(PesMatch);
  GDREGISTER_CLASS(PesMotionPlayer);
  GDREGISTER_CLASS(PesBroadcastCamera);
  GDREGISTER_CLASS(PesCutsceneCamera);
  GDREGISTER_CLASS(PesModelBuilder);
  GDREGISTER_CLASS(PesTurf);
  GDREGISTER_CLASS(PesAudienceBuilder);
  GDREGISTER_CLASS(PesLighting);
  GDREGISTER_CLASS(PesEffects);
  GDREGISTER_CLASS(PesHud);
  GDREGISTER_CLASS(PesSoundStream);
  GDREGISTER_CLASS(PesSoundPlayback);
  GDREGISTER_CLASS(PesAudio);
  GDREGISTER_CLASS(PesMovie);
}

static void uninitialize_module(ModuleInitializationLevel) {}

extern "C" GDExtensionBool GDE_EXPORT godotfootball_library_init(GDExtensionInterfaceGetProcAddress get_proc_address,
                                                                  GDExtensionClassLibraryPtr library,
                                                                  GDExtensionInitialization* initialization) {
  GDExtensionBinding::InitObject init(get_proc_address, library, initialization);
  init.register_initializer(initialize_module);
  init.register_terminator(uninitialize_module);
  init.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
  return init.init();
}
