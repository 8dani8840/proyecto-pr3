#include "CameraExploracionController.hpp"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <algorithm>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
CameraExploracionController::CameraExploracionController() {
    this->player_path = NodePath();
    // Zoom base en 1.0 para que la habitacion completa (1280x720) se distinga
    // con proporciones naturales en pantalla, y un acercamiento moderado (1.10)
    // al aproximarse a un punto de interes sin que parezca un recorte gigante.
    this->zoom_normal = 1.00f;
    this->zoom_interes = 1.10f;
    this->velocidad_zoom = 4.0f;
    this->radio_zoom_poi = 150.0f;
    this->limite_ancho = 1280;
    this->limite_alto = 720;
    this->puntos_interes.clear();
}

void CameraExploracionController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_player_path", "path"), &CameraExploracionController::set_player_path);
    ClassDB::bind_method(D_METHOD("get_player_path"), &CameraExploracionController::get_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"),
                 "set_player_path", "get_player_path");

    ClassDB::bind_method(D_METHOD("set_poi_paths", "paths"), &CameraExploracionController::set_poi_paths);
    ClassDB::bind_method(D_METHOD("get_poi_paths"), &CameraExploracionController::get_poi_paths);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "poi_paths", PROPERTY_HINT_ARRAY_TYPE, "NodePath"),
                 "set_poi_paths", "get_poi_paths");

    ClassDB::bind_method(D_METHOD("set_zoom_normal", "z"), &CameraExploracionController::set_zoom_normal);
    ClassDB::bind_method(D_METHOD("get_zoom_normal"), &CameraExploracionController::get_zoom_normal);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "zoom_normal", PROPERTY_HINT_RANGE, "0.85,1.4,0.02"),
                 "set_zoom_normal", "get_zoom_normal");

    ClassDB::bind_method(D_METHOD("set_zoom_interes", "z"), &CameraExploracionController::set_zoom_interes);
    ClassDB::bind_method(D_METHOD("get_zoom_interes"), &CameraExploracionController::get_zoom_interes);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "zoom_interes", PROPERTY_HINT_RANGE, "0.95,1.5,0.02"),
                 "set_zoom_interes", "get_zoom_interes");

    ClassDB::bind_method(D_METHOD("set_velocidad_zoom", "v"), &CameraExploracionController::set_velocidad_zoom);
    ClassDB::bind_method(D_METHOD("get_velocidad_zoom"), &CameraExploracionController::get_velocidad_zoom);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "velocidad_zoom", PROPERTY_HINT_RANGE, "1.0,12.0,0.5"),
                 "set_velocidad_zoom", "get_velocidad_zoom");

    ClassDB::bind_method(D_METHOD("set_radio_zoom_poi", "r"), &CameraExploracionController::set_radio_zoom_poi);
    ClassDB::bind_method(D_METHOD("get_radio_zoom_poi"), &CameraExploracionController::get_radio_zoom_poi);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_zoom_poi", PROPERTY_HINT_RANGE, "60,320,5"),
                 "set_radio_zoom_poi", "get_radio_zoom_poi");

    ClassDB::bind_method(D_METHOD("set_limite_ancho", "w"), &CameraExploracionController::set_limite_ancho);
    ClassDB::bind_method(D_METHOD("get_limite_ancho"), &CameraExploracionController::get_limite_ancho);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "limite_ancho"),
                 "set_limite_ancho", "get_limite_ancho");

    ClassDB::bind_method(D_METHOD("set_limite_alto", "h"), &CameraExploracionController::set_limite_alto);
    ClassDB::bind_method(D_METHOD("get_limite_alto"), &CameraExploracionController::get_limite_alto);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "limite_alto"),
                 "set_limite_alto", "get_limite_alto");

    ClassDB::bind_method(D_METHOD("agregar_punto_interes", "path"), &CameraExploracionController::agregar_punto_interes);
    ClassDB::bind_method(D_METHOD("limpiar_puntos_interes"), &CameraExploracionController::limpiar_puntos_interes);
    ClassDB::bind_method(D_METHOD("actualizar_limites_habitacion", "ancho", "alto"),
                         &CameraExploracionController::actualizar_limites_habitacion);
}

void CameraExploracionController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Configuramos seguimiento suave y limites exactos de la habitacion (1280x720)
    set_enabled(true);
    set_position_smoothing_enabled(true);
    set_position_smoothing_speed(6.0f);
    set_limit(SIDE_LEFT, 0);
    set_limit(SIDE_TOP, 0);
    set_limit(SIDE_RIGHT, this->limite_ancho);
    set_limit(SIDE_BOTTOM, this->limite_alto);
    set_limit_smoothing_enabled(true);
    set_zoom(Vector2(this->zoom_normal, this->zoom_normal));
    make_current();

    if (Node2D* jugador = resolver_jugador()) {
        set_global_position(jugador->get_global_position());
    }
}

