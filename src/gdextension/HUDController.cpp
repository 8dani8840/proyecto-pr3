#include "HUDController.hpp"
#include "GameBridge.hpp"
#include "Habitacion3Controller.hpp"
#include "VisorPistasController.hpp"
#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/tree_item.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

HUDController::HUDController() {
    this->main_menu_scene_path = String("res://scenes/MainScene.tscn");
    this->map_scene_path = String("res://scenes/MapaNivel.tscn");
    this->active_clue_filter = String("");
    this->boton_usar_linterna = nullptr;
    this->boton_usar_llave = nullptr;
    this->banner_aviso_linterna = nullptr;
    this->label_aviso_linterna = nullptr;
    this->boton_cerrar_aviso_linterna = nullptr;
    this->tiempo_aviso_linterna = 0.0;
    this->pila_estados_pausa.clear();
    this->botones_menu_pausa.clear();
    this->overlay_pausa = nullptr;
    this->panel_pausa = nullptr;
}

#define BIND_NODE_PATH_PROP(NAME)                                                      \
    ClassDB::bind_method(D_METHOD("set_" #NAME, "path"), &HUDController::set_##NAME);  \
    ClassDB::bind_method(D_METHOD("get_" #NAME), &HUDController::get_##NAME);          \
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, #NAME), "set_" #NAME, "get_" #NAME)

void HUDController::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    BIND_NODE_PATH_PROP(game_bridge_path);
    BIND_NODE_PATH_PROP(scene_title_label_path);
    BIND_NODE_PATH_PROP(scene_desc_label_path);
    BIND_NODE_PATH_PROP(decisions_container_path);
    BIND_NODE_PATH_PROP(inventory_panel_path);
    BIND_NODE_PATH_PROP(inventory_toggle_button_path);
    BIND_NODE_PATH_PROP(inventory_grid_path);
    BIND_NODE_PATH_PROP(visor_pistas_path);
    BIND_NODE_PATH_PROP(clue_panel_path);
    BIND_NODE_PATH_PROP(clue_toggle_button_path);
    BIND_NODE_PATH_PROP(clue_tree_path);
    BIND_NODE_PATH_PROP(clue_list_path);
    BIND_NODE_PATH_PROP(alert_label_path);
    BIND_NODE_PATH_PROP(next_alert_button_path);
    BIND_NODE_PATH_PROP(history_list_path);
    BIND_NODE_PATH_PROP(reset_button_path);
    BIND_NODE_PATH_PROP(suspects_panel_path);
    BIND_NODE_PATH_PROP(suspects_toggle_button_path);
    BIND_NODE_PATH_PROP(suspects_label_path);
    BIND_NODE_PATH_PROP(main_menu_button_path);

    ClassDB::bind_method(D_METHOD("set_main_menu_scene_path", "path"), &HUDController::set_main_menu_scene_path);
    ClassDB::bind_method(D_METHOD("get_main_menu_scene_path"), &HUDController::get_main_menu_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "main_menu_scene_path"),
                 "set_main_menu_scene_path", "get_main_menu_scene_path");

    ClassDB::bind_method(D_METHOD("set_map_scene_path", "path"), &HUDController::set_map_scene_path);
    ClassDB::bind_method(D_METHOD("get_map_scene_path"), &HUDController::get_map_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "map_scene_path"),
                 "set_map_scene_path", "get_map_scene_path");

    // Metodos publicos
    ClassDB::bind_method(D_METHOD("refresh_all"), &HUDController::refresh_all);
    ClassDB::bind_method(D_METHOD("refresh_scene"), &HUDController::refresh_scene);
    ClassDB::bind_method(D_METHOD("refresh_inventory"), &HUDController::refresh_inventory);
    ClassDB::bind_method(D_METHOD("refresh_clues"), &HUDController::refresh_clues);
    ClassDB::bind_method(D_METHOD("refresh_suspects"), &HUDController::refresh_suspects);
    ClassDB::bind_method(D_METHOD("refresh_alerts"), &HUDController::refresh_alerts);
    ClassDB::bind_method(D_METHOD("refresh_history"), &HUDController::refresh_history);
    ClassDB::bind_method(D_METHOD("set_clue_category_filter", "category"), &HUDController::set_clue_category_filter);

    // Callbacks internos
    ClassDB::bind_method(D_METHOD("_on_scene_changed", "scene_id", "title"), &HUDController::_on_scene_changed);
    ClassDB::bind_method(D_METHOD("_on_inventory_changed"), &HUDController::_on_inventory_changed);
    ClassDB::bind_method(D_METHOD("_on_clues_changed"), &HUDController::_on_clues_changed);
    ClassDB::bind_method(D_METHOD("_on_alerts_updated"), &HUDController::_on_alerts_updated);
    ClassDB::bind_method(D_METHOD("_on_interaction_feedback", "object_id", "success", "message"),
                         &HUDController::_on_interaction_feedback);
    ClassDB::bind_method(D_METHOD("_on_game_over_reached", "ending_title"), &HUDController::_on_game_over_reached);

    ClassDB::bind_method(D_METHOD("_on_toggle_inventory"), &HUDController::_on_toggle_inventory);
    ClassDB::bind_method(D_METHOD("_on_toggle_clues"), &HUDController::_on_toggle_clues);
    ClassDB::bind_method(D_METHOD("_on_toggle_suspects"), &HUDController::_on_toggle_suspects);
    ClassDB::bind_method(D_METHOD("_on_decision_pressed", "id_destino"), &HUDController::_on_decision_pressed);
    ClassDB::bind_method(D_METHOD("_on_inventory_item_pressed", "key", "desc"),
                         &HUDController::_on_inventory_item_pressed);
    ClassDB::bind_method(D_METHOD("_on_usar_linterna_pressed"),
                         &HUDController::_on_usar_linterna_pressed);
    ClassDB::bind_method(D_METHOD("_on_usar_llave_pressed"),
                         &HUDController::_on_usar_llave_pressed);
    ClassDB::bind_method(D_METHOD("_on_cerrar_aviso_linterna_pressed"),
                         &HUDController::_on_cerrar_aviso_linterna_pressed);
    ClassDB::bind_method(D_METHOD("_on_visor_modal_accion_pulsada", "contexto"),
                         &HUDController::_on_visor_modal_accion_pulsada);
    ClassDB::bind_method(D_METHOD("_on_clue_tree_item_activated"), &HUDController::_on_clue_tree_item_activated);
    ClassDB::bind_method(D_METHOD("_on_next_alert_pressed"), &HUDController::_on_next_alert_pressed);
    ClassDB::bind_method(D_METHOD("_on_reset_pressed"), &HUDController::_on_reset_pressed);
    ClassDB::bind_method(D_METHOD("_on_main_menu_pressed"), &HUDController::_on_main_menu_pressed);

    ClassDB::bind_method(D_METHOD("abrir_menu_pausa"), &HUDController::abrir_menu_pausa);
    ClassDB::bind_method(D_METHOD("cerrar_menu_pausa"), &HUDController::cerrar_menu_pausa);
    ClassDB::bind_method(D_METHOD("esta_en_pausa"), &HUDController::esta_en_pausa);
    ClassDB::bind_method(D_METHOD("_on_pausa_reanudar_pressed"), &HUDController::_on_pausa_reanudar_pressed);
    ClassDB::bind_method(D_METHOD("_on_pausa_ir_mapa_pressed"), &HUDController::_on_pausa_ir_mapa_pressed);
    ClassDB::bind_method(D_METHOD("_on_pausa_ir_menu_principal_pressed"), &HUDController::_on_pausa_ir_menu_principal_pressed);

    // Señales emitidas al pulsar "Usar linterna" o "Usar llave" desde el Inventario
    ADD_SIGNAL(MethodInfo("linterna_usada"));
    ADD_SIGNAL(MethodInfo("llave_usada"));
    // Señal emitida al abrir o cerrar el menu de pausa (true = pausado, false = reanudado)
    ADD_SIGNAL(MethodInfo("pausa_cambiada", PropertyInfo(Variant::BOOL, "en_pausa")));
}

#undef BIND_NODE_PATH_PROP

GameBridge* HUDController::resolve_bridge() const {
    if (game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(game_bridge_path));
}

void HUDController::clear_children(Node* container) const {
    if (container == nullptr) return;
    int count = container->get_child_count();
    for (int i = count - 1; i >= 0; --i) {
        Node* child = container->get_child(i);
        container->remove_child(child);
        child->queue_free();
    }
}

void HUDController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // El contenedor raiz HUD debe dejar pasar clics donde no haya botones/paneles
    // y usar PROCESS_MODE_ALWAYS para que el menu de pausa siga respondiendo
    // mientras SceneTree::set_pause(true) congela la escena y la IA del monstruo.
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    set_process_mode(Node::PROCESS_MODE_ALWAYS);

    // Conectar señales de GameBridge
    GameBridge* bridge = resolve_bridge();
    if (bridge != nullptr) {
        bridge->connect("scene_changed", Callable(this, "_on_scene_changed"));
        bridge->connect("inventory_changed", Callable(this, "_on_inventory_changed"));
        bridge->connect("clues_changed", Callable(this, "_on_clues_changed"));
        bridge->connect("alerts_updated", Callable(this, "_on_alerts_updated"));
        bridge->connect("interaction_feedback", Callable(this, "_on_interaction_feedback"));
        bridge->connect("game_over_reached", Callable(this, "_on_game_over_reached"));
    }

    // Conectar botones fijos de la UI
    if (!inventory_toggle_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(inventory_toggle_button_path))) {
            btn->connect("pressed", Callable(this, "_on_toggle_inventory"));
        }
    }
    if (!clue_toggle_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(clue_toggle_button_path))) {
            btn->connect("pressed", Callable(this, "_on_toggle_clues"));
        }
    }
    if (!next_alert_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(next_alert_button_path))) {
            btn->connect("pressed", Callable(this, "_on_next_alert_pressed"));
        }
    }
    // El reinicio de progreso esta permitido UNICAMENTE en mapa_nivel (MapaNivel.tscn).
    // Si una escena de habitacion aun contiene un boton ResetBtn heredado, se oculta y deshabilita.
    if (!reset_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(reset_button_path))) {
            btn->set_visible(false);
            btn->set_disabled(true);
        }
    }
    if (!suspects_toggle_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(suspects_toggle_button_path))) {
            btn->connect("pressed", Callable(this, "_on_toggle_suspects"));
        }
    }
    if (!main_menu_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(main_menu_button_path))) {
            btn->connect("pressed", Callable(this, "_on_main_menu_pressed"));
        }
    }
    if (!clue_tree_path.is_empty()) {
        if (Tree* tree = Object::cast_to<Tree>(get_node_or_null(clue_tree_path))) {
            tree->connect("item_activated", Callable(this, "_on_clue_tree_item_activated"));
        }
    }
    if (!visor_pistas_path.is_empty()) {
        if (VisorPistasController* visor =
                Object::cast_to<VisorPistasController>(get_node_or_null(visor_pistas_path))) {
            visor->connect("modal_accion_pulsada", Callable(this, "_on_visor_modal_accion_pulsada"));
        }
    }

    // Ocultar paneles de Inventario, Pistas y Sospechosos al entrar a la habitacion,
    // asegurando que su contenedor padre (PanelsHBox) permanezca visible y con MOUSE_FILTER_IGNORE.
    if (!inventory_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(inventory_panel_path))) {
            if (Control* padre = Object::cast_to<Control>(panel->get_parent())) {
                padre->set_visible(true);
                padre->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
            }
            panel->set_visible(false);
        }
    }
    if (!clue_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(clue_panel_path))) {
            if (Control* padre = Object::cast_to<Control>(panel->get_parent())) {
                padre->set_visible(true);
                padre->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
            }
            panel->set_visible(false);
        }
    }
    if (!suspects_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(suspects_panel_path))) {
            if (Control* padre = Object::cast_to<Control>(panel->get_parent())) {
                padre->set_visible(true);
                padre->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
            }
            panel->set_visible(false);
        }
    }
    if (!suspects_label_path.is_empty()) {
        if (Control* lbl = Object::cast_to<Control>(get_node_or_null(suspects_label_path))) {
            lbl->set_visible(true);
        }
    }

    refresh_all();
}

