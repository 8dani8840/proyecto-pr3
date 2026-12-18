// GameBridge.cpp - Implementacion del puente entre GameEngine (DeSiGNAR) y Godot 4.7
#include "GameBridge.hpp"
#include "SaveManager.hpp"
#include "VisorPistasController.hpp"
#include "structures/ReconstructorProgresoPrevio.hpp"
#include "game/ConfigCulpable.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace {
inline godot::String to_godot_utf8(const std::string& s) {
    return godot::String::utf8(s.c_str());
}

inline std::string from_godot_utf8(const godot::String& s) {
    godot::CharString utf8 = s.utf8();
    return std::string(utf8.get_data() ? utf8.get_data() : "");
}

godot::Dictionary estado_habitacion_a_diccionario(const EstadoHabitacion& hab) {
    godot::Dictionary d;
    d["valid"] = true;
    d["id"] = hab.id;
    d["name"] = to_godot_utf8(hab.nombre);
    d["scene_path"] = to_godot_utf8(hab.rutaEscena);
    d["state"] = to_godot_utf8(GestorProgresoHabitaciones::estadoAString(hab.estado));
    d["unlocked"] = (hab.estado == EstadoAccesoHabitacion::DESBLOQUEADA ||
                     hab.estado == EstadoAccesoHabitacion::RESUELTA);
    d["resolved"] = (hab.estado == EstadoAccesoHabitacion::RESUELTA);
    d["clues_collected"] = hab.contarPistasRecolectadas();
    d["clues_required"] = hab.contarPistasRequeridas();
    return d;
}
} // namespace

GameBridge::GameBridge() {
    // Asegurar que la instancia compartida de GameEngine este inicializada
    (void)shared_engine();
}

GameEngine& GameBridge::shared_engine() {
    // Instancia estatica compartida: conserva inventario, pistas AVL y desbloqueos
    // de habitaciones 1..5 entre cambios de escena (MainScene -> Comienzo -> MapaNivel -> HabitacionN).
    static GameEngine instance;
    return instance;
}

bool& GameBridge::progress_loaded_once() {
    // Garantiza que la carga automatica desde disco se ejecute una sola vez
    // al iniciar la aplicacion (evitando sobreescribir el estado vivo al cambiar de escena).
    static bool loaded = false;
    return loaded;
}

