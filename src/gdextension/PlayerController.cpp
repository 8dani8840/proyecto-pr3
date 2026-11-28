#include "PlayerController.hpp"
#include "GameBridge.hpp"
#include "InteractableZone.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <limits>

using namespace godot;

PlayerController::PlayerController() {
    this->move_speed = 210.0f;
    this->game_bridge_path = NodePath();
    this->interaction_area_path = NodePath();
    this->prompt_label_path = NodePath();
    this->sprite_path = NodePath();
    this->interact_action = String("ui_accept");
    this->interact_key_was_pressed = false;
    this->current_object_id = String("");
}

void PlayerController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_move_speed", "speed"), &PlayerController::set_move_speed);
    ClassDB::bind_method(D_METHOD("get_move_speed"), &PlayerController::get_move_speed);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "move_speed", PROPERTY_HINT_RANGE, "20,600,5"),
                 "set_move_speed", "get_move_speed");

    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &PlayerController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &PlayerController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_interaction_area_path", "path"), &PlayerController::set_interaction_area_path);
    ClassDB::bind_method(D_METHOD("get_interaction_area_path"), &PlayerController::get_interaction_area_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "interaction_area_path"),
                 "set_interaction_area_path", "get_interaction_area_path");

    ClassDB::bind_method(D_METHOD("set_prompt_label_path", "path"), &PlayerController::set_prompt_label_path);
    ClassDB::bind_method(D_METHOD("get_prompt_label_path"), &PlayerController::get_prompt_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "prompt_label_path"),
                 "set_prompt_label_path", "get_prompt_label_path");

    ClassDB::bind_method(D_METHOD("set_sprite_path", "path"), &PlayerController::set_sprite_path);
    ClassDB::bind_method(D_METHOD("get_sprite_path"), &PlayerController::get_sprite_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "sprite_path"),
                 "set_sprite_path", "get_sprite_path");

    ClassDB::bind_method(D_METHOD("set_interact_action", "action"), &PlayerController::set_interact_action);
    ClassDB::bind_method(D_METHOD("get_interact_action"), &PlayerController::get_interact_action);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "interact_action"),
                 "set_interact_action", "get_interact_action");

    ClassDB::bind_method(D_METHOD("trigger_interaction"), &PlayerController::trigger_interaction);
    ClassDB::bind_method(D_METHOD("get_current_object_id"), &PlayerController::get_current_object_id);

    ADD_SIGNAL(MethodInfo("nearby_interactable_changed",
                          PropertyInfo(Variant::STRING, "object_id"),
                          PropertyInfo(Variant::STRING, "prompt")));
}

void PlayerController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }
    Label* label = resolve_prompt_label();
    if (label != nullptr) {
        label->set_visible(false);
    }
}

GameBridge* PlayerController::resolve_bridge() const {
    if (game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(game_bridge_path));
}

Area2D* PlayerController::resolve_interaction_area() const {
    if (!interaction_area_path.is_empty()) {
        return Object::cast_to<Area2D>(get_node_or_null(interaction_area_path));
    }
    return Object::cast_to<Area2D>(get_node_or_null(NodePath("InteractionArea")));
}

