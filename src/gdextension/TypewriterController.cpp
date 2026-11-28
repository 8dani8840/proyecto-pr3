#include "TypewriterController.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/callable.hpp>

using namespace godot;

TypewriterController::TypewriterController() {
    this->game_bridge_path = NodePath();
    this->text_label_path = NodePath();
    this->hint_label_path = NodePath();
    this->back_button_path = NodePath();

    this->content_mode = String("intro");
    this->next_scene_path = String("res://scenes/Habitacion1.tscn");
    this->back_scene_path = String("res://scenes/MainScene.tscn");

    this->chars_per_second = 34.0f;
    this->auto_advance_delay = 1.5f;
    this->auto_advance = false;

    this->total_chars = 0;
    this->elapsed_chars = 0.0f;
    this->post_finish_timer = 0.0f;
    this->typing_finished = false;
    this->scene_transitioned = false;
}

void TypewriterController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &TypewriterController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &TypewriterController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_text_label_path", "path"), &TypewriterController::set_text_label_path);
    ClassDB::bind_method(D_METHOD("get_text_label_path"), &TypewriterController::get_text_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "text_label_path"),
                 "set_text_label_path", "get_text_label_path");

    ClassDB::bind_method(D_METHOD("set_hint_label_path", "path"), &TypewriterController::set_hint_label_path);
    ClassDB::bind_method(D_METHOD("get_hint_label_path"), &TypewriterController::get_hint_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "hint_label_path"),
                 "set_hint_label_path", "get_hint_label_path");

    ClassDB::bind_method(D_METHOD("set_back_button_path", "path"), &TypewriterController::set_back_button_path);
    ClassDB::bind_method(D_METHOD("get_back_button_path"), &TypewriterController::get_back_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "back_button_path"),
                 "set_back_button_path", "get_back_button_path");

    ClassDB::bind_method(D_METHOD("set_content_mode", "mode"), &TypewriterController::set_content_mode);
    ClassDB::bind_method(D_METHOD("get_content_mode"), &TypewriterController::get_content_mode);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "content_mode"),
                 "set_content_mode", "get_content_mode");

    ClassDB::bind_method(D_METHOD("set_next_scene_path", "path"), &TypewriterController::set_next_scene_path);
    ClassDB::bind_method(D_METHOD("get_next_scene_path"), &TypewriterController::get_next_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "next_scene_path"),
                 "set_next_scene_path", "get_next_scene_path");

    ClassDB::bind_method(D_METHOD("set_back_scene_path", "path"), &TypewriterController::set_back_scene_path);
    ClassDB::bind_method(D_METHOD("get_back_scene_path"), &TypewriterController::get_back_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "back_scene_path"),
                 "set_back_scene_path", "get_back_scene_path");

    ClassDB::bind_method(D_METHOD("set_chars_per_second", "cps"), &TypewriterController::set_chars_per_second);
    ClassDB::bind_method(D_METHOD("get_chars_per_second"), &TypewriterController::get_chars_per_second);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "chars_per_second", PROPERTY_HINT_RANGE, "5,120,1"),
                 "set_chars_per_second", "get_chars_per_second");

    ClassDB::bind_method(D_METHOD("set_auto_advance_delay", "delay"), &TypewriterController::set_auto_advance_delay);
    ClassDB::bind_method(D_METHOD("get_auto_advance_delay"), &TypewriterController::get_auto_advance_delay);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "auto_advance_delay", PROPERTY_HINT_RANGE, "0,10,0.2"),
                 "set_auto_advance_delay", "get_auto_advance_delay");

    ClassDB::bind_method(D_METHOD("set_auto_advance", "enabled"), &TypewriterController::set_auto_advance);
    ClassDB::bind_method(D_METHOD("get_auto_advance"), &TypewriterController::get_auto_advance);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_advance"),
                 "set_auto_advance", "get_auto_advance");

    ClassDB::bind_method(D_METHOD("_on_back_pressed"), &TypewriterController::_on_back_pressed);
}

GameBridge* TypewriterController::resolve_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

void TypewriterController::advance_to_next_scene() {
    if (this->scene_transitioned || this->next_scene_path.is_empty()) {
        return;
    }
    SceneTree* tree = get_tree();
    if (tree != nullptr) {
        this->scene_transitioned = true;
        tree->change_scene_to_file(this->next_scene_path);
    }
}

void TypewriterController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Conectar botón de regreso al Menú Principal si está presente
    if (!this->back_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->back_button_path))) {
            btn->connect("pressed", Callable(this, "_on_back_pressed"));
        }
    }

    // Ocultar aviso de continuación hasta que termine el texto
    if (!this->hint_label_path.is_empty()) {
        if (Label* hint = Object::cast_to<Label>(get_node_or_null(this->hint_label_path))) {
            hint->set_visible(false);
        }
    }

    // Consultar texto desde el backend C++ (DeSiGNAR)
    String full_text("");
    GameBridge* bridge = resolve_bridge();
    if (bridge != nullptr) {
        if (this->content_mode == String("suspects")) {
            full_text = bridge->get_suspects_text();
        } else {
            full_text = bridge->get_intro_text();
        }
    }

    if (!this->text_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->text_label_path))) {
            lbl->set_text(full_text);
            lbl->set_visible_characters(0);
            this->total_chars = lbl->get_total_character_count();
        }
    }

    this->elapsed_chars = 0.0f;
    this->post_finish_timer = 0.0f;
    this->typing_finished = (this->total_chars <= 0);
    this->scene_transitioned = false;
}

