#ifndef MENU_CONTROLLER_HPP
#define MENU_CONTROLLER_HPP

// MenuController.hpp — Controlador nativo en C++17 para el Menú Principal.
// Enlaza los botones "Jugar ahora" e "Info de los sospechosos" directamente
// con el flujo de escenas de Godot y el puente GameBridge.
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class MenuController : public godot::Control {
    GDCLASS(MenuController, godot::Control)

private:
    godot::NodePath play_button_path;
    godot::NodePath suspects_button_path;
    godot::String intro_scene_path;
    godot::String suspects_scene_path;

protected:
    static void _bind_methods();

public:
    MenuController();
    ~MenuController() override = default;

    void _ready() override;

    // Callbacks conectados a los botones del menú principal
    void _on_play_pressed();
    void _on_suspects_pressed();

    // Propiedades exportadas al Inspector de Godot
    void set_play_button_path(const godot::NodePath& p_path);
    godot::NodePath get_play_button_path() const;

    void set_suspects_button_path(const godot::NodePath& p_path);
    godot::NodePath get_suspects_button_path() const;

    void set_intro_scene_path(const godot::String& p_path);
    godot::String get_intro_scene_path() const;

    void set_suspects_scene_path(const godot::String& p_path);
    godot::String get_suspects_scene_path() const;
};

#endif // MENU_CONTROLLER_HPP