Label* PlayerController::resolve_prompt_label() const {
    if (prompt_label_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<Label>(get_node_or_null(prompt_label_path));
}

Sprite2D* PlayerController::resolve_sprite() const {
    if (!sprite_path.is_empty()) {
        return Object::cast_to<Sprite2D>(get_node_or_null(sprite_path));
    }
    return Object::cast_to<Sprite2D>(get_node_or_null(NodePath("Sprite2D")));
}

InteractableZone* PlayerController::find_nearest_interactable() const {
    Area2D* sensor = resolve_interaction_area();
    if (sensor == nullptr) {
        return nullptr;
    }

    TypedArray<Area2D> areas = sensor->get_overlapping_areas();
    InteractableZone* nearest = nullptr;
    real_t best_dist_sq = std::numeric_limits<real_t>::max();
    Vector2 my_pos = get_global_position();

    for (int i = 0; i < areas.size(); ++i) {
        InteractableZone* zone = Object::cast_to<InteractableZone>(areas[i]);
        if (zone == nullptr || zone->get_object_id().is_empty()) {
            continue;
        }
        real_t d2 = my_pos.distance_squared_to(zone->get_global_position());
        if (d2 < best_dist_sq) {
            best_dist_sq = d2;
            nearest = zone;
        }
    }
    return nearest;
}

void PlayerController::update_prompt(InteractableZone* zone) {
    String new_id = (zone != nullptr) ? zone->get_object_id() : String("");
    String prompt("");

    if (zone != nullptr) {
        if (!zone->get_custom_prompt().is_empty()) {
            prompt = zone->get_custom_prompt();
        } else {
            GameBridge* bridge = resolve_bridge();
            if (bridge != nullptr) {
                prompt = bridge->get_interactable_prompt(new_id);
            } else {
                prompt = String("[E] ") + new_id;
            }
        }
    }

    Label* label = resolve_prompt_label();
    if (label != nullptr) {
        label->set_text(prompt);
        label->set_visible(!prompt.is_empty());
    }

    if (new_id != current_object_id) {
        current_object_id = new_id;
        emit_signal("nearby_interactable_changed", current_object_id, prompt);
    }
}

void PlayerController::_physics_process(double /*delta*/) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    Input* input = Input::get_singleton();
    if (input == nullptr) {
        return;
    }

    // Movimiento en 8 direcciones con flechas (ui_*) o WASD sin requerir InputMap extra
    Vector2 dir(0.0f, 0.0f);
    if (input->is_action_pressed("ui_right") || input->is_physical_key_pressed(KEY_D)) {
        dir.x += 1.0f;
    }
    if (input->is_action_pressed("ui_left") || input->is_physical_key_pressed(KEY_A)) {
        dir.x -= 1.0f;
    }
    if (input->is_action_pressed("ui_down") || input->is_physical_key_pressed(KEY_S)) {
        dir.y += 1.0f;
    }
    if (input->is_action_pressed("ui_up") || input->is_physical_key_pressed(KEY_W)) {
        dir.y -= 1.0f;
    }

    if (dir.length_squared() > 0.0f) {
        dir = dir.normalized();
        if (Sprite2D* sprite = resolve_sprite()) {
            if (dir.x < -0.01f) {
                sprite->set_flip_h(true);
            } else if (dir.x > 0.01f) {
                sprite->set_flip_h(false);
            }
        }
    }

    set_velocity(dir * move_speed);
    move_and_slide();

    // Detectar zona interactiva más cercana
    InteractableZone* nearest = find_nearest_interactable();
    update_prompt(nearest);

    // Disparo por flanco de tecla E, Espacio o acción configurada (ej. ui_accept)
    bool pressed_now = input->is_physical_key_pressed(KEY_E) ||
                       input->is_physical_key_pressed(KEY_SPACE) ||
                       (!interact_action.is_empty() && input->is_action_pressed(interact_action));
    if (pressed_now && !interact_key_was_pressed) {
        trigger_interaction();
    }
    interact_key_was_pressed = pressed_now;
}

bool PlayerController::trigger_interaction() {
    if (current_object_id.is_empty()) {
        return false;
    }
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return false;
    }
    Dictionary res = bridge->interact_with(current_object_id);
    // Refrescar prompt (ej. "(Examinado)")
    update_prompt(find_nearest_interactable());
    return res.get("success", false);
}

void PlayerController::set_move_speed(float p_speed) { move_speed = p_speed; }
float PlayerController::get_move_speed() const { return move_speed; }

void PlayerController::set_game_bridge_path(const NodePath& p_path) { game_bridge_path = p_path; }
NodePath PlayerController::get_game_bridge_path() const { return game_bridge_path; }

void PlayerController::set_interaction_area_path(const NodePath& p_path) { interaction_area_path = p_path; }
NodePath PlayerController::get_interaction_area_path() const { return interaction_area_path; }

void PlayerController::set_prompt_label_path(const NodePath& p_path) { prompt_label_path = p_path; }
NodePath PlayerController::get_prompt_label_path() const { return prompt_label_path; }

void PlayerController::set_sprite_path(const NodePath& p_path) { sprite_path = p_path; }
NodePath PlayerController::get_sprite_path() const { return sprite_path; }

void PlayerController::set_interact_action(const String& p_action) { interact_action = p_action; }
String PlayerController::get_interact_action() const { return interact_action; }

String PlayerController::get_current_object_id() const { return current_object_id; }
