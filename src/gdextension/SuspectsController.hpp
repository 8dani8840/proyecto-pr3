#ifndef SUSPECTS_CONTROLLER_HPP
#define SUSPECTS_CONTROLLER_HPP

// ============================================================================
// SuspectsController.hpp
// Controlador nativo en C++17 (GDExtension, Godot 4.7) para la pantalla
// "Info de los sospechosos" (Sospechosos.tscn).
//
// Consulta los 3 sospechosos (Kael, Alice y Damian) directamente desde
// GameBridge (respaldado por DynArray + SeparateChainingHashTable + DLList
// de DeSiGNAR) y actualiza los nodos de UI de Godot 4.7.
// ============================================================================

#include <array.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;

class SuspectsController : public godot::Control {
    GDCLASS(SuspectsController, godot::Control)

private:
    godot::NodePath game_bridge_path;

    // Labels de la ficha detallada del sospechoso seleccionado
    godot::NodePath name_label_path;
    godot::NodePath role_label_path;
    godot::NodePath statement_label_path;
    godot::NodePath key_fact_label_path;
    godot::NodePath counter_label_path;

    // Botones de navegacion secuencial y regreso al menu
    godot::NodePath prev_button_path;
    godot::NodePath next_button_path;
    godot::NodePath back_button_path;
    godot::String back_scene_path;

    // Botones directos para los 3 sospechosos (Kael = 0, Alice = 1, Damian = 2)
    godot::NodePath suspect1_button_path;
    godot::NodePath suspect2_button_path;
    godot::NodePath suspect3_button_path;

    // Coleccion DeSiGNAR con las rutas de los botones de seleccion rapida
    Designar::DynArray<godot::NodePath> selector_button_paths;

    // Indice del sospechoso actualmente visible (0..2)
    int current_index;

    GameBridge* resolve_bridge() const;
    void rebuild_selector_buttons();
    void update_selector_highlight();

protected:
    static void _bind_methods();

public:
    SuspectsController();
    ~SuspectsController() override = default;

    void _ready() override;

    // Muestra en la UI el sospechoso ubicado en el indice indicado (0..2)
    void show_suspect_at(int index);

    // Callbacks conectados a los botones de Godot
    void _on_prev_pressed();
    void _on_next_pressed();
    void _on_select_suspect(int index);
    void _on_back_pressed();

    // Propiedades exportadas al Inspector de Godot
    void set_game_bridge_path(const godot::NodePath& p_path);
    godot::NodePath get_game_bridge_path() const;

    void set_name_label_path(const godot::NodePath& p_path);
    godot::NodePath get_name_label_path() const;

    void set_role_label_path(const godot::NodePath& p_path);
    godot::NodePath get_role_label_path() const;

    void set_statement_label_path(const godot::NodePath& p_path);
    godot::NodePath get_statement_label_path() const;

    void set_key_fact_label_path(const godot::NodePath& p_path);
    godot::NodePath get_key_fact_label_path() const;

    void set_counter_label_path(const godot::NodePath& p_path);
    godot::NodePath get_counter_label_path() const;

    void set_prev_button_path(const godot::NodePath& p_path);
    godot::NodePath get_prev_button_path() const;

    void set_next_button_path(const godot::NodePath& p_path);
    godot::NodePath get_next_button_path() const;

    void set_back_button_path(const godot::NodePath& p_path);
    godot::NodePath get_back_button_path() const;

    void set_back_scene_path(const godot::String& p_path);
    godot::String get_back_scene_path() const;

    void set_suspect1_button_path(const godot::NodePath& p_path);
    godot::NodePath get_suspect1_button_path() const;

    void set_suspect2_button_path(const godot::NodePath& p_path);
    godot::NodePath get_suspect2_button_path() const;

    void set_suspect3_button_path(const godot::NodePath& p_path);
    godot::NodePath get_suspect3_button_path() const;
};

#endif // SUSPECTS_CONTROLLER_HPP
