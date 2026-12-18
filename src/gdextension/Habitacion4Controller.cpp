#include "Habitacion4Controller.hpp"
#include "GameBridge.hpp"
#include "HUDController.hpp"
#include "HaloAtmosferaController.hpp"
#include "MinijuegoCandadoController.hpp"
#include "MinijuegoPuzzleFotoController.hpp"
#include "MinijuegoRetratoController.hpp"
#include "MinijuegoTocadorController.hpp"
#include "VisorPistasController.hpp"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/static_body2d.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
Habitacion4Controller::Habitacion4Controller() {
    this->player_path = NodePath();
    this->walls_body_path = NodePath();
    this->background_sprite_path = NodePath();
    this->halo_atmosfera_path = NodePath();
    this->hud_controller_path = NodePath();
    this->visor_pistas_path = NodePath();
    this->minijuego_candado_path = NodePath();
    this->minijuego_tocador_path = NodePath();
    this->puzzle_vestido_path = NodePath();
    this->minijuego_retrato_path = NodePath();
    this->feedback_label_path = NodePath();
    this->game_bridge_path = NodePath();
    this->siguiente_habitacion_button_path = NodePath();

    this->diario_kael_node_path = NodePath();
    this->cofre_llave_node_path = NodePath();
    this->cofre_node_path = NodePath();
    this->vestido_node_path = NodePath();
    this->cinta_node_path = NodePath();
    this->amenazas_node_path = NodePath();
    this->retrato_node_path = NodePath();
    this->zona_tocador_node_path = NodePath();
    this->zona_cama_node_path = NodePath();

    this->ruta_fondo_hab4 = String("res://assets/habitacion4.png");
    this->ruta_siguiente_escena = String("res://scenes/Habitacion5.tscn");

    this->radio_proximidad_pista = 58.0f;
    this->radio_proximidad_cofre = 86.0f;
    this->radio_proximidad_tocador = 78.0f;
    this->estaba_en_cofre = false;
    this->estaba_en_tocador_cama = false;
    this->estaba_en_vestido = false;
    this->estaba_en_retrato = false;
    this->cooldown_reabrir = 0.0;
    this->boton_siguiente_cache = nullptr;
}

