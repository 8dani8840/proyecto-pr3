#include "SaveManager.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

const char* SaveManager::DEFAULT_SAVE_PATH = "user://cold_case_save.json";

namespace {
inline godot::String to_godot_utf8(const std::string& s) {
    return godot::String::utf8(s.c_str());
}

inline std::string from_godot_utf8(const godot::String& s) {
    godot::CharString utf8 = s.utf8();
    return std::string(utf8.get_data() ? utf8.get_data() : "");
}
} // namespace

SaveManager::SaveManager() {
    this->game_bridge_path = NodePath();
    this->save_file_path = String(DEFAULT_SAVE_PATH);
}

void SaveManager::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &SaveManager::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &SaveManager::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_save_file_path", "path"), &SaveManager::set_save_file_path);
    ClassDB::bind_method(D_METHOD("get_save_file_path"), &SaveManager::get_save_file_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "save_file_path"),
                 "set_save_file_path", "get_save_file_path");

    // Metodos publicos
    ClassDB::bind_method(D_METHOD("save_game"), &SaveManager::save_game);
    ClassDB::bind_method(D_METHOD("load_game"), &SaveManager::load_game);
    ClassDB::bind_method(D_METHOD("has_save_file"), &SaveManager::has_save_file);
    ClassDB::bind_method(D_METHOD("delete_save"), &SaveManager::delete_save);
    ClassDB::bind_method(D_METHOD("get_resolved_save_path"), &SaveManager::get_resolved_save_path);

    // Señales
    ADD_SIGNAL(MethodInfo("progress_saved", PropertyInfo(Variant::STRING, "path")));
    ADD_SIGNAL(MethodInfo("progress_loaded", PropertyInfo(Variant::INT, "max_room_unlocked")));
    ADD_SIGNAL(MethodInfo("save_deleted"));
}

GameBridge* SaveManager::resolve_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

// ============================================================================
// Serializacion: SnapshotProgreso (DeSiGNAR) -> JSON -> user:// (FileAccess)
// ============================================================================
bool SaveManager::save_snapshot_to_disk(const SnapshotProgreso& snapshot, const String& path) {
    Dictionary root;
    root["version"] = snapshot.versionFormato;
    root["habitacion_actual"] = snapshot.habitacionActual;
    root["maxima_habitacion_desbloqueada"] = snapshot.maximaHabitacionDesbloqueada;
    root["culpable_actual"] = to_godot_utf8(snapshot.culpableActualId);

    // 1. Serializar el DynArray<SnapshotHabitacion> de DeSiGNAR
    Array rooms_array;
    for (Designar::nat_t i = 0; i < snapshot.habitaciones.size(); ++i) {
        const SnapshotHabitacion& hab = snapshot.habitaciones[i];

        Dictionary room_dict;
        room_dict["id"] = hab.id;
        room_dict["estado"] = to_godot_utf8(SerializadorProgreso::estadoACodigo(hab.estado));

        // Serializar la DLList<std::string> de pistas recolectadas en esa habitacion
        Array clues_array;
        for (Designar::DLList<std::string>::Iterator it(hab.pistasRecolectadas);
             it.has_current(); it.next()) {
            clues_array.push_back(to_godot_utf8(it.get_current()));
        }
        room_dict["pistas_recolectadas"] = clues_array;

        rooms_array.push_back(room_dict);
    }
    root["habitaciones"] = rooms_array;

    // 2. Serializar el DynArray<int> del historial de navegacion
    Array history_array;
    for (Designar::nat_t i = 0; i < snapshot.historialNavegacion.size(); ++i) {
        history_array.push_back(snapshot.historialNavegacion[i]);
    }
    root["historial_navegacion"] = history_array;

    // 3. Serializar el DynArray<PistaVisual> acumulado del AVLTree global (Hab 1..4+)
    Array visual_clues_array;
    for (Designar::nat_t i = 0; i < snapshot.pistasVisuales.size(); ++i) {
        const PistaVisual& pv = snapshot.pistasVisuales[i];
        Dictionary pv_dict;
        pv_dict["nombre"] = to_godot_utf8(pv.nombre);
        pv_dict["ruta_imagen"] = to_godot_utf8(pv.rutaImagen);
        pv_dict["texto_corto"] = to_godot_utf8(pv.textoCorto);
        pv_dict["orden"] = pv.ordenDescubrimiento;
        visual_clues_array.push_back(pv_dict);
    }
    root["pistas_visuales"] = visual_clues_array;

    // 4. Serializar el DynArray<SnapshotItemInventario> acumulado del InventarioHash (DeSiGNAR)
    Array inv_array;
    for (Designar::nat_t i = 0; i < snapshot.inventario.size(); ++i) {
        const SnapshotItemInventario& item = snapshot.inventario[i];
        Dictionary item_dict;
        item_dict["clave"] = to_godot_utf8(item.clave);
        item_dict["nombre"] = to_godot_utf8(item.nombre);
        item_dict["descripcion"] = to_godot_utf8(item.descripcion);
        item_dict["usado"] = item.usado;
        inv_array.push_back(item_dict);
    }
    root["inventario"] = inv_array;

    // 5. Convertir a JSON legible con sangria y escribir en user:// con FileAccess
    String json_text = JSON::stringify(root, "  ");
    Ref<FileAccess> file = FileAccess::open(path, FileAccess::WRITE);
    if (file.is_null()) {
        UtilityFunctions::push_warning(String("SaveManager: no se pudo abrir para escritura: ") + path);
        return false;
    }

    file->store_string(json_text);
    file->flush();
    file->close();
    return true;
}

