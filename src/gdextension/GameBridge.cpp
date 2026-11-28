// GameBridge.cpp — Implementación del puente entre GameEngine (DeSiGNAR) y Godot 4
#include "GameBridge.hpp"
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
} // namespace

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

    // Sospechosos e Introducción
    ClassDB::bind_method(D_METHOD("get_suspects"), &GameBridge::get_suspects);
    ClassDB::bind_method(D_METHOD("get_suspect_by_id", "id"), &GameBridge::get_suspect_by_id);
    ClassDB::bind_method(D_METHOD("get_suspects_text"), &GameBridge::get_suspects_text);
    ClassDB::bind_method(D_METHOD("get_intro_text"), &GameBridge::get_intro_text);
    ClassDB::bind_method(D_METHOD("get_total_suspects"), &GameBridge::get_total_suspects);

    // Alertas e historial
    ClassDB::bind_method(D_METHOD("has_pending_alerts"), &GameBridge::has_pending_alerts);
    ClassDB::bind_method(D_METHOD("pop_next_alert"), &GameBridge::pop_next_alert);
    ClassDB::bind_method(D_METHOD("get_recent_history", "n"), &GameBridge::get_recent_history, DEFVAL(10));

    // Estado general
    ClassDB::bind_method(D_METHOD("is_game_over"), &GameBridge::is_game_over);
    ClassDB::bind_method(D_METHOD("reset_game"), &GameBridge::reset_game);

    // Señales para actualización reactiva de la UI (HUDController)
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
}

void GameBridge::_ready() {
    // GameEngine se auto-inicializa en su constructor por defecto
}

void GameBridge::emit_pending_alerts_signal() {
    if (engine.hayAlertasPendientes()) {
        emit_signal("alerts_updated");
    }
}

// ---- Narrativa y Escenas ----

int GameBridge::get_current_scene_id() const {
    return engine.getEscenaActualId();
}

godot::String GameBridge::get_scene_title() const {
    const NodoNarrativo* escena = const_cast<GameEngine&>(engine).getEscenaActual();
    if (escena != nullptr) {
        return to_godot_utf8(escena->titulo);
    }
    return godot::String("");
}

godot::String GameBridge::get_scene_description() const {
    const NodoNarrativo* escena = const_cast<GameEngine&>(engine).getEscenaActual();
    if (escena != nullptr) {
        return to_godot_utf8(escena->descripcion);
    }
    return godot::String("");
}

godot::Array GameBridge::get_decisions() const {
    godot::Array result;
    auto decisiones = engine.getDecisionesDisponibles();
    for (size_t i = 0; i < decisiones.size(); ++i) {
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
    bool ok = engine.recogerObjeto(from_godot_utf8(key), from_godot_utf8(name), from_godot_utf8(desc));
    if (ok) {
        emit_signal("inventory_changed");
        emit_pending_alerts_signal();
    }
    return ok;
}

bool GameBridge::use_item(godot::String key) {
    bool ok = engine.usarObjeto(from_godot_utf8(key));
    if (ok) {
        emit_signal("inventory_changed");
    }
    return ok;
}

bool GameBridge::has_item(godot::String key) const {
    return engine.tieneObjeto(from_godot_utf8(key));
}

godot::Array GameBridge::get_inventory() const {
    godot::Array result;
    for (const auto& item : engine.obtenerInventario()) {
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
    return engine.getTotalObjetos();
}

// ---- Pistas (AVL) ----

bool GameBridge::add_clue(godot::String title, godot::String desc, godot::String category) {
    CategoriaPista cat = stringACategoria(from_godot_utf8(category));
    bool ok = engine.agregarPista(from_godot_utf8(title), from_godot_utf8(desc), cat);
    if (ok) {
        emit_signal("clues_changed");
        emit_pending_alerts_signal();
    }
    return ok;
}

bool GameBridge::analyze_clue(int id) {
    bool ok = engine.marcarPistaAnalizada(id);
    if (ok) {
        emit_signal("clues_changed");
    }
    return ok;
}

godot::Array GameBridge::get_clues() const {
    godot::Array result;
    for (const auto& pista : engine.obtenerExpediente()) {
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
    auto lista = cat.empty() ? engine.obtenerExpediente() : engine.filtrarPistasPorCategoria(cat);
    for (const auto& pista : lista) {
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
    return engine.getTotalPistas();
}

// ---- Interactuables del Mapa 2D ----

godot::Dictionary GameBridge::interact_with(godot::String object_id) {
    std::string id = from_godot_utf8(object_id);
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
    return engine.puedeInteractuar(from_godot_utf8(object_id));
}

godot::String GameBridge::get_interactable_prompt(godot::String object_id) const {
    const ObjetoInteractuable* obj = engine.consultarInteractuable(from_godot_utf8(object_id));
    if (obj == nullptr) {
        return godot::String("");
    }
    if (obj->unSoloUso && obj->interactuado) {
        return to_godot_utf8(obj->nombre + " (Examinado)");
    }
    return to_godot_utf8("[E / Espacio] Examinar: " + obj->nombre);
}

// ---- Sospechosos e Introducción ----

godot::Array GameBridge::get_suspects() const {
    godot::Array result;
    for (const auto& s : engine.obtenerSospechosos()) {
        godot::Dictionary d;
        d["id"]          = to_godot_utf8(s.id);
        d["nombre"]      = to_godot_utf8(s.nombre);
        d["descripcion"] = to_godot_utf8(s.descripcion);
        d["perfil"]      = to_godot_utf8(s.nombre + ": " + s.descripcion);
        result.push_back(d);
    }
    return result;
}

godot::Dictionary GameBridge::get_suspect_by_id(godot::String id) const {
    godot::Dictionary d;
    const Sospechoso* s = engine.consultarSospechoso(from_godot_utf8(id));
    if (s == nullptr) {
        d["valid"] = false;
        return d;
    }
    d["valid"]       = true;
    d["id"]          = to_godot_utf8(s->id);
    d["nombre"]      = to_godot_utf8(s->nombre);
    d["descripcion"] = to_godot_utf8(s->descripcion);
    return d;
}

godot::String GameBridge::get_suspects_text() const {
    return to_godot_utf8(engine.obtenerTextoSospechosos());
}

godot::String GameBridge::get_intro_text() const {
    return to_godot_utf8(engine.getTextoIntroduccion());
}

int GameBridge::get_total_suspects() const {
    return engine.getTotalSospechosos();
}

// ---- Alertas e Historial ----

bool GameBridge::has_pending_alerts() const {
    return engine.hayAlertasPendientes();
}

godot::Dictionary GameBridge::pop_next_alert() {
    godot::Dictionary d;
    if (!engine.hayAlertasPendientes()) {
        d["valid"] = false;
        d["tipo"] = godot::String("");
        d["descripcion"] = godot::String("");
        return d;
    }
    Evento ev = engine.siguienteAlerta();
    d["valid"] = true;
    d["tipo"] = to_godot_utf8(tipoEventoAString(ev.tipo));
    d["descripcion"] = to_godot_utf8(ev.descripcion);
    d["timestamp"] = to_godot_utf8(ev.timestamp);
    return d;
}

godot::Array GameBridge::get_recent_history(int n) const {
    godot::Array result;
    for (const auto& ev : engine.obtenerHistorialReciente(n)) {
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
    return engine.estaTerminado();
}

void GameBridge::reset_game() {
    engine.reiniciar();
    emit_signal("scene_changed", engine.getEscenaActualId(), get_scene_title());
    emit_signal("inventory_changed");
    emit_signal("clues_changed");
    emit_pending_alerts_signal();
}
