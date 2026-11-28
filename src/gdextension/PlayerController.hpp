#ifndef PLAYER_CONTROLLER_HPP
#define PLAYER_CONTROLLER_HPP

// PlayerController.hpp — Controlador 2D nativo en C++17 (CharacterBody2D)
// Maneja movimiento por la mansión, colisiones y detección de zonas InteractableZone.
#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/sprite2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;
class InteractableZone;

class PlayerController : public godot::CharacterBody2D {
    GDCLASS(PlayerController, godot::CharacterBody2D)

private:
    float move_speed;
    godot::NodePath game_bridge_path;
    godot::NodePath interaction_area_path;
    godot::NodePath prompt_label_path;
    godot::NodePath sprite_path;
    godot::String interact_action;

    bool interact_key_was_pressed;
    godot::String current_object_id;

    GameBridge* resolve_bridge() const;
    godot::Area2D* resolve_interaction_area() const;
    godot::Label* resolve_prompt_label() const;
    godot::Sprite2D* resolve_sprite() const;
    InteractableZone* find_nearest_interactable() const;
    void update_prompt(InteractableZone* zone);

protected:
    static void _bind_methods();

public:
    PlayerController();
    ~PlayerController() override = default;

    void _ready() override;
    void _physics_process(double delta) override;

    // Propiedades exportadas al Inspector de Godot
    void set_move_speed(float p_speed);
    float get_move_speed() const;

    void set_game_bridge_path(const godot::NodePath& p_path);
    godot::NodePath get_game_bridge_path() const;

    void set_interaction_area_path(const godot::NodePath& p_path);
    godot::NodePath get_interaction_area_path() const;

    void set_prompt_label_path(const godot::NodePath& p_path);
    godot::NodePath get_prompt_label_path() const;

    void set_sprite_path(const godot::NodePath& p_path);
    godot::NodePath get_sprite_path() const;

    void set_interact_action(const godot::String& p_action);
    godot::String get_interact_action() const;

    // Acción manual (por si se dispara desde un botón en pantalla)
    bool trigger_interaction();
    godot::String get_current_object_id() const;
};

#endif // PLAYER_CONTROLLER_HPP
