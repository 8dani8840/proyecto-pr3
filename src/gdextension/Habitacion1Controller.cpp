#include "Habitacion1Controller.hpp"
#include "GameBridge.hpp"
#include "MinijuegoTresEnRayaController.hpp"
#include "VisorPistasController.hpp"

#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
Habitacion1Controller::Habitacion1Controller() {
    this->player_path = NodePath();
    this->pista1_button_path = NodePath();
    this->picaporte_node_path = NodePath();
    this->jarron_node_path = NodePath();
    this->cofre_button_path = NodePath();
    this->oportunidad_node_path = NodePath();
    this->visor_pistas_path = NodePath();
    this->minijuego_path = NodePath();
    this->feedback_label_path = NodePath();
    this->game_bridge_path = NodePath();
    this->siguiente_habitacion_button_path = NodePath();
    this->ruta_siguiente_escena = String("res://scenes/Habitacion2.tscn");

    // Radios de proximidad para exploracion natural sin "E / Espacio"
    this->rango_proximidad = 155.0f;
    this->radio_auto_pista = 78.0f;
    this->radio_recoger_oportunidad = 58.0f;

    // Rutas exactas de los recursos en godot_project/assets/
    this->ruta_imagen_pista1 = String("res://assets/pista1.png");
    this->ruta_imagen_picaporte = String("res://assets/picaporte.png");
    this->ruta_imagen_jarron = String("res://assets/jarron.png");
    this->ruta_imagen_cofre = String("res://assets/cofre.png");
    this->ruta_imagen_daga = String("res://assets/daga.png");
    this->ruta_imagen_oportunidad = String("res://assets/oportunidad.png");

    this->estaba_en_rango_pista1 = false;
    this->estaba_en_rango_picaporte = false;
    this->estaba_en_rango_jarron = false;
    this->estaba_en_rango_cofre = false;
    this->banner_poder = nullptr;
    this->label_banner_poder = nullptr;
    this->tiempo_banner_poder = 0.0;
    this->boton_siguiente_cache = nullptr;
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

    ClassDB::bind_method(D_METHOD("set_picaporte_node_path", "path"), &Habitacion1Controller::set_picaporte_node_path);
    ClassDB::bind_method(D_METHOD("get_picaporte_node_path"), &Habitacion1Controller::get_picaporte_node_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "picaporte_node_path"),
                 "set_picaporte_node_path", "get_picaporte_node_path");

    ClassDB::bind_method(D_METHOD("set_jarron_node_path", "path"), &Habitacion1Controller::set_jarron_node_path);
    ClassDB::bind_method(D_METHOD("get_jarron_node_path"), &Habitacion1Controller::get_jarron_node_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "jarron_node_path"),
                 "set_jarron_node_path", "get_jarron_node_path");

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

    // Rutas de imagenes editables desde el Inspector
    ClassDB::bind_method(D_METHOD("set_ruta_imagen_pista1", "ruta"), &Habitacion1Controller::set_ruta_imagen_pista1);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_pista1"), &Habitacion1Controller::get_ruta_imagen_pista1);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_pista1"),
                 "set_ruta_imagen_pista1", "get_ruta_imagen_pista1");

    ClassDB::bind_method(D_METHOD("set_ruta_imagen_picaporte", "ruta"), &Habitacion1Controller::set_ruta_imagen_picaporte);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_picaporte"), &Habitacion1Controller::get_ruta_imagen_picaporte);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_picaporte"),
                 "set_ruta_imagen_picaporte", "get_ruta_imagen_picaporte");

    ClassDB::bind_method(D_METHOD("set_ruta_imagen_jarron", "ruta"), &Habitacion1Controller::set_ruta_imagen_jarron);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_jarron"), &Habitacion1Controller::get_ruta_imagen_jarron);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_jarron"),
                 "set_ruta_imagen_jarron", "get_ruta_imagen_jarron");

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

    // Metodos publicos y callbacks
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

String Habitacion1Controller::obtener_culpable_actual() const {
    if (GameBridge* bridge = resolver_bridge()) {
        return bridge->get_culprit_id().to_lower();
    }
    return String("damian");
}

