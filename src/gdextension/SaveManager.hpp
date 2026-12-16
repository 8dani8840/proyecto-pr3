#ifndef SAVE_MANAGER_HPP
#define SAVE_MANAGER_HPP

// ============================================================================
// SaveManager.hpp
// Módulo GDExtension (C++17 + Godot 4.7) dedicado al guardado y carga
// automática persistente en disco usando godot::FileAccess y godot::JSON.
//
// Conecta la ruta persistente "user://cold_case_save.json" con las estructuras
// de datos de DeSiGNAR encapsuladas en SnapshotProgreso:
//   - Designar::DynArray<SnapshotHabitacion> (habitaciones 1..5)
//   - Designar::DLList<std::string>          (pistas recolectadas por sala)
//   - Designar::DynArray<int>                (historial de navegación)
// ============================================================================

#include "structures/SerializadorProgreso.hpp"
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;

class SaveManager : public godot::Node {
    GDCLASS(SaveManager, godot::Node)

private:
    godot::NodePath game_bridge_path;
    godot::String save_file_path;

    GameBridge* resolve_bridge() const;

protected:
    static void _bind_methods();

public:
    static const char* DEFAULT_SAVE_PATH;

    SaveManager();
    ~SaveManager() override = default;

    // ------------------------------------------------------------------------
    // API estática C++ (utilizada internamente por GameBridge para autoguardado
    // y autocarga sin depender de un nodo extra en cada escena).
    // ------------------------------------------------------------------------
    static bool save_snapshot_to_disk(const SnapshotProgreso& snapshot,
                                      const godot::String& path = godot::String("user://cold_case_save.json"));
    static bool load_snapshot_from_disk(SnapshotProgreso& out_snapshot,
                                        const godot::String& path = godot::String("user://cold_case_save.json"));
    static bool save_file_exists(const godot::String& path = godot::String("user://cold_case_save.json"));
    static bool delete_save_file(const godot::String& path = godot::String("user://cold_case_save.json"));
    static godot::String get_absolute_save_path(
        const godot::String& path = godot::String("user://cold_case_save.json"));

    // ------------------------------------------------------------------------
    // Métodos expuestos a Godot 4.7 (cuando SaveManager se añade a una escena)
    // ------------------------------------------------------------------------
    bool save_game();
    bool load_game();
    bool has_save_file() const;
    bool delete_save();
    godot::String get_resolved_save_path() const;

    // Propiedades exportadas al Inspector de Godot
    void set_game_bridge_path(const godot::NodePath& p_path);
    godot::NodePath get_game_bridge_path() const;

    void set_save_file_path(const godot::String& p_path);
    godot::String get_save_file_path() const;
};

#endif // SAVE_MANAGER_HPP
