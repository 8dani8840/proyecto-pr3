#include "MapController.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>

using namespace godot;

MapController::MapController() {
    this->game_bridge_path = NodePath();
    this->map_texture_path = NodePath();
    this->feedback_label_path = NodePath();
    this->back_button_path = NodePath();
    this->reset_button_path = NodePath();
    this->locked_sound_path = NodePath();
    this->back_scene_path = String("res://scenes/MainScene.tscn");

    this->room1_button_path = NodePath();
    this->room2_button_path = NodePath();
    this->room3_button_path = NodePath();
    this->room4_button_path = NodePath();
    this->room5_button_path = NodePath();

    this->room_bindings.clear();
}

void MapController::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &MapController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &MapController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_map_texture_path", "path"), &MapController::set_map_texture_path);
    ClassDB::bind_method(D_METHOD("get_map_texture_path"), &MapController::get_map_texture_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "map_texture_path"),
                 "set_map_texture_path", "get_map_texture_path");

    ClassDB::bind_method(D_METHOD("set_feedback_label_path", "path"), &MapController::set_feedback_label_path);
    ClassDB::bind_method(D_METHOD("get_feedback_label_path"), &MapController::get_feedback_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "feedback_label_path"),
                 "set_feedback_label_path", "get_feedback_label_path");

    ClassDB::bind_method(D_METHOD("set_back_button_path", "path"), &MapController::set_back_button_path);
    ClassDB::bind_method(D_METHOD("get_back_button_path"), &MapController::get_back_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "back_button_path"),
                 "set_back_button_path", "get_back_button_path");

    ClassDB::bind_method(D_METHOD("set_reset_button_path", "path"), &MapController::set_reset_button_path);
    ClassDB::bind_method(D_METHOD("get_reset_button_path"), &MapController::get_reset_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "reset_button_path"),
                 "set_reset_button_path", "get_reset_button_path");

    ClassDB::bind_method(D_METHOD("set_locked_sound_path", "path"), &MapController::set_locked_sound_path);
    ClassDB::bind_method(D_METHOD("get_locked_sound_path"), &MapController::get_locked_sound_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "locked_sound_path"),
                 "set_locked_sound_path", "get_locked_sound_path");

    ClassDB::bind_method(D_METHOD("set_back_scene_path", "path"), &MapController::set_back_scene_path);
    ClassDB::bind_method(D_METHOD("get_back_scene_path"), &MapController::get_back_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "back_scene_path"),
                 "set_back_scene_path", "get_back_scene_path");

    ClassDB::bind_method(D_METHOD("set_room1_button_path", "path"), &MapController::set_room1_button_path);
    ClassDB::bind_method(D_METHOD("get_room1_button_path"), &MapController::get_room1_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room1_button_path"),
                 "set_room1_button_path", "get_room1_button_path");

    ClassDB::bind_method(D_METHOD("set_room2_button_path", "path"), &MapController::set_room2_button_path);
    ClassDB::bind_method(D_METHOD("get_room2_button_path"), &MapController::get_room2_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room2_button_path"),
                 "set_room2_button_path", "get_room2_button_path");

    ClassDB::bind_method(D_METHOD("set_room3_button_path", "path"), &MapController::set_room3_button_path);
    ClassDB::bind_method(D_METHOD("get_room3_button_path"), &MapController::get_room3_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room3_button_path"),
                 "set_room3_button_path", "get_room3_button_path");

    ClassDB::bind_method(D_METHOD("set_room4_button_path", "path"), &MapController::set_room4_button_path);
    ClassDB::bind_method(D_METHOD("get_room4_button_path"), &MapController::get_room4_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room4_button_path"),
                 "set_room4_button_path", "get_room4_button_path");

    ClassDB::bind_method(D_METHOD("set_room5_button_path", "path"), &MapController::set_room5_button_path);
    ClassDB::bind_method(D_METHOD("get_room5_button_path"), &MapController::get_room5_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room5_button_path"),
                 "set_room5_button_path", "get_room5_button_path");

    // Métodos públicos y callbacks
    ClassDB::bind_method(D_METHOD("refresh_map_ui"), &MapController::refresh_map_ui);
    ClassDB::bind_method(D_METHOD("_on_room_button_pressed", "room_id"), &MapController::_on_room_button_pressed);
    ClassDB::bind_method(D_METHOD("_on_back_pressed"), &MapController::_on_back_pressed);
    ClassDB::bind_method(D_METHOD("_on_reset_pressed"), &MapController::_on_reset_pressed);

    // Señales propias del mapa para audio/animaciones adicionales en Godot
    ADD_SIGNAL(MethodInfo("room_selected", PropertyInfo(Variant::INT, "room_id")));
    ADD_SIGNAL(MethodInfo("room_locked_clicked",
                          PropertyInfo(Variant::INT, "room_id"),
                          PropertyInfo(Variant::STRING, "message")));
}

