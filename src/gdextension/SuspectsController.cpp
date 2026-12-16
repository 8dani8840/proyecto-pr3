#include "SuspectsController.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>

using namespace godot;

SuspectsController::SuspectsController() {
    this->game_bridge_path = NodePath();

    this->name_label_path = NodePath();
    this->role_label_path = NodePath();
    this->statement_label_path = NodePath();
    this->key_fact_label_path = NodePath();
    this->counter_label_path = NodePath();

    this->prev_button_path = NodePath();
    this->next_button_path = NodePath();
    this->back_button_path = NodePath();
    this->back_scene_path = String("res://scenes/MainScene.tscn");

    this->suspect1_button_path = NodePath();
    this->suspect2_button_path = NodePath();
    this->suspect3_button_path = NodePath();

    this->selector_button_paths.clear();
    this->current_index = 0;
}

void SuspectsController::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &SuspectsController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &SuspectsController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_name_label_path", "path"), &SuspectsController::set_name_label_path);
    ClassDB::bind_method(D_METHOD("get_name_label_path"), &SuspectsController::get_name_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "name_label_path"),
                 "set_name_label_path", "get_name_label_path");

    ClassDB::bind_method(D_METHOD("set_role_label_path", "path"), &SuspectsController::set_role_label_path);
    ClassDB::bind_method(D_METHOD("get_role_label_path"), &SuspectsController::get_role_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "role_label_path"),
                 "set_role_label_path", "get_role_label_path");

    ClassDB::bind_method(D_METHOD("set_statement_label_path", "path"), &SuspectsController::set_statement_label_path);
    ClassDB::bind_method(D_METHOD("get_statement_label_path"), &SuspectsController::get_statement_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "statement_label_path"),
                 "set_statement_label_path", "get_statement_label_path");

    ClassDB::bind_method(D_METHOD("set_key_fact_label_path", "path"), &SuspectsController::set_key_fact_label_path);
    ClassDB::bind_method(D_METHOD("get_key_fact_label_path"), &SuspectsController::get_key_fact_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "key_fact_label_path"),
                 "set_key_fact_label_path", "get_key_fact_label_path");

    ClassDB::bind_method(D_METHOD("set_counter_label_path", "path"), &SuspectsController::set_counter_label_path);
    ClassDB::bind_method(D_METHOD("get_counter_label_path"), &SuspectsController::get_counter_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "counter_label_path"),
                 "set_counter_label_path", "get_counter_label_path");

    ClassDB::bind_method(D_METHOD("set_prev_button_path", "path"), &SuspectsController::set_prev_button_path);
    ClassDB::bind_method(D_METHOD("get_prev_button_path"), &SuspectsController::get_prev_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "prev_button_path"),
                 "set_prev_button_path", "get_prev_button_path");

    ClassDB::bind_method(D_METHOD("set_next_button_path", "path"), &SuspectsController::set_next_button_path);
    ClassDB::bind_method(D_METHOD("get_next_button_path"), &SuspectsController::get_next_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "next_button_path"),
                 "set_next_button_path", "get_next_button_path");

    ClassDB::bind_method(D_METHOD("set_back_button_path", "path"), &SuspectsController::set_back_button_path);
    ClassDB::bind_method(D_METHOD("get_back_button_path"), &SuspectsController::get_back_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "back_button_path"),
                 "set_back_button_path", "get_back_button_path");

    ClassDB::bind_method(D_METHOD("set_back_scene_path", "path"), &SuspectsController::set_back_scene_path);
    ClassDB::bind_method(D_METHOD("get_back_scene_path"), &SuspectsController::get_back_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "back_scene_path"),
                 "set_back_scene_path", "get_back_scene_path");

    ClassDB::bind_method(D_METHOD("set_suspect1_button_path", "path"), &SuspectsController::set_suspect1_button_path);
    ClassDB::bind_method(D_METHOD("get_suspect1_button_path"), &SuspectsController::get_suspect1_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "suspect1_button_path"),
                 "set_suspect1_button_path", "get_suspect1_button_path");

    ClassDB::bind_method(D_METHOD("set_suspect2_button_path", "path"), &SuspectsController::set_suspect2_button_path);
    ClassDB::bind_method(D_METHOD("get_suspect2_button_path"), &SuspectsController::get_suspect2_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "suspect2_button_path"),
                 "set_suspect2_button_path", "get_suspect2_button_path");

    ClassDB::bind_method(D_METHOD("set_suspect3_button_path", "path"), &SuspectsController::set_suspect3_button_path);
    ClassDB::bind_method(D_METHOD("get_suspect3_button_path"), &SuspectsController::get_suspect3_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "suspect3_button_path"),
                 "set_suspect3_button_path", "get_suspect3_button_path");

    // Métodos públicos y callbacks
    ClassDB::bind_method(D_METHOD("show_suspect_at", "index"), &SuspectsController::show_suspect_at);
    ClassDB::bind_method(D_METHOD("_on_prev_pressed"), &SuspectsController::_on_prev_pressed);
    ClassDB::bind_method(D_METHOD("_on_next_pressed"), &SuspectsController::_on_next_pressed);
    ClassDB::bind_method(D_METHOD("_on_select_suspect", "index"), &SuspectsController::_on_select_suspect);
    ClassDB::bind_method(D_METHOD("_on_back_pressed"), &SuspectsController::_on_back_pressed);

    // Señal emitida al cambiar de sospechoso visible
    ADD_SIGNAL(MethodInfo("suspect_selected",
                          PropertyInfo(Variant::STRING, "id"),
                          PropertyInfo(Variant::STRING, "nombre")));
}

