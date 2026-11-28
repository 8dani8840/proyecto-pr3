// ColdCaseExtension.cpp — Punto de entrada de la GDExtension ByteLock / Cold Case
#include "ColdCaseExtension.hpp"
#include "GameBridge.hpp"
#include "InteractableZone.hpp"
#include "PlayerController.hpp"
#include "HUDController.hpp"
#include "MenuController.hpp"
#include "TypewriterController.hpp"
#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

void initialize_coldcase_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    ClassDB::register_class<GameBridge>();
    ClassDB::register_class<InteractableZone>();
    ClassDB::register_class<PlayerController>();
    ClassDB::register_class<HUDController>();
    ClassDB::register_class<MenuController>();
    ClassDB::register_class<TypewriterController>();
}

void uninitialize_coldcase_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
}

extern "C" {
GDExtensionBool GDE_EXPORT coldcase_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization)
{
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_coldcase_module);
    init_obj.register_terminator(uninitialize_coldcase_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
}
