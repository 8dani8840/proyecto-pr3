#include "Habitacion2Controller.hpp"
#include "GameBridge.hpp"
#include "MinijuegoCartaPalabrasController.hpp"
#include "MinijuegoPuzzleFotoController.hpp"
#include "VisorPistasController.hpp"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
Habitacion2Controller::Habitacion2Controller() {
    this->player_path = NodePath();
    this->foco_node_path = NodePath();
    this->oportunidad_node_path = NodePath();
    this->sobre_node_path = NodePath();
    this->pergamino_node_path = NodePath();
    this->envoltorio_node_path = NodePath();
    this->nota_node_path = NodePath();
    this->mapa_joyas_node_path = NodePath();
    this->visor_pistas_path = NodePath();
    this->puzzle_foto_path = NodePath();
    this->puzzle_carta_path = NodePath();
    this->feedback_label_path = NodePath();
    this->game_bridge_path = NodePath();
    this->siguiente_habitacion_button_path = NodePath();
    this->ruta_siguiente_escena = String("res://scenes/Habitacion3.tscn");

    this->radio_recoger_objeto = 72.0f;
    this->radio_activar_pista = 82.0f;

    this->ruta_imagen_foco = String("res://assets/foco.png");
    this->ruta_imagen_oportunidad = String("res://assets/oportunidad.png");
    this->ruta_imagen_sobre = String("res://assets/sobre.png");
    this->ruta_imagen_foto = String("res://assets/foto.png");
    this->ruta_imagen_pergamino = String("res://assets/pergamino.png");
    this->ruta_imagen_carta = String("res://assets/carta.png");
    this->ruta_imagen_envoltorio = String("res://assets/envoltorio.png");
    this->ruta_imagen_frase = String("res://assets/Frase.png");
    this->ruta_imagen_herencia = String("res://assets/herencia.png");
    this->ruta_imagen_nota = String("res://assets/nota.png");
    this->ruta_imagen_mapa_joyas = String("res://assets/mapa_joyas.png");

    this->estaba_en_sobre = false;
    this->estaba_en_pergamino = false;
    this->estaba_en_envoltorio = false;
    this->estaba_en_nota = false;
    this->estaba_en_mapa_joyas = false;
    this->modo_palabras_activo = String("");
    this->modo_puzzle_activo = String("");

    this->banner_aviso = nullptr;
    this->label_banner_aviso = nullptr;
    this->tiempo_banner_aviso = 0.0;
    this->boton_siguiente_cache = nullptr;
}

EstadoHabitacion2& Habitacion2Controller::estado_compartido() {
    static EstadoHabitacion2 instancia;
    return instancia;
}

#define BIND_H2_PATH(NAME)                                                              \
    ClassDB::bind_method(D_METHOD("set_" #NAME, "path"), &Habitacion2Controller::set_##NAME); \
    ClassDB::bind_method(D_METHOD("get_" #NAME), &Habitacion2Controller::get_##NAME);         \
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, #NAME), "set_" #NAME, "get_" #NAME)

void Habitacion2Controller::_bind_methods() {
    BIND_H2_PATH(player_path);
    BIND_H2_PATH(foco_node_path);
    BIND_H2_PATH(oportunidad_node_path);
    BIND_H2_PATH(sobre_node_path);
    BIND_H2_PATH(pergamino_node_path);
    BIND_H2_PATH(envoltorio_node_path);
    BIND_H2_PATH(nota_node_path);
    BIND_H2_PATH(mapa_joyas_node_path);
    BIND_H2_PATH(visor_pistas_path);
    BIND_H2_PATH(puzzle_foto_path);
    BIND_H2_PATH(puzzle_carta_path);
    BIND_H2_PATH(feedback_label_path);
    BIND_H2_PATH(game_bridge_path);
    BIND_H2_PATH(siguiente_habitacion_button_path);

    ClassDB::bind_method(D_METHOD("set_ruta_siguiente_escena", "ruta"),
                         &Habitacion2Controller::set_ruta_siguiente_escena);
    ClassDB::bind_method(D_METHOD("get_ruta_siguiente_escena"),
                         &Habitacion2Controller::get_ruta_siguiente_escena);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_siguiente_escena"),
                 "set_ruta_siguiente_escena", "get_ruta_siguiente_escena");

    ClassDB::bind_method(D_METHOD("set_radio_recoger_objeto", "r"), &Habitacion2Controller::set_radio_recoger_objeto);
    ClassDB::bind_method(D_METHOD("get_radio_recoger_objeto"), &Habitacion2Controller::get_radio_recoger_objeto);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_recoger_objeto", PROPERTY_HINT_RANGE, "30,130,2"),
                 "set_radio_recoger_objeto", "get_radio_recoger_objeto");

    ClassDB::bind_method(D_METHOD("set_radio_activar_pista", "r"), &Habitacion2Controller::set_radio_activar_pista);
    ClassDB::bind_method(D_METHOD("get_radio_activar_pista"), &Habitacion2Controller::get_radio_activar_pista);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_activar_pista", PROPERTY_HINT_RANGE, "40,160,2"),
                 "set_radio_activar_pista", "get_radio_activar_pista");

    ClassDB::bind_method(D_METHOD("_on_visor_imagen_pulsada", "contexto", "doble_clic"),
                         &Habitacion2Controller::_on_visor_imagen_pulsada);
    ClassDB::bind_method(D_METHOD("_on_puzzle_foto_completado", "movimientos"),
                         &Habitacion2Controller::_on_puzzle_foto_completado);
    ClassDB::bind_method(D_METHOD("_on_carta_completada", "frase"),
                         &Habitacion2Controller::_on_carta_completada);
    ClassDB::bind_method(D_METHOD("_on_siguiente_habitacion_pressed"),
                         &Habitacion2Controller::_on_siguiente_habitacion_pressed);
}

#undef BIND_H2_PATH

Node2D* Habitacion2Controller::resolver_jugador() const {
    if (this->player_path.is_empty()) return nullptr;
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

VisorPistasController* Habitacion2Controller::resolver_visor() const {
    if (this->visor_pistas_path.is_empty()) return nullptr;
    return Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path));
}

