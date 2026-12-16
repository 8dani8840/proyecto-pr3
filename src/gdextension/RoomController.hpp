#ifndef ROOM_CONTROLLER_HPP
#define ROOM_CONTROLLER_HPP

// ============================================================================
// RoomController.hpp
// Controlador modular en C++17 (GDExtension, Godot 4.7) para las escenas de
// habitación (Habitacion1.tscn .. Habitacion5.tscn).
//
// Responsabilidades:
//   - Informar a GameBridge cuál es la habitación activa (1..5).
//   - Actualizar el indicador visual de evidencias recolectadas en la sala.
//   - Escuchar las señales de DeSiGNAR (room_progress_changed, room_resolved,
//     room_unlocked) para notificar cuando la sala se resuelve y habilita
//     la siguiente habitación en el Mapa de Nivel.
//   - Gestionar el botón de regreso al Mapa de Nivel (MapaNivel.tscn).
// ============================================================================

#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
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
    godot::String map_scene_path;

    GameBridge* resolve_bridge() const;

protected:
    static void _bind_methods();

public:
    RoomController();
    ~RoomController() override = default;

    void _ready() override;

    // Refresca el texto de estado de la habitación (ej. Evidencias: 2/4)
    void refresh_room_status();

    // Permite resolver explícitamente la habitación actual (ej. al completar un puzzle)
    bool resolve_current_room();

    // Callbacks enlazados a señales de GameBridge y al botón de mapa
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

    void set_map_scene_path(const godot::String& p_path);
    godot::String get_map_scene_path() const;
};

#endif // ROOM_CONTROLLER_HPP