void HUDController::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Temporizador no bloqueante: oculta automaticamente la nota de linterna bloqueada
    if (this->tiempo_aviso_linterna > 0.0) {
        this->tiempo_aviso_linterna = this->tiempo_aviso_linterna - delta;
        if (this->tiempo_aviso_linterna <= 0.0) {
            ocultar_aviso_linterna_bloqueada();
        }
    }
}

void HUDController::_unhandled_input(const Ref<InputEvent>& event) {
    if (Engine::get_singleton()->is_editor_hint() || event.is_null()) {
        return;
    }

    // Tecla ESC: cierra el menu de pausa si esta abierto, o lo abre si no hay modal de pista activo
    Ref<InputEventKey> key = event;
    if (key.is_valid() && key->is_pressed() && !key->is_echo() && key->get_keycode() == KEY_ESCAPE) {
        if (esta_en_pausa()) {
            cerrar_menu_pausa();
            return;
        }
        bool modal_pista_abierto = false;
        if (!visor_pistas_path.is_empty()) {
            if (VisorPistasController* visor =
                    Object::cast_to<VisorPistasController>(get_node_or_null(visor_pistas_path))) {
                modal_pista_abierto = visor->esta_modal_abierto();
            }
        }
        if (!modal_pista_abierto) {
            abrir_menu_pausa();
            return;
        }
    }

    // Si estamos en pausa, no cerramos paneles por clic externo
    if (esta_en_pausa()) {
        return;
    }

    // Si el jugador hace clic izquierdo fuera de los paneles abiertos de Inventario o Pistas,
    // los cerramos automaticamente (ademas de poder cerrarlos volviendo a pulsar su boton).
    Ref<InputEventMouseButton> mb = event;
    if (mb.is_null() || !mb->is_pressed() || mb->get_button_index() != MOUSE_BUTTON_LEFT) {
        return;
    }

    Vector2 pos_clic = mb->get_global_position();

    if (!inventory_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(inventory_panel_path))) {
            if (panel->is_visible() && !panel->get_global_rect().has_point(pos_clic)) {
                panel->set_visible(false);
            }
        }
    }

    if (!clue_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(clue_panel_path))) {
            if (panel->is_visible() && !panel->get_global_rect().has_point(pos_clic)) {
                panel->set_visible(false);
            }
        }
    }

    if (!suspects_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(suspects_panel_path))) {
            if (panel->is_visible() && !panel->get_global_rect().has_point(pos_clic)) {
                panel->set_visible(false);
            }
        }
    }
}