MinijuegoPuzzleFotoController* Habitacion2Controller::resolver_puzzle_foto() const {
    if (this->puzzle_foto_path.is_empty()) return nullptr;
    return Object::cast_to<MinijuegoPuzzleFotoController>(get_node_or_null(this->puzzle_foto_path));
}

MinijuegoCartaPalabrasController* Habitacion2Controller::resolver_puzzle_carta() const {
    if (this->puzzle_carta_path.is_empty()) return nullptr;
    return Object::cast_to<MinijuegoCartaPalabrasController>(get_node_or_null(this->puzzle_carta_path));
}

GameBridge* Habitacion2Controller::resolver_bridge() const {
    if (!this->game_bridge_path.is_empty()) {
        if (GameBridge* b = Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path))) {
            return b;
        }
    }
    if (SceneTree* tree = get_tree()) {
        if (Node* raiz = tree->get_current_scene()) {
            return Object::cast_to<GameBridge>(raiz->get_node_or_null(NodePath("GameBridge")));
        }
    }
    return nullptr;
}

String Habitacion2Controller::obtener_culpable_actual() const {
    GameBridge* bridge = resolver_bridge();
    if (bridge == nullptr) return String("damian");
    return bridge->get_culprit_id().to_lower();
}

bool Habitacion2Controller::es_culpable_damian() const {
    return obtener_culpable_actual() == String("damian");
}

bool Habitacion2Controller::es_culpable_alice() const {
    return obtener_culpable_actual() == String("alice");
}

bool Habitacion2Controller::es_culpable_kael() const {
    return obtener_culpable_actual() == String("kael");
}

bool Habitacion2Controller::obtener_centro_nodo(const NodePath& ruta, Vector2& out_centro) const {
    if (ruta.is_empty()) return false;
    Node* nodo = get_node_or_null(ruta);
    if (nodo == nullptr) return false;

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

bool Habitacion2Controller::esta_jugador_en_rango(const NodePath& ruta_objetivo, float radio_maximo) const {
    Node2D* jugador = resolver_jugador();
    if (jugador == nullptr) return false;
    Vector2 centro;
    if (!obtener_centro_nodo(ruta_objetivo, centro)) return false;
    return jugador->get_global_position().distance_to(centro) <= radio_maximo;
}

void Habitacion2Controller::mostrar_mensaje_feedback(const String& mensaje) const {
    if (this->feedback_label_path.is_empty()) return;
    if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->feedback_label_path))) {
        lbl->set_text(mensaje);
    }
}