void GameBridge::_bind_methods() {
    // Escenas y narrativa
    ClassDB::bind_method(D_METHOD("get_current_scene_id"), &GameBridge::get_current_scene_id);
    ClassDB::bind_method(D_METHOD("get_scene_title"), &GameBridge::get_scene_title);
    ClassDB::bind_method(D_METHOD("get_scene_description"), &GameBridge::get_scene_description);
    ClassDB::bind_method(D_METHOD("get_decisions"), &GameBridge::get_decisions);
    ClassDB::bind_method(D_METHOD("take_decision", "id"), &GameBridge::take_decision);

    // Inventario
    ClassDB::bind_method(D_METHOD("collect_item", "key", "name", "desc"), &GameBridge::collect_item);
    ClassDB::bind_method(D_METHOD("use_item", "key"), &GameBridge::use_item);
    ClassDB::bind_method(D_METHOD("has_item", "key"), &GameBridge::has_item);
    ClassDB::bind_method(D_METHOD("get_inventory"), &GameBridge::get_inventory);
    ClassDB::bind_method(D_METHOD("get_total_items"), &GameBridge::get_total_items);

    // Pistas (AVL)
    ClassDB::bind_method(D_METHOD("add_clue", "title", "desc", "category"), &GameBridge::add_clue);
    ClassDB::bind_method(D_METHOD("analyze_clue", "id"), &GameBridge::analyze_clue);
    ClassDB::bind_method(D_METHOD("get_clues"), &GameBridge::get_clues);
    ClassDB::bind_method(D_METHOD("filter_clues", "category"), &GameBridge::filter_clues);
    ClassDB::bind_method(D_METHOD("get_total_clues"), &GameBridge::get_total_clues);

    // Interactuables del mapa 2D
    ClassDB::bind_method(D_METHOD("interact_with", "object_id"), &GameBridge::interact_with);
    ClassDB::bind_method(D_METHOD("can_interact", "object_id"), &GameBridge::can_interact);
    ClassDB::bind_method(D_METHOD("get_interactable_prompt", "object_id"), &GameBridge::get_interactable_prompt);

    // Sospechosos e Introduccion
    ClassDB::bind_method(D_METHOD("get_suspects"), &GameBridge::get_suspects);
    ClassDB::bind_method(D_METHOD("get_suspect_by_id", "id"), &GameBridge::get_suspect_by_id);
    ClassDB::bind_method(D_METHOD("get_suspect_by_index", "index"), &GameBridge::get_suspect_by_index);
    ClassDB::bind_method(D_METHOD("get_suspects_text"), &GameBridge::get_suspects_text);
    ClassDB::bind_method(D_METHOD("get_intro_text"), &GameBridge::get_intro_text);
    ClassDB::bind_method(D_METHOD("get_total_suspects"), &GameBridge::get_total_suspects);

    // Culpable rotativo y pistas generales / por culpable
    ClassDB::bind_method(D_METHOD("get_culprit_id"), &GameBridge::get_culprit_id);
    ClassDB::bind_method(D_METHOD("rotate_culprit"), &GameBridge::rotate_culprit);
    ClassDB::bind_method(D_METHOD("select_random_culprit", "seed"), &GameBridge::select_random_culprit);
    ClassDB::bind_method(D_METHOD("set_culprit_id", "id"), &GameBridge::set_culprit_id);
    ClassDB::bind_method(D_METHOD("is_manual_culprit_selection_enabled"),
                         &GameBridge::is_manual_culprit_selection_enabled);
    ClassDB::bind_method(D_METHOD("get_active_room_clues", "room_id"), &GameBridge::get_active_room_clues);

    // Poderes especiales (oportunidad, etc.)
    ClassDB::bind_method(D_METHOD("obtain_power", "id", "name", "desc", "image_path", "origin_room"),
                         &GameBridge::obtain_power);
    ClassDB::bind_method(D_METHOD("has_power", "id"), &GameBridge::has_power);
    ClassDB::bind_method(D_METHOD("was_power_collected", "id"), &GameBridge::was_power_collected);
    ClassDB::bind_method(D_METHOD("use_power", "id", "room_id"), &GameBridge::use_power);
    ClassDB::bind_method(D_METHOD("get_powers"), &GameBridge::get_powers);

    // Progreso de Habitaciones 1..5 (DeSiGNAR)
    ClassDB::bind_method(D_METHOD("is_room_unlocked", "room_id"), &GameBridge::is_room_unlocked);
    ClassDB::bind_method(D_METHOD("is_room_resolved", "room_id"), &GameBridge::is_room_resolved);
    ClassDB::bind_method(D_METHOD("get_room_info", "room_id"), &GameBridge::get_room_info);
    ClassDB::bind_method(D_METHOD("get_all_rooms_status"), &GameBridge::get_all_rooms_status);
    ClassDB::bind_method(D_METHOD("get_current_room_id"), &GameBridge::get_current_room_id);
    ClassDB::bind_method(D_METHOD("set_current_room_id", "room_id"), &GameBridge::set_current_room_id);
    ClassDB::bind_method(D_METHOD("try_enter_room", "room_id"), &GameBridge::try_enter_room);
    ClassDB::bind_method(D_METHOD("register_room_required_clue", "room_id", "clue_id"),
                         &GameBridge::register_room_required_clue);
    ClassDB::bind_method(D_METHOD("complete_room_clue", "clue_id"), &GameBridge::complete_room_clue);
    ClassDB::bind_method(D_METHOD("mark_room_resolved", "room_id"), &GameBridge::mark_room_resolved);
    ClassDB::bind_method(D_METHOD("has_map_messages"), &GameBridge::has_map_messages);
    ClassDB::bind_method(D_METHOD("pop_map_message"), &GameBridge::pop_map_message);
    ClassDB::bind_method(D_METHOD("get_room_navigation_history", "max_items"),
                         &GameBridge::get_room_navigation_history, DEFVAL(10));
    ClassDB::bind_method(D_METHOD("get_max_unlocked_room"), &GameBridge::get_max_unlocked_room);

    // Guardado y carga automatica persistente (user:// + DeSiGNAR)
    ClassDB::bind_method(D_METHOD("save_progress"), &GameBridge::save_progress);
    ClassDB::bind_method(D_METHOD("load_progress"), &GameBridge::load_progress);
    ClassDB::bind_method(D_METHOD("ensure_previous_rooms_state", "room_id"),
                         &GameBridge::ensure_previous_rooms_state);
    ClassDB::bind_method(D_METHOD("has_saved_progress"), &GameBridge::has_saved_progress);
    ClassDB::bind_method(D_METHOD("delete_saved_progress"), &GameBridge::delete_saved_progress);
    ClassDB::bind_method(D_METHOD("get_save_file_absolute_path"), &GameBridge::get_save_file_absolute_path);

    // Alertas e historial
    ClassDB::bind_method(D_METHOD("has_pending_alerts"), &GameBridge::has_pending_alerts);
    ClassDB::bind_method(D_METHOD("pop_next_alert"), &GameBridge::pop_next_alert);
    ClassDB::bind_method(D_METHOD("get_recent_history", "n"), &GameBridge::get_recent_history, DEFVAL(10));

    // Estado general
    ClassDB::bind_method(D_METHOD("is_game_over"), &GameBridge::is_game_over);
    ClassDB::bind_method(D_METHOD("reset_game"), &GameBridge::reset_game);

    // Señales para actualizacion reactiva de la UI (HUDController, MapController, RoomController)
    ADD_SIGNAL(MethodInfo("scene_changed",
                          PropertyInfo(Variant::INT, "scene_id"),
                          PropertyInfo(Variant::STRING, "title")));
    ADD_SIGNAL(MethodInfo("inventory_changed"));
    ADD_SIGNAL(MethodInfo("clues_changed"));
    ADD_SIGNAL(MethodInfo("alerts_updated"));
    ADD_SIGNAL(MethodInfo("interaction_feedback",
                          PropertyInfo(Variant::STRING, "object_id"),
                          PropertyInfo(Variant::BOOL, "success"),
                          PropertyInfo(Variant::STRING, "message")));
    ADD_SIGNAL(MethodInfo("game_over_reached",
                          PropertyInfo(Variant::STRING, "ending_title")));
    ADD_SIGNAL(MethodInfo("room_progress_changed",
                          PropertyInfo(Variant::INT, "room_id")));
    ADD_SIGNAL(MethodInfo("room_resolved",
                          PropertyInfo(Variant::INT, "room_id")));
    ADD_SIGNAL(MethodInfo("room_unlocked",
                          PropertyInfo(Variant::INT, "room_id")));
    ADD_SIGNAL(MethodInfo("room_access_denied",
                          PropertyInfo(Variant::INT, "room_id"),
                          PropertyInfo(Variant::STRING, "reason")));
    ADD_SIGNAL(MethodInfo("power_obtained",
                          PropertyInfo(Variant::STRING, "power_id"),
                          PropertyInfo(Variant::STRING, "power_name")));
}