void TypewriterController::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint() || this->scene_transitioned) {
        return;
    }

    if (!this->typing_finished) {
        this->elapsed_chars += static_cast<float>(delta) * this->chars_per_second;
        int visible = static_cast<int>(this->elapsed_chars);

        if (visible >= this->total_chars) {
            visible = this->total_chars;
            this->typing_finished = true;

            if (!this->hint_label_path.is_empty()) {
                if (Label* hint = Object::cast_to<Label>(get_node_or_null(this->hint_label_path))) {
                    hint->set_visible(true);
                }
            }
        }

        if (!this->text_label_path.is_empty()) {
            if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->text_label_path))) {
                lbl->set_visible_characters(visible);
            }
        }
        return;
    }

    // Tras finalizar el texto en la intro, avanzar automáticamente tras una breve pausa
    if (this->auto_advance) {
        this->post_finish_timer += static_cast<float>(delta);
        if (this->post_finish_timer >= this->auto_advance_delay) {
            advance_to_next_scene();
        }
    }
}

void TypewriterController::_input(const Ref<InputEvent>& event) {
    if (Engine::get_singleton()->is_editor_hint() || this->scene_transitioned) {
        return;
    }
    if (event.is_null()) {
        return;
    }

    bool triggered = false;
    Ref<InputEventKey> key_event = event;
    if (key_event.is_valid() && key_event->is_pressed() && !key_event->is_echo()) {
        triggered = true;
    }

    Ref<InputEventMouseButton> mouse_event = event;
    if (mouse_event.is_valid() && mouse_event->is_pressed()) {
        triggered = true;
    }

    if (!triggered) {
        return;
    }

    // En modo intro: cualquier tecla o clic avanza inmediatamente a Habitacion1
    if (this->auto_advance && !this->next_scene_path.is_empty()) {
        advance_to_next_scene();
        return;
    }

    // En modo sospechosos: si aún se está escribiendo y pulsa Espacio/Enter, completar el texto
    if (!this->typing_finished && key_event.is_valid()) {
        Key code = key_event->get_keycode();
        if (code == KEY_SPACE || code == KEY_ENTER || code == KEY_KP_ENTER) {
            this->elapsed_chars = static_cast<float>(this->total_chars);
            this->typing_finished = true;
            if (!this->text_label_path.is_empty()) {
                if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->text_label_path))) {
                    lbl->set_visible_characters(this->total_chars);
                }
            }
        }
    }
}

void TypewriterController::_on_back_pressed() {
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->back_scene_path.is_empty()) {
        tree->change_scene_to_file(this->back_scene_path);
    }
}

void TypewriterController::set_game_bridge_path(const NodePath& p_path) { this->game_bridge_path = p_path; }
NodePath TypewriterController::get_game_bridge_path() const { return this->game_bridge_path; }

void TypewriterController::set_text_label_path(const NodePath& p_path) { this->text_label_path = p_path; }
NodePath TypewriterController::get_text_label_path() const { return this->text_label_path; }

void TypewriterController::set_hint_label_path(const NodePath& p_path) { this->hint_label_path = p_path; }
NodePath TypewriterController::get_hint_label_path() const { return this->hint_label_path; }

void TypewriterController::set_back_button_path(const NodePath& p_path) { this->back_button_path = p_path; }
NodePath TypewriterController::get_back_button_path() const { return this->back_button_path; }

void TypewriterController::set_content_mode(const String& p_mode) { this->content_mode = p_mode; }
String TypewriterController::get_content_mode() const { return this->content_mode; }

void TypewriterController::set_next_scene_path(const String& p_path) { this->next_scene_path = p_path; }
String TypewriterController::get_next_scene_path() const { return this->next_scene_path; }

void TypewriterController::set_back_scene_path(const String& p_path) { this->back_scene_path = p_path; }
String TypewriterController::get_back_scene_path() const { return this->back_scene_path; }

void TypewriterController::set_chars_per_second(float p_cps) { this->chars_per_second = p_cps; }
float TypewriterController::get_chars_per_second() const { return this->chars_per_second; }

void TypewriterController::set_auto_advance_delay(float p_delay) { this->auto_advance_delay = p_delay; }
float TypewriterController::get_auto_advance_delay() const { return this->auto_advance_delay; }

void TypewriterController::set_auto_advance(bool p_enabled) { this->auto_advance = p_enabled; }
bool TypewriterController::get_auto_advance() const { return this->auto_advance; }