void Habitacion2Controller::mostrar_banner_temporal(const String& texto) {
    mostrar_mensaje_feedback(texto);

    if (this->banner_aviso == nullptr) {
        Node* destino = nullptr;
        if (VisorPistasController* visor = resolver_visor()) {
            destino = visor->get_parent();
        }
        if (destino == nullptr) {
            destino = get_parent();
        }

        this->banner_aviso = memnew(PanelContainer);
        this->banner_aviso->set_anchors_preset(Control::PRESET_CENTER_TOP);
        this->banner_aviso->set_offset(SIDE_LEFT, -190.0f);
        this->banner_aviso->set_offset(SIDE_RIGHT, 190.0f);
        this->banner_aviso->set_offset(SIDE_TOP, 88.0f);
        this->banner_aviso->set_offset(SIDE_BOTTOM, 144.0f);
        this->banner_aviso->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);

        Ref<StyleBoxFlat> estilo;
        estilo.instantiate();
        estilo->set_bg_color(Color(0.11f, 0.08f, 0.03f, 0.94f));
        estilo->set_border_color(Color(1.0f, 0.84f, 0.25f, 1.0f));
        estilo->set_border_width_all(3);
        estilo->set_corner_radius_all(8);
        estilo->set_content_margin_all(10.0f);
        this->banner_aviso->add_theme_stylebox_override("panel", estilo);

        this->label_banner_aviso = memnew(Label);
        this->label_banner_aviso->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        this->label_banner_aviso->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
        this->label_banner_aviso->add_theme_font_size_override("font_size", 22);
        this->label_banner_aviso->add_theme_color_override("font_color", Color(1.0f, 0.90f, 0.42f, 1.0f));
        this->banner_aviso->add_child(this->label_banner_aviso);
        destino->add_child(this->banner_aviso);
    }

    this->label_banner_aviso->set_text(texto);
    this->banner_aviso->set_visible(true);
    this->tiempo_banner_aviso = 3.0;
}

void Habitacion2Controller::actualizar_visibilidad_objetos() const {
    EstadoHabitacion2& estado = estado_compartido();
    bool damian = es_culpable_damian();
    bool alice = es_culpable_alice();
    bool kael = es_culpable_kael();

    // 1. Objetos GENERALES (foco y oportunidad): SIEMPRE presentes para cualquier culpable
    if (!this->foco_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->foco_node_path))) {
            nodo->set_visible(!estado.estaFocoRecogido());
        }
    }
    if (!this->oportunidad_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->oportunidad_node_path))) {
            nodo->set_visible(!estado.estaOportunidadRecogida());
        }
    }

    // 2. Pistas EXCLUSIVAS por culpable (cero cruces):
    //    - Damian: sobre (puzzle foto) y pergamino (palabras carta)
    //    - Alice:  envoltorio (palabras Frase) y pergamino (puzzle herencia)
    //    - Kael:   envoltorio (palabras -> nota) y pergamino (puzzle -> mapa_joyas)
    if (!this->sobre_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->sobre_node_path))) {
            nodo->set_visible(damian && !estado.estaFotoCompletada());
        }
    }
    if (!this->pergamino_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->pergamino_node_path))) {
            bool visible_pergamino = (damian && !estado.estaCartaCompletada()) ||
                                     (alice && !estado.estaHerenciaCompletada()) ||
                                     (kael && !estado.estaMapaJoyasCompletado());
            nodo->set_visible(visible_pergamino);
        }
    }
    if (!this->envoltorio_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->envoltorio_node_path))) {
            bool visible_envoltorio = (alice && !estado.estaFraseCompletada()) ||
                                      (kael && !estado.estaNotaCompletada());
            nodo->set_visible(visible_envoltorio);
        }
    }
    // Para Kael los objetos ocultos en sala son `envoltorio` y `pergamino`; `nota` y `mapa_joyas`
    // solo se muestran al completar sus minijuegos y luego al pulsar su nombre en Pistas.
    if (!this->nota_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->nota_node_path))) {
            nodo->set_visible(false);
        }
    }
    if (!this->mapa_joyas_node_path.is_empty()) {
        if (CanvasItem* nodo = Object::cast_to<CanvasItem>(get_node_or_null(this->mapa_joyas_node_path))) {
            nodo->set_visible(false);
        }
    }
}

bool Habitacion2Controller::esta_biblioteca_completa() const {
    CharString utf8 = obtener_culpable_actual().utf8();
    std::string culpable_std(utf8.get_data() ? utf8.get_data() : "damian");
    return estado_compartido().estaCompletaParaCulpable(culpable_std);
}

BaseButton* Habitacion2Controller::resolver_boton_siguiente() const {
    if (this->boton_siguiente_cache != nullptr) {
        return this->boton_siguiente_cache;
    }
    if (this->siguiente_habitacion_button_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path));
}