void GameBridge::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Carga automatica al iniciar el juego: si existe user://cold_case_save.json,
    // restaura el progreso guardado en las estructuras DeSiGNAR; si es primera
    // partida, mantiene la configuracion inicial (solo Habitacion 1 desbloqueada).
    if (!progress_loaded_once()) {
        progress_loaded_once() = true;
        if (SaveManager::save_file_exists()) {
            load_progress();
        }
    }
}

void GameBridge::emit_pending_alerts_signal() {
    if (shared_engine().hayAlertasPendientes()) {
        emit_signal("alerts_updated");
    }
}

// ---- Narrativa y Escenas ----

int GameBridge::get_current_scene_id() const {
    return shared_engine().getEscenaActualId();
}

godot::String GameBridge::get_scene_title() const {
    const NodoNarrativo* escena = shared_engine().getEscenaActual();
    if (escena != nullptr) {
        return to_godot_utf8(escena->titulo);
    }
    return godot::String("");
}

godot::String GameBridge::get_scene_description() const {
    const NodoNarrativo* escena = shared_engine().getEscenaActual();
    if (escena != nullptr) {
        return to_godot_utf8(escena->descripcion);
    }
    return godot::String("");
}

godot::Array GameBridge::get_decisions() const {
    godot::Array result;
    Designar::DynArray<AristaDecision> decisiones = shared_engine().getDecisionesDisponibles();
    for (Designar::nat_t i = 0; i < decisiones.size(); ++i) {
        godot::Dictionary d;
        d["index"] = static_cast<int>(i);
        d["id_destino"] = decisiones[i].idDestino;
        d["texto"] = to_godot_utf8(decisiones[i].textoDecision);
        d["condicion"] = to_godot_utf8(decisiones[i].condicion);
        result.push_back(d);
    }
    return result;
}

bool GameBridge::take_decision(int id) {
    GameEngine& engine = shared_engine();
    bool ok = engine.tomarDecision(id);
    if (ok) {
        emit_signal("scene_changed", engine.getEscenaActualId(), get_scene_title());
        emit_pending_alerts_signal();
        if (engine.estaTerminado()) {
            emit_signal("game_over_reached", get_scene_title());
        }
    }
    return ok;
}

// ---- Inventario ----

bool GameBridge::collect_item(godot::String key, godot::String name, godot::String desc) {
    bool ok = shared_engine().recogerObjeto(from_godot_utf8(key), from_godot_utf8(name), from_godot_utf8(desc));
    if (ok) {
        emit_signal("inventory_changed");
        emit_pending_alerts_signal();
        // Persistimos de inmediato el inventario acumulado (Designar::SeparateChainingHashTable)
        save_progress();
    }
    return ok;
}