GameBridge* MapController::resolve_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

void MapController::rebuild_room_bindings() {
    // Poblamos el DynArray de DeSiGNAR con las 5 zonas interactivas del mapa
    this->room_bindings.clear();
    this->room_bindings.append(RoomHotspotBinding(1, this->room1_button_path));
    this->room_bindings.append(RoomHotspotBinding(2, this->room2_button_path));
    this->room_bindings.append(RoomHotspotBinding(3, this->room3_button_path));
    this->room_bindings.append(RoomHotspotBinding(4, this->room4_button_path));
    this->room_bindings.append(RoomHotspotBinding(5, this->room5_button_path));
}

void MapController::update_feedback_message(const String& message, bool is_error) {
    if (this->feedback_label_path.is_empty()) {
        return;
    }
    if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->feedback_label_path))) {
        lbl->set_text(message);
        if (is_error) {
            lbl->add_theme_color_override("font_color", Color(1.0f, 0.45f, 0.42f, 1.0f));
        } else {
            lbl->add_theme_color_override("font_color", Color(0.95f, 0.88f, 0.68f, 1.0f));
        }
    }
}

void MapController::play_locked_sound() const {
    if (this->locked_sound_path.is_empty()) {
        return;
    }
    if (AudioStreamPlayer* player = Object::cast_to<AudioStreamPlayer>(get_node_or_null(this->locked_sound_path))) {
        player->play();
    }
}

void MapController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    GameBridge* bridge = resolve_bridge();

    // Construir la colección DynArray (DeSiGNAR) y conectar cada botón 1..5
    rebuild_room_bindings();

    for (Designar::nat_t i = 0; i < this->room_bindings.size(); ++i) {
        const RoomHotspotBinding& binding = this->room_bindings[i];
        if (binding.button_path.is_empty()) {
            continue;
        }
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(binding.button_path))) {
            // Enlazamos la señal pressed pasando el ID de la habitación (1..5)
            btn->connect("pressed", Callable(this, "_on_room_button_pressed").bind(binding.room_id));
        }
    }

    // Conectar botón de regreso al Menú Principal si existe
    if (!this->back_button_path.is_empty()) {
        if (Button* back_btn = Object::cast_to<Button>(get_node_or_null(this->back_button_path))) {
            back_btn->connect("pressed", Callable(this, "_on_back_pressed"));
        }
    }

    // Conectar botón opcional de reinicio de partida (borra el guardado en user://)
    if (!this->reset_button_path.is_empty()) {
        if (Button* reset_btn = Object::cast_to<Button>(get_node_or_null(this->reset_button_path))) {
            reset_btn->connect("pressed", Callable(this, "_on_reset_pressed"));
        }
    }

    // Refrescar el estado visual de las 5 habitaciones desde DeSiGNAR
    refresh_map_ui();

    // Mostrar el mensaje más reciente de la cola FIFO de DeSiGNAR si existe
    if (bridge != nullptr && bridge->has_map_messages()) {
        String last_message("");
        while (bridge->has_map_messages()) {
            last_message = bridge->pop_map_message();
        }
        if (!last_message.is_empty()) {
            update_feedback_message(last_message, false);
        }
    }
}

void MapController::refresh_map_ui() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return;
    }

    // Recorremos el DynArray de DeSiGNAR y aplicamos feedback visual según el estado
    for (Designar::nat_t i = 0; i < this->room_bindings.size(); ++i) {
        const RoomHotspotBinding& binding = this->room_bindings[i];
        if (binding.button_path.is_empty()) {
            continue;
        }

        Button* btn = Object::cast_to<Button>(get_node_or_null(binding.button_path));
        if (btn == nullptr) {
            continue;
        }

        Dictionary info = bridge->get_room_info(binding.room_id);
        if (!bool(info.get("valid", false))) {
            continue;
        }

        bool unlocked = bool(info.get("unlocked", false));
        bool resolved = bool(info.get("resolved", false));
        int collected = int(info.get("clues_collected", 0));
        int required = int(info.get("clues_required", 0));
        String room_name = String(info.get("name", ""));

        // Importante: NO deshabilitamos el botón bloqueado para que el jugador pueda
        // hacer clic y recibir el aviso visual/sonoro de que aún está bloqueado.
        if (resolved) {
            btn->set_text(String::num_int64(binding.room_id) + String(" ✓"));
            btn->set_modulate(Color(0.55f, 1.0f, 0.65f, 0.95f));
            btn->set_tooltip_text(room_name + String(" (Resuelta)"));
        } else if (unlocked) {
            btn->set_text(String::num_int64(binding.room_id));
            btn->set_modulate(Color(1.0f, 0.92f, 0.55f, 1.0f));
            if (required > 0) {
                btn->set_tooltip_text(
                    room_name + String(" — Disponible (") +
                    String::num_int64(collected) + String("/") +
                    String::num_int64(required) + String(" pistas)")
                );
            } else {
                btn->set_tooltip_text(room_name + String(" — Disponible"));
            }
        } else {
            btn->set_text(String("🔒 ") + String::num_int64(binding.room_id));
            btn->set_modulate(Color(0.62f, 0.58f, 0.58f, 0.80f));
            btn->set_tooltip_text(
                room_name + String(" — Bloqueada (resuelve primero la Habitación ") +
                String::num_int64(binding.room_id - 1) + String(")")
            );
        }
    }
}