#define BIND_H4_PATH(NAME)                                                               \
    ClassDB::bind_method(D_METHOD("set_" #NAME, "path"), &Habitacion4Controller::set_##NAME); \
    ClassDB::bind_method(D_METHOD("get_" #NAME), &Habitacion4Controller::get_##NAME);         \
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, #NAME), "set_" #NAME, "get_" #NAME)

void Habitacion4Controller::_bind_methods() {
    BIND_H4_PATH(player_path);
    BIND_H4_PATH(walls_body_path);
    BIND_H4_PATH(background_sprite_path);
    BIND_H4_PATH(halo_atmosfera_path);
    BIND_H4_PATH(hud_controller_path);
    BIND_H4_PATH(visor_pistas_path);
    BIND_H4_PATH(minijuego_candado_path);
    BIND_H4_PATH(minijuego_tocador_path);
    BIND_H4_PATH(puzzle_vestido_path);
    BIND_H4_PATH(minijuego_retrato_path);
    BIND_H4_PATH(feedback_label_path);
    BIND_H4_PATH(game_bridge_path);
    BIND_H4_PATH(siguiente_habitacion_button_path);

    BIND_H4_PATH(diario_kael_node_path);
    BIND_H4_PATH(cofre_llave_node_path);
    BIND_H4_PATH(cofre_node_path);
    BIND_H4_PATH(vestido_node_path);
    BIND_H4_PATH(cinta_node_path);
    BIND_H4_PATH(amenazas_node_path);
    BIND_H4_PATH(retrato_node_path);
    BIND_H4_PATH(zona_tocador_node_path);
    BIND_H4_PATH(zona_cama_node_path);

    ClassDB::bind_method(D_METHOD("set_ruta_fondo_hab4", "ruta"),
                         &Habitacion4Controller::set_ruta_fondo_hab4);
    ClassDB::bind_method(D_METHOD("get_ruta_fondo_hab4"),
                         &Habitacion4Controller::get_ruta_fondo_hab4);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_fondo_hab4"),
                 "set_ruta_fondo_hab4", "get_ruta_fondo_hab4");

    ClassDB::bind_method(D_METHOD("set_ruta_siguiente_escena", "ruta"),
                         &Habitacion4Controller::set_ruta_siguiente_escena);
    ClassDB::bind_method(D_METHOD("get_ruta_siguiente_escena"),
                         &Habitacion4Controller::get_ruta_siguiente_escena);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_siguiente_escena"),
                 "set_ruta_siguiente_escena", "get_ruta_siguiente_escena");

    ClassDB::bind_method(D_METHOD("_on_llave_usada"), &Habitacion4Controller::_on_llave_usada);
    ClassDB::bind_method(D_METHOD("_on_candado_resuelto", "giros"), &Habitacion4Controller::_on_candado_resuelto);
    ClassDB::bind_method(D_METHOD("_on_candado_cancelado"), &Habitacion4Controller::_on_candado_cancelado);
    ClassDB::bind_method(D_METHOD("_on_tocador_completado"), &Habitacion4Controller::_on_tocador_completado);
    ClassDB::bind_method(D_METHOD("_on_tocador_fallado"), &Habitacion4Controller::_on_tocador_fallado);
    ClassDB::bind_method(D_METHOD("_on_tocador_cancelado"), &Habitacion4Controller::_on_tocador_cancelado);
    ClassDB::bind_method(D_METHOD("_on_visor_imagen_pulsada", "contexto", "doble_clic"),
                         &Habitacion4Controller::_on_visor_imagen_pulsada);
    ClassDB::bind_method(D_METHOD("_on_puzzle_vestido_completado", "movimientos"),
                         &Habitacion4Controller::_on_puzzle_vestido_completado);
    ClassDB::bind_method(D_METHOD("_on_puzzle_vestido_cancelado"),
                         &Habitacion4Controller::_on_puzzle_vestido_cancelado);
    ClassDB::bind_method(D_METHOD("_on_retrato_restaurado"),
                         &Habitacion4Controller::_on_retrato_restaurado);
    ClassDB::bind_method(D_METHOD("_on_retrato_cancelado"),
                         &Habitacion4Controller::_on_retrato_cancelado);
    ClassDB::bind_method(D_METHOD("_on_siguiente_habitacion_pressed"),
                         &Habitacion4Controller::_on_siguiente_habitacion_pressed);
}

#undef BIND_H4_PATH

Node2D* Habitacion4Controller::resolver_jugador() const {
    if (this->player_path.is_empty()) return nullptr;
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

GameBridge* Habitacion4Controller::resolver_bridge() const {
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

HUDController* Habitacion4Controller::resolver_hud() const {
    if (this->hud_controller_path.is_empty()) return nullptr;
    return Object::cast_to<HUDController>(get_node_or_null(this->hud_controller_path));
}

VisorPistasController* Habitacion4Controller::resolver_visor() const {
    if (this->visor_pistas_path.is_empty()) return nullptr;
    return Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path));
}

MinijuegoCandadoController* Habitacion4Controller::resolver_candado() const {
    if (this->minijuego_candado_path.is_empty()) return nullptr;
    return Object::cast_to<MinijuegoCandadoController>(get_node_or_null(this->minijuego_candado_path));
}

MinijuegoTocadorController* Habitacion4Controller::resolver_tocador() const {
    if (this->minijuego_tocador_path.is_empty()) return nullptr;
    return Object::cast_to<MinijuegoTocadorController>(get_node_or_null(this->minijuego_tocador_path));
}

MinijuegoPuzzleFotoController* Habitacion4Controller::resolver_puzzle_vestido() const {
    if (!this->puzzle_vestido_path.is_empty()) {
        if (MinijuegoPuzzleFotoController* p =
                Object::cast_to<MinijuegoPuzzleFotoController>(get_node_or_null(this->puzzle_vestido_path))) {
            return p;
        }
    }
    if (get_parent() != nullptr) {
        return Object::cast_to<MinijuegoPuzzleFotoController>(
            get_parent()->get_node_or_null(NodePath("HUDLayer/MinijuegoPuzzleVestido"))
        );
    }
    return nullptr;
}

MinijuegoRetratoController* Habitacion4Controller::resolver_minijuego_retrato() const {
    if (!this->minijuego_retrato_path.is_empty()) {
        if (MinijuegoRetratoController* r =
                Object::cast_to<MinijuegoRetratoController>(get_node_or_null(this->minijuego_retrato_path))) {
            return r;
        }
    }
    if (get_parent() != nullptr) {
        return Object::cast_to<MinijuegoRetratoController>(
            get_parent()->get_node_or_null(NodePath("HUDLayer/MinijuegoRetrato"))
        );
    }
    return nullptr;
}

String Habitacion4Controller::obtener_culpable_actual() const {
    if (GameBridge* bridge = resolver_bridge()) {
        return bridge->get_culprit_id().to_lower();
    }
    return String("damian");
}

Ref<Texture2D> Habitacion4Controller::cargar_textura_con_respaldo(const String& ruta_principal,
                                                                  const String& ruta_respaldo) const {
    // Usamos Designar::DynArray (cero arreglos crudos o std::vector) para
    // intentar la ruta principal y su respaldo por ResourceLoader y disco.
    Designar::DynArray<String> rutas;
    if (!ruta_principal.is_empty()) {
        rutas.append(ruta_principal);
    }
    if (!ruta_respaldo.is_empty()) {
        rutas.append(ruta_respaldo);
    }

    ResourceLoader* loader = ResourceLoader::get_singleton();
    ProjectSettings* ps = ProjectSettings::get_singleton();

    for (Designar::nat_t i = 0; i < rutas.size(); ++i) {
        const String& ruta = rutas[i];
        if (loader != nullptr && loader->exists(ruta)) {
            Ref<Texture2D> tex = loader->load(ruta);
            if (tex.is_valid()) return tex;
        }
        if (ps != nullptr) {
            Ref<Image> img = Image::load_from_file(ps->globalize_path(ruta));
            if (img.is_valid() && !img->is_empty()) {
                return ImageTexture::create_from_image(img);
            }
        }
    }
    return Ref<Texture2D>();
}

String Habitacion4Controller::resolver_ruta_amenazas() const {
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && loader->exists(String("res://assets/amenazas.png"))) {
        return String("res://assets/amenazas.png");
    }
    return String("res://assets/amenazas.png");
}

void Habitacion4Controller::configurar_fondo_habitacion4() {
    Sprite2D* bg = nullptr;
    if (!this->background_sprite_path.is_empty()) {
        bg = Object::cast_to<Sprite2D>(get_node_or_null(this->background_sprite_path));
    }
    if (bg == nullptr && get_parent() != nullptr) {
        bg = Object::cast_to<Sprite2D>(get_parent()->get_node_or_null(NodePath("Background")));
    }
    if (bg == nullptr) return;

    // Resolvemos habitacion4 con fallback de extensiones (.png/.jpeg/.jpg/.webp)
    // mediante GestorFondosHabitacion (AVLTree + DynArray + HashTable DeSiGNAR).
    CharString pref_utf8 = this->ruta_fondo_hab4.utf8();
    std::string pref_std(pref_utf8.get_data() != nullptr ? pref_utf8.get_data() : "");
    Designar::DynArray<std::string> candidatas =
        this->gestor_fondos_hab4.generarRutasCandidatas(4, pref_std);

    Ref<Texture2D> tex;
    std::string ruta_cargada = "";
    for (Designar::nat_t i = 0; i < candidatas.size(); ++i) {
        String ruta_gd = String::utf8(candidatas[i].c_str());
        tex = cargar_textura_con_respaldo(ruta_gd);
        if (tex.is_valid()) {
            ruta_cargada = candidatas[i];
            break;
        }
    }

    if (tex.is_valid()) {
        Vector2 tam = tex->get_size();
        RegistroFondoResuelto encuadre = this->gestor_fondos_hab4.calcularEncuadreYRegistrar(
            4, ruta_cargada, tam.x, tam.y, 1280.0f, 720.0f
        );
        bg->set_texture(tex);
        bg->set_centered(true);
        bg->set_position(Vector2(encuadre.anchoMundo * 0.5f, encuadre.altoMundo * 0.5f));
        bg->set_scale(Vector2(encuadre.escalaX, encuadre.escalaY));
    }
}

void Habitacion4Controller::generar_colisiones_muebles_desde_designar() {
    StaticBody2D* cuerpo_muros = nullptr;
    if (!this->walls_body_path.is_empty()) {
        cuerpo_muros = Object::cast_to<StaticBody2D>(get_node_or_null(this->walls_body_path));
    }
    if (cuerpo_muros == nullptr && get_parent() != nullptr) {
        cuerpo_muros = Object::cast_to<StaticBody2D>(get_parent()->get_node_or_null(NodePath("Walls")));
    }
    if (cuerpo_muros == nullptr) {
        cuerpo_muros = memnew(StaticBody2D);
        cuerpo_muros->set_name("WallsDeSiGNAR");
        add_child(cuerpo_muros);
    } else {
        for (int i = cuerpo_muros->get_child_count() - 1; i >= 0; --i) {
            Node* hijo = cuerpo_muros->get_child(i);
            cuerpo_muros->remove_child(hijo);
            hijo->queue_free();
        }
    }

    cuerpo_muros->set_position(Vector2(0.0f, 0.0f));
    cuerpo_muros->set_collision_layer(1);
    cuerpo_muros->set_collision_mask(1);

    const Designar::DynArray<ObstaculoHab4>& obstaculos = this->mapa_hab4.obtenerObstaculos();
    for (Designar::nat_t i = 0; i < obstaculos.size(); ++i) {
        const ObstaculoHab4& obs = obstaculos[i];
        CollisionShape2D* col = memnew(CollisionShape2D);
        col->set_name(String::utf8(obs.id.c_str()));
        col->set_position(Vector2(obs.centroX(), obs.centroY()));

        Ref<RectangleShape2D> rect;
        rect.instantiate();
        rect->set_size(Vector2(obs.ancho, obs.alto));
        col->set_shape(rect);
        cuerpo_muros->add_child(col);
    }
}

void Habitacion4Controller::configurar_objetos_por_culpable() {
    auto cargar_sprite = [&](const NodePath& path, const String& ruta_a, const String& ruta_b = String("")) {
        if (path.is_empty()) return;
        if (Sprite2D* sp = Object::cast_to<Sprite2D>(get_node_or_null(path))) {
            Ref<Texture2D> tex = cargar_textura_con_respaldo(ruta_a, ruta_b);
            if (tex.is_valid()) {
                sp->set_texture(tex);
            }
        }
    };

    cargar_sprite(this->diario_kael_node_path, String("res://assets/diario_kael.png"));
    cargar_sprite(this->cofre_llave_node_path, String("res://assets/cofre_llave.png"));
    cargar_sprite(this->cofre_node_path, String("res://assets/cofre.png"));
    // En habitacion4 se oculta `vestido_doblado.png`; al hacer doble clic en su modal se arma `vestido.png`
    cargar_sprite(this->vestido_node_path, String("res://assets/vestido_doblado.png"), String("res://assets/vestido.png"));
    cargar_sprite(this->cinta_node_path, String("res://assets/cinta.png"));
    cargar_sprite(this->amenazas_node_path, String("res://assets/amenazas.png"));

    // Cuando Kael es el culpable, ocultamos mejor `diario_kael` y `cofre_llave`
    // en sombras discretas consultadas desde el AVLTree de MapaHabitacion4,
    // con escala y opacidad reducidas para que no queden demasiado a la vista.
    if (this->estado_hab4.getCulpableActivoId() == "kael") {
        if (!this->diario_kael_node_path.is_empty()) {
            if (Sprite2D* sp_dk = Object::cast_to<Sprite2D>(get_node_or_null(this->diario_kael_node_path))) {
                if (const ZonaInteresHab4* z_dk = this->mapa_hab4.buscarZonaInteres("pista_kael_diario")) {
                    sp_dk->set_global_position(Vector2(z_dk->x, z_dk->y));
                }
                sp_dk->set_scale(Vector2(0.022f, 0.022f));
                sp_dk->set_modulate(Color(0.54f, 0.50f, 0.46f, 0.58f));
            }
        }
        if (!this->cofre_llave_node_path.is_empty()) {
            if (Sprite2D* sp_cl = Object::cast_to<Sprite2D>(get_node_or_null(this->cofre_llave_node_path))) {
                if (const ZonaInteresHab4* z_cl = this->mapa_hab4.buscarZonaInteres("pista_kael_cofre_llave")) {
                    sp_cl->set_global_position(Vector2(z_cl->x, z_cl->y));
                }
                sp_cl->set_scale(Vector2(0.022f, 0.022f));
                sp_cl->set_modulate(Color(0.54f, 0.50f, 0.46f, 0.58f));
            }
        }
    }

    // Unicamente cuando Alice es la culpable, ocultamos mejor `amenazas`
    // en la esquina discreta entre la cama y el escritorio y colocamos oculto
    // `retrato` en la pared trasera transitable (consultados en Designar::AVLTree).
    if (this->estado_hab4.getCulpableActivoId() == "alice") {
        if (!this->amenazas_node_path.is_empty()) {
            if (Sprite2D* sp_am = Object::cast_to<Sprite2D>(get_node_or_null(this->amenazas_node_path))) {
                if (const ZonaInteresHab4* z_am = this->mapa_hab4.buscarZonaInteres("pista_alice_amenazas")) {
                    sp_am->set_global_position(Vector2(z_am->x, z_am->y));
                }
                sp_am->set_scale(Vector2(0.022f, 0.022f));
                sp_am->set_modulate(Color(0.56f, 0.50f, 0.44f, 0.62f));
            }
        }

        Sprite2D* sp_ret = nullptr;
        if (!this->retrato_node_path.is_empty()) {
            sp_ret = Object::cast_to<Sprite2D>(get_node_or_null(this->retrato_node_path));
        }
        if (sp_ret == nullptr && get_parent() != nullptr) {
            sp_ret = Object::cast_to<Sprite2D>(get_parent()->get_node_or_null(NodePath("RetratoOculto")));
            if (sp_ret == nullptr) {
                sp_ret = memnew(Sprite2D);
                sp_ret->set_name("RetratoOculto");
                get_parent()->add_child(sp_ret);
            }
            this->retrato_node_path = NodePath("../RetratoOculto");
        }
        if (sp_ret != nullptr) {
            Ref<Texture2D> tex_ret = cargar_textura_con_respaldo(String("res://assets/retrato.png"));
            if (tex_ret.is_valid()) {
                sp_ret->set_texture(tex_ret);
            }
            if (const ZonaInteresHab4* z_ret = this->mapa_hab4.buscarZonaInteres("pista_alice_retrato")) {
                sp_ret->set_global_position(Vector2(z_ret->x, z_ret->y));
            } else {
                sp_ret->set_global_position(Vector2(335.0f, 448.0f));
            }
            sp_ret->set_scale(Vector2(0.028f, 0.028f));
            sp_ret->set_modulate(Color(0.62f, 0.56f, 0.52f, 0.68f));
        }
    }
}

void Habitacion4Controller::actualizar_visibilidad_objetos() const {
    auto set_vis = [&](const NodePath& path, bool vis) {
        if (path.is_empty()) return;
        if (CanvasItem* item = Object::cast_to<CanvasItem>(get_node_or_null(path))) {
            item->set_visible(vis);
        }
    };

    std::string culp = this->estado_hab4.getCulpableActivoId();
    bool es_kael = (culp == "kael");
    bool es_damian = (culp == "damian");
    bool es_alice = (culp == "alice");

    // Kael: diario_kael, cofre_llave (cerca de diario_kael) y cofre (hasta obtener joya_kael)
    set_vis(this->diario_kael_node_path, es_kael && !this->estado_hab4.estaPistaCompletada("diario_kael"));
    set_vis(this->cofre_llave_node_path, es_kael && !this->estado_hab4.estaPistaCompletada("cofre_llave"));
    set_vis(this->cofre_node_path, es_kael && !this->estado_hab4.estaPistaCompletada("joya_kael"));

    // Damian: vestido y cinta (el tocador/cama activa el minijuego directamente)
    set_vis(this->vestido_node_path, es_damian && !this->estado_hab4.estaPistaCompletada("vestido"));
    set_vis(this->cinta_node_path, es_damian && !this->estado_hab4.estaPistaCompletada("cinta"));

    // Alice: amenazas y retrato oculto en pared (solo Alice)
    set_vis(this->amenazas_node_path, es_alice && !this->estado_hab4.estaPistaCompletada("amenazas"));
    set_vis(this->retrato_node_path, es_alice && !this->estado_hab4.estaPistaCompletada("retrato"));
}

BaseButton* Habitacion4Controller::resolver_boton_siguiente() const {
    if (this->boton_siguiente_cache != nullptr) {
        return this->boton_siguiente_cache;
    }
    if (this->siguiente_habitacion_button_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path));
}