bool GameBridge::use_item(godot::String key) {
    bool ok = shared_engine().usarObjeto(from_godot_utf8(key));
    if (ok) {
        emit_signal("inventory_changed");
    }
    return ok;
}

bool GameBridge::has_item(godot::String key) const {
    return shared_engine().tieneObjeto(from_godot_utf8(key));
}

godot::Array GameBridge::get_inventory() const {
    godot::Array result;
    Designar::DynArray<ObjetoInventario> items = shared_engine().obtenerInventario();
    for (Designar::nat_t i = 0; i < items.size(); ++i) {
        const ObjetoInventario& item = items[i];
        godot::Dictionary d;
        d["key"]   = to_godot_utf8(item.clave);
        d["name"]  = to_godot_utf8(item.nombre);
        d["desc"]  = to_godot_utf8(item.descripcion);
        d["usado"] = item.usado;
        result.push_back(d);
    }
    return result;
}

int GameBridge::get_total_items() const {
    return shared_engine().getTotalObjetos();
}

// ---- Pistas (AVL) ----

bool GameBridge::add_clue(godot::String title, godot::String desc, godot::String category) {
    CategoriaPista cat = stringACategoria(from_godot_utf8(category));
    bool ok = shared_engine().agregarPista(from_godot_utf8(title), from_godot_utf8(desc), cat);
    if (ok) {
        emit_signal("clues_changed");
        emit_pending_alerts_signal();
    }
    return ok;
}

bool GameBridge::analyze_clue(int id) {
    bool ok = shared_engine().marcarPistaAnalizada(id);
    if (ok) {
        emit_signal("clues_changed");
    }
    return ok;
}

godot::Array GameBridge::get_clues() const {
    godot::Array result;
    Designar::DynArray<Pista> pistas = shared_engine().obtenerExpediente();
    for (Designar::nat_t i = 0; i < pistas.size(); ++i) {
        const Pista& pista = pistas[i];
        godot::Dictionary d;
        d["id"]          = pista.id;
        d["titulo"]      = to_godot_utf8(pista.titulo);
        d["descripcion"] = to_godot_utf8(pista.descripcion);
        d["categoria"]   = to_godot_utf8(categoriaAString(pista.categoria));
        d["analizada"]   = pista.analizada;
        result.push_back(d);
    }
    return result;
}

godot::Array GameBridge::filter_clues(godot::String category) const {
    godot::Array result;
    std::string cat = from_godot_utf8(category);
    Designar::DynArray<Pista> lista = cat.empty() ? shared_engine().obtenerExpediente()
                                                  : shared_engine().filtrarPistasPorCategoria(cat);
    for (Designar::nat_t i = 0; i < lista.size(); ++i) {
        const Pista& pista = lista[i];
        godot::Dictionary d;
        d["id"]          = pista.id;
        d["titulo"]      = to_godot_utf8(pista.titulo);
        d["descripcion"] = to_godot_utf8(pista.descripcion);
        d["categoria"]   = to_godot_utf8(categoriaAString(pista.categoria));
        d["analizada"]   = pista.analizada;
        result.push_back(d);
    }
    return result;
}

int GameBridge::get_total_clues() const {
    return shared_engine().getTotalPistas();
}

// ---- Interactuables del Mapa 2D ----

godot::Dictionary GameBridge::interact_with(godot::String object_id) {
    GameEngine& engine = shared_engine();
    std::string id = from_godot_utf8(object_id);

    // Guardamos el estado previo de la habitacion activa para detectar resolucion/desbloqueo
    int room_before = engine.getHabitacionActualId();
    bool was_resolved_before = (room_before > 0) ? engine.estaHabitacionResuelta(room_before) : false;

    ResultadoInteraccion res = engine.interactuarCon(id);

    godot::Dictionary d;
    d["success"]        = res.exito;
    d["requires_item"]  = res.requiereObjeto;
    d["message"]        = to_godot_utf8(res.mensaje);
    d["added_item"]     = res.agregoObjeto;
    d["added_clue"]     = res.agregoPista;
    d["changed_scene"]  = res.cambioEscena;

    emit_signal("interaction_feedback", object_id, res.exito, to_godot_utf8(res.mensaje));

    if (res.agregoObjeto) {
        emit_signal("inventory_changed");
    }
    if (res.agregoPista) {
        emit_signal("clues_changed");
    }
    if (res.exito && room_before > 0) {
        emit_signal("room_progress_changed", room_before);
        if (!was_resolved_before && engine.estaHabitacionResuelta(room_before)) {
            emit_signal("room_resolved", room_before);
            int next_room = room_before + 1;
            if (engine.estaHabitacionDesbloqueada(next_room)) {
                emit_signal("room_unlocked", next_room);
            }
        }
        // Autoguardado inmediato tras recolectar una evidencia o resolver una habitacion
        save_progress();
    }
    if (res.cambioEscena) {
        emit_signal("scene_changed", engine.getEscenaActualId(), get_scene_title());
        if (engine.estaTerminado()) {
            emit_signal("game_over_reached", get_scene_title());
        }
    }
    emit_pending_alerts_signal();

    return d;
}

