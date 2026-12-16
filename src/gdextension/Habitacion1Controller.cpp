#include "Habitacion1Controller.hpp"
#include "GameBridge.hpp"
#include "MinijuegoTresEnRayaController.hpp"
#include "VisorPistasController.hpp"

#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explícitas en el cuerpo
// ============================================================================
Habitacion1Controller::Habitacion1Controller() {
    this->player_path = NodePath();
    this->pista1_button_path = NodePath();
    this->cofre_button_path = NodePath();
    this->oportunidad_node_path = NodePath();
    this->visor_pistas_path = NodePath();
    this->minijuego_path = NodePath();
    this->feedback_label_path = NodePath();
    this->game_bridge_path = NodePath();
    this->siguiente_habitacion_button_path = NodePath();
    this->ruta_siguiente_escena = String("res://scenes/Habitacion2.tscn");

    // Radios de proximidad para exploración natural sin "E / Espacio"
    this->rango_proximidad = 155.0f;
    this->radio_auto_pista = 78.0f;
    this->radio_recoger_oportunidad = 58.0f;

    // Rutas exactas de los recursos en godot_project/assets/
    this->ruta_imagen_pista1 = String("res://assets/pista1.png");
    this->ruta_imagen_cofre = String("res://assets/cofre.png");
    this->ruta_imagen_daga = String("res://assets/daga.png");
    this->ruta_imagen_oportunidad = String("res://assets/oportunidad.png");

    this->estaba_en_rango_pista1 = false;
    this->estaba_en_rango_cofre = false;
    this->banner_poder = nullptr;
    this->label_banner_poder = nullptr;
    this->tiempo_banner_poder = 0.0;
}

EstadoHabitacion1& Habitacion1Controller::estado_compartido() {
    // Conserva el estado de pista1 y del cofre/daga al salir y volver a habitacion1
    static EstadoHabitacion1 instancia;
    return instancia;
}