// ============================================================================
// Deserializacion: user:// (FileAccess) -> JSON -> SnapshotProgreso (DeSiGNAR)
// ============================================================================
bool SaveManager::load_snapshot_from_disk(SnapshotProgreso& out_snapshot, const String& path) {
    out_snapshot = SnapshotProgreso();

    // Si no existe archivo de guardado (primera partida), retornamos false limpiamente
    if (!FileAccess::file_exists(path)) {
        return false;
    }

    Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
    if (file.is_null()) {
        UtilityFunctions::push_warning(String("SaveManager: no se pudo abrir para lectura: ") + path);
        return false;
    }

    String json_text = file->get_as_text();
    file->close();

    if (json_text.is_empty()) {
        return false;
    }

    // Parsear el JSON usando el parser nativo de Godot 4.7
    Variant parsed = JSON::parse_string(json_text);
    if (parsed.get_type() != Variant::DICTIONARY) {
        UtilityFunctions::push_warning("SaveManager: formato JSON invalido en archivo de guardado.");
        return false;
    }

    Dictionary root = parsed;
    out_snapshot.versionFormato = int(root.get("version", SerializadorProgreso::VERSION_ACTUAL));
    out_snapshot.habitacionActual = int(root.get("habitacion_actual", 0));
    out_snapshot.maximaHabitacionDesbloqueada = int(root.get("maxima_habitacion_desbloqueada", 1));
    out_snapshot.culpableActualId = from_godot_utf8(String(root.get("culpable_actual", "")));

    // 1. Reconstruir el DynArray<SnapshotHabitacion> de DeSiGNAR
    out_snapshot.habitaciones.clear();
    Variant rooms_var = root.get("habitaciones", Array());
    if (rooms_var.get_type() == Variant::ARRAY) {
        Array rooms_array = rooms_var;
        for (int i = 0; i < rooms_array.size(); ++i) {
            if (rooms_array[i].get_type() != Variant::DICTIONARY) {
                continue;
            }
            Dictionary room_dict = rooms_array[i];
            int id = int(room_dict.get("id", 0));
            String estado_str = String(room_dict.get("estado", "BLOQUEADA"));
            EstadoAccesoHabitacion estado =
                SerializadorProgreso::codigoAEstado(from_godot_utf8(estado_str));

            SnapshotHabitacion snap_hab(id, estado);

            // Reconstruir la DLList<std::string> de pistas recolectadas de esta habitacion
            Variant clues_var = room_dict.get("pistas_recolectadas", Array());
            if (clues_var.get_type() == Variant::ARRAY) {
                Array clues_array = clues_var;
                for (int c = 0; c < clues_array.size(); ++c) {
                    String clue_str = String(clues_array[c]);
                    if (!clue_str.is_empty()) {
                        snap_hab.pistasRecolectadas.append(from_godot_utf8(clue_str));
                    }
                }
            }

            out_snapshot.habitaciones.append(snap_hab);
        }
    }

    // 2. Reconstruir el DynArray<int> del historial de navegacion
    out_snapshot.historialNavegacion.clear();
    Variant hist_var = root.get("historial_navegacion", Array());
    if (hist_var.get_type() == Variant::ARRAY) {
        Array hist_array = hist_var;
        for (int i = 0; i < hist_array.size(); ++i) {
            out_snapshot.historialNavegacion.append(int(hist_array[i]));
        }
    }

    // 3. Reconstruir el DynArray<PistaVisual> acumulado para restaurar el AVLTree global
    out_snapshot.pistasVisuales.clear();
    Variant vc_var = root.get("pistas_visuales", Array());
    if (vc_var.get_type() == Variant::ARRAY) {
        Array vc_array = vc_var;
        for (int i = 0; i < vc_array.size(); ++i) {
            if (vc_array[i].get_type() != Variant::DICTIONARY) {
                continue;
            }
            Dictionary pv_dict = vc_array[i];
            std::string nombre = from_godot_utf8(String(pv_dict.get("nombre", "")));
            std::string ruta = from_godot_utf8(String(pv_dict.get("ruta_imagen", "")));
            std::string texto = from_godot_utf8(String(pv_dict.get("texto_corto", "")));
            int orden = int(pv_dict.get("orden", i + 1));
            if (!nombre.empty()) {
                out_snapshot.pistasVisuales.append(PistaVisual(nombre, ruta, texto, orden));
            }
        }
    }

    // 4. Reconstruir el DynArray<SnapshotItemInventario> para restaurar el InventarioHash
    out_snapshot.inventario.clear();
    Variant inv_var = root.get("inventario", Array());
    if (inv_var.get_type() == Variant::ARRAY) {
        Array inv_array = inv_var;
        for (int i = 0; i < inv_array.size(); ++i) {
            if (inv_array[i].get_type() != Variant::DICTIONARY) {
                continue;
            }
            Dictionary item_dict = inv_array[i];
            std::string clave = from_godot_utf8(String(item_dict.get("clave", "")));
            std::string nombre = from_godot_utf8(String(item_dict.get("nombre", "")));
            std::string desc = from_godot_utf8(String(item_dict.get("descripcion", "")));
            bool usado = bool(item_dict.get("usado", false));
            if (!clave.empty()) {
                out_snapshot.inventario.append(SnapshotItemInventario(clave, nombre, desc, usado));
            }
        }
    }

    return !out_snapshot.habitaciones.is_empty();
}