void Habitacion2Controller::actualizar_visibilidad_siguiente_habitacion() {
    BaseButton* btn = resolver_boton_siguiente();
    if (btn == nullptr) {
        return;
    }
    bool completa = esta_biblioteca_completa();
    this->estilizador_boton_siguiente.actualizar_visibilidad(btn, completa);
}

void Habitacion2Controller::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Conectamos el doble clic en el modal de VisorPistasController
    if (VisorPistasController* visor = resolver_visor()) {
        visor->connect("modal_imagen_pulsada", Callable(this, "_on_visor_imagen_pulsada"));
    }

    // Conectamos las señales de finalizacion de los dos minijuegos de Damian
    if (MinijuegoPuzzleFotoController* pf = resolver_puzzle_foto()) {
        pf->connect("puzzle_foto_completado", Callable(this, "_on_puzzle_foto_completado"));
    }
    if (MinijuegoCartaPalabrasController* pc = resolver_puzzle_carta()) {
        pc->connect("carta_completada", Callable(this, "_on_carta_completada"));
    }
    if (!this->siguiente_habitacion_button_path.is_empty()) {
        if (BaseButton* btn = Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path))) {
            this->boton_siguiente_cache = btn;
            this->estilizador_boton_siguiente.configurar_en_esquina_inferior_derecha(btn, nullptr);
            btn->connect("pressed", Callable(this, "_on_siguiente_habitacion_pressed"));
        }
    }

    // Si cambio el culpable o se reinicio la partida, reiniciamos el estado compartido
    // para garantizar que "siguiente habitacion" solo se habilite al completar todas las pistas.
    static String ultimo_culpable_hab2("");
    String culpable_actual = obtener_culpable_actual();
    if (!ultimo_culpable_hab2.is_empty() && ultimo_culpable_hab2 != culpable_actual) {
        estado_compartido().reiniciar();
    }
    ultimo_culpable_hab2 = culpable_actual;

    if (GameBridge* bridge = resolver_bridge()) {
        Dictionary info = bridge->get_room_info(2);
        bool resuelta = bool(info.get("resolved", false));
        if (!resuelta && !bridge->has_item(String("linterna")) &&
            !bridge->was_power_collected(String("oportunidad_hab2"))) {
            estado_compartido().reiniciar();
        }
    }

    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    // Registro en la consola de salida de Godot para verificar el culpable activo durante pruebas
    if (GameBridge* bridge = resolver_bridge()) {
        UtilityFunctions::print("[Habitacion2] Culpable activo en esta partida: ", bridge->get_culprit_id());
    }
}