bool GameBridge::can_interact(godot::String object_id) const {
    return shared_engine().puedeInteractuar(from_godot_utf8(object_id));
}

godot::String GameBridge::get_interactable_prompt(godot::String object_id) const {
    const ObjetoInteractuable* obj = shared_engine().consultarInteractuable(from_godot_utf8(object_id));
    if (obj == nullptr) {
        return godot::String("");
    }
    if (obj->unSoloUso && obj->interactuado) {
        return to_godot_utf8(obj->nombre + " (Examinado)");
    }
    return to_godot_utf8("[E / Espacio] Examinar: " + obj->nombre);
}

// ---- Sospechosos e Introduccion ----

godot::Array GameBridge::get_suspects() const {
    godot::Array result;
    // Recorremos el DynArray<Sospechoso> de DeSiGNAR (sin std::vector)
    const Designar::DynArray<Sospechoso>& lista = shared_engine().obtenerSospechosos();
    for (Designar::nat_t i = 0; i < lista.size(); ++i) {
        const Sospechoso& s = lista[i];
        godot::Dictionary d;
        d["valid"]       = true;
        d["id"]          = to_godot_utf8(s.id);
        d["nombre"]      = to_godot_utf8(s.nombre);
        d["rol"]         = to_godot_utf8(s.rolVinculo);
        d["declaracion"] = to_godot_utf8(s.declaracion);
        d["dato_clave"]  = to_godot_utf8(s.datoClave);
        d["ficha"]       = to_godot_utf8(s.formatearFicha());
        result.push_back(d);
    }
    return result;
}

godot::Dictionary GameBridge::get_suspect_by_id(godot::String id) const {
    godot::Dictionary d;
    const Sospechoso* s = shared_engine().consultarSospechoso(from_godot_utf8(id));
    if (s == nullptr) {
        d["valid"] = false;
        return d;
    }
    d["valid"]       = true;
    d["id"]          = to_godot_utf8(s->id);
    d["nombre"]      = to_godot_utf8(s->nombre);
    d["rol"]         = to_godot_utf8(s->rolVinculo);
    d["declaracion"] = to_godot_utf8(s->declaracion);
    d["dato_clave"]  = to_godot_utf8(s->datoClave);
    d["ficha"]       = to_godot_utf8(s->formatearFicha());
    return d;
}

godot::Dictionary GameBridge::get_suspect_by_index(int index) const {
    godot::Dictionary d;
    const Sospechoso* s = shared_engine().consultarSospechosoPorIndice(index);
    if (s == nullptr) {
        d["valid"] = false;
        return d;
    }
    d["valid"]       = true;
    d["id"]          = to_godot_utf8(s->id);
    d["nombre"]      = to_godot_utf8(s->nombre);
    d["rol"]         = to_godot_utf8(s->rolVinculo);
    d["declaracion"] = to_godot_utf8(s->declaracion);
    d["dato_clave"]  = to_godot_utf8(s->datoClave);
    d["ficha"]       = to_godot_utf8(s->formatearFicha());
    return d;
}

godot::String GameBridge::get_suspects_text() const {
    return to_godot_utf8(shared_engine().obtenerTextoSospechosos());
}

godot::String GameBridge::get_intro_text() const {
    return to_godot_utf8(shared_engine().getTextoIntroduccion());
}

int GameBridge::get_total_suspects() const {
    return shared_engine().getTotalSospechosos();
}

// ---- Progreso de Habitaciones 1..5 (DeSiGNAR) ----

bool GameBridge::is_room_unlocked(int room_id) const {
    return shared_engine().estaHabitacionDesbloqueada(room_id);
}

bool GameBridge::is_room_resolved(int room_id) const {
    return shared_engine().estaHabitacionResuelta(room_id);
}

godot::Dictionary GameBridge::get_room_info(int room_id) const {
    const EstadoHabitacion* hab = shared_engine().obtenerEstadoHabitacion(room_id);
    if (hab == nullptr) {
        godot::Dictionary d;
        d["valid"] = false;
        return d;
    }
    return estado_habitacion_a_diccionario(*hab);
}

godot::Array GameBridge::get_all_rooms_status() const {
    godot::Array result;
    const Designar::DynArray<EstadoHabitacion>& lista = shared_engine().obtenerTodasLasHabitaciones();
    for (Designar::nat_t i = 0; i < lista.size(); ++i) {
        result.push_back(estado_habitacion_a_diccionario(lista[i]));
    }
    return result;
}