Node2D* CameraExploracionController::resolver_jugador() const {
    if (this->player_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

bool CameraExploracionController::obtener_centro_nodo(const NodePath& ruta, Vector2& out_centro) const {
    if (ruta.is_empty()) {
        return false;
    }
    Node* nodo = get_node_or_null(ruta);
    if (nodo == nullptr) {
        return false;
    }

    if (Control* ctrl = Object::cast_to<Control>(nodo)) {
        if (!ctrl->is_visible()) {
            return false;
        }
        out_centro = ctrl->get_global_position() + (ctrl->get_size() * 0.5f);
        return true;
    }

    if (Node2D* n2d = Object::cast_to<Node2D>(nodo)) {
        if (!n2d->is_visible()) {
            return false;
        }
        out_centro = n2d->get_global_position();
        return true;
    }

    return false;
}

void CameraExploracionController::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    Node2D* jugador = resolver_jugador();
    if (jugador == nullptr) {
        return;
    }

    // 1. La camara sigue al jugador en cada fotograma
    Vector2 pos_jugador = jugador->get_global_position();
    set_global_position(pos_jugador);

    // 2. Comprobamos si el jugador esta cerca de algun punto de interes en DynArray
    bool cerca_de_interes = false;
    float radio_sq = this->radio_zoom_poi * this->radio_zoom_poi;
    for (Designar::nat_t i = 0; i < this->puntos_interes.size(); ++i) {
        Vector2 centro_poi;
        if (obtener_centro_nodo(this->puntos_interes[i], centro_poi)) {
            if (pos_jugador.distance_squared_to(centro_poi) <= radio_sq) {
                cerca_de_interes = true;
                break;
            }
        }
    }

    // 3. Interpolacion suave (lerp) del zoom hacia el objetivo
    float objetivo = cerca_de_interes ? this->zoom_interes : this->zoom_normal;
    float actual = get_zoom().x;
    float t = std::min(1.0f, static_cast<float>(delta) * this->velocidad_zoom);
    float nuevo_zoom = actual + ((objetivo - actual) * t);
    set_zoom(Vector2(nuevo_zoom, nuevo_zoom));
}

void CameraExploracionController::agregar_punto_interes(const NodePath& path) {
    if (!path.is_empty()) {
        this->puntos_interes.append(path);
    }
}

void CameraExploracionController::limpiar_puntos_interes() {
    this->puntos_interes.clear();
}

void CameraExploracionController::actualizar_limites_habitacion(int ancho, int alto) {
    if (ancho > 0) {
        this->limite_ancho = ancho;
    }
    if (alto > 0) {
        this->limite_alto = alto;
    }
    set_limit(SIDE_LEFT, 0);
    set_limit(SIDE_TOP, 0);
    set_limit(SIDE_RIGHT, this->limite_ancho);
    set_limit(SIDE_BOTTOM, this->limite_alto);
}

// ---- Getters / Setters ----
void CameraExploracionController::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath CameraExploracionController::get_player_path() const { return this->player_path; }

void CameraExploracionController::set_poi_paths(const TypedArray<NodePath>& paths) {
    this->puntos_interes.clear();
    for (int i = 0; i < paths.size(); ++i) {
        NodePath p = paths[i];
        if (!p.is_empty()) {
            this->puntos_interes.append(p);
        }
    }
}

TypedArray<NodePath> CameraExploracionController::get_poi_paths() const {
    TypedArray<NodePath> salida;
    for (Designar::nat_t i = 0; i < this->puntos_interes.size(); ++i) {
        salida.push_back(this->puntos_interes[i]);
    }
    return salida;
}

void CameraExploracionController::set_zoom_normal(float z) { this->zoom_normal = z; }
float CameraExploracionController::get_zoom_normal() const { return this->zoom_normal; }

void CameraExploracionController::set_zoom_interes(float z) { this->zoom_interes = z; }
float CameraExploracionController::get_zoom_interes() const { return this->zoom_interes; }

void CameraExploracionController::set_velocidad_zoom(float v) { this->velocidad_zoom = v; }
float CameraExploracionController::get_velocidad_zoom() const { return this->velocidad_zoom; }

void CameraExploracionController::set_radio_zoom_poi(float r) { this->radio_zoom_poi = r; }
float CameraExploracionController::get_radio_zoom_poi() const { return this->radio_zoom_poi; }

void CameraExploracionController::set_limite_ancho(int w) { this->limite_ancho = w; }
int CameraExploracionController::get_limite_ancho() const { return this->limite_ancho; }

void CameraExploracionController::set_limite_alto(int h) { this->limite_alto = h; }
int CameraExploracionController::get_limite_alto() const { return this->limite_alto; }