void Habitacion1Controller::_bind_methods() {
    // NodePaths exportados al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_player_path", "path"), &Habitacion1Controller::set_player_path);
    ClassDB::bind_method(D_METHOD("get_player_path"), &Habitacion1Controller::get_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"),
                 "set_player_path", "get_player_path");

    ClassDB::bind_method(D_METHOD("set_pista1_button_path", "path"), &Habitacion1Controller::set_pista1_button_path);
    ClassDB::bind_method(D_METHOD("get_pista1_button_path"), &Habitacion1Controller::get_pista1_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "pista1_button_path"),
                 "set_pista1_button_path", "get_pista1_button_path");

    ClassDB::bind_method(D_METHOD("set_cofre_button_path", "path"), &Habitacion1Controller::set_cofre_button_path);
    ClassDB::bind_method(D_METHOD("get_cofre_button_path"), &Habitacion1Controller::get_cofre_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "cofre_button_path"),
                 "set_cofre_button_path", "get_cofre_button_path");

    ClassDB::bind_method(D_METHOD("set_oportunidad_node_path", "path"),
                         &Habitacion1Controller::set_oportunidad_node_path);
    ClassDB::bind_method(D_METHOD("get_oportunidad_node_path"),
                         &Habitacion1Controller::get_oportunidad_node_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "oportunidad_node_path"),
                 "set_oportunidad_node_path", "get_oportunidad_node_path");

    ClassDB::bind_method(D_METHOD("set_visor_pistas_path", "path"), &Habitacion1Controller::set_visor_pistas_path);
    ClassDB::bind_method(D_METHOD("get_visor_pistas_path"), &Habitacion1Controller::get_visor_pistas_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "visor_pistas_path"),
                 "set_visor_pistas_path", "get_visor_pistas_path");

    ClassDB::bind_method(D_METHOD("set_minijuego_path", "path"), &Habitacion1Controller::set_minijuego_path);
    ClassDB::bind_method(D_METHOD("get_minijuego_path"), &Habitacion1Controller::get_minijuego_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "minijuego_path"),
                 "set_minijuego_path", "get_minijuego_path");

    ClassDB::bind_method(D_METHOD("set_feedback_label_path", "path"), &Habitacion1Controller::set_feedback_label_path);
    ClassDB::bind_method(D_METHOD("get_feedback_label_path"), &Habitacion1Controller::get_feedback_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "feedback_label_path"),
                 "set_feedback_label_path", "get_feedback_label_path");

    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &Habitacion1Controller::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &Habitacion1Controller::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_siguiente_habitacion_button_path", "path"),
                         &Habitacion1Controller::set_siguiente_habitacion_button_path);
    ClassDB::bind_method(D_METHOD("get_siguiente_habitacion_button_path"),
                         &Habitacion1Controller::get_siguiente_habitacion_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "siguiente_habitacion_button_path"),
                 "set_siguiente_habitacion_button_path", "get_siguiente_habitacion_button_path");

    ClassDB::bind_method(D_METHOD("set_ruta_siguiente_escena", "ruta"),
                         &Habitacion1Controller::set_ruta_siguiente_escena);
    ClassDB::bind_method(D_METHOD("get_ruta_siguiente_escena"),
                         &Habitacion1Controller::get_ruta_siguiente_escena);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_siguiente_escena"),
                 "set_ruta_siguiente_escena", "get_ruta_siguiente_escena");

    // Radios de proximidad
    ClassDB::bind_method(D_METHOD("set_rango_proximidad", "radio"), &Habitacion1Controller::set_rango_proximidad);
    ClassDB::bind_method(D_METHOD("get_rango_proximidad"), &Habitacion1Controller::get_rango_proximidad);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "rango_proximidad", PROPERTY_HINT_RANGE, "60,300,5"),
                 "set_rango_proximidad", "get_rango_proximidad");

    ClassDB::bind_method(D_METHOD("set_radio_auto_pista", "radio"), &Habitacion1Controller::set_radio_auto_pista);
    ClassDB::bind_method(D_METHOD("get_radio_auto_pista"), &Habitacion1Controller::get_radio_auto_pista);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_auto_pista", PROPERTY_HINT_RANGE, "35,160,5"),
                 "set_radio_auto_pista", "get_radio_auto_pista");

    ClassDB::bind_method(D_METHOD("set_radio_recoger_oportunidad", "radio"),
                         &Habitacion1Controller::set_radio_recoger_oportunidad);
    ClassDB::bind_method(D_METHOD("get_radio_recoger_oportunidad"),
                         &Habitacion1Controller::get_radio_recoger_oportunidad);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_recoger_oportunidad", PROPERTY_HINT_RANGE, "25,120,2"),
                 "set_radio_recoger_oportunidad", "get_radio_recoger_oportunidad");

    // Rutas de imágenes editables desde el Inspector
    ClassDB::bind_method(D_METHOD("set_ruta_imagen_pista1", "ruta"), &Habitacion1Controller::set_ruta_imagen_pista1);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_pista1"), &Habitacion1Controller::get_ruta_imagen_pista1);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_pista1"),
                 "set_ruta_imagen_pista1", "get_ruta_imagen_pista1");

    ClassDB::bind_method(D_METHOD("set_ruta_imagen_cofre", "ruta"), &Habitacion1Controller::set_ruta_imagen_cofre);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_cofre"), &Habitacion1Controller::get_ruta_imagen_cofre);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_cofre"),
                 "set_ruta_imagen_cofre", "get_ruta_imagen_cofre");

    ClassDB::bind_method(D_METHOD("set_ruta_imagen_daga", "ruta"), &Habitacion1Controller::set_ruta_imagen_daga);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_daga"), &Habitacion1Controller::get_ruta_imagen_daga);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_daga"),
                 "set_ruta_imagen_daga", "get_ruta_imagen_daga");

    ClassDB::bind_method(D_METHOD("set_ruta_imagen_oportunidad", "ruta"),
                         &Habitacion1Controller::set_ruta_imagen_oportunidad);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_oportunidad"),
                         &Habitacion1Controller::get_ruta_imagen_oportunidad);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_oportunidad"),
                 "set_ruta_imagen_oportunidad", "get_ruta_imagen_oportunidad");

    // Métodos públicos y callbacks
    ClassDB::bind_method(D_METHOD("actualizarVisibilidadSiguienteHabitacion"),
                         &Habitacion1Controller::actualizarVisibilidadSiguienteHabitacion);
    ClassDB::bind_method(D_METHOD("reiniciar_habitacion1"), &Habitacion1Controller::reiniciar_habitacion1);
    ClassDB::bind_method(D_METHOD("_on_pista1_pressed"), &Habitacion1Controller::_on_pista1_pressed);
    ClassDB::bind_method(D_METHOD("_on_cofre_pressed"), &Habitacion1Controller::_on_cofre_pressed);
    ClassDB::bind_method(D_METHOD("_on_visor_imagen_pulsada", "contexto", "doble_clic"),
                         &Habitacion1Controller::_on_visor_imagen_pulsada);
    ClassDB::bind_method(D_METHOD("_on_minijuego_completado", "puntaje", "combinaciones"),
                         &Habitacion1Controller::_on_minijuego_completado);
    ClassDB::bind_method(D_METHOD("_on_minijuego_fallido", "motivo"),
                         &Habitacion1Controller::_on_minijuego_fallido);
    ClassDB::bind_method(D_METHOD("_on_minijuego_cancelado"), &Habitacion1Controller::_on_minijuego_cancelado);
    ClassDB::bind_method(D_METHOD("_on_siguiente_habitacion_pressed"),
                         &Habitacion1Controller::_on_siguiente_habitacion_pressed);
}