int GameBridge::get_current_room_id() const {
    return shared_engine().getHabitacionActualId();
}

void GameBridge::set_current_room_id(int room_id) {
    shared_engine().setHabitacionActualId(room_id);
    if (!Engine::get_singleton()->is_editor_hint() && progress_loaded_once()) {
        save_progress();
    }
}

godot::Dictionary GameBridge::try_enter_room(int room_id) {
    ResultadoAccesoHabitacion res = shared_engine().intentarEntrarHabitacion(room_id);

    godot::Dictionary d;
    d["allowed"] = res.permitido;
    d["room_id"] = res.idHabitacion;
    d["scene_path"] = to_godot_utf8(res.rutaEscena);
    d["message"] = to_godot_utf8(res.mensaje);

    if (res.permitido) {
        // Guardamos automaticamente la habitacion actual y el historial DynStack
        save_progress();
    } else {
        emit_signal("room_access_denied", room_id, to_godot_utf8(res.mensaje));
    }
    emit_pending_alerts_signal();
    return d;
}

bool GameBridge::register_room_required_clue(int room_id, godot::String clue_id) {
    bool ok = shared_engine().registrarPistaRequeridaHabitacion(room_id, from_godot_utf8(clue_id));
    if (ok) {
        emit_signal("room_progress_changed", room_id);
    }
    return ok;
}

bool GameBridge::complete_room_clue(godot::String clue_id) {
    int habResuelta = 0;
    int habDesbloqueada = 0;
    bool ok = shared_engine().registrarPistaHabitacion(from_godot_utf8(clue_id), &habResuelta, &habDesbloqueada);
    if (ok) {
        int current = shared_engine().getHabitacionActualId();
        if (current > 0) {
            emit_signal("room_progress_changed", current);
        }
        if (habResuelta > 0) {
            emit_signal("room_resolved", habResuelta);
        }
        if (habDesbloqueada > 0) {
            emit_signal("room_unlocked", habDesbloqueada);
        }
        save_progress();
        emit_pending_alerts_signal();
    }
    return ok;
}

bool GameBridge::mark_room_resolved(int room_id) {
    int habDesbloqueada = 0;
    bool ok = shared_engine().marcarHabitacionResuelta(room_id, &habDesbloqueada);
    if (ok) {
        emit_signal("room_progress_changed", room_id);
        emit_signal("room_resolved", room_id);
        if (habDesbloqueada > 0) {
            emit_signal("room_unlocked", habDesbloqueada);
        }
        save_progress();
        emit_pending_alerts_signal();
    }
    return ok;
}

bool GameBridge::has_map_messages() const {
    return shared_engine().hayMensajesMapa();
}

godot::String GameBridge::pop_map_message() {
    return to_godot_utf8(shared_engine().extraerMensajeMapa());
}

godot::Array GameBridge::get_room_navigation_history(int max_items) const {
    godot::Array result;
    Designar::DynArray<int> hist = shared_engine().obtenerHistorialHabitaciones(max_items);
    for (Designar::nat_t i = 0; i < hist.size(); ++i) {
        result.push_back(hist[i]);
    }
    return result;
}

int GameBridge::get_max_unlocked_room() const {
    return shared_engine().getMaximaHabitacionDesbloqueada();
}

// ---- Guardado y Carga Automatica Persistente (user:// + DeSiGNAR) ----

bool GameBridge::save_progress() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return false;
    }
    SnapshotProgreso snapshot = shared_engine().exportarSnapshotProgreso();
    // Exportamos tambien el AVLTree global de pistas visuales (Designar::DynArray<PistaVisual>)
    snapshot.pistasVisuales = VisorPistasController::exportar_pistas_visuales_avl();
    return SaveManager::save_snapshot_to_disk(snapshot);
}

bool GameBridge::load_progress() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return false;
    }
    SnapshotProgreso snapshot;
    if (!SaveManager::load_snapshot_from_disk(snapshot)) {
        return false;
    }
    bool ok = shared_engine().aplicarSnapshotProgreso(snapshot);
    if (ok) {
        // Restauramos en el Designar::AVLTree global UNICAMENTE las pistas visuales
        // de las habitaciones estrictamente anteriores (1 .. habitacionObjetivo - 1)
        // segun el culpable activo, excluyendo la habitacion actual para que el
        // jugador deba explorar y resolver la sala en la que se quedo.
        int maxDesbloqueada = shared_engine().getMaximaHabitacionDesbloqueada();
        int habitacionObjetivo = ReconstructorProgresoPrevio::determinarHabitacionObjetivoRestauracion(
            shared_engine().getHabitacionActualId(),
            maxDesbloqueada
        );
        std::string culp = shared_engine().getCulpableActualId();
        Designar::DynArray<PistaVisual> previas =
            ReconstructorProgresoPrevio::generarPistasVisualesPrevias(habitacionObjetivo, culp);
        VisorPistasController::importar_pistas_visuales_avl(previas);

        emit_signal("inventory_changed");
        emit_signal("clues_changed");
        emit_signal("room_progress_changed", maxDesbloqueada);
    }
    return ok;
}