Ref<Texture2D> Habitacion1Controller::cargar_textura_con_respaldo(const String& ruta) const {
    if (ruta.is_empty()) {
        return Ref<Texture2D>();
    }
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && loader->exists(ruta)) {
        Ref<Texture2D> tex = loader->load(ruta);
        if (tex.is_valid()) {
            return tex;
        }
    }
    ProjectSettings* ps = ProjectSettings::get_singleton();
    if (ps != nullptr) {
        Ref<Image> img = Image::load_from_file(ps->globalize_path(ruta));
        if (img.is_valid() && !img->is_empty()) {
            return ImageTexture::create_from_image(img);
        }
    }
    return Ref<Texture2D>();
}

void Habitacion1Controller::configurar_objetos_por_culpable() {
    Node* raiz = get_parent();

    // Aseguramos existencia del nodo oculto `PicaporteOculto` (solo Kael)
    Sprite2D* sp_picaporte = nullptr;
    if (!this->picaporte_node_path.is_empty()) {
        sp_picaporte = Object::cast_to<Sprite2D>(get_node_or_null(this->picaporte_node_path));
    }
    if (sp_picaporte == nullptr && raiz != nullptr) {
        sp_picaporte = Object::cast_to<Sprite2D>(raiz->get_node_or_null(NodePath("PicaporteOculto")));
        if (sp_picaporte == nullptr) {
            sp_picaporte = memnew(Sprite2D);
            sp_picaporte->set_name("PicaporteOculto");
            sp_picaporte->set_position(Vector2(345.0f, 515.0f));
            sp_picaporte->set_scale(Vector2(0.038f, 0.038f));
            sp_picaporte->set_modulate(Color(0.68f, 0.64f, 0.58f, 0.72f));
            raiz->add_child(sp_picaporte);
        }
        this->picaporte_node_path = NodePath("../PicaporteOculto");
    }
    if (sp_picaporte != nullptr) {
        Ref<Texture2D> tex = cargar_textura_con_respaldo(this->ruta_imagen_picaporte);
        if (tex.is_valid()) {
            sp_picaporte->set_texture(tex);
        }
    }

    // Aseguramos existencia del nodo oculto `JarronOculto` (solo Alice)
    Sprite2D* sp_jarron = nullptr;
    if (!this->jarron_node_path.is_empty()) {
        sp_jarron = Object::cast_to<Sprite2D>(get_node_or_null(this->jarron_node_path));
    }
    if (sp_jarron == nullptr && raiz != nullptr) {
        sp_jarron = Object::cast_to<Sprite2D>(raiz->get_node_or_null(NodePath("JarronOculto")));
        if (sp_jarron == nullptr) {
            sp_jarron = memnew(Sprite2D);
            sp_jarron->set_name("JarronOculto");
            sp_jarron->set_position(Vector2(435.0f, 650.0f));
            sp_jarron->set_scale(Vector2(0.038f, 0.038f));
            sp_jarron->set_modulate(Color(0.68f, 0.64f, 0.58f, 0.72f));
            raiz->add_child(sp_jarron);
        }
        this->jarron_node_path = NodePath("../JarronOculto");
    }
    if (sp_jarron != nullptr) {
        Ref<Texture2D> tex = cargar_textura_con_respaldo(this->ruta_imagen_jarron);
        if (tex.is_valid()) {
            sp_jarron->set_texture(tex);
        }
    }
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
        // Si no se configuro player_path, permitimos interaccion directa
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
    // Mostramos el aviso exacto "poder guardado para habitacion3" en la barra de estado y banner
    mostrar_mensaje_feedback(String("poder guardado para habitacion3"));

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
        this->banner_poder->set_offset(SIDE_LEFT, -210.0f);
        this->banner_poder->set_offset(SIDE_RIGHT, 210.0f);
        this->banner_poder->set_offset(SIDE_TOP, 88.0f);
        this->banner_poder->set_offset(SIDE_BOTTOM, 144.0f);
        this->banner_poder->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);

        Ref<StyleBoxFlat> estilo;
        estilo.instantiate();
        estilo->set_bg_color(Color(0.08f, 0.05f, 0.06f, 0.96f));
        estilo->set_border_color(Color(0.45f, 0.24f, 0.22f, 1.0f));
        estilo->set_border_width_all(2);
        estilo->set_corner_radius_all(8);
        estilo->set_content_margin_all(10.0f);
        this->banner_poder->add_theme_stylebox_override("panel", estilo);

        this->label_banner_poder = memnew(Label);
        this->label_banner_poder->set_text(String("poder guardado para habitacion3"));
        this->label_banner_poder->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        this->label_banner_poder->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
        this->label_banner_poder->add_theme_font_size_override("font_size", 21);
        this->label_banner_poder->add_theme_color_override("font_color", Color(0.90f, 0.86f, 0.78f, 1.0f));
        this->banner_poder->add_child(this->label_banner_poder);

        destino->add_child(this->banner_poder);
    }

    this->banner_poder->set_visible(true);
    this->tiempo_banner_poder = 3.0;
}