Node2D* Habitacion1Controller::resolver_jugador() const {
    if (this->player_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

VisorPistasController* Habitacion1Controller::resolver_visor() const {
    if (this->visor_pistas_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path));
}

MinijuegoTresEnRayaController* Habitacion1Controller::resolver_minijuego() const {
    if (this->minijuego_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<MinijuegoTresEnRayaController>(get_node_or_null(this->minijuego_path));
}

GameBridge* Habitacion1Controller::resolver_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

bool Habitacion1Controller::obtener_centro_nodo(const NodePath& ruta, Vector2& out_centro) const {
    if (ruta.is_empty()) {
        return false;
    }
    Node* nodo = get_node_or_null(ruta);
    if (nodo == nullptr) {
        return false;
    }

    if (Control* ctrl = Object::cast_to<Control>(nodo)) {
        out_centro = ctrl->get_global_position() + (ctrl->get_size() * 0.5f);
        return true;
    }

    if (Node2D* n2d = Object::cast_to<Node2D>(nodo)) {
        out_centro = n2d->get_global_position();
        return true;
    }

    return false;
}

bool Habitacion1Controller::esta_jugador_en_rango(const NodePath& ruta_objetivo, float radio_maximo) const {
    Node2D* jugador = resolver_jugador();
    if (jugador == nullptr) {
        // Si no se configuró player_path, permitimos interacción directa
        return true;
    }

    Vector2 centro_obj;
    if (!obtener_centro_nodo(ruta_objetivo, centro_obj)) {
        return false;
    }

    float dist = jugador->get_global_position().distance_to(centro_obj);
    return dist <= radio_maximo;
}

void Habitacion1Controller::mostrar_mensaje_feedback(const String& mensaje) const {
    if (this->feedback_label_path.is_empty()) {
        return;
    }
    if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->feedback_label_path))) {
        lbl->set_text(mensaje);
    }
}