void Habitacion4Controller::actualizar_visibilidad_siguiente_habitacion() {
    BaseButton* btn = resolver_boton_siguiente();
    if (btn == nullptr) return;
    bool completa = this->estado_hab4.estaHabitacion4Completa();
    this->estilizador_boton_siguiente.actualizar_visibilidad(btn, completa);
}

void Habitacion4Controller::mostrar_mensaje_feedback(const String& mensaje) const {
    if (this->feedback_label_path.is_empty()) return;
    if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->feedback_label_path))) {
        lbl->set_text(mensaje);
    }
}

void Habitacion4Controller::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    configurar_fondo_habitacion4();

    // Inicializamos el estado de habitacion4 exclusivamente para el culpable activo (DeSiGNAR DLList)
    String culp_gd = obtener_culpable_actual();
    CharString culp_utf8 = culp_gd.utf8();
    std::string culp_std(culp_utf8.get_data() ? culp_utf8.get_data() : "damian");
    this->estado_hab4.inicializarParaCulpable(culp_std);

    // Aplicamos ajuste de colision de cama/mesa (solo para Alice) antes de generar StaticBody2D
    this->mapa_hab4.aplicarAjusteCulpable(culp_std);
    generar_colisiones_muebles_desde_designar();

    // Spawn de Elara desde el AVLTree de MapaHabitacion4 + incremento de escala del +2% (* 1.02f)
    static constexpr float FACTOR_ESCALA_HAB4 = 1.02f;
    if (Node2D* jugador = resolver_jugador()) {
        if (const ZonaInteresHab4* spawn = this->mapa_hab4.buscarZonaInteres("spawn_jugador")) {
            jugador->set_global_position(Vector2(spawn->x, spawn->y));
        }
        // Aplicamos +2% en X e Y al sprite de Elara manteniendo sus colisiones ajustadas a los muebles
        if (Sprite2D* sp_jugador = Object::cast_to<Sprite2D>(jugador->get_node_or_null(NodePath("Sprite2D")))) {
            sp_jugador->set_scale(sp_jugador->get_scale() * FACTOR_ESCALA_HAB4);
        } else {
            jugador->set_scale(jugador->get_scale() * FACTOR_ESCALA_HAB4);
        }
    }

    // Incremento de escala del +2% (* 1.02f) en X e Y para la pista `vestido`
    if (!this->vestido_node_path.is_empty()) {
        if (Node2D* nodo_vestido = Object::cast_to<Node2D>(get_node_or_null(this->vestido_node_path))) {
            nodo_vestido->set_scale(nodo_vestido->get_scale() * FACTOR_ESCALA_HAB4);
        }
    }

    // Oscurecimiento leve + aro de luz alrededor del jugador (como en biblioteca / habitacion2)
    if (!this->halo_atmosfera_path.is_empty()) {
        if (HaloAtmosferaController* halo =
                Object::cast_to<HaloAtmosferaController>(get_node_or_null(this->halo_atmosfera_path))) {
            halo->activar_linterna_led(false);
            halo->activar_halo_mounstruo(false);
        }
    }

    // Conectar señales de HUD ("Usar llave"), Candado, Tocador y Siguiente habitacion
    if (HUDController* hud = resolver_hud()) {
        hud->connect("llave_usada", Callable(this, "_on_llave_usada"));
    }
    if (MinijuegoCandadoController* candado = resolver_candado()) {
        candado->connect("candado_resuelto", Callable(this, "_on_candado_resuelto"));
        candado->connect("candado_cancelado", Callable(this, "_on_candado_cancelado"));
    }
    if (MinijuegoTocadorController* tocador = resolver_tocador()) {
        tocador->connect("tocador_completado", Callable(this, "_on_tocador_completado"));
        tocador->connect("tocador_fallado", Callable(this, "_on_tocador_fallado"));
        tocador->connect("tocador_cancelado", Callable(this, "_on_tocador_cancelado"));
    }
    if (VisorPistasController* visor = resolver_visor()) {
        visor->connect("modal_imagen_pulsada", Callable(this, "_on_visor_imagen_pulsada"));
    }
    if (MinijuegoPuzzleFotoController* puzzle_vestido = resolver_puzzle_vestido()) {
        puzzle_vestido->connect("puzzle_foto_completado", Callable(this, "_on_puzzle_vestido_completado"));
        puzzle_vestido->connect("puzzle_foto_cancelado", Callable(this, "_on_puzzle_vestido_cancelado"));
    }
    MinijuegoRetratoController* mj_retrato = resolver_minijuego_retrato();
    if (mj_retrato == nullptr && get_parent() != nullptr) {
        if (Node* hud_layer = get_parent()->get_node_or_null(NodePath("HUDLayer"))) {
            mj_retrato = memnew(MinijuegoRetratoController);
            mj_retrato->set_name("MinijuegoRetrato");
            hud_layer->add_child(mj_retrato);
            this->minijuego_retrato_path = NodePath("../HUDLayer/MinijuegoRetrato");
        }
    }
    if (mj_retrato != nullptr) {
        mj_retrato->connect("retrato_restaurado", Callable(this, "_on_retrato_restaurado"));
        mj_retrato->connect("retrato_cancelado", Callable(this, "_on_retrato_cancelado"));
    }
    if (!this->siguiente_habitacion_button_path.is_empty()) {
        if (BaseButton* btn = Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path))) {
            this->boton_siguiente_cache = btn;
            // Reubica/ancla el boton unicamente en la esquina inferior derecha con alto contraste
            this->estilizador_boton_siguiente.configurar_en_esquina_inferior_derecha(btn, resolver_hud());
            btn->connect("pressed", Callable(this, "_on_siguiente_habitacion_pressed"));
        }
    }

    if (GameBridge* bridge = resolver_bridge()) {
        bridge->set_current_room_id(4);
        // Descartamos cualquier alerta residual heredada (como la de linterna) al entrar a habitacion4
        while (bridge->has_pending_alerts()) {
            bridge->pop_next_alert();
        }
        UtilityFunctions::print("[Habitacion4] Sala inicializada con culpable sorpresa.");
    }

    configurar_objetos_por_culpable();
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    mostrar_mensaje_feedback(
        String("Habitacion 4 - Dormitorio de Eleanor. Explora cada rincon rodeando los muebles.")
    );
}