void GameBridge::ensure_previous_rooms_state(int room_id) {
    if (room_id < 1) {
        return;
    }

    GameEngine& engine = shared_engine();
    std::string culp = engine.getCulpableActualId();

    // Limite estricto = room_id: solo se restauran pistas e inventario de las
    // habitaciones anteriores (1 .. room_id - 1), nunca de la habitacion actual.
    // Ejemplo: al entrar/volver a habitacion3 se cargan solo habitacion1 y habitacion2.
    engine.limpiarInventario();
    Designar::DynArray<SnapshotItemInventario> itemsPrevios =
        ReconstructorProgresoPrevio::generarInventarioPrevio(room_id, culp);
    for (Designar::nat_t i = 0; i < itemsPrevios.size(); ++i) {
        const SnapshotItemInventario& item = itemsPrevios[i];
        engine.recogerObjeto(item.clave, item.nombre, item.descripcion);
        if (item.clave == "oportunidad" && !engine.fuePoderRecogido("oportunidad")) {
            engine.obtenerPoder("oportunidad", "Oportunidad", item.descripcion, "res://assets/oportunidad.png", 1);
        } else if (item.clave == "oportunidad_hab2" && !engine.fuePoderRecogido("oportunidad_hab2")) {
            engine.obtenerPoder("oportunidad_hab2", "Oportunidad", item.descripcion, "res://assets/oportunidad.png", 2);
        }
    }
    // Vaciamos alertas generadas por la restauracion silenciosa del inventario previo
    // (evita que al entrar a habitacion4 salte la alerta heredada de la linterna).
    while (engine.hayAlertasPendientes()) {
        engine.siguienteAlerta();
    }

    // Reconstruimos el Designar::AVLTree de Pistas con SOLO las habitaciones previas
    // filtradas estrictamente por el culpable activo (sin pistas de room_id).
    Designar::DynArray<PistaVisual> pistasPrevias =
        ReconstructorProgresoPrevio::generarPistasVisualesPrevias(room_id, culp);
    VisorPistasController::importar_pistas_visuales_avl(pistasPrevias);

    emit_signal("inventory_changed");
    emit_signal("clues_changed");
}

bool GameBridge::has_saved_progress() const {
    return SaveManager::save_file_exists();
}

bool GameBridge::delete_saved_progress() {
    return SaveManager::delete_save_file();
}

godot::String GameBridge::get_save_file_absolute_path() const {
    return SaveManager::get_absolute_save_path();
}

// ---- Alertas e Historial ----

bool GameBridge::has_pending_alerts() const {
    return shared_engine().hayAlertasPendientes();
}

godot::Dictionary GameBridge::pop_next_alert() {
    godot::Dictionary d;
    if (!shared_engine().hayAlertasPendientes()) {
        d["valid"] = false;
        d["tipo"] = godot::String("");
        d["descripcion"] = godot::String("");
        return d;
    }
    Evento ev = shared_engine().siguienteAlerta();
    d["valid"] = true;
    d["tipo"] = to_godot_utf8(tipoEventoAString(ev.tipo));
    d["descripcion"] = to_godot_utf8(ev.descripcion);
    d["timestamp"] = to_godot_utf8(ev.timestamp);
    return d;
}

godot::Array GameBridge::get_recent_history(int n) const {
    godot::Array result;
    Designar::DynArray<Evento> eventos = shared_engine().obtenerHistorialReciente(n);
    for (Designar::nat_t i = 0; i < eventos.size(); ++i) {
        const Evento& ev = eventos[i];
        godot::Dictionary d;
        d["tipo"] = to_godot_utf8(tipoEventoAString(ev.tipo));
        d["descripcion"] = to_godot_utf8(ev.descripcion);
        d["timestamp"] = to_godot_utf8(ev.timestamp);
        result.push_back(d);
    }
    return result;
}

// ---- Estado General ----

bool GameBridge::is_game_over() const {
    return shared_engine().estaTerminado();
}

