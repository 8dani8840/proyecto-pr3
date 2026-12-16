#include "RoomController.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>

using namespace godot;

RoomController::RoomController() {
    this->room_id = 1;
    this->game_bridge_path = NodePath();
    this->return_map_button_path = NodePath();
    this->room_status_label_path = NodePath();
    this->map_scene_path = String("res://scenes/MapaNivel.tscn");
}

void RoomController::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_room_id", "id"), &RoomController::set_room_id);
    ClassDB::bind_method(D_METHOD("get_room_id"), &RoomController::get_room_id);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "room_id", PROPERTY_HINT_RANGE, "1,5,1"),
                 "set_room_id", "get_room_id");

    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &RoomController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &RoomController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_return_map_button_path", "path"), &RoomController::set_return_map_button_path);
    ClassDB::bind_method(D_METHOD("get_return_map_button_path"), &RoomController::get_return_map_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "return_map_button_path"),
                 "set_return_map_button_path", "get_return_map_button_path");

    ClassDB::bind_method(D_METHOD("set_room_status_label_path", "path"), &RoomController::set_room_status_label_path);
    ClassDB::bind_method(D_METHOD("get_room_status_label_path"), &RoomController::get_room_status_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room_status_label_path"),
                 "set_room_status_label_path", "get_room_status_label_path");

    ClassDB::bind_method(D_METHOD("set_map_scene_path", "path"), &RoomController::set_map_scene_path);
    ClassDB::bind_method(D_METHOD("get_map_scene_path"), &RoomController::get_map_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "map_scene_path"),
                 "set_map_scene_path", "get_map_scene_path");

    // Métodos públicos y callbacks
    ClassDB::bind_method(D_METHOD("refresh_room_status"), &RoomController::refresh_room_status);
    ClassDB::bind_method(D_METHOD("resolve_current_room"), &RoomController::resolve_current_room);
    ClassDB::bind_method(D_METHOD("_on_room_progress_changed", "changed_room_id"),
                         &RoomController::_on_room_progress_changed);
    ClassDB::bind_method(D_METHOD("_on_room_resolved", "resolved_room_id"),
                         &RoomController::_on_room_resolved);
    ClassDB::bind_method(D_METHOD("_on_return_map_pressed"),
                         &RoomController::_on_return_map_pressed);
}

GameBridge* RoomController::resolve_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

void RoomController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    GameBridge* bridge = resolve_bridge();
    if (bridge != nullptr) {
        // Registramos en DeSiGNAR que el jugador está dentro de esta habitación
        bridge->set_current_room_id(this->room_id);
        bridge->connect("room_progress_changed", Callable(this, "_on_room_progress_changed"));
        bridge->connect("room_resolved", Callable(this, "_on_room_resolved"));
    }

    // Conectar el botón de regreso al Mapa de Nivel
    if (!this->return_map_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->return_map_button_path))) {
            btn->connect("pressed", Callable(this, "_on_return_map_pressed"));
        }
    }

    refresh_room_status();
}

void RoomController::refresh_room_status() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr || this->room_status_label_path.is_empty()) {
        return;
    }

    Label* lbl = Object::cast_to<Label>(get_node_or_null(this->room_status_label_path));
    if (lbl == nullptr) {
        return;
    }

    Dictionary info = bridge->get_room_info(this->room_id);
    if (!bool(info.get("valid", false))) {
        return;
    }

    String room_name = String(info.get("name", ""));
    bool resolved = bool(info.get("resolved", false));
    int collected = int(info.get("clues_collected", 0));
    int required = int(info.get("clues_required", 0));

    if (resolved) {
        String text = room_name + String("  |  RESUELTA ✓");
        lbl->set_text(text);
        lbl->add_theme_color_override("font_color", Color(0.55f, 1.0f, 0.65f, 1.0f));
    } else {
        String text = room_name;
        if (required > 0) {
            text += String("  |  Pistas: ") +
                    String::num_int64(collected) + String("/") + String::num_int64(required);
        }
        text += String("  |  WASD / Flechas: Explorar");
        lbl->set_text(text);
        lbl->add_theme_color_override("font_color", Color(0.95f, 0.86f, 0.64f, 1.0f));
    }
}

bool RoomController::resolve_current_room() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return false;
    }
    return bridge->mark_room_resolved(this->room_id);
}

void RoomController::_on_room_progress_changed(int changed_room_id) {
    if (changed_room_id == this->room_id) {
        refresh_room_status();
    }
}

void RoomController::_on_room_resolved(int resolved_room_id) {
    if (resolved_room_id == this->room_id) {
        refresh_room_status();
    }
}

void RoomController::_on_return_map_pressed() {
    GameBridge* bridge = resolve_bridge();
    if (bridge != nullptr) {
        bridge->set_current_room_id(0);
    }

    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->map_scene_path.is_empty()) {
        tree->change_scene_to_file(this->map_scene_path);
    }
}

// ---- Getters / Setters ----

void RoomController::set_room_id(int p_id) { this->room_id = p_id; }
int RoomController::get_room_id() const { return this->room_id; }

void RoomController::set_game_bridge_path(const NodePath& p_path) { this->game_bridge_path = p_path; }
NodePath RoomController::get_game_bridge_path() const { return this->game_bridge_path; }

void RoomController::set_return_map_button_path(const NodePath& p_path) { this->return_map_button_path = p_path; }
NodePath RoomController::get_return_map_button_path() const { return this->return_map_button_path; }

void RoomController::set_room_status_label_path(const NodePath& p_path) { this->room_status_label_path = p_path; }
NodePath RoomController::get_room_status_label_path() const { return this->room_status_label_path; }

void RoomController::set_map_scene_path(const String& p_path) { this->map_scene_path = p_path; }
String RoomController::get_map_scene_path() const { return this->map_scene_path; }