void HUDController::refresh_all() {
    refresh_scene();
    refresh_inventory();
    refresh_clues();
    refresh_suspects();
    refresh_alerts();
    refresh_history();
}

void HUDController::refresh_scene() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) return;

    if (!scene_title_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(scene_title_label_path))) {
            lbl->set_text(bridge->get_scene_title());
        }
    }
    if (!scene_desc_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(scene_desc_label_path))) {
            lbl->set_text(bridge->get_scene_description());
        }
    }
    if (!decisions_container_path.is_empty()) {
        if (VBoxContainer* box = Object::cast_to<VBoxContainer>(get_node_or_null(decisions_container_path))) {
            clear_children(box);
            Array decisions = bridge->get_decisions();
            for (int i = 0; i < decisions.size(); ++i) {
                Dictionary d = decisions[i];
                int id_destino = d.get("id_destino", -1);
                String texto = d.get("texto", String(""));

                Button* btn = memnew(Button);
                btn->set_text(texto);
                btn->connect("pressed", Callable(this, "_on_decision_pressed").bind(id_destino));
                box->add_child(btn);
            }
        }
    }
}

void HUDController::refresh_inventory() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) return;

    if (inventory_grid_path.is_empty()) return;
    GridContainer* grid = Object::cast_to<GridContainer>(get_node_or_null(inventory_grid_path));
    if (grid == nullptr) return;

    clear_children(grid);
    Array items = bridge->get_inventory();
    for (int i = 0; i < items.size(); ++i) {
        Dictionary d = items[i];
        String key = d.get("key", String(""));
        String name = d.get("name", String(""));
        String desc = d.get("desc", String(""));
        bool usado = d.get("usado", false);

        Button* btn = memnew(Button);
        btn->set_focus_mode(Control::FOCUS_NONE);
        btn->set_text(usado ? (name + String(" (Usado)")) : name);
        btn->set_tooltip_text(desc);
        btn->connect("pressed", Callable(this, "_on_inventory_item_pressed").bind(key, desc));
        grid->add_child(btn);
    }
}