void Habitacion1Controller::mostrar_aviso_poder_obtenido() {
    // Mostramos el aviso exacto "poder obtenido" en la barra de estado y en un banner temporal
    mostrar_mensaje_feedback(String("poder obtenido"));

    if (this->banner_poder == nullptr) {
        Node* destino = nullptr;
        if (VisorPistasController* visor = resolver_visor()) {
            destino = visor->get_parent();
        }
        if (destino == nullptr) {
            destino = get_parent();
        }

        this->banner_poder = memnew(PanelContainer);
        this->banner_poder->set_anchors_preset(Control::PRESET_CENTER_TOP);
        this->banner_poder->set_offset(SIDE_LEFT, -170.0f);
        this->banner_poder->set_offset(SIDE_RIGHT, 170.0f);
        this->banner_poder->set_offset(SIDE_TOP, 88.0f);
        this->banner_poder->set_offset(SIDE_BOTTOM, 144.0f);
        this->banner_poder->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);

        Ref<StyleBoxFlat> estilo;
        estilo.instantiate();
        estilo->set_bg_color(Color(0.11f, 0.08f, 0.03f, 0.94f));
        estilo->set_border_color(Color(1.0f, 0.84f, 0.25f, 1.0f));
        estilo->set_border_width_all(3);
        estilo->set_corner_radius_all(8);
        estilo->set_content_margin_all(10.0f);
        this->banner_poder->add_theme_stylebox_override("panel", estilo);

        this->label_banner_poder = memnew(Label);
        this->label_banner_poder->set_text(String("poder obtenido"));
        this->label_banner_poder->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        this->label_banner_poder->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
        this->label_banner_poder->add_theme_font_size_override("font_size", 24);
        this->label_banner_poder->add_theme_color_override("font_color", Color(1.0f, 0.90f, 0.42f, 1.0f));
        this->banner_poder->add_child(this->label_banner_poder);

        destino->add_child(this->banner_poder);
    }

    this->banner_poder->set_visible(true);
    this->tiempo_banner_poder = 3.0;
}

void Habitacion1Controller::actualizar_apariencia_objetos() const {
    EstadoHabitacion1& estado = estado_compartido();

    // El cofre escondido se mantiene ligeramente atenuado en las sombras hasta descubrirlo
    if (!this->cofre_button_path.is_empty()) {
        if (CanvasItem* cofre_visual = Object::cast_to<CanvasItem>(get_node_or_null(this->cofre_button_path))) {
            if (estado.getFaseCofre() == FaseCofreHab1::OCULTO) {
                cofre_visual->set_modulate(Color(0.62f, 0.58f, 0.56f, 0.85f));
            } else {
                cofre_visual->set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
            }
        }
    }

    // Si el poder oculto "oportunidad" ya fue recogido, lo ocultamos en habitacion1
    if (!this->oportunidad_node_path.is_empty()) {
        if (CanvasItem* op_visual = Object::cast_to<CanvasItem>(get_node_or_null(this->oportunidad_node_path))) {
            GameBridge* bridge = resolver_bridge();
            bool ya_recogido = (bridge != nullptr) ? bridge->was_power_collected(String("oportunidad")) : false;
            op_visual->set_visible(!ya_recogido);
        }
    }
}

void Habitacion1Controller::sincronizar_progreso_habitacion() const {
    GameBridge* bridge = resolver_bridge();
    if (bridge == nullptr) {
        return;
    }

    // Registramos las 2 pistas generales + el poder oculto "oportunidad" en DeSiGNAR
    // para que habitacion1 solo se marque completada al obtener todos los elementos.
    bridge->register_room_required_clue(1, String("hab1_copa_anillo"));
    bridge->register_room_required_clue(1, String("hab1_daga"));
    bridge->register_room_required_clue(1, String("hab1_oportunidad"));

    EstadoHabitacion1& estado = estado_compartido();
    if (estado.estaPista1Recolectada()) {
        bridge->complete_room_clue(String("hab1_copa_anillo"));
    }
    if (estado.estaDagaObtenida()) {
        bridge->complete_room_clue(String("hab1_daga"));
    }
    if (bridge->was_power_collected(String("oportunidad"))) {
        bridge->complete_room_clue(String("hab1_oportunidad"));
    }
}

