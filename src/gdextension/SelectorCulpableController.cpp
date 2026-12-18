#include "SelectorCulpableController.hpp"
#include "GameBridge.hpp"
#include "game/ConfigCulpable.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Implementacion de OpcionCulpable con asignaciones explicitas
// ============================================================================

OpcionCulpable::OpcionCulpable() {
    this->id = "";
    this->etiqueta = "";
}

OpcionCulpable::OpcionCulpable(const std::string& idOpcion, const std::string& textoVisible) {
    this->id = idOpcion;
    this->etiqueta = textoVisible;
}

// ============================================================================
// Implementacion de SelectorCulpableController (100% DeSiGNAR)
// ============================================================================

SelectorCulpableController::SelectorCulpableController() {
    this->game_bridge_path = NodePath();
    this->permitir_seleccion_manual = false;
    this->opciones.clear();
    this->label_titulo = nullptr;
    this->desplegable_culpable = nullptr;
    this->label_estado = nullptr;
}

bool& SelectorCulpableController::asignacion_automatica_hecha() {
    // Evita re-sortear el culpable si el jugador vuelve al menu durante la misma sesion
    static bool hecha = false;
    return hecha;
}

void SelectorCulpableController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"),
                         &SelectorCulpableController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"),
                         &SelectorCulpableController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_permitir_seleccion_manual", "habilitado"),
                         &SelectorCulpableController::set_permitir_seleccion_manual);
    ClassDB::bind_method(D_METHOD("get_permitir_seleccion_manual"),
                         &SelectorCulpableController::get_permitir_seleccion_manual);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "permitir_seleccion_manual"),
                 "set_permitir_seleccion_manual", "get_permitir_seleccion_manual");

    ClassDB::bind_method(D_METHOD("_on_opcion_seleccionada", "indice"),
                         &SelectorCulpableController::_on_opcion_seleccionada);
}

GameBridge* SelectorCulpableController::resolver_bridge() const {
    if (!this->game_bridge_path.is_empty()) {
        if (GameBridge* b = Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path))) {
            return b;
        }
    }
    // Respaldo automatico: busca GameBridge en la raiz de la escena actual si la ruta relativa varia
    if (SceneTree* tree = get_tree()) {
        if (Node* raiz = tree->get_current_scene()) {
            return Object::cast_to<GameBridge>(raiz->get_node_or_null(NodePath("GameBridge")));
        }
    }
    return nullptr;
}

void SelectorCulpableController::poblar_opciones_designar() {
    // Cargamos las opciones en Designar::DynArray (cero std::vector)
    this->opciones.clear();
    this->opciones.append(OpcionCulpable("auto", "Automatico (Sorpresa)"));
    this->opciones.append(OpcionCulpable("kael", "Kael"));
    this->opciones.append(OpcionCulpable("alice", "Alice"));
    this->opciones.append(OpcionCulpable("damian", "Damian"));
}

void SelectorCulpableController::construir_ui_si_es_necesario() {
    if (this->desplegable_culpable != nullptr) {
        return;
    }

    add_theme_constant_override("separation", 6);

    this->label_titulo = memnew(Label);
    this->label_titulo->set_text("Modo prueba - Culpable de la partida:");
    this->label_titulo->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_titulo->add_theme_font_size_override("font_size", 14);
    this->label_titulo->add_theme_color_override("font_color", Color(0.92f, 0.80f, 0.48f, 1.0f));
    add_child(this->label_titulo);

    this->desplegable_culpable = memnew(OptionButton);
    this->desplegable_culpable->set_custom_minimum_size(Vector2(0.0f, 38.0f));
    this->desplegable_culpable->set_focus_mode(Control::FOCUS_NONE);

    // Poblar el OptionButton recorriendo el DynArray de DeSiGNAR
    for (Designar::nat_t i = 0; i < this->opciones.size(); ++i) {
        this->desplegable_culpable->add_item(String::utf8(this->opciones[i].etiqueta.c_str()),
                                             static_cast<int>(i));
    }

    this->desplegable_culpable->connect("item_selected", Callable(this, "_on_opcion_seleccionada"));
    add_child(this->desplegable_culpable);

    this->label_estado = memnew(Label);
    this->label_estado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado->add_theme_font_size_override("font_size", 12);
    this->label_estado->add_theme_color_override("font_color", Color(0.76f, 0.76f, 0.80f, 0.95f));
    add_child(this->label_estado);
}