void HUDController::refresh_clues() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) return;

    Array clues = active_clue_filter.is_empty()
                      ? bridge->get_clues()
                      : bridge->filter_clues(active_clue_filter);

    // 1. Tree (CluePanel)
    if (!clue_tree_path.is_empty()) {
        if (Tree* tree = Object::cast_to<Tree>(get_node_or_null(clue_tree_path))) {
            tree->clear();
            TreeItem* root = tree->create_item();
            root->set_text(0, String("Pistas"));

            for (int i = 0; i < clues.size(); ++i) {
                Dictionary d = clues[i];
                int id = d.get("id", 0);
                String titulo = d.get("titulo", String(""));
                String descripcion = d.get("descripcion", String(""));
                String categoria = d.get("categoria", String(""));
                bool analizada = d.get("analizada", false);

                TreeItem* item = tree->create_item(root);
                String estado = analizada ? String(" [ANALIZADA]") : String(" [PENDIENTE]");
                item->set_text(0, String("[#") + String::num_int64(id) + String("] [") + categoria +
                                      String("] ") + titulo + estado);
                item->set_tooltip_text(0, descripcion);
                item->set_metadata(0, id);
            }
        }
    }

    // 2. ItemList opcional (InvestigationPanel)
    if (!clue_list_path.is_empty()) {
        if (ItemList* list = Object::cast_to<ItemList>(get_node_or_null(clue_list_path))) {
            list->clear();
            for (int i = 0; i < clues.size(); ++i) {
                Dictionary d = clues[i];
                String titulo = d.get("titulo", String(""));
                String categoria = d.get("categoria", String(""));
                list->add_item(String("[") + categoria + String("] ") + titulo);
            }
        }
    }
}

void HUDController::refresh_suspects() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) return;

    if (suspects_label_path.is_empty()) return;
    if (Label* lbl = Object::cast_to<Label>(get_node_or_null(suspects_label_path))) {
        lbl->set_text(bridge->get_suspects_text());
    }
}

void HUDController::refresh_alerts() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) return;

    if (alert_label_path.is_empty()) return;
    Label* lbl = Object::cast_to<Label>(get_node_or_null(alert_label_path));
    if (lbl == nullptr) return;

    if (bridge->has_pending_alerts()) {
        Dictionary ev = bridge->pop_next_alert();
        if (ev.get("valid", false)) {
            String tipo = ev.get("tipo", String("ALERTA"));
            String desc = ev.get("descripcion", String(""));
            lbl->set_text(String("[") + tipo + String("] ") + desc);
        }
    }
}

void HUDController::refresh_history() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) return;

    if (history_list_path.is_empty()) return;
    ItemList* list = Object::cast_to<ItemList>(get_node_or_null(history_list_path));
    if (list == nullptr) return;

    list->clear();
    Array history = bridge->get_recent_history(15);
    for (int i = 0; i < history.size(); ++i) {
        Dictionary d = history[i];
        String tipo = d.get("tipo", String(""));
        String desc = d.get("descripcion", String(""));
        list->add_item(String("[") + tipo + String("] ") + desc);
    }
}

void HUDController::set_clue_category_filter(const String& category) {
    active_clue_filter = category;
    refresh_clues();
}

// ---- Callbacks ----

void HUDController::_on_scene_changed(int /*scene_id*/, const String& /*title*/) {
    refresh_scene();
    refresh_history();
}

void HUDController::_on_inventory_changed() {
    refresh_inventory();
    refresh_scene(); // Algunas decisiones dependen de objetos del inventario
    refresh_history();
}

void HUDController::_on_clues_changed() {
    refresh_clues();
    refresh_history();
}

void HUDController::_on_alerts_updated() {
    refresh_alerts();
    refresh_history();
}

void HUDController::_on_interaction_feedback(const String& /*object_id*/, bool /*success*/, const String& message) {
    if (!alert_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(alert_label_path))) {
            lbl->set_text(message);
        }
    }
}

void HUDController::_on_game_over_reached(const String& ending_title) {
    if (!alert_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(alert_label_path))) {
            lbl->set_text(String("CASO FINALIZADO: ") + ending_title);
        }
    }
}

void HUDController::_on_toggle_inventory() {
    if (inventory_panel_path.is_empty()) return;
    if (Control* panel = Object::cast_to<Control>(get_node_or_null(inventory_panel_path))) {
        // Garantizamos que el contenedor padre (PanelsHBox) este visible al desplegar
        if (Control* padre = Object::cast_to<Control>(panel->get_parent())) {
            padre->set_visible(true);
        }
        bool next_vis = !panel->is_visible();
        panel->set_visible(next_vis);
        if (next_vis) {
            refresh_inventory();
            panel->move_to_front();
        } else {
            ocultar_opcion_usar_linterna();
        }
    }
}