void Habitacion1Controller::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // 1. Conectar clic en Pista 1 (copa caída con líquido morado y anillo)
    if (!this->pista1_button_path.is_empty()) {
        if (BaseButton* btn_pista1 = Object::cast_to<BaseButton>(get_node_or_null(this->pista1_button_path))) {
            btn_pista1->connect("pressed", Callable(this, "_on_pista1_pressed"));
        }
    }

    // 2. Conectar clic en el Cofre escondido
    if (!this->cofre_button_path.is_empty()) {
        if (BaseButton* btn_cofre = Object::cast_to<BaseButton>(get_node_or_null(this->cofre_button_path))) {
            btn_cofre->connect("pressed", Callable(this, "_on_cofre_pressed"));
        }
    }

    // 3. Conectar señales del minijuego 3 en raya / Candy Crush
    if (MinijuegoTresEnRayaController* minijuego = resolver_minijuego()) {
        minijuego->connect("minijuego_completado", Callable(this, "_on_minijuego_completado"));
        minijuego->connect("minijuego_fallido", Callable(this, "_on_minijuego_fallido"));
        minijuego->connect("minijuego_cancelado", Callable(this, "_on_minijuego_cancelado"));
    }

    // 4. Conectar clic/doble clic directo sobre la imagen grande del cofre en el Visor
    if (VisorPistasController* visor = resolver_visor()) {
        visor->connect("modal_imagen_pulsada", Callable(this, "_on_visor_imagen_pulsada"));
    }

    // 5. Conectar el botón "Siguiente habitación" (oculto hasta completar pistas + oportunidad)
    if (!this->siguiente_habitacion_button_path.is_empty()) {
        if (BaseButton* btn_sig = Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path))) {
            btn_sig->connect("pressed", Callable(this, "_on_siguiente_habitacion_pressed"));
        }
    }

    sincronizar_progreso_habitacion();
    actualizar_apariencia_objetos();
    actualizarVisibilidadSiguienteHabitacion();
}

void Habitacion1Controller::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Temporizador del banner flotante "poder obtenido"
    if (this->tiempo_banner_poder > 0.0) {
        this->tiempo_banner_poder = this->tiempo_banner_poder - delta;
        if (this->tiempo_banner_poder <= 0.0 && this->banner_poder != nullptr) {
            this->banner_poder->set_visible(false);
        }
    }

    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();
    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    // 1. Detección automática al pasar por encima del poder oculto "oportunidad"
    if (!this->oportunidad_node_path.is_empty()) {
        GameBridge* bridge = resolver_bridge();
        bool ya_recogido = (bridge != nullptr) ? bridge->was_power_collected(String("oportunidad")) : false;
        if (!ya_recogido && esta_jugador_en_rango(this->oportunidad_node_path, this->radio_recoger_oportunidad)) {
            if (bridge != nullptr) {
                bridge->obtain_power(
                    String("oportunidad"),
                    String("Oportunidad"),
                    String("Poder oculto hallado en la Habitación 1. Utilizable en otra habitación."),
                    this->ruta_imagen_oportunidad,
                    1
                );
                bridge->collect_item(
                    String("oportunidad"),
                    String("Oportunidad"),
                    String("Poder especial hallado en la Habitación 1.")
                );
                bridge->complete_room_clue(String("hab1_oportunidad"));
            }
            actualizar_apariencia_objetos();
            mostrar_aviso_poder_obtenido();
            actualizarVisibilidadSiguienteHabitacion();
        }
    }

    // 2. Proximidad directa en Pista 1 (al caminar hasta ella, se examina sin pulsar E/Espacio)
    bool cerca_pista1 = esta_jugador_en_rango(this->pista1_button_path, this->radio_auto_pista);
    if (cerca_pista1 && !this->estaba_en_rango_pista1 && !estado_compartido().estaPista1Recolectada()) {
        this->estaba_en_rango_pista1 = true;
        _on_pista1_pressed();
        return;
    }
    this->estaba_en_rango_pista1 = cerca_pista1;

    // 3. Proximidad directa en Cofre escondido (al acercarse por primera vez lo descubre)
    bool cerca_cofre = esta_jugador_en_rango(this->cofre_button_path, this->radio_auto_pista);
    if (cerca_cofre && !this->estaba_en_rango_cofre &&
        estado_compartido().getFaseCofre() == FaseCofreHab1::OCULTO) {
        this->estaba_en_rango_cofre = true;
        _on_cofre_pressed();
        return;
    }
    this->estaba_en_rango_cofre = cerca_cofre;
}