void SelectorCulpableController::sincronizar_seleccion_actual() {
    GameBridge* bridge = resolver_bridge();
    if (bridge == nullptr || this->desplegable_culpable == nullptr) {
        return;
    }

    String culpable_actual = bridge->get_culprit_id();
    int indice_encontrado = 0;

    for (Designar::nat_t i = 0; i < this->opciones.size(); ++i) {
        if (String::utf8(this->opciones[i].id.c_str()) == culpable_actual) {
            indice_encontrado = static_cast<int>(i);
            break;
        }
    }

    this->desplegable_culpable->select(indice_encontrado);
    if (this->label_estado != nullptr) {
        this->label_estado->set_text(
            String("Activo para pruebas: ") +
            String::utf8(this->opciones[static_cast<Designar::nat_t>(indice_encontrado)].etiqueta.c_str())
        );
    }
}

void SelectorCulpableController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    GameBridge* bridge = resolver_bridge();

    // Evaluamos el interruptor central (ConfigCulpable.hpp) + la propiedad del Inspector
    bool modo_manual_habilitado =
        ConfigCulpable::PERMITIR_SELECCION_MANUAL_CULPABLE && this->permitir_seleccion_manual;

    if (!modo_manual_habilitado) {
        // MODO FINAL / AUTOMATICO: ocultamos el selector por completo
        set_visible(false);

        // Si no hay una partida guardada en disco y aun no se sorteo en esta sesion,
        // asignamos/rotamos un culpable sorpresivo en secreto usando Designar::DynQueue.
        if (bridge != nullptr && !asignacion_automatica_hecha()) {
            asignacion_automatica_hecha() = true;
            if (!bridge->has_saved_progress()) {
                int semilla = static_cast<int>(Time::get_singleton()->get_ticks_msec());
                bridge->select_random_culprit(semilla);
            }
        }
        return;
    }

    // MODO PRUEBA: mostramos el selector manual en el menu principal
    set_visible(true);
    poblar_opciones_designar();
    construir_ui_si_es_necesario();
    sincronizar_seleccion_actual();
}

void SelectorCulpableController::_on_opcion_seleccionada(int indice) {
    if (indice < 0 || static_cast<Designar::nat_t>(indice) >= this->opciones.size()) {
        return;
    }

    GameBridge* bridge = resolver_bridge();
    if (bridge == nullptr) {
        return;
    }

    const OpcionCulpable& opcion = this->opciones[static_cast<Designar::nat_t>(indice)];
    if (opcion.id == "auto") {
        // Modo automatico dentro del selector: rota de forma sorpresiva sin revelar quien toco
        int semilla = static_cast<int>(Time::get_singleton()->get_ticks_msec());
        bridge->select_random_culprit(semilla);
        if (this->label_estado != nullptr) {
            this->label_estado->set_text("Culpable asignado en secreto (Automatico).");
        }
    } else {
        // Modo manual: fija al sospechoso elegido para probar sus pistas de inmediato
        bridge->set_culprit_id(String::utf8(opcion.id.c_str()));
        if (this->label_estado != nullptr) {
            this->label_estado->set_text(
                String("Activo para pruebas: ") + String::utf8(opcion.etiqueta.c_str())
            );
        }
    }
}

void SelectorCulpableController::set_game_bridge_path(const NodePath& path) { this->game_bridge_path = path; }
NodePath SelectorCulpableController::get_game_bridge_path() const { return this->game_bridge_path; }

void SelectorCulpableController::set_permitir_seleccion_manual(bool habilitado) {
    this->permitir_seleccion_manual = habilitado;
}
bool SelectorCulpableController::get_permitir_seleccion_manual() const {
    return this->permitir_seleccion_manual;
}