void Habitacion2Controller::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    if (this->tiempo_banner_aviso > 0.0) {
        this->tiempo_banner_aviso = this->tiempo_banner_aviso - delta;
        if (this->tiempo_banner_aviso <= 0.0 && this->banner_aviso != nullptr) {
            this->banner_aviso->set_visible(false);
        }
    }

    this->estilizador_boton_siguiente.actualizar_pulso(resolver_boton_siguiente(), delta);

    // No disparar interacciones del suelo si hay un modal o minijuego abierto
    VisorPistasController* visor = resolver_visor();
    MinijuegoPuzzleFotoController* pf = resolver_puzzle_foto();
    MinijuegoCartaPalabrasController* pc = resolver_puzzle_carta();
    if ((visor != nullptr && visor->esta_modal_abierto()) ||
        (pf != nullptr && pf->esta_activo()) ||
        (pc != nullptr && pc->esta_activo())) {
        return;
    }

    EstadoHabitacion2& estado = estado_compartido();
    GameBridge* bridge = resolver_bridge();

    // ---- 1. FOCO (Linterna) - General para todos los culpables ----
    if (!estado.estaFocoRecogido() &&
        esta_jugador_en_rango(this->foco_node_path, this->radio_recoger_objeto)) {
        estado.marcarFocoRecogido();
        if (bridge != nullptr) {
            bridge->collect_item(
                String("linterna"),
                String("Linterna"),
                String("Linterna encontrada en la Habitacion 2. Permite iluminar zonas oscuras.")
            );
        }
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();
        mostrar_mensaje_feedback(String("Has encontrado la linterna (guardada en Inventario)."));
        // Mostramos la imagen de la linterna (foco.png) en grande al recogerla
        if (visor != nullptr) {
            visor->mostrar_modal_imagen(
                this->ruta_imagen_foco,
                String("Linterna encontrada"),
                String("Guardada en Inventario. Puedes consultarla en cualquier momento.")
            );
        }
        return;
    }

    // ---- 2. OPORTUNIDAD - General para todos los culpables ----
    if (!estado.estaOportunidadRecogida() &&
        esta_jugador_en_rango(this->oportunidad_node_path, this->radio_recoger_objeto)) {
        estado.marcarOportunidadRecogida();
        if (bridge != nullptr) {
            bridge->obtain_power(
                String("oportunidad_hab2"),
                String("Oportunidad"),
                String("Poder oculto hallado en la Habitacion 2. Utilizable en otra habitacion."),
                this->ruta_imagen_oportunidad,
                2
            );
            bridge->collect_item(
                String("oportunidad_hab2"),
                String("Oportunidad"),
                String("Poder especial hallado en la Habitacion 2.")
            );
        }
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();
        mostrar_banner_temporal(String("poder guardado para habitacion3"));
        return;
    }

    // ---- 3. Pistas segun culpable activo en biblioteca ----
    if (es_culpable_alice()) {
        // 3A-1. ENVOLTORIO oculto -> doble clic -> ordenamiento de palabras de `Frase`
        bool cerca_env = !estado.estaFraseCompletada() &&
                         esta_jugador_en_rango(this->envoltorio_node_path, this->radio_activar_pista);
        if (cerca_env && !this->estaba_en_envoltorio) {
            this->estaba_en_envoltorio = true;
            estado.marcarEnvoltorioDescubierto();
            if (visor != nullptr) {
                visor->mostrar_modal_imagen_con_contexto(
                    this->ruta_imagen_envoltorio,
                    String("Envoltorio encontrado"),
                    String("Haz doble clic sobre el envoltorio para descifrar la frase."),
                    String("envoltorio_alice_hab2")
                );
            }
            return;
        }
        this->estaba_en_envoltorio = cerca_env;

        // 3A-2. PERGAMINO oculto -> doble clic -> puzzle de piezas de `herencia`
        bool cerca_perg = !estado.estaHerenciaCompletada() &&
                          esta_jugador_en_rango(this->pergamino_node_path, this->radio_activar_pista);
        if (cerca_perg && !this->estaba_en_pergamino) {
            this->estaba_en_pergamino = true;
            estado.marcarPergaminoDescubierto();
            if (visor != nullptr) {
                visor->mostrar_modal_imagen_con_contexto(
                    this->ruta_imagen_pergamino,
                    String("Pergamino encontrado"),
                    String("Haz doble clic sobre el pergamino para reconstruir la herencia."),
                    String("pergamino_alice_hab2")
                );
            }
            return;
        }
        this->estaba_en_pergamino = cerca_perg;
        return;
    }

    if (es_culpable_kael()) {
        // 3K-1. ENVOLTORIO oculto de Kael -> al pasar por encima abre directamente el
        //       minijuego de ordenar palabras; al completarlo muestra `nota` y la guarda en pistas.
        bool cerca_env_kael = !estado.estaNotaCompletada() &&
                              esta_jugador_en_rango(this->envoltorio_node_path, this->radio_activar_pista);
        if (cerca_env_kael && !this->estaba_en_envoltorio) {
            this->estaba_en_envoltorio = true;
            estado.marcarNotaDescubierta();
            if (MinijuegoCartaPalabrasController* pc = resolver_puzzle_carta()) {
                this->modo_palabras_activo = String("nota");
                pc->set_frase_objetivo(String("Donde entra el interes, la palabra sale sobrando."));
                pc->iniciar_rompecabezas();
            }
            return;
        }
        this->estaba_en_envoltorio = cerca_env_kael;

        // 3K-2. PERGAMINO oculto de Kael -> al pasar por encima abre directamente el
        //       minijuego de puzzle; al armarlo muestra `mapa_joyas` y lo guarda en pistas.
        bool cerca_perg_kael = !estado.estaMapaJoyasCompletado() &&
                               esta_jugador_en_rango(this->pergamino_node_path, this->radio_activar_pista);
        if (cerca_perg_kael && !this->estaba_en_pergamino) {
            this->estaba_en_pergamino = true;
            estado.marcarMapaJoyasDescubierto();
            if (MinijuegoPuzzleFotoController* pf = resolver_puzzle_foto()) {
                this->modo_puzzle_activo = String("mapa_joyas");
                pf->iniciar_puzzle_con_imagen(
                    this->ruta_imagen_mapa_joyas,
                    String("Arma el mapa de joyas intercambiando las piezas")
                );
            }
            return;
        }
        this->estaba_en_pergamino = cerca_perg_kael;
        return;
    }

    // Guardia explicita: el bloque de "sobre" (foto) y "pergamino" (carta) es EXCLUSIVO de Damian
    if (!es_culpable_damian()) {
        return;
    }

    // 3a. SOBRE oculto -> abrir imagen grande indicando doble clic -> puzzle de FOTO
    bool cerca_sobre = !estado.estaFotoCompletada() &&
                       esta_jugador_en_rango(this->sobre_node_path, this->radio_activar_pista);
    if (cerca_sobre && !this->estaba_en_sobre) {
        this->estaba_en_sobre = true;
        estado.marcarSobreDescubierto();
        if (visor != nullptr) {
            visor->mostrar_modal_imagen_con_contexto(
                this->ruta_imagen_sobre,
                String("Sobre encontrado"),
                String("Haz doble clic sobre el sobre para abrirlo."),
                String("sobre_hab2")
            );
        }
        return;
    }
    this->estaba_en_sobre = cerca_sobre;

    // 3b. PERGAMINO oculto -> abrir imagen grande indicando doble clic -> rompecabezas de CARTA
    bool cerca_pergamino = !estado.estaCartaCompletada() &&
                           esta_jugador_en_rango(this->pergamino_node_path, this->radio_activar_pista);
    if (cerca_pergamino && !this->estaba_en_pergamino) {
        this->estaba_en_pergamino = true;
        estado.marcarPergaminoDescubierto();
        if (visor != nullptr) {
            visor->mostrar_modal_imagen_con_contexto(
                this->ruta_imagen_pergamino,
                String("Pergamino encontrado"),
                String("Haz doble clic sobre el pergamino para descifrar la carta."),
                String("pergamino_hab2")
            );
        }
        return;
    }
    this->estaba_en_pergamino = cerca_pergamino;
}

