#ifndef TYPEWRITER_CONTROLLER_HPP
#define TYPEWRITER_CONTROLLER_HPP

// TypewriterController.hpp — Controlador nativo en C++17 para pantallas
// con efecto máquina de escribir ("Info de los sospechosos" y "Comienzo").
// Obtiene los textos directamente desde GameBridge (motor C++ / DeSiGNAR).
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;

class TypewriterController : public godot::Control {
    GDCLASS(TypewriterController, godot::Control)

private:
    godot::NodePath game_bridge_path;
    godot::NodePath text_label_path;
    godot::NodePath hint_label_path;
    godot::NodePath back_button_path;

    // Modo de contenido: "intro" o "suspects"
    godot::String content_mode;
    godot::String next_scene_path;
    godot::String back_scene_path;

    float chars_per_second;
    float auto_advance_delay;
    bool auto_advance;

    // Estado interno del efecto máquina de escribir
    int total_chars;
    float elapsed_chars;
    float post_finish_timer;
    bool typing_finished;
    bool scene_transitioned;

    GameBridge* resolve_bridge() const;
    void advance_to_next_scene();

protected:
    static void _bind_methods();

public:
    TypewriterController();
    ~TypewriterController() override = default;

    void _ready() override;
    void _process(double delta) override;
    void _input(const godot::Ref<godot::InputEvent>& event) override;

    void _on_back_pressed();

    // Propiedades exportadas al Inspector de Godot
    void set_game_bridge_path(const godot::NodePath& p_path);
    godot::NodePath get_game_bridge_path() const;

    void set_text_label_path(const godot::NodePath& p_path);
    godot::NodePath get_text_label_path() const;

    void set_hint_label_path(const godot::NodePath& p_path);
    godot::NodePath get_hint_label_path() const;

    void set_back_button_path(const godot::NodePath& p_path);
    godot::NodePath get_back_button_path() const;

    void set_content_mode(const godot::String& p_mode);
    godot::String get_content_mode() const;

    void set_next_scene_path(const godot::String& p_path);
    godot::String get_next_scene_path() const;

    void set_back_scene_path(const godot::String& p_path);
    godot::String get_back_scene_path() const;

    void set_chars_per_second(float p_cps);
    float get_chars_per_second() const;

    void set_auto_advance_delay(float p_delay);
    float get_auto_advance_delay() const;

    void set_auto_advance(bool p_enabled);
    bool get_auto_advance() const;
};

#endif // TYPEWRITER_CONTROLLER_HPP