void Habitacion1Controller::actualizar_apariencia_objetos() const {
    EstadoHabitacion1& estado = estado_compartido();
    std::string culp = estado.getCulpableActivoId();
    bool es_damian = (culp == "damian");
    bool es_kael = (culp == "kael");
    bool es_alice = (culp == "alice");

    // `pista1` permanece UNICAMENTE cuando Damian es el culpable
    if (!this->pista1_button_path.is_empty()) {
        Node* nodo_pista1 = get_node_or_null(this->pista1_button_path);
        if (CanvasItem* visual_p1 = Object::cast_to<CanvasItem>(nodo_pista1)) {
            visual_p1->set_visible(es_damian);
        }
        if (BaseButton* btn_p1 = Object::cast_to<BaseButton>(nodo_pista1)) {
            btn_p1->set_disabled(!es_damian);
        }
    }

    // `picaporte` oculto UNICAMENTE cuando Kael es el culpable (se oculta al recolectarlo)
    if (!this->picaporte_node_path.is_empty()) {
        if (CanvasItem* visual_pic = Object::cast_to<CanvasItem>(get_node_or_null(this->picaporte_node_path))) {
            visual_pic->set_visible(es_kael && !estado.estaPicaporteRecolectado());
        }
    }

    // `jarron` oculto UNICAMENTE cuando Alice es la culpable (se oculta al recolectarlo)
    if (!this->jarron_node_path.is_empty()) {
        if (CanvasItem* visual_jar = Object::cast_to<CanvasItem>(get_node_or_null(this->jarron_node_path))) {
            visual_jar->set_visible(es_alice && !estado.estaJarronRecolectado());
        }
    }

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

    // Registramos las 2 pistas requeridas del culpable activo + el poder oculto "oportunidad"
    // en DeSiGNAR para que habitacion1 solo se marque completada al obtener todos los elementos.
    EstadoHabitacion1& estado = estado_compartido();
    std::string culp = estado.getCulpableActivoId();
    String id_pista_principal("hab1_copa_anillo");
    if (culp == "kael") {
        id_pista_principal = String("hab1_picaporte");
    } else if (culp == "alice") {
        id_pista_principal = String("hab1_jarron");
    }

    bridge->register_room_required_clue(1, id_pista_principal);
    bridge->register_room_required_clue(1, String("hab1_daga"));
    bridge->register_room_required_clue(1, String("hab1_oportunidad"));

    if (estado.estaPistaPrincipalCulpableRecolectada()) {
        bridge->complete_room_clue(id_pista_principal);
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

    // 1. Conectar clic en Pista 1 (copa caida con liquido morado y anillo)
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

    // 5. Conectar el boton "Siguiente habitacion" (oculto hasta completar pistas + oportunidad)
    if (!this->siguiente_habitacion_button_path.is_empty()) {
        if (BaseButton* btn_sig = Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path))) {
            this->boton_siguiente_cache = btn_sig;
            this->estilizador_boton_siguiente.configurar_en_esquina_inferior_derecha(btn_sig, nullptr);
            btn_sig->connect("pressed", Callable(this, "_on_siguiente_habitacion_pressed"));
        }
    }

    // 6. Sincronizamos el culpable activo en EstadoHabitacion1 (DeSiGNAR) y si la partida
    //    fue reiniciada desde el mapa o menu, limpiamos el estado estatico.
    String culp_gd = obtener_culpable_actual();
    CharString culp_utf8 = culp_gd.utf8();
    std::string culp_std(culp_utf8.get_data() != nullptr ? culp_utf8.get_data() : "damian");
    estado_compartido().configurarParaCulpable(culp_std);

    if (GameBridge* bridge = resolver_bridge()) {
        Dictionary info = bridge->get_room_info(1);
        int recolectadas = int(info.get("clues_collected", 0));
        bool resuelta = bool(info.get("resolved", false));
        if (!resuelta && recolectadas == 0 && !bridge->was_power_collected(String("oportunidad"))) {
            estado_compartido().reiniciar();
        }
    }

    configurar_objetos_por_culpable();
    sincronizar_progreso_habitacion();
    actualizar_apariencia_objetos();
    actualizarVisibilidadSiguienteHabitacion();

    if (culp_std == "kael" || culp_std == "alice") {
        mostrar_mensaje_feedback(
            String("Camina y explora cada rincon de la sala: busca objetos ocultos en las sombras.")
        );
    }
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

    this->estilizador_boton_siguiente.actualizar_pulso(resolver_boton_siguiente(), delta);

    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();
    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    // 1. Deteccion automatica al pasar por encima del poder oculto "oportunidad"
    if (!this->oportunidad_node_path.is_empty()) {
        GameBridge* bridge = resolver_bridge();
        bool ya_recogido = (bridge != nullptr) ? bridge->was_power_collected(String("oportunidad")) : false;
        if (!ya_recogido && esta_jugador_en_rango(this->oportunidad_node_path, this->radio_recoger_oportunidad)) {
            if (bridge != nullptr) {
                bridge->obtain_power(
                    String("oportunidad"),
                    String("Oportunidad"),
                    String("Poder oculto hallado en la Habitacion 1. Utilizable en otra habitacion."),
                    this->ruta_imagen_oportunidad,
                    1
                );
                bridge->collect_item(
                    String("oportunidad"),
                    String("Oportunidad"),
                    String("Poder especial hallado en la Habitacion 1.")
                );
                bridge->complete_room_clue(String("hab1_oportunidad"));
            }
            actualizar_apariencia_objetos();
            mostrar_aviso_poder_obtenido();
            actualizarVisibilidadSiguienteHabitacion();
        }
    }

    // 2. Proximidad directa en la pista principal segun el culpable activo:
    //    - Damian: pista1 (copa y anillo)
    //    - Kael:   picaporte oculto
    //    - Alice:  jarron oculto
    std::string culp = estado_compartido().getCulpableActivoId();
    if (culp == "damian") {
        bool cerca_pista1 = esta_jugador_en_rango(this->pista1_button_path, this->radio_auto_pista);
        if (cerca_pista1 && !this->estaba_en_rango_pista1 && !estado_compartido().estaPista1Recolectada()) {
            this->estaba_en_rango_pista1 = true;
            _on_pista1_pressed();
            return;
        }
        this->estaba_en_rango_pista1 = cerca_pista1;
    } else if (culp == "kael") {
        bool cerca_picaporte = esta_jugador_en_rango(this->picaporte_node_path, this->radio_auto_pista);
        if (cerca_picaporte && !this->estaba_en_rango_picaporte && !estado_compartido().estaPicaporteRecolectado()) {
            this->estaba_en_rango_picaporte = true;
            inspeccionar_picaporte();
            return;
        }
        this->estaba_en_rango_picaporte = cerca_picaporte;
    } else if (culp == "alice") {
        bool cerca_jarron = esta_jugador_en_rango(this->jarron_node_path, this->radio_auto_pista);
        if (cerca_jarron && !this->estaba_en_rango_jarron && !estado_compartido().estaJarronRecolectado()) {
            this->estaba_en_rango_jarron = true;
            inspeccionar_jarron();
            return;
        }
        this->estaba_en_rango_jarron = cerca_jarron;
    }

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
    this->estaba_en_rango_picaporte = false;
    this->estaba_en_rango_jarron = false;
    this->estaba_en_rango_cofre = false;
    if (VisorPistasController* visor = resolver_visor()) {
        visor->limpiar_pistas_visuales();
    }
    actualizar_apariencia_objetos();
}