void Habitacion2Controller::_on_visor_imagen_pulsada(const String& contexto, bool doble_clic) {
    // Requisito exacto: abrir los minijuegos mediante DOBLE CLIC y filtrando SIEMPRE
    // por el culpable activo para impedir cualquier cruce entre Damian, Alice y Kael.
    if (!doble_clic) {
        return;
    }

    // --- DAMIAN: unico con puzzle de piezas "foto" (desde "sobre") y palabras "carta" ---
    if (contexto == String("sobre_hab2") && es_culpable_damian()) {
        if (VisorPistasController* visor = resolver_visor()) {
            visor->ocultar_modal();
        }
        if (MinijuegoPuzzleFotoController* pf = resolver_puzzle_foto()) {
            this->modo_puzzle_activo = String("foto");
            pf->iniciar_puzzle_con_imagen(
                this->ruta_imagen_foto,
                String("Arma la foto intercambiando las piezas")
            );
        }
    } else if (contexto == String("pergamino_hab2") && es_culpable_damian()) {
        if (VisorPistasController* visor = resolver_visor()) {
            visor->ocultar_modal();
        }
        if (MinijuegoCartaPalabrasController* pc = resolver_puzzle_carta()) {
            this->modo_palabras_activo = String("carta");
            pc->set_frase_objetivo(String("LO QUE SE OCULTA TARDE O TEMPRANO SALE A LA LUZ."));
            pc->iniciar_rompecabezas();
        }
    // --- ALICE: unico con puzzle de piezas "herencia" (desde "pergamino") y palabras "Frase" ---
    } else if (contexto == String("envoltorio_alice_hab2") && es_culpable_alice()) {
        if (VisorPistasController* visor = resolver_visor()) {
            visor->ocultar_modal();
        }
        if (MinijuegoCartaPalabrasController* pc = resolver_puzzle_carta()) {
            this->modo_palabras_activo = String("frase");
            pc->set_frase_objetivo(String("El deseo propio PESA, pero el ajeno ARRASTRA."));
            pc->iniciar_rompecabezas();
        }
    } else if (contexto == String("pergamino_alice_hab2") && es_culpable_alice()) {
        if (VisorPistasController* visor = resolver_visor()) {
            visor->ocultar_modal();
        }
        if (MinijuegoPuzzleFotoController* pf = resolver_puzzle_foto()) {
            // Inicia el puzzle recortando exclusivamente herencia.png (invalida cualquier cache previa)
            this->modo_puzzle_activo = String("herencia");
            pf->iniciar_puzzle_con_imagen(
                this->ruta_imagen_herencia,
                String("Arma la herencia intercambiando las piezas")
            );
        }
    // --- KAEL: unico con puzzle de piezas "mapa_joyas" y palabras "nota" ---
    } else if (contexto == String("nota_hab2") && es_culpable_kael()) {
        if (VisorPistasController* visor = resolver_visor()) {
            visor->ocultar_modal();
        }
        if (MinijuegoCartaPalabrasController* pc = resolver_puzzle_carta()) {
            this->modo_palabras_activo = String("nota");
            pc->set_frase_objetivo(String("Donde entra el interes, la palabra sale sobrando."));
            pc->iniciar_rompecabezas();
        }
    } else if (contexto == String("mapa_joyas_kael_hab2") && es_culpable_kael()) {
        if (VisorPistasController* visor = resolver_visor()) {
            visor->ocultar_modal();
        }
        if (MinijuegoPuzzleFotoController* pf = resolver_puzzle_foto()) {
            // Inicia el puzzle recortando exclusivamente mapa_joyas.png
            this->modo_puzzle_activo = String("mapa_joyas");
            pf->iniciar_puzzle_con_imagen(
                this->ruta_imagen_mapa_joyas,
                String("Arma el mapa de joyas intercambiando las piezas")
            );
        }
    }
}