GameBridge* SuspectsController::resolve_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

void SuspectsController::rebuild_selector_buttons() {
    // Almacenamos las rutas de los 3 botones en un Designar::DynArray (sin STL)
    this->selector_button_paths.clear();
    this->selector_button_paths.append(this->suspect1_button_path);
    this->selector_button_paths.append(this->suspect2_button_path);
    this->selector_button_paths.append(this->suspect3_button_path);
}

void SuspectsController::update_selector_highlight() {
    for (Designar::nat_t i = 0; i < this->selector_button_paths.size(); ++i) {
        const NodePath& path = this->selector_button_paths[i];
        if (path.is_empty()) {
            continue;
        }
        Button* btn = Object::cast_to<Button>(get_node_or_null(path));
        if (btn == nullptr) {
            continue;
        }
        if (static_cast<int>(i) == this->current_index) {
            btn->set_modulate(Color(1.0f, 0.90f, 0.55f, 1.0f));
        } else {
            btn->set_modulate(Color(0.75f, 0.75f, 0.78f, 0.85f));
        }
    }
}

void SuspectsController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // 1. Conectar botones Anterior / Siguiente / Volver
    if (!this->prev_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->prev_button_path))) {
            btn->connect("pressed", Callable(this, "_on_prev_pressed"));
        }
    }

    if (!this->next_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->next_button_path))) {
            btn->connect("pressed", Callable(this, "_on_next_pressed"));
        }
    }

    if (!this->back_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->back_button_path))) {
            btn->connect("pressed", Callable(this, "_on_back_pressed"));
        }
    }

    // 2. Poblar el DynArray de botones directos y asignar sus nombres desde DeSiGNAR
    rebuild_selector_buttons();
    GameBridge* bridge = resolve_bridge();

    for (Designar::nat_t i = 0; i < this->selector_button_paths.size(); ++i) {
        const NodePath& path = this->selector_button_paths[i];
        if (path.is_empty()) {
            continue;
        }
        Button* btn = Object::cast_to<Button>(get_node_or_null(path));
        if (btn == nullptr) {
            continue;
        }

        int idx = static_cast<int>(i);
        btn->connect("pressed", Callable(this, "_on_select_suspect").bind(idx));

        if (bridge != nullptr) {
            Dictionary info = bridge->get_suspect_by_index(idx);
            if (bool(info.get("valid", false))) {
                btn->set_text(String(info.get("nombre", "")));
            }
        }
    }

    // 3. Mostrar el primer sospechoso (Kael, índice 0) al abrir la pantalla
    show_suspect_at(0);
}

