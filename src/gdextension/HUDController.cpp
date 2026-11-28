#include "HUDController.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/tree_item.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/dictionary.hpp>

using namespace godot;

HUDController::HUDController() {
    this->main_menu_scene_path = String("res://scenes/MainScene.tscn");
    this->active_clue_filter = String("");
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

    // Métodos públicos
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
    ClassDB::bind_method(D_METHOD("_on_clue_tree_item_activated"), &HUDController::_on_clue_tree_item_activated);
    ClassDB::bind_method(D_METHOD("_on_next_alert_pressed"), &HUDController::_on_next_alert_pressed);
    ClassDB::bind_method(D_METHOD("_on_reset_pressed"), &HUDController::_on_reset_pressed);
    ClassDB::bind_method(D_METHOD("_on_main_menu_pressed"), &HUDController::_on_main_menu_pressed);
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
    if (!reset_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(reset_button_path))) {
            btn->connect("pressed", Callable(this, "_on_reset_pressed"));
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

    refresh_all();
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
            root->set_text(0, String("Expediente de Pistas (AVL)"));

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
        bool next_vis = !panel->is_visible();
        panel->set_visible(next_vis);
        if (next_vis) {
            refresh_inventory();
        }
    }
}

void HUDController::_on_toggle_clues() {
    if (clue_panel_path.is_empty()) return;
    if (Control* panel = Object::cast_to<Control>(get_node_or_null(clue_panel_path))) {
        bool next_vis = !panel->is_visible();
        panel->set_visible(next_vis);
        if (next_vis) {
            refresh_clues();
        }
    }
}

void HUDController::_on_toggle_suspects() {
    if (suspects_panel_path.is_empty()) return;
    if (Control* panel = Object::cast_to<Control>(get_node_or_null(suspects_panel_path))) {
        bool next_vis = !panel->is_visible();
        panel->set_visible(next_vis);
        if (next_vis) {
            refresh_suspects();
        }
    }
}

void HUDController::_on_decision_pressed(int id_destino) {
    if (GameBridge* bridge = resolve_bridge()) {
        bridge->take_decision(id_destino);
    }
}

void HUDController::_on_inventory_item_pressed(const String& key, const String& desc) {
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
    if (GameBridge* bridge = resolve_bridge()) {
        bridge->reset_game();
        refresh_all();
    }
}

void HUDController::_on_main_menu_pressed() {
    SceneTree* tree = get_tree();
    if (tree != nullptr && !main_menu_scene_path.is_empty()) {
        tree->change_scene_to_file(main_menu_scene_path);
    }
}