void Habitacion2Controller::_on_puzzle_foto_completado(int /*movimientos*/) {
    // 1. ALICE -> "herencia": muestra la imagen completa y la inserta en el AVLTree de Pistas
    if (this->modo_puzzle_activo == String("herencia") && es_culpable_alice()) {
        estado_compartido().marcarHerenciaCompletada();
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("herencia"),
                this->ruta_imagen_herencia,
                String("Documento de herencia reconstruido: el nombre de Eleanor fue tachado.")
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_herencia,
                String("Pista encontrada"),
                String("Has armado la herencia. Guardada en Pistas como \"herencia\".")
            );
        }
        mostrar_mensaje_feedback(String("Pista encontrada: herencia."));
        return;
    }

    // 2. KAEL -> "mapa_joyas": muestra la imagen completa y la inserta en el AVLTree de Pistas
    if (this->modo_puzzle_activo == String("mapa_joyas") && es_culpable_kael()) {
        estado_compartido().marcarMapaJoyasCompletado();
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("mapa_joyas"),
                this->ruta_imagen_mapa_joyas,
                String("Mapa de joyas reconstruido: marca el escondite de las alhajas robadas.")
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_mapa_joyas,
                String("Pista encontrada"),
                String("Has armado el mapa de joyas. guardada en pistas...")
            );
        }
        mostrar_mensaje_feedback(String("Pista mapa de joyas guardada en pistas..."));
        return;
    }

    // 3. DAMIAN -> "foto": exclusivo de Damian, sin fallthrough accidental para otros culpables
    if (this->modo_puzzle_activo == String("foto") && es_culpable_damian()) {
        estado_compartido().marcarFotoCompletada();
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        // Guardamos la pista bajo el nombre exacto "foto" en el AVLTree de Pistas
        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("foto"),
                this->ruta_imagen_foto,
                String("Fotografia reconstruida: \"te espero donde siempre .K\"")
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_foto,
                String("Pista encontrada"),
                String("Has armado la foto. Guardada en Pistas como \"foto\".")
            );
        }
        mostrar_mensaje_feedback(String("Pista encontrada: foto."));
    }
}

void Habitacion2Controller::_on_carta_completada(const String& frase) {
    // Filtrado estricto por culpable activo: cero mezclas entre Alice, Kael y Damian
    if (this->modo_palabras_activo == String("frase") && es_culpable_alice()) {
        estado_compartido().marcarFraseCompletada();
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("Frase"),
                this->ruta_imagen_frase,
                frase
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_frase,
                String("Pista encontrada"),
                frase
            );
        }
        mostrar_banner_temporal(String("Pista guardada: Frase"));
        return;
    }

    if (this->modo_palabras_activo == String("nota") && es_culpable_kael()) {
        estado_compartido().marcarNotaCompletada();
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        // Al resolverla en el orden correcto: muestra `nota` en grande y guarda en Pistas (AVLTree)
        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("nota"),
                this->ruta_imagen_nota,
                frase
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_nota,
                String("Pista encontrada"),
                frase + String(" guardada en pistas...")
            );
        }
        mostrar_banner_temporal(String("nota guardada en pistas..."));
        return;
    }

    if (this->modo_palabras_activo == String("carta") && es_culpable_damian()) {
        estado_compartido().marcarCartaCompletada();
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        // Guardamos la pista en el AVLTree de Pistas y mostramos aviso de nueva pista encontrada
        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("carta"),
                this->ruta_imagen_carta,
                frase
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_carta,
                String("Encontraste otra pista"),
                frase
            );
        }
        mostrar_banner_temporal(String("Encontraste otra pista"));
    }
}