void Habitacion4Controller::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    if (this->cooldown_reabrir > 0.0) {
        this->cooldown_reabrir = this->cooldown_reabrir - delta;
        if (this->cooldown_reabrir < 0.0) this->cooldown_reabrir = 0.0;
    }

    this->estilizador_boton_siguiente.actualizar_pulso(resolver_boton_siguiente(), delta);

    VisorPistasController* visor = resolver_visor();
    MinijuegoCandadoController* candado = resolver_candado();
    MinijuegoTocadorController* tocador = resolver_tocador();
    MinijuegoPuzzleFotoController* puzzle_vestido = resolver_puzzle_vestido();
    MinijuegoRetratoController* mj_retrato = resolver_minijuego_retrato();

    if ((visor != nullptr && visor->esta_modal_abierto()) ||
        (candado != nullptr && candado->esta_activo()) ||
        (tocador != nullptr && tocador->esta_activo()) ||
        (puzzle_vestido != nullptr && puzzle_vestido->esta_activo()) ||
        (mj_retrato != nullptr && mj_retrato->esta_activo())) {
        return;
    }

    Node2D* jugador = resolver_jugador();
    if (jugador == nullptr) return;

    Vector2 pos_j = jugador->get_global_position();
    std::string culp = this->estado_hab4.getCulpableActivoId();

    // ========================================================================
    // A. FLUJO DE KAEL: diario_kael, cofre_llave y cofre (+ llave -> candado)
    // ========================================================================
    if (culp == "kael") {
        // 1. `diario_kael` -> modal en grande + Pistas (AVLTree)
        if (!this->estado_hab4.estaPistaCompletada("diario_kael") && !this->diario_kael_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->diario_kael_node_path))) {
                if (pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_pista) {
                    this->estado_hab4.registrarPistaCompletada("diario_kael");
                    actualizar_visibilidad_objetos();
                    actualizar_visibilidad_siguiente_habitacion();
                    if (visor != nullptr) {
                        // Nombre limpio "diario" en el AVLTree, vinculado a `diario_kael.png`
                        visor->agregar_pista_visual(
                            String("diario"),
                            String("res://assets/diario_kael.png"),
                            String("Diario oculto encontrado en la Habitacion 4.")
                        );
                        visor->mostrar_modal_imagen(
                            String("res://assets/diario_kael.png"),
                            String("Pista encontrada: diario"),
                            String("guardada en pistas...")
                        );
                    }
                    mostrar_mensaje_feedback(String("Pista encontrada: diario (guardada en Pistas)."));
                    return;
                }
            }
        }

        // 2. `cofre_llave` -> imagen en grande + guardado en Pistas (AVLTree) como `cofre_llave`
        if (!this->estado_hab4.estaPistaCompletada("cofre_llave") && !this->cofre_llave_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->cofre_llave_node_path))) {
                if (pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_pista) {
                    this->estado_hab4.registrarPistaCompletada("cofre_llave");
                    actualizar_visibilidad_objetos();
                    actualizar_visibilidad_siguiente_habitacion();
                    if (visor != nullptr) {
                        visor->agregar_pista_visual(
                            String("cofre_llave"),
                            String("res://assets/cofre_llave.png"),
                            String("Indicio sobre el cofre cerrado con llave en la Habitacion 4.")
                        );
                        visor->mostrar_modal_imagen(
                            String("res://assets/cofre_llave.png"),
                            String("Pista encontrada: cofre_llave"),
                            String("guardada en pistas...")
                        );
                    }
                    mostrar_mensaje_feedback(String("Pista encontrada: cofre_llave (guardada en pistas...)."));
                    return;
                }
            }
        }

        // 3. `cofre` -> se abre en grande y pide usar la `llave` desde Inventario
        if (!this->estado_hab4.estaPistaCompletada("joya_kael") && !this->cofre_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->cofre_node_path))) {
                bool cerca_cofre = pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_cofre;
                this->estado_hab4.marcarHito("en_rango_cofre", cerca_cofre);

                if (cerca_cofre && !this->estaba_en_cofre && this->cooldown_reabrir <= 0.0) {
                    this->estaba_en_cofre = true;
                    this->estado_hab4.marcarHito("cofre_inspeccionado", true);
                    if (visor != nullptr) {
                        visor->mostrar_modal_imagen(
                            String("res://assets/cofre.png"),
                            String("Cofre cerrado con candado"),
                            String("Necesitas utilizar la llave encontrada en la Habitacion 3. Abre tu Inventario y pulsa 'Usar llave'.")
                        );
                    }
                    mostrar_mensaje_feedback(String("Abre el Inventario y pulsa 'Usar llave' para abrir el candado del cofre."));
                    return;
                }
                this->estaba_en_cofre = cerca_cofre;
            }
        }
        return;
    }

    // ========================================================================
    // B. FLUJO DE DAMIAN: vestido_doblado -> puzzle vestido, cinta y tocador
    // ========================================================================
    if (culp == "damian") {
        // 1. `vestido_doblado` -> al pasar encima se abre en grande;
        //    al hacer doble clic abre el puzzle de piezas de `vestido.png`.
        if (!this->estado_hab4.estaPistaCompletada("vestido") && !this->vestido_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->vestido_node_path))) {
                bool cerca_vestido = pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_pista;
                if (cerca_vestido && !this->estaba_en_vestido && this->cooldown_reabrir <= 0.0) {
                    this->estaba_en_vestido = true;
                    if (visor != nullptr) {
                        visor->mostrar_modal_imagen_con_contexto(
                            String("res://assets/vestido_doblado.png"),
                            String("Vestido doblado"),
                            String("Haz doble clic sobre la imagen para armar el rompecabezas del vestido."),
                            String("vestido_doblado_hab4")
                        );
                    }
                    mostrar_mensaje_feedback(
                        String("Encontraste un vestido doblado. Haz doble clic en la imagen para armarlo.")
                    );
                    return;
                }
                this->estaba_en_vestido = cerca_vestido;
            }
        }

        // 2. `cinta` -> en grande + Pistas (AVLTree)
        if (!this->estado_hab4.estaPistaCompletada("cinta") && !this->cinta_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->cinta_node_path))) {
                if (pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_pista) {
                    this->estado_hab4.registrarPistaCompletada("cinta");
                    actualizar_visibilidad_objetos();
                    actualizar_visibilidad_siguiente_habitacion();
                    if (visor != nullptr) {
                        visor->agregar_pista_visual(
                            String("cinta de cabello"),
                            String("res://assets/cinta.png"),
                            String("Cinta de cabello encontrada oculta en la Habitacion 4.")
                        );
                        visor->mostrar_modal_imagen(
                            String("res://assets/cinta.png"),
                            String("Pista encontrada: cinta de cabello"),
                            String("guardada en pistas...")
                        );
                    }
                    mostrar_mensaje_feedback(String("Pista encontrada: cinta de cabello (guardada en Pistas)."));
                    return;
                }
            }
        }

        // 3. Zona del tocador UNICAMENTE (NO desde la cama):
        //    Al pasar cerca del tocador, muestra primero la imagen clicable de `tocador`
        //    y al hacer clic entra al minijuego del espejo con arana, pintalabios, calabera y perfum.
        if (!this->estado_hab4.estaPistaCompletada("diario_damian") && !this->zona_tocador_node_path.is_empty()) {
            if (Node2D* zt = Object::cast_to<Node2D>(get_node_or_null(this->zona_tocador_node_path))) {
                bool cerca_tocador = pos_j.distance_to(zt->get_global_position()) <= this->radio_proximidad_tocador;

                if (cerca_tocador && !this->estaba_en_tocador_cama && this->cooldown_reabrir <= 0.0) {
                    this->estaba_en_tocador_cama = true;
                    if (tocador != nullptr) {
                        tocador->abrir_vista_previa_tocador();
                    }
                    mostrar_mensaje_feedback(
                        String("Has encontrado el tocador. Haz clic sobre su imagen para iniciar el minijuego del espejo.")
                    );
                    return;
                }
                this->estaba_en_tocador_cama = cerca_tocador;
            }
        }
        return;
    }

    // ========================================================================
    // C. FLUJO DE ALICE: `amenazas` + `retrato` oculto en pared (minijuego)
    // ========================================================================
    if (culp == "alice") {
        // 1. `amenazas` -> en grande + Pistas (AVLTree)
        if (!this->estado_hab4.estaPistaCompletada("amenazas") && !this->amenazas_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->amenazas_node_path))) {
                if (pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_pista) {
                    this->estado_hab4.registrarPistaCompletada("amenazas");
                    actualizar_visibilidad_objetos();
                    actualizar_visibilidad_siguiente_habitacion();
                    String ruta_am = resolver_ruta_amenazas();
                    if (visor != nullptr) {
                        visor->agregar_pista_visual(
                            String("amenazas"),
                            ruta_am,
                            String("Notas de amenazas halladas ocultas en la Habitacion 4.")
                        );
                        visor->mostrar_modal_imagen(
                            ruta_am,
                            String("Pista encontrada: amenazas"),
                            String("guardada en pistas...")
                        );
                    }
                    if (this->estado_hab4.estaHabitacion4Completa()) {
                        mostrar_mensaje_feedback(String("Pista encontrada: amenazas. Habitacion 4 completada."));
                    } else {
                        mostrar_mensaje_feedback(String("Pista encontrada: amenazas. Busca el retrato oculto en las paredes."));
                    }
                    return;
                }
            }
        }

        // 2. `retrato` oculto en pared -> abre minijuego de restauracion con controles deslizantes
        if (!this->estado_hab4.estaPistaCompletada("retrato") && !this->retrato_node_path.is_empty()) {
            if (Node2D* n = Object::cast_to<Node2D>(get_node_or_null(this->retrato_node_path))) {
                bool cerca_retrato = pos_j.distance_to(n->get_global_position()) <= this->radio_proximidad_pista;
                if (cerca_retrato && !this->estaba_en_retrato && this->cooldown_reabrir <= 0.0) {
                    this->estaba_en_retrato = true;
                    if (mj_retrato != nullptr) {
                        mj_retrato->iniciar_restauracion();
                    }
                    mostrar_mensaje_feedback(
                        String("Encontraste un retrato danado en la pared. Ajusta los controles para restaurarlo.")
                    );
                    return;
                }
                this->estaba_en_retrato = cerca_retrato;
            }
        }
    }
}