void Habitacion1Controller::reiniciar_habitacion1() {
    estado_compartido().reiniciar();
    this->estaba_en_rango_pista1 = false;
    this->estaba_en_rango_cofre = false;
    if (VisorPistasController* visor = resolver_visor()) {
        visor->limpiar_pistas_visuales();
    }
    actualizar_apariencia_objetos();
}

// ============================================================================
// Mecánica 1: Pista 1 — Copa caída con líquido morado/oscuro y anillo
// ============================================================================
void Habitacion1Controller::_on_pista1_pressed() {
    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();

    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    // Exigimos que el jugador camine dentro del rango de proximidad
    if (!esta_jugador_en_rango(this->pista1_button_path, this->rango_proximidad)) {
        mostrar_mensaje_feedback(String("Acércate más a la copa caída para examinarla."));
        return;
    }

    const String texto_pista1 = String(
        "Eleanor bebió de esta copa antes de caer. Dejaron un anillo junto a ella."
    );
    const String nombre_pista1 = String("Copa y anillo brillante");

    bool es_primera_vez = estado_compartido().registrarInspeccionPista1();
    mostrar_mensaje_feedback(texto_pista1);

    if (visor != nullptr) {
        visor->agregar_pista_visual(nombre_pista1, this->ruta_imagen_pista1, texto_pista1);
        visor->mostrar_modal_imagen(
            this->ruta_imagen_pista1,
            es_primera_vez ? String("Pista encontrada: Copa y anillo brillante") : nombre_pista1,
            texto_pista1
        );
    }

    if (es_primera_vez) {
        if (GameBridge* bridge = resolver_bridge()) {
            bridge->complete_room_clue(String("hab1_copa_anillo"));
        }
    }
    actualizarVisibilidadSiguienteHabitacion();
}

// ============================================================================
// Mecánica 2: Cofre escondido -> 1er clic (vista grande) -> 2do clic (minijuego)
// ============================================================================
void Habitacion1Controller::_on_cofre_pressed() {
    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();

    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    // Exigimos que el jugador camine dentro del rango de proximidad
    if (!esta_jugador_en_rango(this->cofre_button_path, this->rango_proximidad)) {
        mostrar_mensaje_feedback(String("Acércate más a las sombras para inspeccionar ese objeto."));
        return;
    }

    FaseCofreHab1 fase = estado_compartido().registrarClicCofre();
    actualizar_apariencia_objetos();

    if (fase == FaseCofreHab1::INSPECCIONADO_GRANDE) {
        mostrar_mensaje_feedback(
            String("Pista encontrada: hallaste un cofre escondido. Haz clic sobre la imagen del cofre para abrir el sello.")
        );
        if (visor != nullptr) {
            visor->mostrar_modal_imagen_con_contexto(
                this->ruta_imagen_cofre,
                String("Pista encontrada"),
                String("Haz clic o doble clic sobre el cofre para abrir el minijuego del sello."),
                String("cofre_hab1")
            );
        }
    } else if (fase == FaseCofreHab1::MINIJUEGO_ACTIVO) {
        mostrar_mensaje_feedback(
            String("Combina 3 o más fichas iguales para romper el sello.")
        );
        if (minijuego != nullptr) {
            minijuego->iniciar_minijuego();
        }
    } else if (fase == FaseCofreHab1::COMPLETADO_DAGA) {
        mostrar_mensaje_feedback(String("Encontraste una daga ensangrentada."));
        if (visor != nullptr) {
            visor->mostrar_modal_imagen(
                this->ruta_imagen_daga,
                String("Daga"),
                String("Encontraste una daga ensangrentada.")
            );
        }
    }
}