void MapController::_on_room_button_pressed(int room_id) {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return;
    }

    // Consultamos al gestor DeSiGNAR si la habitación está desbloqueada
    Dictionary access = bridge->try_enter_room(room_id);
    bool allowed = bool(access.get("allowed", false));
    String scene_path = String(access.get("scene_path", ""));
    String message = String(access.get("message", ""));

    if (!allowed) {
        // Habitación bloqueada: impedir entrada y mostrar feedback claro
        update_feedback_message(message, true);
        play_locked_sound();
        emit_signal("room_locked_clicked", room_id, message);
        return;
    }

    // Validar que el archivo .tscn de la habitación exista antes de cambiar escena
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (scene_path.is_empty() || (loader != nullptr && !loader->exists(scene_path))) {
        String missing_msg = String("La escena de la Habitación ") + String::num_int64(room_id) +
                             String(" aún no está creada: ") + scene_path;
        update_feedback_message(missing_msg, true);
        return;
    }

    emit_signal("room_selected", room_id);

    SceneTree* tree = get_tree();
    if (tree != nullptr) {
        tree->change_scene_to_file(scene_path);
    }
}

void MapController::_on_back_pressed() {
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->back_scene_path.is_empty()) {
        tree->change_scene_to_file(this->back_scene_path);
    }
}

void MapController::_on_reset_pressed() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return;
    }

    // Reinicia las estructuras DeSiGNAR (solo Habitación 1 desbloqueada)
    // y elimina el archivo user://cold_case_save.json del disco.
    bridge->reset_game();
    refresh_map_ui();
    update_feedback_message(
        String("Progreso reiniciado. Solo la Habitación 1 está disponible."),
        false
    );
}

// ---- Getters / Setters ----

void MapController::set_game_bridge_path(const NodePath& p_path) { this->game_bridge_path = p_path; }
NodePath MapController::get_game_bridge_path() const { return this->game_bridge_path; }

void MapController::set_map_texture_path(const NodePath& p_path) { this->map_texture_path = p_path; }
NodePath MapController::get_map_texture_path() const { return this->map_texture_path; }

void MapController::set_feedback_label_path(const NodePath& p_path) { this->feedback_label_path = p_path; }
NodePath MapController::get_feedback_label_path() const { return this->feedback_label_path; }

void MapController::set_back_button_path(const NodePath& p_path) { this->back_button_path = p_path; }
NodePath MapController::get_back_button_path() const { return this->back_button_path; }

void MapController::set_reset_button_path(const NodePath& p_path) { this->reset_button_path = p_path; }
NodePath MapController::get_reset_button_path() const { return this->reset_button_path; }

void MapController::set_locked_sound_path(const NodePath& p_path) { this->locked_sound_path = p_path; }
NodePath MapController::get_locked_sound_path() const { return this->locked_sound_path; }

void MapController::set_back_scene_path(const String& p_path) { this->back_scene_path = p_path; }
String MapController::get_back_scene_path() const { return this->back_scene_path; }

void MapController::set_room1_button_path(const NodePath& p_path) { this->room1_button_path = p_path; }
NodePath MapController::get_room1_button_path() const { return this->room1_button_path; }

void MapController::set_room2_button_path(const NodePath& p_path) { this->room2_button_path = p_path; }
NodePath MapController::get_room2_button_path() const { return this->room2_button_path; }

void MapController::set_room3_button_path(const NodePath& p_path) { this->room3_button_path = p_path; }
NodePath MapController::get_room3_button_path() const { return this->room3_button_path; }

void MapController::set_room4_button_path(const NodePath& p_path) { this->room4_button_path = p_path; }
NodePath MapController::get_room4_button_path() const { return this->room4_button_path; }

void MapController::set_room5_button_path(const NodePath& p_path) { this->room5_button_path = p_path; }
NodePath MapController::get_room5_button_path() const { return this->room5_button_path; }