// ============================================================================
// Callbacks de señales: Usar llave, Candado, Tocador y Siguiente habitacion
// ============================================================================
void Habitacion4Controller::_on_llave_usada() {
    if (this->estado_hab4.getCulpableActivoId() != "kael" ||
        this->estado_hab4.estaPistaCompletada("joya_kael")) {
        return;
    }

    // Verificamos en tiempo real si el jugador esta encima/cerca del cofre
    bool encima_cofre_ahora = false;
    Node2D* jugador = resolver_jugador();
    if (jugador != nullptr && !this->cofre_node_path.is_empty()) {
        if (Node2D* nodo_cofre = Object::cast_to<Node2D>(get_node_or_null(this->cofre_node_path))) {
            float dist = jugador->get_global_position().distance_to(nodo_cofre->get_global_position());
            encima_cofre_ahora = (dist <= (this->radio_proximidad_cofre + 32.0f));
        }
    }

    bool permitido = encima_cofre_ahora ||
                     this->estado_hab4.consultarHito("en_rango_cofre") ||
                     this->estado_hab4.consultarHito("cofre_inspeccionado");
    if (!permitido) {
        mostrar_mensaje_feedback(String("Colocate encima del cofre oculto antes de pulsar 'usar llave'."));
        return;
    }

    if (MinijuegoCandadoController* candado = resolver_candado()) {
        candado->iniciar_candado();
        mostrar_mensaje_feedback(String("Gira las 3 ruedas del candado hasta alinear las 3 LLAVES."));
    }
}