void SuspectsController::show_suspect_at(int index) {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return;
    }

    int total = bridge->get_total_suspects();
    if (total <= 0) {
        return;
    }

    // Navegación circular segura dentro del rango [0, total - 1]
    if (index < 0) {
        index = total - 1;
    } else if (index >= total) {
        index = 0;
    }

    Dictionary info = bridge->get_suspect_by_index(index);
    if (!bool(info.get("valid", false))) {
        return;
    }

    this->current_index = index;

    String id = String(info.get("id", ""));
    String nombre = String(info.get("nombre", ""));
    String rol = String(info.get("rol", ""));
    String declaracion = String(info.get("declaracion", ""));
    String dato_clave = String(info.get("dato_clave", ""));

    // Actualizar cada Label de la ficha en Godot
    if (!this->name_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->name_label_path))) {
            lbl->set_text(nombre);
        }
    }

    if (!this->role_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->role_label_path))) {
            lbl->set_text(String("Rol: ") + rol);
        }
    }

    if (!this->statement_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->statement_label_path))) {
            lbl->set_text(String("Dice: \"") + declaracion + String("\""));
        }
    }

    if (!this->key_fact_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->key_fact_label_path))) {
            lbl->set_text(String("Dato clave: ") + dato_clave);
        }
    }

    if (!this->counter_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->counter_label_path))) {
            lbl->set_text(
                String("Sospechoso ") + String::num_int64(this->current_index + 1) +
                String(" de ") + String::num_int64(total)
            );
        }
    }

    update_selector_highlight();
    emit_signal("suspect_selected", id, nombre);
}

void SuspectsController::_on_prev_pressed() {
    show_suspect_at(this->current_index - 1);
}

void SuspectsController::_on_next_pressed() {
    show_suspect_at(this->current_index + 1);
}

void SuspectsController::_on_select_suspect(int index) {
    show_suspect_at(index);
}

void SuspectsController::_on_back_pressed() {
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->back_scene_path.is_empty()) {
        tree->change_scene_to_file(this->back_scene_path);
    }
}

// ---- Getters / Setters ----

void SuspectsController::set_game_bridge_path(const NodePath& p_path) { this->game_bridge_path = p_path; }
NodePath SuspectsController::get_game_bridge_path() const { return this->game_bridge_path; }

void SuspectsController::set_name_label_path(const NodePath& p_path) { this->name_label_path = p_path; }
NodePath SuspectsController::get_name_label_path() const { return this->name_label_path; }

void SuspectsController::set_role_label_path(const NodePath& p_path) { this->role_label_path = p_path; }
NodePath SuspectsController::get_role_label_path() const { return this->role_label_path; }

void SuspectsController::set_statement_label_path(const NodePath& p_path) { this->statement_label_path = p_path; }
NodePath SuspectsController::get_statement_label_path() const { return this->statement_label_path; }

void SuspectsController::set_key_fact_label_path(const NodePath& p_path) { this->key_fact_label_path = p_path; }
NodePath SuspectsController::get_key_fact_label_path() const { return this->key_fact_label_path; }

void SuspectsController::set_counter_label_path(const NodePath& p_path) { this->counter_label_path = p_path; }
NodePath SuspectsController::get_counter_label_path() const { return this->counter_label_path; }

void SuspectsController::set_prev_button_path(const NodePath& p_path) { this->prev_button_path = p_path; }
NodePath SuspectsController::get_prev_button_path() const { return this->prev_button_path; }

void SuspectsController::set_next_button_path(const NodePath& p_path) { this->next_button_path = p_path; }
NodePath SuspectsController::get_next_button_path() const { return this->next_button_path; }

void SuspectsController::set_back_button_path(const NodePath& p_path) { this->back_button_path = p_path; }
NodePath SuspectsController::get_back_button_path() const { return this->back_button_path; }

void SuspectsController::set_back_scene_path(const String& p_path) { this->back_scene_path = p_path; }
String SuspectsController::get_back_scene_path() const { return this->back_scene_path; }

void SuspectsController::set_suspect1_button_path(const NodePath& p_path) { this->suspect1_button_path = p_path; }
NodePath SuspectsController::get_suspect1_button_path() const { return this->suspect1_button_path; }

void SuspectsController::set_suspect2_button_path(const NodePath& p_path) { this->suspect2_button_path = p_path; }
NodePath SuspectsController::get_suspect2_button_path() const { return this->suspect2_button_path; }

void SuspectsController::set_suspect3_button_path(const NodePath& p_path) { this->suspect3_button_path = p_path; }
NodePath SuspectsController::get_suspect3_button_path() const { return this->suspect3_button_path; }