void HUDController::_on_toggle_clues() {
    if (clue_panel_path.is_empty()) return;
    if (Control* panel = Object::cast_to<Control>(get_node_or_null(clue_panel_path))) {
        // Garantizamos que el contenedor padre (PanelsHBox) este visible al desplegar
        if (Control* padre = Object::cast_to<Control>(panel->get_parent())) {
            padre->set_visible(true);
        }
        bool next_vis = !panel->is_visible();
        panel->set_visible(next_vis);
        if (next_vis) {
            refresh_clues();
            // Refrescamos tambien las pistas visuales del AVLTree de DeSiGNAR en VisorPistasController
            if (!visor_pistas_path.is_empty()) {
                if (VisorPistasController* visor =
                        Object::cast_to<VisorPistasController>(get_node_or_null(visor_pistas_path))) {
                    visor->refrescar_lista_pistas();
                }
            }
            panel->move_to_front();
        }
    }
}

void HUDController::_on_toggle_suspects() {
    if (suspects_panel_path.is_empty()) return;
    if (Control* panel = Object::cast_to<Control>(get_node_or_null(suspects_panel_path))) {
        // Garantizamos que el contenedor padre (PanelsHBox) y el Label interno esten visibles
        if (Control* padre = Object::cast_to<Control>(panel->get_parent())) {
            padre->set_visible(true);
        }
        if (!suspects_label_path.is_empty()) {
            if (Control* lbl = Object::cast_to<Control>(get_node_or_null(suspects_label_path))) {
                lbl->set_visible(true);
            }
        }
        bool next_vis = !panel->is_visible();
        panel->set_visible(next_vis);
        if (next_vis) {
            refresh_suspects();
            panel->move_to_front();
        }
    }
}

void HUDController::_on_decision_pressed(int id_destino) {
    if (GameBridge* bridge = resolve_bridge()) {
        bridge->take_decision(id_destino);
    }
}

void HUDController::mostrar_opcion_usar_linterna() {
    if (this->boton_usar_linterna == nullptr) {
        // Creamos el boton "Usar linterna" directamente dentro del panel de Inventario
        Node* destino = nullptr;
        if (!this->inventory_grid_path.is_empty()) {
            if (Node* grid = get_node_or_null(this->inventory_grid_path)) {
                destino = grid->get_parent();
            }
        }
        if (destino == nullptr) {
            destino = this;
        }

        this->boton_usar_linterna = memnew(Button);
        this->boton_usar_linterna->set_text(String("Usar linterna"));
        this->boton_usar_linterna->set_focus_mode(Control::FOCUS_NONE);
        this->boton_usar_linterna->add_theme_font_size_override("font_size", 16);
        this->boton_usar_linterna->add_theme_color_override("font_color", Color(1.0f, 0.72f, 1.0f, 1.0f));
        this->boton_usar_linterna->connect("pressed", Callable(this, "_on_usar_linterna_pressed"));
        destino->add_child(this->boton_usar_linterna);
    }
    this->boton_usar_linterna->set_visible(true);
}

void HUDController::ocultar_opcion_usar_linterna() {
    if (this->boton_usar_linterna != nullptr) {
        this->boton_usar_linterna->set_visible(false);
    }
}

void HUDController::mostrar_opcion_usar_llave() {
    if (this->boton_usar_llave == nullptr) {
        Node* destino = nullptr;
        if (!this->inventory_grid_path.is_empty()) {
            if (Node* grid = get_node_or_null(this->inventory_grid_path)) {
                destino = grid->get_parent();
            }
        }
        if (destino == nullptr) {
            destino = this;
        }

        this->boton_usar_llave = memnew(Button);
        this->boton_usar_llave->set_text(String("Usar llave"));
        this->boton_usar_llave->set_focus_mode(Control::FOCUS_NONE);
        this->boton_usar_llave->add_theme_font_size_override("font_size", 16);
        this->boton_usar_llave->add_theme_color_override("font_color", Color(0.98f, 0.85f, 0.45f, 1.0f));
        this->boton_usar_llave->connect("pressed", Callable(this, "_on_usar_llave_pressed"));
        destino->add_child(this->boton_usar_llave);
    }
    this->boton_usar_llave->set_visible(true);
}

void HUDController::ocultar_opcion_usar_llave() {
    if (this->boton_usar_llave != nullptr) {
        this->boton_usar_llave->set_visible(false);
    }
}

void HUDController::_on_usar_llave_pressed() {
    ocultar_opcion_usar_llave();

    if (!this->inventory_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(this->inventory_panel_path))) {
            panel->set_visible(false);
        }
    }
    if (!this->visor_pistas_path.is_empty()) {
        if (VisorPistasController* visor =
                Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path))) {
            visor->ocultar_modal();
        }
    }

    if (GameBridge* bridge = resolve_bridge()) {
        bridge->use_item(String("llave"));
    }

    // Notificamos a la habitacion activa (ej. Habitacion4Controller) que se uso la llave
    emit_signal("llave_usada");
}

void HUDController::_on_visor_modal_accion_pulsada(const String& contexto) {
    if (contexto == String("llave_inventario")) {
        _on_usar_llave_pressed();
    }
}