// ============================================================================
// Recompensa al completar el minijuego: Daga en grande + guardado en AVL
// ============================================================================
void Habitacion1Controller::_on_minijuego_completado(int /*puntaje*/, int /*combinaciones*/) {
    estado_compartido().marcarMinijuegoCompletado();

    // Texto exacto requerido al obtener la daga (sin referencias a "hueco en la pared")
    const String nombre_daga = String("Daga");
    const String texto_daga = String("Encontraste una daga ensangrentada.");

    mostrar_mensaje_feedback(texto_daga);

    if (VisorPistasController* visor = resolver_visor()) {
        // Guardamos el nombre "Daga" en el AVLTree de DeSiGNAR con su imagen y texto exacto
        visor->agregar_pista_visual(nombre_daga, this->ruta_imagen_daga, texto_daga);

        // Mostramos daga.png en grande con "Pista encontrada" y el texto exacto
        visor->mostrar_modal_imagen(
            this->ruta_imagen_daga,
            String("Pista encontrada"),
            texto_daga
        );
    }

    if (GameBridge* bridge = resolver_bridge()) {
        bridge->complete_room_clue(String("hab1_daga"));
    }
    actualizarVisibilidadSiguienteHabitacion();
}

void Habitacion1Controller::_on_visor_imagen_pulsada(const String& contexto, bool /*doble_clic*/) {
    // Al hacer clic o doble clic directo sobre la imagen grande del cofre, cerramos el modal
    // e iniciamos inmediatamente el minijuego tipo 3 en raya
    if (contexto != String("cofre_hab1")) {
        return;
    }

    if (VisorPistasController* visor = resolver_visor()) {
        visor->ocultar_modal();
    }

    if (estado_compartido().activarMinijuegoDesdeModal()) {
        mostrar_mensaje_feedback(
            String("Combina 3 o más fichas iguales para romper el sello.")
        );
        if (MinijuegoTresEnRayaController* minijuego = resolver_minijuego()) {
            minijuego->iniciar_minijuego();
        }
    }
}

void Habitacion1Controller::_on_minijuego_fallido(const String& motivo) {
    // Si terminó el tiempo sin haber movido fichas, reiniciamos la fase del cofre
    // para que el jugador vuelva a tocarlo en habitacion1 e intente de nuevo.
    estado_compartido().reiniciarFaseCofrePorFallo();
    this->estaba_en_rango_cofre = true;
    actualizar_apariencia_objetos();
    mostrar_mensaje_feedback(
        motivo + String(" Vuelve a tocar el cofre para intentarlo de nuevo.")
    );
}

void Habitacion1Controller::_on_minijuego_cancelado() {
    estado_compartido().cancelarMinijuegoSiNoCompletado();
    mostrar_mensaje_feedback(String("Has cerrado el sello. Pulsa el cofre nuevamente para reintentar."));
}

bool Habitacion1Controller::esta_habitacion1_completa() const {
    EstadoHabitacion1& estado = estado_compartido();
    GameBridge* bridge = resolver_bridge();

    // Comprobación explícita de las dos condiciones requeridas en DeSiGNAR:
    //   1) Todas las pistas de habitacion1 obtenidas (copa y anillo + daga)
    //   2) Poder "oportunidad" recogido en GestorPoderes (Tabla Hash DeSiGNAR)
    bool todasLasPistasObtenidas =
        estado.estaPista1Recolectada() && estado.estaDagaObtenida();
    bool oportunidadObtenida =
        (bridge != nullptr) ? bridge->was_power_collected(String("oportunidad")) : false;

    return (todasLasPistasObtenidas && oportunidadObtenida);
}

void Habitacion1Controller::actualizarVisibilidadSiguienteHabitacion() const {
    if (this->siguiente_habitacion_button_path.is_empty()) {
        return;
    }

    BaseButton* btn = Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path));
    if (btn == nullptr) {
        return;
    }

    // Solo se muestra y habilita "Siguiente habitación" cuando se cumplen
    // TODAS las pistas de habitacion1 Y el poder "oportunidad".
    bool puedeAvanzar = esta_habitacion1_completa();
    btn->set_visible(puedeAvanzar);
    btn->set_disabled(!puedeAvanzar);
}

void Habitacion1Controller::_on_siguiente_habitacion_pressed() {
    if (!esta_habitacion1_completa()) {
        return;
    }

    // 1. Marcar habitacion1 como resuelta, desbloquear habitacion2 en DeSiGNAR y guardar en user://
    if (GameBridge* bridge = resolver_bridge()) {
        bridge->mark_room_resolved(1);
        bridge->set_current_room_id(0);
        bridge->save_progress();
    }

    // 2. Navegar hacia MapaNivel.tscn (con Habitación 2 desbloqueada) o Habitacion2.tscn
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->ruta_siguiente_escena.is_empty()) {
        tree->change_scene_to_file(this->ruta_siguiente_escena);
    }
}