void GameBridge::reset_game() {
    GameEngine& engine = shared_engine();
    engine.reiniciar();
    VisorPistasController::limpiar_gestor_compartido();
    // Borrar el archivo persistente en user:// para iniciar una partida limpia
    SaveManager::delete_save_file();
    emit_signal("scene_changed", engine.getEscenaActualId(), get_scene_title());
    emit_signal("inventory_changed");
    emit_signal("clues_changed");
    emit_signal("room_progress_changed", 1);
    emit_pending_alerts_signal();
}


// ---- Culpable Rotativo y Pistas Generales / por Culpable (DeSiGNAR) ----

godot::String GameBridge::get_culprit_id() const {
    return to_godot_utf8(shared_engine().getCulpableActualId());
}

godot::String GameBridge::rotate_culprit() {
    std::string anterior = shared_engine().getCulpableActualId();
    std::string nuevo = shared_engine().rotarCulpableCaso();
    if (nuevo != anterior) {
        // Limpiamos el AVLTree de pistas visuales al cambiar de caso para evitar mezclas
        VisorPistasController::limpiar_gestor_compartido();
        emit_signal("clues_changed");
    }
    return to_godot_utf8(nuevo);
}

godot::String GameBridge::select_random_culprit(int seed) {
    std::string anterior = shared_engine().getCulpableActualId();
    std::string nuevo = shared_engine().seleccionarCulpableAleatorioCaso(static_cast<unsigned int>(seed));
    if (nuevo != anterior) {
        VisorPistasController::limpiar_gestor_compartido();
        emit_signal("clues_changed");
    }
    return to_godot_utf8(nuevo);
}

bool GameBridge::set_culprit_id(godot::String id) {
    std::string anterior = shared_engine().getCulpableActualId();
    bool cambiado = shared_engine().establecerCulpableCaso(from_godot_utf8(id));
    if (cambiado && shared_engine().getCulpableActualId() != anterior) {
        // Evita residuos del culpable anterior en el AVLTree de Pistas
        VisorPistasController::limpiar_gestor_compartido();
        emit_signal("clues_changed");
    }
    return cambiado;
}

bool GameBridge::is_manual_culprit_selection_enabled() const {
    return ConfigCulpable::PERMITIR_SELECCION_MANUAL_CULPABLE;
}

godot::Array GameBridge::get_active_room_clues(int room_id) const {
    godot::Array result;
    Designar::DynArray<PistaCaso> pistas = shared_engine().obtenerPistasActivasHabitacion(room_id);
    for (Designar::nat_t i = 0; i < pistas.size(); ++i) {
        const PistaCaso& p = pistas[i];
        godot::Dictionary d;
        d["key"] = to_godot_utf8(p.claveUnica);
        d["room_id"] = p.habitacionId;
        d["is_general"] = (p.alcance == AlcancePistaCaso::GENERAL);
        d["culprit_id"] = to_godot_utf8(p.culpableId);
        d["name"] = to_godot_utf8(p.nombre);
        d["description"] = to_godot_utf8(p.descripcion);
        d["image_path"] = to_godot_utf8(p.rutaImagen);
        result.push_back(d);
    }
    return result;
}

// ---- Poderes Especiales (ej. "oportunidad" en DeSiGNAR) ----

bool GameBridge::obtain_power(godot::String id, godot::String name, godot::String desc,
                              godot::String image_path, int origin_room) {
    bool ok = shared_engine().obtenerPoder(
        from_godot_utf8(id),
        from_godot_utf8(name),
        from_godot_utf8(desc),
        from_godot_utf8(image_path),
        origin_room
    );
    if (ok) {
        emit_signal("power_obtained", id, name);
        emit_pending_alerts_signal();
    }
    return ok;
}

bool GameBridge::has_power(godot::String id) const {
    return shared_engine().tienePoderDisponible(from_godot_utf8(id));
}

bool GameBridge::was_power_collected(godot::String id) const {
    return shared_engine().fuePoderRecogido(from_godot_utf8(id));
}

bool GameBridge::use_power(godot::String id, int room_id) {
    return shared_engine().usarPoder(from_godot_utf8(id), room_id);
}

godot::Array GameBridge::get_powers() const {
    godot::Array result;
    Designar::DynArray<PoderJugador> poderes = shared_engine().obtenerPoderesJugador();
    for (Designar::nat_t i = 0; i < poderes.size(); ++i) {
        const PoderJugador& p = poderes[i];
        godot::Dictionary d;
        d["id"] = to_godot_utf8(p.id);
        d["name"] = to_godot_utf8(p.nombre);
        d["description"] = to_godot_utf8(p.descripcion);
        d["image_path"] = to_godot_utf8(p.rutaImagen);
        d["uses_available"] = p.usosDisponibles;
        d["origin_room"] = p.habitacionOrigen;
        result.push_back(d);
    }
    return result;
}
