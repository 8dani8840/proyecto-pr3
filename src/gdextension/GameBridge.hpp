#ifndef GAME_BRIDGE_HPP
#define GAME_BRIDGE_HPP

// GameBridge.hpp - Puente GDExtension entre GameEngine (C++17 + DeSiGNAR) y Godot 4
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include "game/GameEngine.hpp"

class GameBridge : public godot::Node {
    GDCLASS(GameBridge, godot::Node)

private:
    // Instancia compartida de GameEngine para conservar el progreso DeSiGNAR
    // al cambiar de escena (Menu -> Comienzo -> MapaNivel -> Habitacion 1..5).
    static GameEngine& shared_engine();
    static bool& progress_loaded_once();

    void emit_pending_alerts_signal();

protected:
    static void _bind_methods();

public:
    GameBridge();
    ~GameBridge() override = default;

    void _ready() override;

    // ---- Narrativa y Escenas (Tabla Hash + DLList DeSiGNAR) ----
    int get_current_scene_id() const;
    godot::String get_scene_title() const;
    godot::String get_scene_description() const;
    godot::Array get_decisions() const;
    bool take_decision(int id);

    // ---- Inventario (Tabla Hash DeSiGNAR) ----
    bool collect_item(godot::String key, godot::String name, godot::String desc);
    bool use_item(godot::String key);
    bool has_item(godot::String key) const;
    godot::Array get_inventory() const;
    int get_total_items() const;

    // ---- Pistas (Arbol AVL DeSiGNAR) ----
    bool add_clue(godot::String title, godot::String desc, godot::String category);
    bool analyze_clue(int id);
    godot::Array get_clues() const;
    godot::Array filter_clues(godot::String category) const;
    int get_total_clues() const;

    // ---- Interactuables del Mapa 2D (Tabla Hash DeSiGNAR) ----
    godot::Dictionary interact_with(godot::String object_id);
    bool can_interact(godot::String object_id) const;
    godot::String get_interactable_prompt(godot::String object_id) const;

    // ---- Sospechosos e Introduccion (DeSiGNAR DynArray + DLList + Hash) ----
    godot::Array get_suspects() const;
    godot::Dictionary get_suspect_by_id(godot::String id) const;
    godot::Dictionary get_suspect_by_index(int index) const;
    godot::String get_suspects_text() const;
    godot::String get_intro_text() const;
    int get_total_suspects() const;

    // ---- Culpable Rotativo y Pistas Generales / por Culpable (DeSiGNAR DynQueue + AVLTree) ----
    godot::String get_culprit_id() const;
    godot::String rotate_culprit();
    godot::String select_random_culprit(int seed);
    bool set_culprit_id(godot::String id);
    bool is_manual_culprit_selection_enabled() const;
    godot::Array get_active_room_clues(int room_id) const;

    // ---- Poderes Especiales (ej. "oportunidad" en DeSiGNAR Hash + DLList + DynStack) ----
    bool obtain_power(godot::String id, godot::String name, godot::String desc,
                      godot::String image_path, int origin_room);
    bool has_power(godot::String id) const;
    bool was_power_collected(godot::String id) const;
    bool use_power(godot::String id, int room_id);
    godot::Array get_powers() const;

    // ---- Progreso de Habitaciones 1..5 (DeSiGNAR: DynArray + Hash + DLList + DynStack + DynQueue) ----
    bool is_room_unlocked(int room_id) const;
    bool is_room_resolved(int room_id) const;
    godot::Dictionary get_room_info(int room_id) const;
    godot::Array get_all_rooms_status() const;
    int get_current_room_id() const;
    void set_current_room_id(int room_id);
    godot::Dictionary try_enter_room(int room_id);
    bool register_room_required_clue(int room_id, godot::String clue_id);
    bool complete_room_clue(godot::String clue_id);
    bool mark_room_resolved(int room_id);
    bool has_map_messages() const;
    godot::String pop_map_message();
    godot::Array get_room_navigation_history(int max_items = 10) const;
    int get_max_unlocked_room() const;

    // ---- Guardado y Carga Automatica Persistente (user:// + DeSiGNAR) ----
    bool save_progress();
    bool load_progress();
    void ensure_previous_rooms_state(int room_id);
    bool has_saved_progress() const;
    bool delete_saved_progress();
    godot::String get_save_file_absolute_path() const;

    // ---- Alertas (Cola FIFO) e Historial (Pila LIFO) ----
    bool has_pending_alerts() const;
    godot::Dictionary pop_next_alert();
    godot::Array get_recent_history(int n = 10) const;

    // ---- Estado del juego ----
    bool is_game_over() const;
    void reset_game();
};

#endif // GAME_BRIDGE_HPP