bool SaveManager::save_file_exists(const String& path) {
    return FileAccess::file_exists(path);
}

bool SaveManager::delete_save_file(const String& path) {
    if (!FileAccess::file_exists(path)) {
        return true;
    }
    String abs_path = get_absolute_save_path(path);
    Error err = DirAccess::remove_absolute(abs_path);
    return err == OK;
}

String SaveManager::get_absolute_save_path(const String& path) {
    ProjectSettings* ps = ProjectSettings::get_singleton();
    if (ps != nullptr) {
        return ps->globalize_path(path);
    }
    return path;
}

// ============================================================================
// Metodos de instancia (para uso como nodo en escenas de Godot)
// ============================================================================

bool SaveManager::save_game() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return false;
    }
    bool ok = bridge->save_progress();
    if (ok) {
        emit_signal("progress_saved", this->save_file_path);
    }
    return ok;
}

bool SaveManager::load_game() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return false;
    }
    bool ok = bridge->load_progress();
    if (ok) {
        emit_signal("progress_loaded", bridge->get_max_unlocked_room());
    }
    return ok;
}

bool SaveManager::has_save_file() const {
    return save_file_exists(this->save_file_path);
}

bool SaveManager::delete_save() {
    GameBridge* bridge = resolve_bridge();
    bool ok = delete_save_file(this->save_file_path);
    if (bridge != nullptr) {
        bridge->reset_game();
    }
    if (ok) {
        emit_signal("save_deleted");
    }
    return ok;
}

String SaveManager::get_resolved_save_path() const {
    return get_absolute_save_path(this->save_file_path);
}

void SaveManager::set_game_bridge_path(const NodePath& p_path) { this->game_bridge_path = p_path; }
NodePath SaveManager::get_game_bridge_path() const { return this->game_bridge_path; }

void SaveManager::set_save_file_path(const String& p_path) { this->save_file_path = p_path; }
String SaveManager::get_save_file_path() const { return this->save_file_path; }
