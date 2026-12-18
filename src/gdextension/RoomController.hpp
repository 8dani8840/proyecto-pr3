#ifndef ROOM_CONTROLLER_HPP
#define ROOM_CONTROLLER_HPP

// ============================================================================
// RoomController.hpp
// Controlador modular en C++17 (GDExtension, Godot 4.7) para las escenas de
// habitacion (Habitacion1.tscn .. Habitacion5.tscn).
//
// Responsabilidades:
//   - Informar a GameBridge cual es la habitacion activa (1..5).
//   - Actualizar el indicador visual de evidencias recolectadas en la sala.
//   - Escuchar las señales de DeSiGNAR (room_progress_changed, room_resolved,
//     room_unlocked) para notificar cuando la sala se resuelve y habilita
//     la siguiente habitacion en el Mapa de Nivel.
//   - Gestionar el boton de regreso al Mapa de Nivel (MapaNivel.tscn).
//   - Cargar de forma robusta el fondo de habitacion1..5 (con fallback de
//     extensiones .png/.jpeg/.jpg/.webp y alias como "biblioteca") usando
//     GestorFondosHabitacion (100% DeSiGNAR: AVLTree + DynArray + HashTable),
//     ajustando automaticamente su escala al viewport logico (1280x720) para
//     que nunca se vea gigante, recortada ni en blanco.
// ============================================================================

#include "structures/GestorFondosHabitacion.hpp"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;

class RoomController : public godot::Node {
    GDCLASS(RoomController, godot::Node)

private:
    int room_id;
    godot::NodePath game_bridge_path;
    godot::NodePath return_map_button_path;
    godot::NodePath room_status_label_path;
    godot::NodePath background_node_path;
    godot::NodePath camera_node_path;
    godot::String map_scene_path;
    godot::String background_override_path;
    float target_world_width;
    float target_world_height;

    // Gestor de fondos respaldado por DeSiGNAR (AVLTree + DynArray + HashTable)
    GestorFondosHabitacion gestor_fondos;

    GameBridge* resolve_bridge() const;
    godot::Ref<godot::Texture2D> cargar_textura_habitacion(godot::String& out_ruta_cargada) const;
    void configurar_fondo_y_encuadre_habitacion();

protected:
    static void _bind_methods();

public:
    RoomController();
    ~RoomController() override = default;

    void _ready() override;

    // Refresca el texto de estado de la habitacion (ej. Evidencias: 2/4)
    void refresh_room_status();

    // Permite recargar y reencuadrar el fondo de la habitacion actual
    void reload_room_background();

    // Permite resolver explicitamente la habitacion actual (ej. al completar un puzzle)
    bool resolve_current_room();

    // Callbacks enlazados a señales de GameBridge y al boton de mapa
    void _on_room_progress_changed(int changed_room_id);
    void _on_room_resolved(int resolved_room_id);
    void _on_return_map_pressed();

    // Propiedades exportadas al Inspector de Godot
    void set_room_id(int p_id);
    int get_room_id() const;

    void set_game_bridge_path(const godot::NodePath& p_path);
    godot::NodePath get_game_bridge_path() const;

    void set_return_map_button_path(const godot::NodePath& p_path);
    godot::NodePath get_return_map_button_path() const;

    void set_room_status_label_path(const godot::NodePath& p_path);
    godot::NodePath get_room_status_label_path() const;

    void set_background_node_path(const godot::NodePath& p_path);
    godot::NodePath get_background_node_path() const;

    void set_camera_node_path(const godot::NodePath& p_path);
    godot::NodePath get_camera_node_path() const;

    void set_map_scene_path(const godot::String& p_path);
    godot::String get_map_scene_path() const;

    void set_background_override_path(const godot::String& p_path);
    godot::String get_background_override_path() const;

    void set_target_world_width(float p_width);
    float get_target_world_width() const;

    void set_target_world_height(float p_height);
    float get_target_world_height() const;
};

#endif // ROOM_CONTROLLER_HPP