int HUDController::resolver_room_id_actual() const {
    // 1. Verificamos directamente la escena actual de Godot para maxima precision
    if (SceneTree* tree = get_tree()) {
        if (Node* raiz = tree->get_current_scene()) {
            if (raiz->get_node_or_null(NodePath("Habitacion3Controller")) != nullptr ||
                raiz->get_name() == StringName("Habitacion3")) {
                return 3;
            }
            if (raiz->get_node_or_null(NodePath("Habitacion1Controller")) != nullptr ||
                raiz->get_name() == StringName("Habitacion1")) {
                return 1;
            }
            if (raiz->get_node_or_null(NodePath("Habitacion2Controller")) != nullptr ||
                raiz->get_name() == StringName("Habitacion2")) {
                return 2;
            }
            if (raiz->get_node_or_null(NodePath("Habitacion4Controller")) != nullptr ||
                raiz->get_name() == StringName("Habitacion4")) {
                return 4;
            }
            if (raiz->get_node_or_null(NodePath("Habitacion5Controller")) != nullptr ||
                raiz->get_name() == StringName("Habitacion5")) {
                return 5;
            }
        }
    }

    // 2. Respaldo desde el estado global de GameBridge (DeSiGNAR)
    if (GameBridge* bridge = resolve_bridge()) {
        return bridge->get_current_room_id();
    }
    return 0;
}

bool HUDController::esta_aviso_hab3_encontrado() const {
    // Consultamos directamente el estado DeSiGNAR de Habitacion3Controller
    if (SceneTree* tree = get_tree()) {
        if (Node* raiz = tree->get_current_scene()) {
            if (Habitacion3Controller* hab3 =
                    Object::cast_to<Habitacion3Controller>(raiz->get_node_or_null(NodePath("Habitacion3Controller")))) {
                return hab3->esta_aviso_encontrado();
            }
        }
    }
    return false;
}

void HUDController::mostrar_aviso_linterna_bloqueada(const String& mensaje) {
    // Tambien reflejamos la nota en la barra inferior de feedback
    if (!this->alert_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->alert_label_path))) {
            lbl->set_text(mensaje);
        }
    }

    if (this->banner_aviso_linterna == nullptr) {
        this->banner_aviso_linterna = memnew(PanelContainer);
        this->banner_aviso_linterna->set_name("BannerAvisoLinterna");
        this->banner_aviso_linterna->set_anchors_preset(Control::PRESET_CENTER_TOP);
        this->banner_aviso_linterna->set_offset(SIDE_LEFT, -320.0f);
        this->banner_aviso_linterna->set_offset(SIDE_RIGHT, 320.0f);
        this->banner_aviso_linterna->set_offset(SIDE_TOP, 78.0f);
        this->banner_aviso_linterna->set_offset(SIDE_BOTTOM, 146.0f);
        // MOUSE_FILTER_PASS permite pulsar el boton de cierre sin bloquear movimiento ni el resto de la UI
        this->banner_aviso_linterna->set_mouse_filter(Control::MOUSE_FILTER_PASS);

        Ref<StyleBoxFlat> estilo;
        estilo.instantiate();
        estilo->set_bg_color(Color(0.08f, 0.05f, 0.07f, 0.94f));
        estilo->set_border_color(Color(0.84f, 0.62f, 0.30f, 0.96f));
        estilo->set_border_width_all(2);
        estilo->set_corner_radius_all(8);
        estilo->set_content_margin_all(10.0f);
        this->banner_aviso_linterna->add_theme_stylebox_override("panel", estilo);

        HBoxContainer* fila = memnew(HBoxContainer);
        fila->add_theme_constant_override("separation", 10);
        fila->set_mouse_filter(Control::MOUSE_FILTER_PASS);
        this->banner_aviso_linterna->add_child(fila);

        this->label_aviso_linterna = memnew(Label);
        this->label_aviso_linterna->set_h_size_flags(Control::SIZE_EXPAND_FILL);
        this->label_aviso_linterna->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
        this->label_aviso_linterna->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
        this->label_aviso_linterna->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
        this->label_aviso_linterna->add_theme_font_size_override("font_size", 15);
        this->label_aviso_linterna->add_theme_color_override("font_color", Color(0.96f, 0.89f, 0.70f, 1.0f));
        fila->add_child(this->label_aviso_linterna);

        this->boton_cerrar_aviso_linterna = memnew(Button);
        this->boton_cerrar_aviso_linterna->set_text(String("X"));
        this->boton_cerrar_aviso_linterna->set_custom_minimum_size(Vector2(30.0f, 30.0f));
        this->boton_cerrar_aviso_linterna->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
        this->boton_cerrar_aviso_linterna->set_focus_mode(Control::FOCUS_NONE);
        this->boton_cerrar_aviso_linterna->set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
        this->boton_cerrar_aviso_linterna->connect("pressed", Callable(this, "_on_cerrar_aviso_linterna_pressed"));
        fila->add_child(this->boton_cerrar_aviso_linterna);

        add_child(this->banner_aviso_linterna);
    }

    if (this->label_aviso_linterna != nullptr) {
        this->label_aviso_linterna->set_text(mensaje);
    }
    this->banner_aviso_linterna->set_visible(true);
    this->banner_aviso_linterna->move_to_front();
    this->tiempo_aviso_linterna = 4.0;
}

void HUDController::ocultar_aviso_linterna_bloqueada() {
    this->tiempo_aviso_linterna = 0.0;
    if (this->banner_aviso_linterna != nullptr) {
        this->banner_aviso_linterna->set_visible(false);
    }
}