// ---- Getters / Setters ----
void Habitacion1Controller::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath Habitacion1Controller::get_player_path() const { return this->player_path; }

void Habitacion1Controller::set_pista1_button_path(const NodePath& path) { this->pista1_button_path = path; }
NodePath Habitacion1Controller::get_pista1_button_path() const { return this->pista1_button_path; }

void Habitacion1Controller::set_cofre_button_path(const NodePath& path) { this->cofre_button_path = path; }
NodePath Habitacion1Controller::get_cofre_button_path() const { return this->cofre_button_path; }

void Habitacion1Controller::set_oportunidad_node_path(const NodePath& path) { this->oportunidad_node_path = path; }
NodePath Habitacion1Controller::get_oportunidad_node_path() const { return this->oportunidad_node_path; }

void Habitacion1Controller::set_visor_pistas_path(const NodePath& path) { this->visor_pistas_path = path; }
NodePath Habitacion1Controller::get_visor_pistas_path() const { return this->visor_pistas_path; }

void Habitacion1Controller::set_minijuego_path(const NodePath& path) { this->minijuego_path = path; }
NodePath Habitacion1Controller::get_minijuego_path() const { return this->minijuego_path; }

void Habitacion1Controller::set_feedback_label_path(const NodePath& path) { this->feedback_label_path = path; }
NodePath Habitacion1Controller::get_feedback_label_path() const { return this->feedback_label_path; }

void Habitacion1Controller::set_game_bridge_path(const NodePath& path) { this->game_bridge_path = path; }
NodePath Habitacion1Controller::get_game_bridge_path() const { return this->game_bridge_path; }

void Habitacion1Controller::set_siguiente_habitacion_button_path(const NodePath& path) {
    this->siguiente_habitacion_button_path = path;
}
NodePath Habitacion1Controller::get_siguiente_habitacion_button_path() const {
    return this->siguiente_habitacion_button_path;
}

void Habitacion1Controller::set_ruta_siguiente_escena(const String& ruta) {
    this->ruta_siguiente_escena = ruta;
}
String Habitacion1Controller::get_ruta_siguiente_escena() const {
    return this->ruta_siguiente_escena;
}

void Habitacion1Controller::set_rango_proximidad(float radio) { this->rango_proximidad = radio; }
float Habitacion1Controller::get_rango_proximidad() const { return this->rango_proximidad; }

void Habitacion1Controller::set_radio_auto_pista(float radio) { this->radio_auto_pista = radio; }
float Habitacion1Controller::get_radio_auto_pista() const { return this->radio_auto_pista; }

void Habitacion1Controller::set_radio_recoger_oportunidad(float radio) { this->radio_recoger_oportunidad = radio; }
float Habitacion1Controller::get_radio_recoger_oportunidad() const { return this->radio_recoger_oportunidad; }

void Habitacion1Controller::set_ruta_imagen_pista1(const String& ruta) { this->ruta_imagen_pista1 = ruta; }
String Habitacion1Controller::get_ruta_imagen_pista1() const { return this->ruta_imagen_pista1; }

void Habitacion1Controller::set_ruta_imagen_cofre(const String& ruta) { this->ruta_imagen_cofre = ruta; }
String Habitacion1Controller::get_ruta_imagen_cofre() const { return this->ruta_imagen_cofre; }

void Habitacion1Controller::set_ruta_imagen_daga(const String& ruta) { this->ruta_imagen_daga = ruta; }
String Habitacion1Controller::get_ruta_imagen_daga() const { return this->ruta_imagen_daga; }

void Habitacion1Controller::set_ruta_imagen_oportunidad(const String& ruta) { this->ruta_imagen_oportunidad = ruta; }
String Habitacion1Controller::get_ruta_imagen_oportunidad() const { return this->ruta_imagen_oportunidad; }
