#ifndef HUD_CONTROLLER_HPP
#define HUD_CONTROLLER_HPP

// HUDController.hpp - Controlador de interfaz 100% en C++17 (GDExtension, cero GDScript)
// Conecta paneles visuales de Godot (Inventario Hash, Pistas AVL, Alertas FIFO, Decisiones)
// directamente con las señales y metodos de GameBridge.
#include "structures/ValidadorUsoLinterna.hpp"
#include <array.hpp>
#include <stack.hpp>
#include <string>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/grid_container.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/tree.hpp>
#include <godot_cpp/classes/item_list.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;

class HUDController : public godot::Control {
    GDCLASS(HUDController, godot::Control)

private:
    godot::NodePath game_bridge_path;

    // Panel de Escena / Investigacion
    godot::NodePath scene_title_label_path;
    godot::NodePath scene_desc_label_path;
    godot::NodePath decisions_container_path;

    // Panel de Inventario (Tabla Hash DeSiGNAR)
    godot::NodePath inventory_panel_path;
    godot::NodePath inventory_toggle_button_path;
    godot::NodePath inventory_grid_path;
    godot::NodePath visor_pistas_path;

    // Panel de Pistas (Arbol AVL DeSiGNAR)
    godot::NodePath clue_panel_path;
    godot::NodePath clue_toggle_button_path;
    godot::NodePath clue_tree_path;
    godot::NodePath clue_list_path;

    // Alertas (Cola FIFO) e Historial (Pila LIFO)
    godot::NodePath alert_label_path;
    godot::NodePath next_alert_button_path;
    godot::NodePath history_list_path;

    // Panel de Sospechosos en partida (DLList + Tabla Hash DeSiGNAR)
    godot::NodePath suspects_panel_path;
    godot::NodePath suspects_toggle_button_path;
    godot::NodePath suspects_label_path;

    // Botones opcionales de control de partida
    godot::NodePath reset_button_path;
    godot::NodePath main_menu_button_path;
    godot::String main_menu_scene_path;
    godot::String map_scene_path;

    godot::String active_clue_filter;

    // Botones dinamicos dentro del panel de Inventario ("Usar linterna" y "Usar llave")
    godot::Button* boton_usar_linterna;
    godot::Button* boton_usar_llave;

    // Validacion de linterna (DeSiGNAR AVLTree + DynQueue) y aviso flotante no bloqueante
    ValidadorUsoLinterna validador_linterna;
    godot::PanelContainer* banner_aviso_linterna;
    godot::Label* label_aviso_linterna;
    godot::Button* boton_cerrar_aviso_linterna;
    double tiempo_aviso_linterna;

    // Menu / Overlay de Pausa respaldado 100% por DeSiGNAR (DynStack + DynArray)
    Designar::DynStack<std::string> pila_estados_pausa;
    Designar::DynArray<godot::Button*> botones_menu_pausa;
    godot::ColorRect* overlay_pausa;
    godot::PanelContainer* panel_pausa;

    GameBridge* resolve_bridge() const;
    void clear_children(godot::Node* container) const;
    void mostrar_opcion_usar_linterna();
    void ocultar_opcion_usar_linterna();
    void mostrar_opcion_usar_llave();
    void ocultar_opcion_usar_llave();
    int resolver_room_id_actual() const;
    bool esta_aviso_hab3_encontrado() const;
    void mostrar_aviso_linterna_bloqueada(const godot::String& mensaje);
    void ocultar_aviso_linterna_bloqueada();
    void construir_menu_pausa_si_es_necesario();

protected:
    static void _bind_methods();

public:
    HUDController();
    ~HUDController() override = default;

    void _ready() override;
    void _process(double delta) override;
    void _unhandled_input(const godot::Ref<godot::InputEvent>& event) override;

    // Metodos de refresco completo/parcial
    void refresh_all();
    void refresh_scene();
    void refresh_inventory();
    void refresh_clues();
    void refresh_suspects();
    void refresh_alerts();
    void refresh_history();

    // Filtro de pistas por categoria ("", "Fisica", "Documental", "Testimonial", "Digital")
    void set_clue_category_filter(const godot::String& category);

    // Callbacks enlazados a botones y señales
    void _on_scene_changed(int scene_id, const godot::String& title);
    void _on_inventory_changed();
    void _on_clues_changed();
    void _on_alerts_updated();
    void _on_interaction_feedback(const godot::String& object_id, bool success, const godot::String& message);
    void _on_game_over_reached(const godot::String& ending_title);