void Habitacion2Controller::_on_siguiente_habitacion_pressed() {
    if (!esta_biblioteca_completa()) {
        return;
    }
    if (GameBridge* bridge = resolver_bridge()) {
        bridge->mark_room_resolved(2);
        bridge->set_current_room_id(3);
        bridge->save_progress();
    }
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->ruta_siguiente_escena.is_empty()) {
        tree->change_scene_to_file(this->ruta_siguiente_escena);
    }
}

// ---- Getters / Setters ----
void Habitacion2Controller::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath Habitacion2Controller::get_player_path() const { return this->player_path; }

void Habitacion2Controller::set_foco_node_path(const NodePath& path) { this->foco_node_path = path; }
NodePath Habitacion2Controller::get_foco_node_path() const { return this->foco_node_path; }

void Habitacion2Controller::set_oportunidad_node_path(const NodePath& path) { this->oportunidad_node_path = path; }
NodePath Habitacion2Controller::get_oportunidad_node_path() const { return this->oportunidad_node_path; }

void Habitacion2Controller::set_sobre_node_path(const NodePath& path) { this->sobre_node_path = path; }
NodePath Habitacion2Controller::get_sobre_node_path() const { return this->sobre_node_path; }

void Habitacion2Controller::set_pergamino_node_path(const NodePath& path) { this->pergamino_node_path = path; }
NodePath Habitacion2Controller::get_pergamino_node_path() const { return this->pergamino_node_path; }

void Habitacion2Controller::set_envoltorio_node_path(const NodePath& path) { this->envoltorio_node_path = path; }
NodePath Habitacion2Controller::get_envoltorio_node_path() const { return this->envoltorio_node_path; }

void Habitacion2Controller::set_nota_node_path(const NodePath& path) { this->nota_node_path = path; }
NodePath Habitacion2Controller::get_nota_node_path() const { return this->nota_node_path; }

void Habitacion2Controller::set_mapa_joyas_node_path(const NodePath& path) { this->mapa_joyas_node_path = path; }
NodePath Habitacion2Controller::get_mapa_joyas_node_path() const { return this->mapa_joyas_node_path; }

void Habitacion2Controller::set_siguiente_habitacion_button_path(const NodePath& path) {
    this->siguiente_habitacion_button_path = path;
}
NodePath Habitacion2Controller::get_siguiente_habitacion_button_path() const {
    return this->siguiente_habitacion_button_path;
}

void Habitacion2Controller::set_ruta_siguiente_escena(const String& ruta) {
    this->ruta_siguiente_escena = ruta;
}
String Habitacion2Controller::get_ruta_siguiente_escena() const {
    return this->ruta_siguiente_escena;
}

void Habitacion2Controller::set_visor_pistas_path(const NodePath& path) { this->visor_pistas_path = path; }
NodePath Habitacion2Controller::get_visor_pistas_path() const { return this->visor_pistas_path; }

void Habitacion2Controller::set_puzzle_foto_path(const NodePath& path) { this->puzzle_foto_path = path; }
NodePath Habitacion2Controller::get_puzzle_foto_path() const { return this->puzzle_foto_path; }

void Habitacion2Controller::set_puzzle_carta_path(const NodePath& path) { this->puzzle_carta_path = path; }
NodePath Habitacion2Controller::get_puzzle_carta_path() const { return this->puzzle_carta_path; }

void Habitacion2Controller::set_feedback_label_path(const NodePath& path) { this->feedback_label_path = path; }
NodePath Habitacion2Controller::get_feedback_label_path() const { return this->feedback_label_path; }

void Habitacion2Controller::set_game_bridge_path(const NodePath& path) { this->game_bridge_path = path; }
NodePath Habitacion2Controller::get_game_bridge_path() const { return this->game_bridge_path; }

void Habitacion2Controller::set_radio_recoger_objeto(float r) { this->radio_recoger_objeto = r; }
float Habitacion2Controller::get_radio_recoger_objeto() const { return this->radio_recoger_objeto; }

void Habitacion2Controller::set_radio_activar_pista(float r) { this->radio_activar_pista = r; }
float Habitacion2Controller::get_radio_activar_pista() const { return this->radio_activar_pista; }