void Habitacion4Controller::_on_candado_resuelto(int /*giros*/) {
    this->estado_hab4.registrarPistaCompletada("joya_kael");
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    if (VisorPistasController* visor = resolver_visor()) {
        // Nombre limpio "joya" en el AVLTree, vinculado a `joya_kael.png`
        visor->agregar_pista_visual(
            String("joya"),
            String("res://assets/joya_kael.png"),
            String("Joya hallada dentro del cofre tras alinear las tres llaves del candado.")
        );
        visor->mostrar_modal_imagen(
            String("res://assets/joya_kael.png"),
            String("Pista encontrada: joya"),
            String("Candado abierto. Has hallado una joya. guardada en pistas...")
        );
    }

    if (this->estado_hab4.estaHabitacion4Completa()) {
        mostrar_mensaje_feedback(String("¡Has obtenido la joya! Habitacion 4 completa: pulsa Siguiente habitacion."));
    } else {
        mostrar_mensaje_feedback(String("¡Has obtenido la joya! Busca las pistas restantes de la Habitacion 4."));
    }
}

void Habitacion4Controller::_on_candado_cancelado() {
    this->estaba_en_cofre = true;
    this->cooldown_reabrir = 0.6;
    mostrar_mensaje_feedback(String("Cerraste el candado. Pulsa 'Usar llave' en Inventario para intentarlo de nuevo."));
}