    void _on_toggle_inventory();
    void _on_toggle_clues();
    void _on_toggle_suspects();
    void _on_decision_pressed(int id_destino);
    void _on_inventory_item_pressed(const godot::String& key, const godot::String& desc);
    void _on_usar_linterna_pressed();
    void _on_usar_llave_pressed();
    void _on_cerrar_aviso_linterna_pressed();
    void _on_visor_modal_accion_pulsada(const godot::String& contexto);
    void _on_clue_tree_item_activated();
    void _on_next_alert_pressed();
    void _on_reset_pressed();
    void _on_main_menu_pressed();

    // Control del menu de pausa (Reanudar / Ir a mapa / Volver a menu principal)
    void abrir_menu_pausa();
    void cerrar_menu_pausa();
    bool esta_en_pausa() const;
    void _on_pausa_reanudar_pressed();
    void _on_pausa_ir_mapa_pressed();
    void _on_pausa_ir_menu_principal_pressed();

    // Getters / Setters de NodePaths para el Inspector de Godot
    void set_game_bridge_path(const godot::NodePath& p) { game_bridge_path = p; }
    godot::NodePath get_game_bridge_path() const { return game_bridge_path; }

    void set_scene_title_label_path(const godot::NodePath& p) { scene_title_label_path = p; }
    godot::NodePath get_scene_title_label_path() const { return scene_title_label_path; }

    void set_scene_desc_label_path(const godot::NodePath& p) { scene_desc_label_path = p; }
    godot::NodePath get_scene_desc_label_path() const { return scene_desc_label_path; }

    void set_decisions_container_path(const godot::NodePath& p) { decisions_container_path = p; }
    godot::NodePath get_decisions_container_path() const { return decisions_container_path; }

    void set_inventory_panel_path(const godot::NodePath& p) { inventory_panel_path = p; }
    godot::NodePath get_inventory_panel_path() const { return inventory_panel_path; }

    void set_inventory_toggle_button_path(const godot::NodePath& p) { inventory_toggle_button_path = p; }
    godot::NodePath get_inventory_toggle_button_path() const { return inventory_toggle_button_path; }

    void set_inventory_grid_path(const godot::NodePath& p) { inventory_grid_path = p; }
    godot::NodePath get_inventory_grid_path() const { return inventory_grid_path; }

    void set_visor_pistas_path(const godot::NodePath& p) { visor_pistas_path = p; }
    godot::NodePath get_visor_pistas_path() const { return visor_pistas_path; }

    void set_clue_panel_path(const godot::NodePath& p) { clue_panel_path = p; }
    godot::NodePath get_clue_panel_path() const { return clue_panel_path; }

    void set_clue_toggle_button_path(const godot::NodePath& p) { clue_toggle_button_path = p; }
    godot::NodePath get_clue_toggle_button_path() const { return clue_toggle_button_path; }

    void set_clue_tree_path(const godot::NodePath& p) { clue_tree_path = p; }
    godot::NodePath get_clue_tree_path() const { return clue_tree_path; }

    void set_clue_list_path(const godot::NodePath& p) { clue_list_path = p; }
    godot::NodePath get_clue_list_path() const { return clue_list_path; }

    void set_alert_label_path(const godot::NodePath& p) { alert_label_path = p; }
    godot::NodePath get_alert_label_path() const { return alert_label_path; }

    void set_next_alert_button_path(const godot::NodePath& p) { next_alert_button_path = p; }
    godot::NodePath get_next_alert_button_path() const { return next_alert_button_path; }

    void set_history_list_path(const godot::NodePath& p) { history_list_path = p; }
    godot::NodePath get_history_list_path() const { return history_list_path; }

    void set_reset_button_path(const godot::NodePath& p) { reset_button_path = p; }
    godot::NodePath get_reset_button_path() const { return reset_button_path; }

    void set_suspects_panel_path(const godot::NodePath& p) { suspects_panel_path = p; }
    godot::NodePath get_suspects_panel_path() const { return suspects_panel_path; }

    void set_suspects_toggle_button_path(const godot::NodePath& p) { suspects_toggle_button_path = p; }
    godot::NodePath get_suspects_toggle_button_path() const { return suspects_toggle_button_path; }

    void set_suspects_label_path(const godot::NodePath& p) { suspects_label_path = p; }
    godot::NodePath get_suspects_label_path() const { return suspects_label_path; }

    void set_main_menu_button_path(const godot::NodePath& p) { main_menu_button_path = p; }
    godot::NodePath get_main_menu_button_path() const { return main_menu_button_path; }

    void set_main_menu_scene_path(const godot::String& p) { main_menu_scene_path = p; }
    godot::String get_main_menu_scene_path() const { return main_menu_scene_path; }

    void set_map_scene_path(const godot::String& p) { map_scene_path = p; }
    godot::String get_map_scene_path() const { return map_scene_path; }
};

#endif // HUD_CONTROLLER_HPP
