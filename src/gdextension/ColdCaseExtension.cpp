// ColdCaseExtension.cpp - Punto de entrada de la GDExtension ByteLock / Cold Case
#include "ColdCaseExtension.hpp"
#include "GameBridge.hpp"
#include "InteractableZone.hpp"
#include "PlayerController.hpp"
#include "HUDController.hpp"
#include "MenuController.hpp"
#include "TypewriterController.hpp"
#include "MapController.hpp"
#include "RoomController.hpp"
#include "SaveManager.hpp"
#include "SuspectsController.hpp"
#include "VisorPistasController.hpp"
#include "MinijuegoTresEnRayaController.hpp"
#include "Habitacion1Controller.hpp"
#include "CameraExploracionController.hpp"
#include "HaloAtmosferaController.hpp"
#include "MinijuegoPuzzleFotoController.hpp"
#include "MinijuegoCartaPalabrasController.hpp"
#include "Habitacion2Controller.hpp"
#include "SelectorCulpableController.hpp"
#include "MounstruoPersecutorController.hpp"
#include "Habitacion3Controller.hpp"
#include "MinijuegoMemoryController.hpp"
#include "MinijuegoCandadoController.hpp"
#include "MinijuegoTocadorController.hpp"
#include "MinijuegoRetratoController.hpp"
#include "Habitacion4Controller.hpp"
#include "Habitacion5Controller.hpp"
#include "MusicaAmbienteController.hpp"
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
    ClassDB::register_class<MapController>();
    ClassDB::register_class<RoomController>();
    ClassDB::register_class<SaveManager>();
    ClassDB::register_class<SuspectsController>();
    ClassDB::register_class<VisorPistasController>();
    ClassDB::register_class<MinijuegoTresEnRayaController>();
    ClassDB::register_class<Habitacion1Controller>();
    ClassDB::register_class<CameraExploracionController>();
    ClassDB::register_class<HaloAtmosferaController>();
    ClassDB::register_class<MinijuegoPuzzleFotoController>();
    ClassDB::register_class<MinijuegoCartaPalabrasController>();
    ClassDB::register_class<Habitacion2Controller>();
    ClassDB::register_class<SelectorCulpableController>();
    ClassDB::register_class<MounstruoPersecutorController>();
    ClassDB::register_class<Habitacion3Controller>();
    ClassDB::register_class<MinijuegoMemoryController>();
    ClassDB::register_class<MinijuegoCandadoController>();
    ClassDB::register_class<MinijuegoTocadorController>();
    ClassDB::register_class<MinijuegoRetratoController>();
    ClassDB::register_class<Habitacion4Controller>();
    ClassDB::register_class<Habitacion5Controller>();
    ClassDB::register_class<MusicaAmbienteController>();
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