void Habitacion4Controller::_on_tocador_completado() {
    this->estado_hab4.registrarPistaCompletada("diario_damian");
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    if (VisorPistasController* visor = resolver_visor()) {
        // Nombre limpio "diario" en el AVLTree, vinculado a `diario_damian.png`
        visor->agregar_pista_visual(
            String("diario"),
            String("res://assets/diario_damian.png"),
            String("Diario descubierto tras replicar la secuencia exacta del espejo del tocador.")
        );
        visor->mostrar_modal_imagen(
            String("res://assets/diario_damian.png"),
            String("Pista encontrada: diario"),
            String("Secuencia correcta. Has encontrado un diario. guardada en pistas...")
        );
    }

    if (this->estado_hab4.estaHabitacion4Completa()) {
        mostrar_mensaje_feedback(String("¡Secuencia correcta! diario guardado en Pistas. Pulsa Siguiente habitacion."));
    } else {
        mostrar_mensaje_feedback(String("¡Secuencia correcta! diario guardado en Pistas. Busca las pistas restantes."));
    }
}

void Habitacion4Controller::_on_tocador_fallado() {
    this->estaba_en_tocador_cama = true;
    this->cooldown_reabrir = 0.8;
    mostrar_mensaje_feedback(
        String("Fallaste el orden o la cantidad en el espejo. Vuelve a pasar cerca del tocador para reintentar.")
    );
}

void Habitacion4Controller::_on_tocador_cancelado() {
    this->estaba_en_tocador_cama = true;
    this->cooldown_reabrir = 0.6;
    mostrar_mensaje_feedback(String("Saliste del tocador. Vuelve a acercarte al tocador cuando quieras."));
}

void Habitacion4Controller::_on_visor_imagen_pulsada(const String& contexto, bool doble_clic) {
    // Doble clic sobre la imagen ampliada de `vestido_doblado` -> abre el rompecabezas de `vestido.png`
    // respaldado por PuzzlePiezasFoto (Designar::DynArray).
    if (!doble_clic || contexto != String("vestido_doblado_hab4")) {
        return;
    }
    if (this->estado_hab4.estaPistaCompletada("vestido")) {
        return;
    }

    if (VisorPistasController* visor = resolver_visor()) {
        visor->ocultar_modal();
    }

    if (MinijuegoPuzzleFotoController* puzzle = resolver_puzzle_vestido()) {
        puzzle->iniciar_puzzle_con_imagen(
            String("res://assets/vestido.png"),
            String("Arma el vestido intercambiando las piezas")
        );
        mostrar_mensaje_feedback(String("Arma el rompecabezas del vestido colocando todas las piezas en su lugar."));
    }
}

void Habitacion4Controller::_on_puzzle_vestido_completado(int /*movimientos*/) {
    // Registramos la pista en EstadoHabitacion4 (DeSiGNAR DLList + AVLTree)
    this->estado_hab4.registrarPistaCompletada("vestido");
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    const String mensaje_exacto("encontraste la pista: vestido de novia");
    if (VisorPistasController* visor = resolver_visor()) {
        // Guardamos en Pistas (Designar::AVLTree) con el nombre exacto "vestido de novia"
        visor->agregar_pista_visual(
            String("vestido de novia"),
            String("res://assets/vestido.png"),
            mensaje_exacto
        );
        // Mostramos `vestido.png` en grande con el mensaje exacto requerido
        visor->mostrar_modal_imagen(
            String("res://assets/vestido.png"),
            String("vestido de novia"),
            mensaje_exacto
        );
    }

    mostrar_mensaje_feedback(mensaje_exacto);
}

void Habitacion4Controller::_on_puzzle_vestido_cancelado() {
    this->estaba_en_vestido = true;
    this->cooldown_reabrir = 0.6;
    mostrar_mensaje_feedback(String("Saliste del rompecabezas. Acercate al vestido doblado para intentarlo de nuevo."));
}

void Habitacion4Controller::_on_retrato_restaurado() {
    this->estado_hab4.registrarPistaCompletada("retrato");
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    if (VisorPistasController* visor = resolver_visor()) {
        visor->agregar_pista_visual(
            String("retrato"),
            String("res://assets/retrato.png"),
            String("Retrato oculto en la pared de la Habitacion 4, restaurado con enfoque, color y sintonia.")
        );
        visor->mostrar_modal_imagen(
            String("res://assets/retrato.png"),
            String("Pista encontrada: retrato"),
            String("guardada en pistas...")
        );
    }

    if (this->estado_hab4.estaHabitacion4Completa()) {
        mostrar_mensaje_feedback(String("Retrato restaurado y guardado en pistas. Habitacion 4 completada."));
    } else {
        mostrar_mensaje_feedback(String("Retrato restaurado y guardado en pistas. Busca las pistas restantes."));
    }
}

