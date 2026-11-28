#ifndef GAME_BRIDGE_HPP
#define GAME_BRIDGE_HPP

// GameBridge.hpp — Puente GDExtension entre GameEngine (C++17 + DeSiGNAR) y Godot 4
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include "game/GameEngine.hpp"

class GameBridge : public godot::Node {
    GDCLASS(GameBridge, godot::Node)

private:
    GameEngine engine;

    void emit_pending_alerts_signal();

protected:
    static void _bind_methods();

public:
    GameBridge() = default;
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

    // ---- Pistas (Árbol AVL DeSiGNAR) ----
    bool add_clue(godot::String title, godot::String desc, godot::String category);
    bool analyze_clue(int id);
    godot::Array get_clues() const;
    godot::Array filter_clues(godot::String category) const;
    int get_total_clues() const;

    // ---- Interactuables del Mapa 2D (Tabla Hash DeSiGNAR) ----
    godot::Dictionary interact_with(godot::String object_id);
    bool can_interact(godot::String object_id) const;
    godot::String get_interactable_prompt(godot::String object_id) const;

    // ---- Sospechosos e Introducción (DeSiGNAR DLList + Hash) ----
    godot::Array get_suspects() const;
    godot::Dictionary get_suspect_by_id(godot::String id) const;
    godot::String get_suspects_text() const;
    godot::String get_intro_text() const;
    int get_total_suspects() const;

    // ---- Alertas (Cola FIFO) e Historial (Pila LIFO) ----
    bool has_pending_alerts() const;
    godot::Dictionary pop_next_alert();
    godot::Array get_recent_history(int n = 10) const;

    // ---- Estado del juego ----
    bool is_game_over() const;
    void reset_game();
};

#endif // GAME_BRIDGE_HPP