// ============================================================================
// Mecanica 1: Pista 1 - Copa caida con liquido morado/oscuro y anillo (solo Damian)
// ============================================================================
void Habitacion1Controller::_on_pista1_pressed() {
    if (estado_compartido().getCulpableActivoId() != "damian") {
        return;
    }
    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();

    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    // Exigimos que el jugador camine dentro del rango de proximidad
    if (!esta_jugador_en_rango(this->pista1_button_path, this->rango_proximidad)) {
        mostrar_mensaje_feedback(String("Acercate mas a la copa caida para examinarla."));
        return;
    }

    const String texto_pista1 = String(
        "Eleanor bebio de esta copa antes de caer. Dejaron un anillo junto a ella."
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
// Mecanica 1B (Kael): Picaporte oculto -> vista en grande + guardado en Pistas
// ============================================================================
void Habitacion1Controller::inspeccionar_picaporte() {
    if (estado_compartido().getCulpableActivoId() != "kael") {
        return;
    }
    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();

    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    bool es_primera_vez = estado_compartido().registrarInspeccionPicaporte();
    actualizar_apariencia_objetos();

    const String nombre_picaporte("picaporte");
    const String texto_desc("Picaporte oculto encontrado en la Habitacion 1.");

    if (visor != nullptr) {
        visor->agregar_pista_visual(nombre_picaporte, this->ruta_imagen_picaporte, texto_desc);
        visor->mostrar_modal_imagen(
            this->ruta_imagen_picaporte,
            String("Pista encontrada: picaporte"),
            String("guardada en pistas...")
        );
    }

    mostrar_mensaje_feedback(String("Pista encontrada: picaporte (guardada en pistas...)."));

    if (es_primera_vez) {
        if (GameBridge* bridge = resolver_bridge()) {
            bridge->complete_room_clue(String("hab1_picaporte"));
        }
    }
    actualizarVisibilidadSiguienteHabitacion();
}

// ============================================================================
// Mecanica 1C (Alice): Jarron oculto -> vista en grande + guardado en Pistas
// ============================================================================
void Habitacion1Controller::inspeccionar_jarron() {
    if (estado_compartido().getCulpableActivoId() != "alice") {
        return;
    }
    VisorPistasController* visor = resolver_visor();
    MinijuegoTresEnRayaController* minijuego = resolver_minijuego();

    if ((minijuego != nullptr && minijuego->esta_activo()) ||
        (visor != nullptr && visor->esta_modal_abierto())) {
        return;
    }

    bool es_primera_vez = estado_compartido().registrarInspeccionJarron();
    actualizar_apariencia_objetos();

    const String nombre_jarron("jarron");
    const String texto_desc("Jarron oculto encontrado en la Habitacion 1.");

    if (visor != nullptr) {
        visor->agregar_pista_visual(nombre_jarron, this->ruta_imagen_jarron, texto_desc);
        visor->mostrar_modal_imagen(
            this->ruta_imagen_jarron,
            String("Pista encontrada: jarron"),
            String("guardada en pistas...")
        );
    }

    mostrar_mensaje_feedback(String("Pista encontrada: jarron (guardada en pistas...)."));

    if (es_primera_vez) {
        if (GameBridge* bridge = resolver_bridge()) {
            bridge->complete_room_clue(String("hab1_jarron"));
        }
    }
    actualizarVisibilidadSiguienteHabitacion();
}

// ============================================================================
// Mecanica 2: Cofre escondido -> 1er clic (vista grande) -> 2do clic (minijuego)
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
        mostrar_mensaje_feedback(String("Acercate mas a las sombras para inspeccionar ese objeto."));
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
            String("Combina 3 o mas fichas iguales (+200 pts por acierto) hasta alcanzar 2000 puntos.")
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
            String("Combina 3 o mas fichas iguales (+200 pts por acierto) hasta alcanzar 2000 puntos.")
        );
        if (MinijuegoTresEnRayaController* minijuego = resolver_minijuego()) {
            minijuego->iniciar_minijuego();
        }
    }
}