void Habitacion4Controller::_on_retrato_cancelado() {
    this->estaba_en_retrato = true;
    this->cooldown_reabrir = 0.6;
    mostrar_mensaje_feedback(String("Saliste de la restauracion del retrato. Acercate a la pared para reintentar."));
}

void Habitacion4Controller::_on_siguiente_habitacion_pressed() {
    if (!this->estado_hab4.estaHabitacion4Completa()) {
        return;
    }
    if (GameBridge* bridge = resolver_bridge()) {
        bridge->mark_room_resolved(4);
        bridge->set_current_room_id(5);
        bridge->save_progress();
    }
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->ruta_siguiente_escena.is_empty()) {
        tree->change_scene_to_file(this->ruta_siguiente_escena);
    }
}

// ---- Getters / Setters ----
void Habitacion4Controller::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath Habitacion4Controller::get_player_path() const { return this->player_path; }

void Habitacion4Controller::set_walls_body_path(const NodePath& path) { this->walls_body_path = path; }
NodePath Habitacion4Controller::get_walls_body_path() const { return this->walls_body_path; }

void Habitacion4Controller::set_background_sprite_path(const NodePath& path) { this->background_sprite_path = path; }
NodePath Habitacion4Controller::get_background_sprite_path() const { return this->background_sprite_path; }

void Habitacion4Controller::set_halo_atmosfera_path(const NodePath& path) { this->halo_atmosfera_path = path; }
NodePath Habitacion4Controller::get_halo_atmosfera_path() const { return this->halo_atmosfera_path; }

void Habitacion4Controller::set_hud_controller_path(const NodePath& path) { this->hud_controller_path = path; }
NodePath Habitacion4Controller::get_hud_controller_path() const { return this->hud_controller_path; }

void Habitacion4Controller::set_visor_pistas_path(const NodePath& path) { this->visor_pistas_path = path; }
NodePath Habitacion4Controller::get_visor_pistas_path() const { return this->visor_pistas_path; }

void Habitacion4Controller::set_minijuego_candado_path(const NodePath& path) { this->minijuego_candado_path = path; }
NodePath Habitacion4Controller::get_minijuego_candado_path() const { return this->minijuego_candado_path; }

void Habitacion4Controller::set_minijuego_tocador_path(const NodePath& path) { this->minijuego_tocador_path = path; }
NodePath Habitacion4Controller::get_minijuego_tocador_path() const { return this->minijuego_tocador_path; }

void Habitacion4Controller::set_puzzle_vestido_path(const NodePath& path) { this->puzzle_vestido_path = path; }
NodePath Habitacion4Controller::get_puzzle_vestido_path() const { return this->puzzle_vestido_path; }

void Habitacion4Controller::set_minijuego_retrato_path(const NodePath& path) { this->minijuego_retrato_path = path; }
NodePath Habitacion4Controller::get_minijuego_retrato_path() const { return this->minijuego_retrato_path; }

void Habitacion4Controller::set_feedback_label_path(const NodePath& path) { this->feedback_label_path = path; }
NodePath Habitacion4Controller::get_feedback_label_path() const { return this->feedback_label_path; }

void Habitacion4Controller::set_game_bridge_path(const NodePath& path) { this->game_bridge_path = path; }
NodePath Habitacion4Controller::get_game_bridge_path() const { return this->game_bridge_path; }

void Habitacion4Controller::set_siguiente_habitacion_button_path(const NodePath& path) {
    this->siguiente_habitacion_button_path = path;
}
NodePath Habitacion4Controller::get_siguiente_habitacion_button_path() const {
    return this->siguiente_habitacion_button_path;
}

void Habitacion4Controller::set_diario_kael_node_path(const NodePath& path) { this->diario_kael_node_path = path; }
NodePath Habitacion4Controller::get_diario_kael_node_path() const { return this->diario_kael_node_path; }

void Habitacion4Controller::set_cofre_llave_node_path(const NodePath& path) { this->cofre_llave_node_path = path; }
NodePath Habitacion4Controller::get_cofre_llave_node_path() const { return this->cofre_llave_node_path; }

void Habitacion4Controller::set_cofre_node_path(const NodePath& path) { this->cofre_node_path = path; }
NodePath Habitacion4Controller::get_cofre_node_path() const { return this->cofre_node_path; }

void Habitacion4Controller::set_vestido_node_path(const NodePath& path) { this->vestido_node_path = path; }
NodePath Habitacion4Controller::get_vestido_node_path() const { return this->vestido_node_path; }

void Habitacion4Controller::set_cinta_node_path(const NodePath& path) { this->cinta_node_path = path; }
NodePath Habitacion4Controller::get_cinta_node_path() const { return this->cinta_node_path; }

void Habitacion4Controller::set_amenazas_node_path(const NodePath& path) { this->amenazas_node_path = path; }
NodePath Habitacion4Controller::get_amenazas_node_path() const { return this->amenazas_node_path; }

void Habitacion4Controller::set_retrato_node_path(const NodePath& path) { this->retrato_node_path = path; }
NodePath Habitacion4Controller::get_retrato_node_path() const { return this->retrato_node_path; }

void Habitacion4Controller::set_zona_tocador_node_path(const NodePath& path) { this->zona_tocador_node_path = path; }
NodePath Habitacion4Controller::get_zona_tocador_node_path() const { return this->zona_tocador_node_path; }

void Habitacion4Controller::set_zona_cama_node_path(const NodePath& path) { this->zona_cama_node_path = path; }
NodePath Habitacion4Controller::get_zona_cama_node_path() const { return this->zona_cama_node_path; }

void Habitacion4Controller::set_ruta_fondo_hab4(const String& ruta) { this->ruta_fondo_hab4 = ruta; }
String Habitacion4Controller::get_ruta_fondo_hab4() const { return this->ruta_fondo_hab4; }

void Habitacion4Controller::set_ruta_siguiente_escena(const String& ruta) { this->ruta_siguiente_escena = ruta; }
String Habitacion4Controller::get_ruta_siguiente_escena() const { return this->ruta_siguiente_escena; }
