#include "MenuController.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/callable.hpp>

using namespace godot;

MenuController::MenuController() {
    this->play_button_path = NodePath();
    this->suspects_button_path = NodePath();
    this->intro_scene_path = String("res://scenes/Comienzo.tscn");
    this->suspects_scene_path = String("res://scenes/Sospechosos.tscn");
}

void MenuController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_play_button_path", "path"), &MenuController::set_play_button_path);
    ClassDB::bind_method(D_METHOD("get_play_button_path"), &MenuController::get_play_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "play_button_path"),
                 "set_play_button_path", "get_play_button_path");

    ClassDB::bind_method(D_METHOD("set_suspects_button_path", "path"), &MenuController::set_suspects_button_path);
    ClassDB::bind_method(D_METHOD("get_suspects_button_path"), &MenuController::get_suspects_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "suspects_button_path"),
                 "set_suspects_button_path", "get_suspects_button_path");

    ClassDB::bind_method(D_METHOD("set_intro_scene_path", "path"), &MenuController::set_intro_scene_path);
    ClassDB::bind_method(D_METHOD("get_intro_scene_path"), &MenuController::get_intro_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "intro_scene_path"),
                 "set_intro_scene_path", "get_intro_scene_path");

    ClassDB::bind_method(D_METHOD("set_suspects_scene_path", "path"), &MenuController::set_suspects_scene_path);
    ClassDB::bind_method(D_METHOD("get_suspects_scene_path"), &MenuController::get_suspects_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "suspects_scene_path"),
                 "set_suspects_scene_path", "get_suspects_scene_path");

    ClassDB::bind_method(D_METHOD("_on_play_pressed"), &MenuController::_on_play_pressed);
    ClassDB::bind_method(D_METHOD("_on_suspects_pressed"), &MenuController::_on_suspects_pressed);
}

void MenuController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    if (!this->play_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->play_button_path))) {
            btn->connect("pressed", Callable(this, "_on_play_pressed"));
        }
    }

    if (!this->suspects_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->suspects_button_path))) {
            btn->connect("pressed", Callable(this, "_on_suspects_pressed"));
        }
    }
}

void MenuController::_on_play_pressed() {
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->intro_scene_path.is_empty()) {
        tree->change_scene_to_file(this->intro_scene_path);
    }
}

void MenuController::_on_suspects_pressed() {
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->suspects_scene_path.is_empty()) {
        tree->change_scene_to_file(this->suspects_scene_path);
    }
}

void MenuController::set_play_button_path(const NodePath& p_path) { this->play_button_path = p_path; }
NodePath MenuController::get_play_button_path() const { return this->play_button_path; }

void MenuController::set_suspects_button_path(const NodePath& p_path) { this->suspects_button_path = p_path; }
NodePath MenuController::get_suspects_button_path() const { return this->suspects_button_path; }

void MenuController::set_intro_scene_path(const String& p_path) { this->intro_scene_path = p_path; }
String MenuController::get_intro_scene_path() const { return this->intro_scene_path; }

void MenuController::set_suspects_scene_path(const String& p_path) { this->suspects_scene_path = p_path; }
String MenuController::get_suspects_scene_path() const { return this->suspects_scene_path; }