void HUDController::_on_cerrar_aviso_linterna_pressed() {
    ocultar_aviso_linterna_bloqueada();
}

void HUDController::_on_usar_linterna_pressed() {
    ocultar_opcion_usar_linterna();

    // Cerramos el panel de Inventario y cualquier modal abierto para volver a explorar
    if (!this->inventory_panel_path.is_empty()) {
        if (Control* panel = Object::cast_to<Control>(get_node_or_null(this->inventory_panel_path))) {
            panel->set_visible(false);
        }
    }
    if (!this->visor_pistas_path.is_empty()) {
        if (VisorPistasController* visor =
                Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path))) {
            visor->ocultar_modal();
        }
    }

    // Validacion 100% DeSiGNAR (AVLTree + DynQueue): la linterna solo puede activarse
    // en las habitaciones autorizadas (habitacion3) y tras haber encontrado `aviso`.
    int room_actual = resolver_room_id_actual();
    bool aviso_hallado = (room_actual == 3) ? esta_aviso_hab3_encontrado() : true;
    ResultadoValidacionLinterna validacion =
        this->validador_linterna.validarUsoEnHabitacion(room_actual, aviso_hallado);
    if (!validacion.permitido) {
        std::string aviso_std = this->validador_linterna.hayAvisoPendiente()
                                    ? this->validador_linterna.extraerSiguienteAviso()
                                    : validacion.mensaje;
        mostrar_aviso_linterna_bloqueada(String::utf8(aviso_std.c_str()));
        return;
    }

    ocultar_aviso_linterna_bloqueada();

    if (GameBridge* bridge = resolve_bridge()) {
        bridge->use_item(String("linterna"));
    }

    // Notificamos a la habitacion activa (Habitacion3Controller) que la linterna LED fue activada
    emit_signal("linterna_usada");
}

void HUDController::_on_inventory_item_pressed(const String& key, const String& desc) {
    // Al pulsar "linterna" en Inventario, aparece la opcion "Usar linterna"
    if (key == String("linterna")) {
        ocultar_opcion_usar_llave();
        mostrar_opcion_usar_linterna();
        if (!alert_label_path.is_empty()) {
            if (Label* lbl = Object::cast_to<Label>(get_node_or_null(alert_label_path))) {
                lbl->set_text(String("Pulsa 'Usar linterna' para encender la luz LED."));
            }
        }
        return;
    }

    // Al pulsar "llave" en Inventario, mostramos su imagen en grande con el boton
    // destacado "usar llave" ahi mismo sobre la imagen (ademas de la opcion en Inventario).
    if (key == String("llave")) {
        ocultar_opcion_usar_linterna();
        mostrar_opcion_usar_llave();
        if (!visor_pistas_path.is_empty()) {
            if (VisorPistasController* visor =
                    Object::cast_to<VisorPistasController>(get_node_or_null(visor_pistas_path))) {
                visor->mostrar_modal_imagen_con_accion(
                    String("res://assets/llave.png"),
                    String("Llave"),
                    desc,
                    String("llave_inventario"),
                    String("usar llave")
                );
            }
        }
        if (!alert_label_path.is_empty()) {
            if (Label* lbl = Object::cast_to<Label>(get_node_or_null(alert_label_path))) {
                lbl->set_text(String("Pulsa 'usar llave' sobre la imagen cuando estes encima del cofre."));
            }
        }
        return;
    }

    ocultar_opcion_usar_linterna();
    ocultar_opcion_usar_llave();

    if (!visor_pistas_path.is_empty()) {
        if (VisorPistasController* visor = Object::cast_to<VisorPistasController>(get_node_or_null(visor_pistas_path))) {
            if (key == String("aviso")) {
                visor->mostrar_modal_imagen(
                    String("res://assets/aviso.png"),
                    String("Aviso"),
                    desc
                );
                return;
            }
            if (key == String("oportunidad") || key == String("oportunidad_hab2")) {
                visor->mostrar_modal_imagen(
                    String("res://assets/oportunidad.png"),
                    String("Oportunidad"),
                    desc
                );
                return;
            }
        }
    }

    if (GameBridge* bridge = resolve_bridge()) {
        bridge->use_item(key);
    }
    if (!alert_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(alert_label_path))) {
            lbl->set_text(desc);
        }
    }
}

void HUDController::_on_clue_tree_item_activated() {
    if (clue_tree_path.is_empty()) return;
    Tree* tree = Object::cast_to<Tree>(get_node_or_null(clue_tree_path));
    if (tree == nullptr) return;

    TreeItem* selected = tree->get_selected();
    if (selected == nullptr) return;

    Variant meta = selected->get_metadata(0);
    if (meta.get_type() == Variant::INT) {
        int clue_id = static_cast<int>(meta);
        if (GameBridge* bridge = resolve_bridge()) {
            bridge->analyze_clue(clue_id);
        }
    }
}

void HUDController::_on_next_alert_pressed() {
    refresh_alerts();
}

void HUDController::_on_reset_pressed() {
    // Desactivado dentro de las habitaciones: el reinicio de progreso
    // existe unicamente en mapa_nivel (MapController::_on_reset_pressed).
}

