#ifndef MAP_CONTROLLER_HPP
#define MAP_CONTROLLER_HPP

// ============================================================================
// MapController.hpp
// Controlador nativo en C++17 (GDExtension, Godot 4.7) para la escena del
// Mapa de Nivel (MapaNivel.tscn con la textura res://assets/mapa_nivel.png).
//
// Utiliza Designar::DynArray para gestionar internamente los enlaces a los
// botones/zonas interactivas de las habitaciones 1 a 5 y consulta a GameBridge
// (respaldado por GestorProgresoHabitaciones de DeSiGNAR) para aplicar las
// reglas de desbloqueo secuencial.
// ============================================================================

#include <array.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;

// Registro de enlace entre un ID de habitacion (1..5) y su boton en el mapa.
// Se almacena dentro de un Designar::DynArray<RoomHotspotBinding>.
struct RoomHotspotBinding {
    int room_id;
    godot::NodePath button_path;

    RoomHotspotBinding() {
        this->room_id = 0;
        this->button_path = godot::NodePath();
    }

    RoomHotspotBinding(int id, const godot::NodePath& path) {
        this->room_id = id;
        this->button_path = path;
    }
};

class MapController : public godot::Control {
    GDCLASS(MapController, godot::Control)

private:
    godot::NodePath game_bridge_path;
    godot::NodePath map_texture_path;
    godot::NodePath feedback_label_path;
    godot::NodePath back_button_path;
    godot::NodePath reset_button_path;
    godot::NodePath locked_sound_path;

    godot::String back_scene_path;

    // Rutas de los 5 botones interactivos ubicados sobre los numeros 1..5 del mapa
    godot::NodePath room1_button_path;
    godot::NodePath room2_button_path;
    godot::NodePath room3_button_path;
    godot::NodePath room4_button_path;
    godot::NodePath room5_button_path;

    // Coleccion DeSiGNAR con los enlaces registrados de las 5 habitaciones
    Designar::DynArray<RoomHotspotBinding> room_bindings;

    GameBridge* resolve_bridge() const;
    void rebuild_room_bindings();
    void update_feedback_message(const godot::String& message, bool is_error);
    void play_locked_sound() const;

protected:
    static void _bind_methods();

public:
    MapController();
    ~MapController() override = default;

    void _ready() override;

    // Actualiza el estado visual (disponible / bloqueada / resuelta) de los 5 botones
    void refresh_map_ui();

    // Callbacks conectados a los botones del mapa
    void _on_room_button_pressed(int room_id);
    void _on_back_pressed();
    void _on_reset_pressed();

    // Propiedades exportadas al Inspector de Godot
    void set_game_bridge_path(const godot::NodePath& p_path);
    godot::NodePath get_game_bridge_path() const;

    void set_map_texture_path(const godot::NodePath& p_path);
    godot::NodePath get_map_texture_path() const;

    void set_feedback_label_path(const godot::NodePath& p_path);
    godot::NodePath get_feedback_label_path() const;

    void set_back_button_path(const godot::NodePath& p_path);
    godot::NodePath get_back_button_path() const;

    void set_reset_button_path(const godot::NodePath& p_path);
    godot::NodePath get_reset_button_path() const;

    void set_locked_sound_path(const godot::NodePath& p_path);
    godot::NodePath get_locked_sound_path() const;

    void set_back_scene_path(const godot::String& p_path);
    godot::String get_back_scene_path() const;

    void set_room1_button_path(const godot::NodePath& p_path);
    godot::NodePath get_room1_button_path() const;

    void set_room2_button_path(const godot::NodePath& p_path);
    godot::NodePath get_room2_button_path() const;

    void set_room3_button_path(const godot::NodePath& p_path);
    godot::NodePath get_room3_button_path() const;

    void set_room4_button_path(const godot::NodePath& p_path);
    godot::NodePath get_room4_button_path() const;

    void set_room5_button_path(const godot::NodePath& p_path);
    godot::NodePath get_room5_button_path() const;
};

#endif // MAP_CONTROLLER_HPP