void Habitacion1Controller::_on_minijuego_fallido(const String& motivo) {
    // Si termino el tiempo sin haber movido fichas, reiniciamos la fase del cofre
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

    // Comprobacion explicita de las dos condiciones requeridas en DeSiGNAR:
    //   1) Todas las pistas de habitacion1 obtenidas (pista principal del culpable + daga)
    //   2) Poder "oportunidad" recogido en GestorPoderes (Tabla Hash DeSiGNAR)
    bool todasLasPistasObtenidas =
        estado.estaPistaPrincipalCulpableRecolectada() && estado.estaDagaObtenida();
    bool oportunidadObtenida =
        (bridge != nullptr) ? bridge->was_power_collected(String("oportunidad")) : false;

    return (todasLasPistasObtenidas && oportunidadObtenida);
}

BaseButton* Habitacion1Controller::resolver_boton_siguiente() const {
    if (this->boton_siguiente_cache != nullptr) {
        return this->boton_siguiente_cache;
    }
    if (this->siguiente_habitacion_button_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path));
}

void Habitacion1Controller::actualizarVisibilidadSiguienteHabitacion() {
    BaseButton* btn = resolver_boton_siguiente();
    if (btn == nullptr) {
        return;
    }

    // Solo se muestra y habilita "Siguiente habitacion" cuando se cumplen
    // TODAS las pistas de habitacion1 Y el poder "oportunidad".
    bool puedeAvanzar = esta_habitacion1_completa();
    this->estilizador_boton_siguiente.actualizar_visibilidad(btn, puedeAvanzar);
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

    // 2. Navegar hacia MapaNivel.tscn (con Habitacion 2 desbloqueada) o Habitacion2.tscn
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

void Habitacion1Controller::set_picaporte_node_path(const NodePath& path) { this->picaporte_node_path = path; }
NodePath Habitacion1Controller::get_picaporte_node_path() const { return this->picaporte_node_path; }

void Habitacion1Controller::set_jarron_node_path(const NodePath& path) { this->jarron_node_path = path; }
NodePath Habitacion1Controller::get_jarron_node_path() const { return this->jarron_node_path; }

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

void Habitacion1Controller::set_ruta_imagen_picaporte(const String& ruta) { this->ruta_imagen_picaporte = ruta; }
String Habitacion1Controller::get_ruta_imagen_picaporte() const { return this->ruta_imagen_picaporte; }

void Habitacion1Controller::set_ruta_imagen_jarron(const String& ruta) { this->ruta_imagen_jarron = ruta; }
String Habitacion1Controller::get_ruta_imagen_jarron() const { return this->ruta_imagen_jarron; }

void Habitacion1Controller::set_ruta_imagen_cofre(const String& ruta) { this->ruta_imagen_cofre = ruta; }
String Habitacion1Controller::get_ruta_imagen_cofre() const { return this->ruta_imagen_cofre; }

void Habitacion1Controller::set_ruta_imagen_daga(const String& ruta) { this->ruta_imagen_daga = ruta; }
String Habitacion1Controller::get_ruta_imagen_daga() const { return this->ruta_imagen_daga; }

void Habitacion1Controller::set_ruta_imagen_oportunidad(const String& ruta) { this->ruta_imagen_oportunidad = ruta; }
String Habitacion1Controller::get_ruta_imagen_oportunidad() const { return this->ruta_imagen_oportunidad; }