void HUDController::construir_menu_pausa_si_es_necesario() {
    if (this->overlay_pausa != nullptr) {
        return;
    }

    this->botones_menu_pausa.clear();

    // 1. Fondo semitransparente a pantalla completa que bloquea interacciones detras
    this->overlay_pausa = memnew(ColorRect);
    this->overlay_pausa->set_name("OverlayMenuPausa");
    this->overlay_pausa->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->overlay_pausa->set_color(Color(0.02f, 0.02f, 0.04f, 0.78f));
    this->overlay_pausa->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    this->overlay_pausa->set_process_mode(Node::PROCESS_MODE_ALWAYS);
    this->overlay_pausa->set_visible(false);
    add_child(this->overlay_pausa);

    // 2. Contenedor centrado para la tarjeta del menu de pausa
    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(Control::PRESET_FULL_RECT);
    centro->set_mouse_filter(Control::MOUSE_FILTER_PASS);
    this->overlay_pausa->add_child(centro);

    this->panel_pausa = memnew(PanelContainer);
    this->panel_pausa->set_custom_minimum_size(Vector2(340.0f, 250.0f));
    Ref<StyleBoxFlat> estilo;
    estilo.instantiate();
    estilo->set_bg_color(Color(0.07f, 0.06f, 0.10f, 0.96f));
    estilo->set_border_color(Color(0.76f, 0.58f, 0.30f, 1.0f));
    estilo->set_border_width_all(3);
    estilo->set_corner_radius_all(10);
    estilo->set_content_margin_all(22.0f);
    this->panel_pausa->add_theme_stylebox_override("panel", estilo);
    centro->add_child(this->panel_pausa);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 14);
    this->panel_pausa->add_child(vbox);

    Label* titulo = memnew(Label);
    titulo->set_text(String("Pausa"));
    titulo->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    titulo->add_theme_font_size_override("font_size", 24);
    titulo->add_theme_color_override("font_color", Color(0.98f, 0.86f, 0.52f, 1.0f));
    vbox->add_child(titulo);

    // 3. Opciones exactas almacenadas en Designar::DynArray<Button*> (cero std::vector)
    Button* btn_reanudar = memnew(Button);
    btn_reanudar->set_text(String("Reanudar"));
    btn_reanudar->set_custom_minimum_size(Vector2(0.0f, 40.0f));
    btn_reanudar->set_focus_mode(Control::FOCUS_NONE);
    btn_reanudar->connect("pressed", Callable(this, "_on_pausa_reanudar_pressed"));
    vbox->add_child(btn_reanudar);
    this->botones_menu_pausa.append(btn_reanudar);

    Button* btn_mapa = memnew(Button);
    btn_mapa->set_text(String("Ir a mapa"));
    btn_mapa->set_custom_minimum_size(Vector2(0.0f, 40.0f));
    btn_mapa->set_focus_mode(Control::FOCUS_NONE);
    btn_mapa->connect("pressed", Callable(this, "_on_pausa_ir_mapa_pressed"));
    vbox->add_child(btn_mapa);
    this->botones_menu_pausa.append(btn_mapa);

    Button* btn_menu = memnew(Button);
    btn_menu->set_text(String("Volver a menu principal"));
    btn_menu->set_custom_minimum_size(Vector2(0.0f, 40.0f));
    btn_menu->set_focus_mode(Control::FOCUS_NONE);
    btn_menu->connect("pressed", Callable(this, "_on_pausa_ir_menu_principal_pressed"));
    vbox->add_child(btn_menu);
    this->botones_menu_pausa.append(btn_menu);
}

void HUDController::abrir_menu_pausa() {
    construir_menu_pausa_si_es_necesario();
    if (esta_en_pausa()) {
        return;
    }

    // Apilamos el estado "PAUSA" en Designar::DynStack
    this->pila_estados_pausa.push("PAUSA");

    if (this->overlay_pausa != nullptr) {
        this->overlay_pausa->set_visible(true);
        this->overlay_pausa->move_to_front();
    }

    // Congelamos el arbol de escena (jugador, monstruo y temporizadores) hasta pulsar Reanudar
    if (SceneTree* tree = get_tree()) {
        tree->set_pause(true);
    }
    emit_signal("pausa_cambiada", true);
}

void HUDController::cerrar_menu_pausa() {
    if (!this->pila_estados_pausa.is_empty()) {
        this->pila_estados_pausa.pop();
    }
    if (this->overlay_pausa != nullptr) {
        this->overlay_pausa->set_visible(false);
    }
    if (SceneTree* tree = get_tree()) {
        tree->set_pause(false);
    }
    emit_signal("pausa_cambiada", false);
}

bool HUDController::esta_en_pausa() const {
    return !this->pila_estados_pausa.is_empty();
}

void HUDController::_on_pausa_reanudar_pressed() {
    cerrar_menu_pausa();
}

void HUDController::_on_pausa_ir_mapa_pressed() {
    cerrar_menu_pausa();
    if (GameBridge* bridge = resolve_bridge()) {
        bridge->set_current_room_id(0);
    }
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->map_scene_path.is_empty()) {
        tree->change_scene_to_file(this->map_scene_path);
    }
}

void HUDController::_on_pausa_ir_menu_principal_pressed() {
    cerrar_menu_pausa();
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->main_menu_scene_path.is_empty()) {
        tree->change_scene_to_file(this->main_menu_scene_path);
    }
}

void HUDController::_on_main_menu_pressed() {
    // Ya NO saca directamente al menu principal: alterna el menu/overlay de pausa
    if (esta_en_pausa()) {
        cerrar_menu_pausa();
    } else {
        abrir_menu_pausa();
    }
}
