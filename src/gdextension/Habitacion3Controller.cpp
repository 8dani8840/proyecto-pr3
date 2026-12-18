#include "Habitacion3Controller.hpp"
#include "GameBridge.hpp"
#include "HUDController.hpp"
#include "HaloAtmosferaController.hpp"
#include "MinijuegoPuzzleFotoController.hpp"
#include "MinijuegoMemoryController.hpp"
#include "MounstruoPersecutorController.hpp"
#include "VisorPistasController.hpp"

#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/rectangle_shape2d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/static_body2d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
Habitacion3Controller::Habitacion3Controller() {
    this->player_path = NodePath();
    this->player_sprite_path = NodePath();
    this->mounstruo_path = NodePath();
    this->walls_body_path = NodePath();
    this->aviso_node_path = NodePath();
    this->pista_oculta_node_path = NodePath();
    this->reloj_node_path = NodePath();
    this->guante_node_path = NodePath();
    this->llave_node_path = NodePath();
    this->perfume_node_path = NodePath();
    this->huellas_node_path = NodePath();
    this->cinta_node_path = NodePath();
    this->halo_atmosfera_path = NodePath();
    this->hud_controller_path = NodePath();
    this->visor_pistas_path = NodePath();
    this->puzzle_instantanea_path = NodePath();
    this->minijuego_memory_path = NodePath();
    this->feedback_label_path = NodePath();
    this->game_bridge_path = NodePath();
    this->siguiente_habitacion_button_path = NodePath();
    this->contenedor_estrellas_path = NodePath();
    this->ruta_siguiente_escena = String("res://scenes/Habitacion4.tscn");

    this->radio_recoger_aviso = 52.0f;
    this->radio_recoger_pista = 56.0f;
    this->radio_atrapar_jugador = 40.0f;
    this->radio_lanzar_estrella = 260.0f;
    this->distancia_activar_mounstruo = 135.0f;
    this->velocidad_estrella = 460.0f;

    this->ruta_sprite_normal = String("res://assets/detective caminando.png");
    this->ruta_sprite_linterna = String("res://assets/detective_con_linterna.png");
    this->ruta_imagen_aviso = String("res://assets/aviso.png");
    this->ruta_imagen_oportunidad = String("res://assets/oportunidad.png");
    this->ruta_imagen_reloj = String("res://assets/reloj.png");
    this->ruta_imagen_instantanea = String("res://assets/instantanea.png");
    this->ruta_imagen_guante = String("res://assets/Guante.png");
    this->ruta_imagen_llave = String("res://assets/llave.png");
    this->ruta_imagen_perfume = String("res://assets/perfume.png");
    this->ruta_imagen_huellas = String("res://assets/huellas.png");
    this->ruta_imagen_memory = String("res://assets/memory.png");
    this->ruta_imagen_cinta = String("res://assets/cinta.png");

    this->spawn_jugador = Vector2(64.0f, 668.0f);
    this->spawn_mounstruo = Vector2(64.0f, 668.0f);
    this->pista_memory_activa = String("");
    this->estaba_en_pista_oculta = false;
    this->cooldown_reabrir_pista = 0.0;
    this->estrella_en_vuelo = false;
    this->estrella_desvaneciendo = false;
    this->tiempo_fade_estrella = 0.0;
    this->sprite_estrella_proyectil = nullptr;
    this->boton_siguiente_cache = nullptr;
    this->iconos_estrellas.clear();
}

#define BIND_H3_PATH(NAME)                                                               \
    ClassDB::bind_method(D_METHOD("set_" #NAME, "path"), &Habitacion3Controller::set_##NAME); \
    ClassDB::bind_method(D_METHOD("get_" #NAME), &Habitacion3Controller::get_##NAME);         \
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, #NAME), "set_" #NAME, "get_" #NAME)

void Habitacion3Controller::_bind_methods() {
    BIND_H3_PATH(player_path);
    BIND_H3_PATH(player_sprite_path);
    BIND_H3_PATH(mounstruo_path);
    BIND_H3_PATH(walls_body_path);
    BIND_H3_PATH(aviso_node_path);
    BIND_H3_PATH(pista_oculta_node_path);
    BIND_H3_PATH(reloj_node_path);
    BIND_H3_PATH(guante_node_path);
    BIND_H3_PATH(llave_node_path);
    BIND_H3_PATH(perfume_node_path);
    BIND_H3_PATH(huellas_node_path);
    BIND_H3_PATH(cinta_node_path);
    BIND_H3_PATH(halo_atmosfera_path);
    BIND_H3_PATH(hud_controller_path);
    BIND_H3_PATH(visor_pistas_path);
    BIND_H3_PATH(puzzle_instantanea_path);
    BIND_H3_PATH(minijuego_memory_path);
    BIND_H3_PATH(feedback_label_path);
    BIND_H3_PATH(game_bridge_path);
    BIND_H3_PATH(siguiente_habitacion_button_path);
    BIND_H3_PATH(contenedor_estrellas_path);

    ClassDB::bind_method(D_METHOD("set_ruta_siguiente_escena", "ruta"),
                         &Habitacion3Controller::set_ruta_siguiente_escena);
    ClassDB::bind_method(D_METHOD("get_ruta_siguiente_escena"),
                         &Habitacion3Controller::get_ruta_siguiente_escena);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_siguiente_escena"),
                 "set_ruta_siguiente_escena", "get_ruta_siguiente_escena");

    ClassDB::bind_method(D_METHOD("_on_linterna_usada"), &Habitacion3Controller::_on_linterna_usada);
    ClassDB::bind_method(D_METHOD("_on_pausa_cambiada", "en_pausa"), &Habitacion3Controller::_on_pausa_cambiada);
    ClassDB::bind_method(D_METHOD("_on_puzzle_instantanea_completado", "movimientos"),
                         &Habitacion3Controller::_on_puzzle_instantanea_completado);
    ClassDB::bind_method(D_METHOD("_on_puzzle_instantanea_cancelado"),
                         &Habitacion3Controller::_on_puzzle_instantanea_cancelado);
    ClassDB::bind_method(D_METHOD("_on_memory_llave_completado", "turnos"),
                         &Habitacion3Controller::_on_memory_llave_completado);
    ClassDB::bind_method(D_METHOD("_on_memory_llave_cancelado"),
                         &Habitacion3Controller::_on_memory_llave_cancelado);
    ClassDB::bind_method(D_METHOD("_on_siguiente_habitacion_pressed"),
                         &Habitacion3Controller::_on_siguiente_habitacion_pressed);
}

#undef BIND_H3_PATH

// ============================================================================
// Resolucion segura de nodos de Godot 4.7
// ============================================================================

Node2D* Habitacion3Controller::resolver_jugador() const {
    if (this->player_path.is_empty()) return nullptr;
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

Sprite2D* Habitacion3Controller::resolver_sprite_jugador() const {
    if (!this->player_sprite_path.is_empty()) {
        if (Sprite2D* sp = Object::cast_to<Sprite2D>(get_node_or_null(this->player_sprite_path))) {
            return sp;
        }
    }
    if (Node2D* j = resolver_jugador()) {
        return Object::cast_to<Sprite2D>(j->get_node_or_null(NodePath("Sprite2D")));
    }
    return nullptr;
}

MounstruoPersecutorController* Habitacion3Controller::resolver_mounstruo() const {
    if (this->mounstruo_path.is_empty()) return nullptr;
    return Object::cast_to<MounstruoPersecutorController>(get_node_or_null(this->mounstruo_path));
}

HaloAtmosferaController* Habitacion3Controller::resolver_halo() const {
    if (this->halo_atmosfera_path.is_empty()) return nullptr;
    return Object::cast_to<HaloAtmosferaController>(get_node_or_null(this->halo_atmosfera_path));
}

HUDController* Habitacion3Controller::resolver_hud() const {
    if (this->hud_controller_path.is_empty()) return nullptr;
    return Object::cast_to<HUDController>(get_node_or_null(this->hud_controller_path));
}

VisorPistasController* Habitacion3Controller::resolver_visor() const {
    if (this->visor_pistas_path.is_empty()) return nullptr;
    return Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path));
}

MinijuegoPuzzleFotoController* Habitacion3Controller::resolver_puzzle_instantanea() const {
    if (this->puzzle_instantanea_path.is_empty()) return nullptr;
    return Object::cast_to<MinijuegoPuzzleFotoController>(get_node_or_null(this->puzzle_instantanea_path));
}

MinijuegoMemoryController* Habitacion3Controller::resolver_minijuego_memory() const {
    if (this->minijuego_memory_path.is_empty()) return nullptr;
    return Object::cast_to<MinijuegoMemoryController>(get_node_or_null(this->minijuego_memory_path));
}

GameBridge* Habitacion3Controller::resolver_bridge() const {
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

String Habitacion3Controller::obtener_culpable_actual() const {
    if (GameBridge* bridge = resolver_bridge()) {
        return bridge->get_culprit_id().to_lower();
    }
    return String("damian");
}

bool Habitacion3Controller::es_culpable_damian() const {
    return obtener_culpable_actual() == String("damian");
}

bool Habitacion3Controller::es_culpable_alice() const {
    return obtener_culpable_actual() == String("alice");
}

bool Habitacion3Controller::es_culpable_kael() const {
    return obtener_culpable_actual() == String("kael");
}

// ============================================================================
// Construccion de muros de pasillos desde DeSiGNAR (DynArray<RectParedHab3>)
// ============================================================================
void Habitacion3Controller::generar_paredes_pasillos_desde_designar() {
    // CORRECCION CRITICA DE GODOT 4:
    // Antes se llamaba a `padre->add_child(cuerpo_muros)` dentro de `_ready()`, lo cual
    // falla en Godot 4 ("Parent node is busy setting up children") dejando la sala SIN muros.
    // Ahora reutilizamos el nodo StaticBody2D `Walls` existente en Habitacion3.tscn
    // (o lo creamos como hijo directo de `this`, que ya puede recibir hijos en `_ready()`).
    StaticBody2D* cuerpo_muros = nullptr;
    if (!this->walls_body_path.is_empty()) {
        cuerpo_muros = Object::cast_to<StaticBody2D>(get_node_or_null(this->walls_body_path));
    }
    // Respaldo automatico: si `walls_body_path` no fue asignado en el Inspector,
    // buscamos el nodo hermano `../Walls` en la escena de Habitacion3.
    if (cuerpo_muros == nullptr && get_parent() != nullptr) {
        cuerpo_muros = Object::cast_to<StaticBody2D>(get_parent()->get_node_or_null(NodePath("Walls")));
    }
    if (cuerpo_muros == nullptr) {
        cuerpo_muros = Object::cast_to<StaticBody2D>(get_node_or_null(NodePath("PasillosColisionesDeSiGNAR")));
    }
    if (cuerpo_muros == nullptr) {
        cuerpo_muros = memnew(StaticBody2D);
        cuerpo_muros->set_name("PasillosColisionesDeSiGNAR");
        add_child(cuerpo_muros);
    } else {
        // Limpiamos colisiones previas para regenerarlas exactamente desde DeSiGNAR
        for (int i = cuerpo_muros->get_child_count() - 1; i >= 0; --i) {
            Node* hijo = cuerpo_muros->get_child(i);
            cuerpo_muros->remove_child(hijo);
            hijo->queue_free();
        }
    }

    // Capa y mascara 1: colisiona tanto con Player (CharacterBody2D) como con Mounstruo
    cuerpo_muros->set_position(Vector2(0.0f, 0.0f));
    cuerpo_muros->set_collision_layer(1);
    cuerpo_muros->set_collision_mask(1);

    // Recorremos el Designar::DynArray<RectParedHab3> y creamos cada CollisionShape2D
    const Designar::DynArray<RectParedHab3>& paredes = this->mapa_pasillos.obtenerParedes();
    for (Designar::nat_t i = 0; i < paredes.size(); ++i) {
        const RectParedHab3& muro = paredes[i];

        CollisionShape2D* col = memnew(CollisionShape2D);
        col->set_name(String::utf8(muro.id.c_str()));
        col->set_position(Vector2(muro.centroX(), muro.centroY()));

        Ref<RectangleShape2D> rect;
        rect.instantiate();
        rect->set_size(Vector2(muro.ancho, muro.alto));
        col->set_shape(rect);

        cuerpo_muros->add_child(col);
    }

    UtilityFunctions::print("[Habitacion3] Muros de colision DeSiGNAR activos: ",
                            static_cast<int64_t>(paredes.size()));
}

// ============================================================================
// HUD de 2 estrellas (`oportunidad`) sincronizado con Designar::DynStack
// ============================================================================
void Habitacion3Controller::inicializar_hud_estrellas() {
    this->iconos_estrellas.clear();

    HBoxContainer* contenedor = nullptr;
    if (!this->contenedor_estrellas_path.is_empty()) {
        contenedor = Object::cast_to<HBoxContainer>(get_node_or_null(this->contenedor_estrellas_path));
    }
    if (contenedor == nullptr) {
        return;
    }

    // Limpiar hijos previos si los hubiera
    for (int i = contenedor->get_child_count() - 1; i >= 0; --i) {
        Node* hijo = contenedor->get_child(i);
        contenedor->remove_child(hijo);
        hijo->queue_free();
    }

    ResourceLoader* loader = ResourceLoader::get_singleton();
    Ref<Texture2D> tex_estrella;
    if (loader != nullptr && loader->exists(this->ruta_imagen_oportunidad)) {
        tex_estrella = loader->load(this->ruta_imagen_oportunidad);
    }

    // Creamos exactamente 2 iconos de estrella (`oportunidad.png`) arriba
    for (int i = 0; i < 2; ++i) {
        TextureRect* icono = memnew(TextureRect);
        icono->set_custom_minimum_size(Vector2(34.0f, 34.0f));
        icono->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
        icono->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
        if (tex_estrella.is_valid()) {
            icono->set_texture(tex_estrella);
        }
        contenedor->add_child(icono);
        this->iconos_estrellas.append(icono);
    }

    actualizar_hud_estrellas();
}

void Habitacion3Controller::actualizar_hud_estrellas() {
    // Consultamos cuantas estrellas quedan en la Designar::DynStack de EstadoHabitacion3
    int restantes = this->estado.obtenerEstrellasRestantes();
    for (Designar::nat_t i = 0; i < this->iconos_estrellas.size(); ++i) {
        TextureRect* icono = this->iconos_estrellas[i];
        if (icono == nullptr) continue;
        bool disponible = static_cast<int>(i) < restantes;
        icono->set_visible(disponible);
    }
}

Ref<Texture2D> Habitacion3Controller::cargar_textura_desde_assets(const String& ruta_res) const {
    if (ruta_res.is_empty()) {
        return Ref<Texture2D>();
    }
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && loader->exists(ruta_res)) {
        Ref<Texture2D> tex = loader->load(ruta_res);
        if (tex.is_valid()) {
            return tex;
        }
    }
    if (ProjectSettings* ps = ProjectSettings::get_singleton()) {
        Ref<Image> img = Image::load_from_file(ps->globalize_path(ruta_res));
        if (img.is_valid() && !img->is_empty()) {
            return ImageTexture::create_from_image(img);
        }
    }
    return Ref<Texture2D>();
}

Sprite2D* Habitacion3Controller::resolver_nodo_pista_linterna(const PistaLinternaHab3& pista) const {
    if (pista.id == "reloj") {
        if (!this->reloj_node_path.is_empty()) {
            if (Sprite2D* sp = Object::cast_to<Sprite2D>(get_node_or_null(this->reloj_node_path))) {
                return sp;
            }
        }
        if (!this->pista_oculta_node_path.is_empty()) {
            return Object::cast_to<Sprite2D>(get_node_or_null(this->pista_oculta_node_path));
        }
        return nullptr;
    }
    if (pista.id == "guante") {
        if (!this->guante_node_path.is_empty()) {
            if (Sprite2D* sp = Object::cast_to<Sprite2D>(get_node_or_null(this->guante_node_path))) {
                return sp;
            }
        }
        if (!this->pista_oculta_node_path.is_empty()) {
            return Object::cast_to<Sprite2D>(get_node_or_null(this->pista_oculta_node_path));
        }
        return nullptr;
    }
    if (pista.id == "llave") {
        if (!this->llave_node_path.is_empty()) {
            return Object::cast_to<Sprite2D>(get_node_or_null(this->llave_node_path));
        }
        return nullptr;
    }
    if (pista.id == "perfume") {
        if (!this->perfume_node_path.is_empty()) {
            return Object::cast_to<Sprite2D>(get_node_or_null(this->perfume_node_path));
        }
        return nullptr;
    }
    if (pista.id == "huellas") {
        if (!this->huellas_node_path.is_empty()) {
            return Object::cast_to<Sprite2D>(get_node_or_null(this->huellas_node_path));
        }
        return nullptr;
    }
    if (pista.id == "cinta") {
        if (!this->cinta_node_path.is_empty()) {
            return Object::cast_to<Sprite2D>(get_node_or_null(this->cinta_node_path));
        }
        return nullptr;
    }
    if (!this->pista_oculta_node_path.is_empty()) {
        return Object::cast_to<Sprite2D>(get_node_or_null(this->pista_oculta_node_path));
    }
    return nullptr;
}

void Habitacion3Controller::configurar_pistas_reveladas_desde_designar() {
    // Recorremos el Designar::DynArray<PistaLinternaHab3> exportado desde la DLList
    // de EstadoHabitacion3 (solo contiene las pistas del culpable activo + cinta).
    Designar::DynArray<PistaLinternaHab3> reveladas = this->estado.obtenerPistasReveladas();
    for (Designar::nat_t i = 0; i < reveladas.size(); ++i) {
        const PistaLinternaHab3& pista = reveladas[i];
        Sprite2D* sp = resolver_nodo_pista_linterna(pista);
        if (sp == nullptr) {
            continue;
        }
        // Posicionamos en la coordenada exacta del AVLTree de MapaPasillosHab3
        if (const ZonaPasilloHab3* zona = this->mapa_pasillos.buscarZonaClave(pista.zonaClave)) {
            sp->set_global_position(Vector2(zona->x, zona->y));
        }
        // Cargamos el asset desde godot_project/assets/ (reloj.png, Guante.png, instantanea.png, cinta.png)
        Ref<Texture2D> tex = cargar_textura_desde_assets(String::utf8(pista.rutaAsset.c_str()));
        if (tex.is_valid()) {
            sp->set_texture(tex);
        }
    }
}

void Habitacion3Controller::configurar_pista_oculta_por_culpable() {
    // Preconfigura texturas y posiciones de los nodos ocultos (permanecen visible = false
    // hasta que el jugador active `detective_con_linterna`).
    if (!this->reloj_node_path.is_empty()) {
        if (Sprite2D* sp_reloj = Object::cast_to<Sprite2D>(get_node_or_null(this->reloj_node_path))) {
            if (const ZonaPasilloHab3* zr = this->mapa_pasillos.buscarZonaClave("pista_damian_reloj")) {
                sp_reloj->set_global_position(Vector2(zr->x, zr->y));
            }
            Ref<Texture2D> tex = cargar_textura_desde_assets(this->ruta_imagen_reloj);
            if (tex.is_valid()) {
                sp_reloj->set_texture(tex);
            }
        }
    }
    if (!this->guante_node_path.is_empty()) {
        if (Sprite2D* sp_guante = Object::cast_to<Sprite2D>(get_node_or_null(this->guante_node_path))) {
            if (const ZonaPasilloHab3* zg = this->mapa_pasillos.buscarZonaClave("pista_alice_guante")) {
                sp_guante->set_global_position(Vector2(zg->x, zg->y));
            }
            Ref<Texture2D> tex = cargar_textura_desde_assets(this->ruta_imagen_guante);
            if (tex.is_valid()) {
                sp_guante->set_texture(tex);
            }
        }
    }
    if (!this->llave_node_path.is_empty()) {
        if (Sprite2D* sp_llave = Object::cast_to<Sprite2D>(get_node_or_null(this->llave_node_path))) {
            if (const ZonaPasilloHab3* zl = this->mapa_pasillos.buscarZonaClave("pista_kael_llave")) {
                sp_llave->set_global_position(Vector2(zl->x, zl->y));
            }
            Ref<Texture2D> tex = cargar_textura_desde_assets(this->ruta_imagen_llave);
            if (tex.is_valid()) {
                sp_llave->set_texture(tex);
            }
        }
    }
    if (!this->perfume_node_path.is_empty()) {
        if (Sprite2D* sp_perf = Object::cast_to<Sprite2D>(get_node_or_null(this->perfume_node_path))) {
            if (const ZonaPasilloHab3* zp = this->mapa_pasillos.buscarZonaClave("pista_damian_perfume")) {
                sp_perf->set_global_position(Vector2(zp->x, zp->y));
            }
            Ref<Texture2D> tex = cargar_textura_desde_assets(this->ruta_imagen_perfume);
            if (tex.is_valid()) {
                sp_perf->set_texture(tex);
            }
        }
    }
    if (!this->huellas_node_path.is_empty()) {
        if (Sprite2D* sp_huellas = Object::cast_to<Sprite2D>(get_node_or_null(this->huellas_node_path))) {
            if (const ZonaPasilloHab3* zh = this->mapa_pasillos.buscarZonaClave("pista_huellas")) {
                sp_huellas->set_global_position(Vector2(zh->x, zh->y));
            }
            // Ocultamos visualmente `huellas` con escala y opacidad reducidas (Damian y Kael + linterna)
            sp_huellas->set_scale(Vector2(0.028f, 0.028f));
            sp_huellas->set_modulate(Color(0.66f, 0.62f, 0.58f, 0.65f));
            Ref<Texture2D> tex = cargar_textura_desde_assets(this->ruta_imagen_huellas);
            if (tex.is_valid()) {
                sp_huellas->set_texture(tex);
            }
        }
    }
    if (!this->pista_oculta_node_path.is_empty()) {
        if (Sprite2D* sp_pista = Object::cast_to<Sprite2D>(get_node_or_null(this->pista_oculta_node_path))) {
            String ruta_tex = this->ruta_imagen_reloj;
            const ZonaPasilloHab3* zona = this->mapa_pasillos.buscarZonaClave("pista_damian_reloj");
            if (es_culpable_alice()) {
                ruta_tex = this->ruta_imagen_instantanea;
                zona = this->mapa_pasillos.buscarZonaClave("pista_alice_instantanea");
            } else if (es_culpable_kael()) {
                ruta_tex = this->ruta_imagen_llave;
                zona = this->mapa_pasillos.buscarZonaClave("pista_kael_llave");
            }
            if (zona != nullptr) {
                sp_pista->set_global_position(Vector2(zona->x, zona->y));
            }
            Ref<Texture2D> tex = cargar_textura_desde_assets(ruta_tex);
            if (tex.is_valid()) {
                sp_pista->set_texture(tex);
            }
        }
    }
}

void Habitacion3Controller::actualizar_visibilidad_objetos() const {
    if (!this->aviso_node_path.is_empty()) {
        if (CanvasItem* aviso = Object::cast_to<CanvasItem>(get_node_or_null(this->aviso_node_path))) {
            aviso->set_visible(!this->estado.estaAvisoRecogido());
        }
    }

    // REQUISITO CLAVE: Antes de cambiar a `detective_con_linterna`, TODAS las pistas
    // ocultas (reloj, Guante, instantanea, cinta) permanecen estrictamente invisibles.
    if (!this->reloj_node_path.is_empty()) {
        if (CanvasItem* reloj = Object::cast_to<CanvasItem>(get_node_or_null(this->reloj_node_path))) {
            reloj->set_visible(false);
        }
    }
    if (!this->guante_node_path.is_empty()) {
        if (CanvasItem* guante = Object::cast_to<CanvasItem>(get_node_or_null(this->guante_node_path))) {
            guante->set_visible(false);
        }
    }
    if (!this->llave_node_path.is_empty()) {
        if (CanvasItem* llave = Object::cast_to<CanvasItem>(get_node_or_null(this->llave_node_path))) {
            llave->set_visible(false);
        }
    }
    if (!this->perfume_node_path.is_empty()) {
        if (CanvasItem* perfume = Object::cast_to<CanvasItem>(get_node_or_null(this->perfume_node_path))) {
            perfume->set_visible(false);
        }
    }
    if (!this->huellas_node_path.is_empty()) {
        if (CanvasItem* huellas = Object::cast_to<CanvasItem>(get_node_or_null(this->huellas_node_path))) {
            huellas->set_visible(false);
        }
    }
    if (!this->pista_oculta_node_path.is_empty()) {
        if (CanvasItem* pista = Object::cast_to<CanvasItem>(get_node_or_null(this->pista_oculta_node_path))) {
            pista->set_visible(false);
        }
    }
    if (!this->cinta_node_path.is_empty()) {
        if (CanvasItem* cinta = Object::cast_to<CanvasItem>(get_node_or_null(this->cinta_node_path))) {
            cinta->set_visible(false);
        }
    }

    if (!this->estado.estaLinternaActivada()) {
        return;
    }

    // Solo hacemos visibles las pistas registradas en la Designar::DLList de
    // EstadoHabitacion3 para el culpable activo que aun no han sido encontradas.
    Designar::DynArray<PistaLinternaHab3> reveladas = this->estado.obtenerPistasReveladas();
    for (Designar::nat_t i = 0; i < reveladas.size(); ++i) {
        const PistaLinternaHab3& pista = reveladas[i];
        if (pista.encontrada) {
            continue;
        }
        if (Sprite2D* nodo = resolver_nodo_pista_linterna(pista)) {
            nodo->set_visible(true);
        }
    }
}

BaseButton* Habitacion3Controller::resolver_boton_siguiente() const {
    if (this->boton_siguiente_cache != nullptr) {
        return this->boton_siguiente_cache;
    }
    if (this->siguiente_habitacion_button_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path));
}

void Habitacion3Controller::actualizar_visibilidad_siguiente_habitacion() {
    BaseButton* btn = resolver_boton_siguiente();
    if (btn == nullptr) {
        return;
    }
    bool completa = this->estado.estaHabitacion3Completa();
    this->estilizador_boton_siguiente.actualizar_visibilidad(btn, completa);
}

void Habitacion3Controller::mostrar_mensaje_feedback(const String& mensaje) const {
    if (this->feedback_label_path.is_empty()) return;
    if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->feedback_label_path))) {
        lbl->set_text(mensaje);
    }
}

// ============================================================================
// Ciclo de vida Godot 4.7
// ============================================================================
void Habitacion3Controller::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // 1. Generar los muros de pasillos desde DeSiGNAR (DynArray)
    generar_paredes_pasillos_desde_designar();

    // 1b. Separacion estricta de capas fisicas para que el monstruo (capa 2, mascara 1)
    //     y el jugador (capa 4, mascara 1) colisionen SOLO con Walls (capa 1), evitando
    //     que el monstruo se quede pegado/bloqueado al encarar al jugador.
    if (CharacterBody2D* cuerpo_jugador = Object::cast_to<CharacterBody2D>(resolver_jugador())) {
        cuerpo_jugador->set_collision_layer(4);
        cuerpo_jugador->set_collision_mask(1);
    }

    // 2. Consultar puntos de spawn en el AVLTree de MapaPasillosHab3
    if (const ZonaPasilloHab3* zj = this->mapa_pasillos.buscarZonaClave("spawn_jugador")) {
        this->spawn_jugador = Vector2(zj->x, zj->y);
    }
    if (const ZonaPasilloHab3* zm = this->mapa_pasillos.buscarZonaClave("spawn_mounstruo")) {
        this->spawn_mounstruo = Vector2(zm->x, zm->y);
    }
    if (const ZonaPasilloHab3* za = this->mapa_pasillos.buscarZonaClave("aviso_oculto")) {
        if (!this->aviso_node_path.is_empty()) {
            if (Node2D* aviso = Object::cast_to<Node2D>(get_node_or_null(this->aviso_node_path))) {
                aviso->set_global_position(Vector2(za->x, za->y));
            }
        }
    }
    // Ubicamos `cinta` desde el AVLTree de MapaPasillosHab3 y aseguramos su textura
    if (const ZonaPasilloHab3* zc = this->mapa_pasillos.buscarZonaClave("pista_cinta")) {
        if (!this->cinta_node_path.is_empty()) {
            if (Sprite2D* cinta = Object::cast_to<Sprite2D>(get_node_or_null(this->cinta_node_path))) {
                cinta->set_global_position(Vector2(zc->x, zc->y));
                if (cinta->get_texture().is_null()) {
                    Ref<Texture2D> tex_cinta;
                    ResourceLoader* loader = ResourceLoader::get_singleton();
                    if (loader != nullptr && loader->exists(this->ruta_imagen_cinta)) {
                        tex_cinta = loader->load(this->ruta_imagen_cinta);
                    }
                    if (tex_cinta.is_null()) {
                        if (ProjectSettings* ps = ProjectSettings::get_singleton()) {
                            Ref<Image> img = Image::load_from_file(ps->globalize_path(this->ruta_imagen_cinta));
                            if (img.is_valid() && !img->is_empty()) {
                                tex_cinta = ImageTexture::create_from_image(img);
                            }
                        }
                    }
                    if (tex_cinta.is_valid()) {
                        cinta->set_texture(tex_cinta);
                    }
                }
            }
        }
    }

    // 3. Conectar señales del HUD ("Usar linterna" y menu de Pausa), puzzle de `instantanea` y "Siguiente habitacion"
    if (HUDController* hud = resolver_hud()) {
        hud->connect("linterna_usada", Callable(this, "_on_linterna_usada"));
        hud->connect("pausa_cambiada", Callable(this, "_on_pausa_cambiada"));
    }
    if (MinijuegoPuzzleFotoController* puzzle = resolver_puzzle_instantanea()) {
        puzzle->set_ruta_imagen_foto(this->ruta_imagen_instantanea);
        puzzle->connect("puzzle_foto_completado", Callable(this, "_on_puzzle_instantanea_completado"));
        puzzle->connect("puzzle_foto_cancelado", Callable(this, "_on_puzzle_instantanea_cancelado"));
    }
    if (MinijuegoMemoryController* mem = resolver_minijuego_memory()) {
        mem->set_ruta_imagen_memory(this->ruta_imagen_memory);
        mem->connect("memory_completado", Callable(this, "_on_memory_llave_completado"));
        mem->connect("memory_cancelado", Callable(this, "_on_memory_llave_cancelado"));
    }
    if (!this->siguiente_habitacion_button_path.is_empty()) {
        if (BaseButton* btn = Object::cast_to<BaseButton>(get_node_or_null(this->siguiente_habitacion_button_path))) {
            this->boton_siguiente_cache = btn;
            // Reubica/ancla el boton unicamente en la esquina inferior derecha con estilo de alto contraste
            this->estilizador_boton_siguiente.configurar_en_esquina_inferior_derecha(btn, resolver_hud());
            btn->connect("pressed", Callable(this, "_on_siguiente_habitacion_pressed"));
        }
    }

    // 4. Asegurar que la linterna exista en Inventario si se prueba Habitacion3 directamente
    if (GameBridge* bridge = resolver_bridge()) {
        if (!bridge->has_item(String("linterna"))) {
            bridge->collect_item(
                String("linterna"),
                String("Linterna"),
                String("Linterna LED. Haz clic y selecciona 'Usar linterna' para iluminar los pasillos.")
            );
        }
        UtilityFunctions::print("[Habitacion3] Culpable activo: ", bridge->get_culprit_id());
    }

    // 5. Inicializar estrellas, pista oculta y estado inicial limpio con el mensaje exacto requerido
    //    (sin mencionar la linterna al comenzar).
    inicializar_hud_estrellas();
    configurar_pista_oculta_por_culpable();
    reiniciar_habitacion_desde_cero(
        String("Te acechan desde las sombras... Pulsa E o Espacio cuando este cerca para alejarlo."),
        false
    );
}

void Habitacion3Controller::_unhandled_input(const Ref<InputEvent>& event) {
    if (Engine::get_singleton()->is_editor_hint() || event.is_null()) {
        return;
    }

    Ref<InputEventKey> key = event;
    if (key.is_null() || !key->is_pressed() || key->is_echo()) {
        return;
    }

    // Lanzamiento de estrella `oportunidad` con E o Espacio
    if (key->get_keycode() == KEY_E || key->get_keycode() == KEY_SPACE) {
        intentar_lanzar_estrella();
    }
}

void Habitacion3Controller::intentar_lanzar_estrella() {
    if (this->estrella_en_vuelo || this->estrella_desvaneciendo) {
        return;
    }

    MounstruoPersecutorController* mounstruo = resolver_mounstruo();
    Node2D* jugador = resolver_jugador();
    if (mounstruo == nullptr || jugador == nullptr) {
        return;
    }

    if (!mounstruo->esta_activo() || mounstruo->esta_pausado() || mounstruo->esta_desvaneciendo()) {
        return;
    }

    // Verificamos si el monstruo esta cerca y si quedan estrellas en la Designar::DynStack
    float dist = jugador->get_global_position().distance_to(mounstruo->get_global_position());
    if (dist > this->radio_lanzar_estrella) {
        mostrar_mensaje_feedback(String("Espera a que el monstruo este mas cerca para lanzar una estrella."));
        return;
    }

    if (!this->estado.consumirUnaEstrella()) {
        mostrar_mensaje_feedback(String("¡Ya no te quedan estrellas de oportunidad!"));
        return;
    }

    actualizar_hud_estrellas();

    // Crear/reutilizar el proyectil Sprite2D con `oportunidad.png`
    if (this->sprite_estrella_proyectil == nullptr) {
        this->sprite_estrella_proyectil = memnew(Sprite2D);
        this->sprite_estrella_proyectil->set_name("EstrellaProyectil");
        this->sprite_estrella_proyectil->set_scale(Vector2(0.055f, 0.055f));
        ResourceLoader* loader = ResourceLoader::get_singleton();
        if (loader != nullptr && loader->exists(this->ruta_imagen_oportunidad)) {
            Ref<Texture2D> tex = loader->load(this->ruta_imagen_oportunidad);
            if (tex.is_valid()) {
                this->sprite_estrella_proyectil->set_texture(tex);
            }
        }
        if (Node* padre = get_parent()) {
            padre->add_child(this->sprite_estrella_proyectil);
        }
    }

    this->sprite_estrella_proyectil->set_global_position(jugador->get_global_position());
    this->sprite_estrella_proyectil->set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
    this->sprite_estrella_proyectil->set_visible(true);
    this->estrella_en_vuelo = true;
    this->estrella_desvaneciendo = false;
    this->tiempo_fade_estrella = 0.0;

    mostrar_mensaje_feedback(
        String("¡Estrella lanzada! Te queda(n) ") +
        String::num_int64(this->estado.obtenerEstrellasRestantes()) +
        String(" oportunidad(es).")
    );
}

void Habitacion3Controller::actualizar_proyectil_estrella(double delta) {
    if (this->sprite_estrella_proyectil == nullptr) {
        return;
    }

    if (this->estrella_desvaneciendo) {
        this->tiempo_fade_estrella = this->tiempo_fade_estrella + delta;
        double progreso = this->tiempo_fade_estrella / 0.45;
        if (progreso >= 1.0) {
            this->estrella_desvaneciendo = false;
            this->sprite_estrella_proyectil->set_visible(false);
        } else {
            this->sprite_estrella_proyectil->set_modulate(
                Color(1.0f, 0.92f, 0.45f, static_cast<float>(1.0 - progreso))
            );
        }
        return;
    }

    if (!this->estrella_en_vuelo) {
        return;
    }

    MounstruoPersecutorController* mounstruo = resolver_mounstruo();
    if (mounstruo == nullptr || !mounstruo->esta_activo()) {
        this->estrella_en_vuelo = false;
        this->sprite_estrella_proyectil->set_visible(false);
        return;
    }

    Vector2 pos_est = this->sprite_estrella_proyectil->get_global_position();
    Vector2 pos_m = mounstruo->get_global_position();
    Vector2 diff = pos_m - pos_est;
    float dist = diff.length();

    if (dist <= 26.0f) {
        // Impacto: ambos se desvanecen y `mounstruo` reaparece donde comenzo
        this->estrella_en_vuelo = false;
        this->estrella_desvaneciendo = true;
        this->tiempo_fade_estrella = 0.0;
        mounstruo->iniciar_desvanecimiento_y_reaparicion();
        mostrar_mensaje_feedback(
            String("¡Impacto! El monstruo se desvanece y reaparece donde comenzo.")
        );
    } else {
        Vector2 paso = diff.normalized() * this->velocidad_estrella * static_cast<float>(delta);
        this->sprite_estrella_proyectil->set_global_position(pos_est + paso);
        this->sprite_estrella_proyectil->set_rotation(
            this->sprite_estrella_proyectil->get_rotation() + static_cast<float>(delta * 10.0)
        );
    }
}

void Habitacion3Controller::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    if (this->cooldown_reabrir_pista > 0.0) {
        this->cooldown_reabrir_pista = this->cooldown_reabrir_pista - delta;
        if (this->cooldown_reabrir_pista < 0.0) {
            this->cooldown_reabrir_pista = 0.0;
        }
    }

    actualizar_proyectil_estrella(delta);
    this->estilizador_boton_siguiente.actualizar_pulso(resolver_boton_siguiente(), delta);

    Node2D* jugador = resolver_jugador();
    if (jugador == nullptr) {
        return;
    }

    VisorPistasController* visor = resolver_visor();
    MinijuegoPuzzleFotoController* puzzle = resolver_puzzle_instantanea();
    MinijuegoMemoryController* memory = resolver_minijuego_memory();
    MounstruoPersecutorController* mounstruo = resolver_mounstruo();

    bool puzzle_abierto = (puzzle != nullptr && puzzle->esta_activo());
    bool memory_abierto = (memory != nullptr && memory->esta_activo());
    bool modal_abierto = (visor != nullptr && visor->esta_modal_abierto());

    // Mientras un minijuego (`instantanea` o `memory`) o modal este abierto, `mounstruo` se detiene
    if (mounstruo != nullptr && mounstruo->esta_activo()) {
        mounstruo->pausar_persecucion(puzzle_abierto || memory_abierto || modal_abierto);
    }

    if (puzzle_abierto || memory_abierto || modal_abierto) {
        return;
    }

    // Control de parpadeo de `detective_con_linterna` tras 10 segundos de uso continuo:
    // durante cada lapso de falla el jugador se queda sin aro de luz (a oscuras).
    if (this->estado.estaLinternaActivada()) {
        bool empezo_a_fallar = this->parpadeo_linterna.actualizar(delta);
        if (HaloAtmosferaController* halo = resolver_halo()) {
            halo->establecer_halo_jugador_apagado(this->parpadeo_linterna.estaApagadaPorParpadeo());
        }
        if (empezo_a_fallar) {
            mostrar_mensaje_feedback(String("La linterna comienza a fallar y parpadear en la oscuridad..."));
        }
    }

    Vector2 pos_jugador = jugador->get_global_position();

    // 1. Aparicion de `mounstruo` detras del jugador tras avanzar un poco caminando
    if (!this->estado.haAparecidoMounstruo()) {
        float avance = pos_jugador.distance_to(this->spawn_jugador);
        if (avance >= this->distancia_activar_mounstruo) {
            this->estado.marcarMounstruoAparecido();
            if (mounstruo != nullptr) {
                mounstruo->activar_en_posicion(this->spawn_mounstruo);
            }
            if (HaloAtmosferaController* halo = resolver_halo()) {
                halo->activar_halo_mounstruo(true);
            }
            mostrar_mensaje_feedback(
                String("¡Algo aparecio detras de ti! Corre por los pasillos o pulsa E / Espacio si se acerca.")
            );
        }
    }

    // 2. Comprobar si `mounstruo` atrapo al jugador -> reiniciar habitacion3 desde cero
    if (mounstruo != nullptr && mounstruo->esta_activo() &&
        !mounstruo->esta_pausado() && !mounstruo->esta_desvaneciendo()) {
        float dist_m = pos_jugador.distance_to(mounstruo->get_global_position());
        if (dist_m <= this->radio_atrapar_jugador) {
            reiniciar_habitacion_desde_cero(
                String("El monstruo te atrapo. Se perdieron solo las pistas de la Habitacion 3."),
                true
            );
            return;
        }
    }

    // 3. `aviso` oculto -> mostrar en grande y guardar en Inventario (NO en Pistas)
    if (!this->estado.estaAvisoRecogido() && !this->aviso_node_path.is_empty()) {
        if (Node2D* aviso = Object::cast_to<Node2D>(get_node_or_null(this->aviso_node_path))) {
            if (pos_jugador.distance_to(aviso->get_global_position()) <= this->radio_recoger_aviso) {
                this->estado.marcarAvisoRecogido();
                if (GameBridge* bridge = resolver_bridge()) {
                    bridge->collect_item(
                        String("aviso"),
                        String("aviso"),
                        String("Si la pista quieres hallar, la oscuridad debes alumbrar.")
                    );
                }
                actualizar_visibilidad_objetos();
                if (visor != nullptr) {
                    visor->mostrar_modal_imagen(
                        this->ruta_imagen_aviso,
                        String("Aviso encontrado"),
                        String("Guardado en Inventario como \"aviso\". Abre tu Inventario y usa la linterna.")
                    );
                }
                mostrar_mensaje_feedback(String("Has encontrado un aviso (guardado en Inventario)."));
                return;
            }
        }
    }

    // 4. Pistas reveladas exclusivamente tras activar `detective_con_linterna`:
    //    Recorremos el Designar::DynArray<PistaLinternaHab3> generado desde la
    //    Designar::DLList de EstadoHabitacion3 (solo contiene la pista del culpable
    //    activo: `reloj` para Damian, `guante` para Kael, `instantanea` para Alice, + `cinta`).
    if (this->estado.estaLinternaActivada()) {
        Designar::DynArray<PistaLinternaHab3> reveladas = this->estado.obtenerPistasReveladas();
        bool cerca_de_pista_culpable = false;

        for (Designar::nat_t i = 0; i < reveladas.size(); ++i) {
            const PistaLinternaHab3& pista = reveladas[i];
            if (pista.encontrada) {
                continue;
            }
            Sprite2D* nodo_pista = resolver_nodo_pista_linterna(pista);
            if (nodo_pista == nullptr || !nodo_pista->is_visible()) {
                continue;
            }

            float dist_pista = pos_jugador.distance_to(nodo_pista->get_global_position());
            if (dist_pista > this->radio_recoger_pista) {
                continue;
            }

            if (pista.tipoMinijuego != TipoMinijuegoHab3::NINGUNO) {
                cerca_de_pista_culpable = true;
                if (this->estaba_en_pista_oculta || this->cooldown_reabrir_pista > 0.0) {
                    continue;
                }
                this->estaba_en_pista_oculta = true;
            }

            String nombre_gd = String::utf8(pista.nombrePista.c_str());
            String ruta_gd = String::utf8(pista.rutaAsset.c_str());
            String desc_gd = String::utf8(pista.descripcion.c_str());

            if (pista.tipoMinijuego == TipoMinijuegoHab3::PUZZLE_FOTO) {
                // Alice: `instantanea` en rompecabezas mientras `mounstruo` se detiene
                if (mounstruo != nullptr) {
                    mounstruo->pausar_persecucion(true);
                }
                if (puzzle != nullptr) {
                    puzzle->iniciar_puzzle_con_imagen(
                        ruta_gd,
                        String("Arma la instantanea intercambiando las piezas")
                    );
                }
                mostrar_mensaje_feedback(
                    String("Arma la instantanea. Puedes pulsar Salir si necesitas escapar.")
                );
                return;
            }

            if (pista.tipoMinijuego == TipoMinijuegoHab3::MEMORY) {
                // Kael (`llave`) o Damian (`huellas`): abre el minijuego de memoria con IA (`memory.png`)
                this->pista_memory_activa = String::utf8(pista.id.c_str());
                if (mounstruo != nullptr) {
                    mounstruo->pausar_persecucion(true);
                }
                if (memory != nullptr) {
                    if (pista.id == "huellas") {
                        memory->iniciar_minijuego_con_titulo(
                            String("Memoria de las Huellas - Encuentra 1 par de LUPAS"),
                            String("Turnos alternados contra la IA. Encuentra 1 par de LUPAS para revelar las huellas.")
                        );
                    } else {
                        memory->iniciar_minijuego_con_titulo(
                            String("Memoria de la Llave - Encuentra 1 par de LUPAS"),
                            String("Turnos alternados contra la IA. Encuentra 1 par de LUPAS para obtener la llave.")
                        );
                    }
                }
                if (pista.id == "huellas") {
                    mostrar_mensaje_feedback(
                        String("Minijuego de memoria: encuentra 1 par de lupas para revelar las huellas.")
                    );
                } else {
                    mostrar_mensaje_feedback(
                        String("Minijuego de memoria: encuentra 1 par de lupas para obtener la llave.")
                    );
                }
                return;
            }

            // Pistas directas: Damian (`reloj`, `perfume`), Kael (`Guante`, `cinta`), Alice (`cinta`)
            this->estado.registrarPistaEncontrada(pista.id);
            actualizar_visibilidad_objetos();
            actualizar_visibilidad_siguiente_habitacion();

            if (visor != nullptr) {
                visor->agregar_pista_visual(nombre_gd, ruta_gd, desc_gd);
                visor->mostrar_modal_imagen(
                    ruta_gd,
                    String("Pista encontrada: ") + nombre_gd,
                    desc_gd + String(" guardada en pistas...")
                );
            }

            if (this->estado.estaHabitacion3Completa()) {
                mostrar_mensaje_feedback(
                    String("Pista guardada en Pistas: ") + nombre_gd +
                    String(". ¡Todas las pistas de la Habitacion 3 completas! Pulsa Siguiente habitacion.")
                );
            } else {
                int faltan = this->estado.contarPistasPendientes();
                mostrar_mensaje_feedback(
                    String("Pista encontrada: ") + nombre_gd +
                    String(" (guardada en Pistas). Te falta(n) ") +
                    String::num_int64(faltan) + String(" pista(s) en la Habitacion 3.")
                );
            }
            return;
        }

        this->estaba_en_pista_oculta = cerca_de_pista_culpable;
    }
}

// ============================================================================
// Callbacks: Usar linterna, Puzzle de instantanea, Reinicio y Siguiente hab.
// ============================================================================
bool Habitacion3Controller::esta_aviso_encontrado() const {
    return this->estado.estaAvisoRecogido();
}

void Habitacion3Controller::_on_linterna_usada() {
    // Validacion defensiva en DeSiGNAR: exige haber encontrado `aviso` en habitacion3
    if (!this->estado.estaAvisoRecogido()) {
        mostrar_mensaje_feedback(
            String("Aun no puedes encender la linterna; primero necesitas hallar el aviso en esta habitacion.")
        );
        return;
    }

    // 1. Consultamos el culpable activo y registramos dinamicamente en la Designar::DLList
    //    de EstadoHabitacion3 unicamente las pistas que corresponden a este culpable:
    //      - Damian -> `reloj` (res://assets/reloj.png)
    //      - Kael   -> `guante` (res://assets/Guante.png)
    //      - Alice  -> `instantanea` (res://assets/instantanea.png)
    String culpable_gd = obtener_culpable_actual();
    CharString culpable_utf8 = culpable_gd.utf8();
    std::string culpable_std(culpable_utf8.get_data() ? culpable_utf8.get_data() : "damian");
    this->estado.activarLinternaYRevelarPistas(culpable_std);

    // 2. Cambiar sprite de `detective caminando` a `detective_con_linterna`
    if (Sprite2D* sp = resolver_sprite_jugador()) {
        Ref<Texture2D> tex = cargar_textura_desde_assets(this->ruta_sprite_linterna);
        if (tex.is_valid()) {
            sp->set_texture(tex);
        }
    }

    // 3. Cambiar aro de luz del jugador a tono LED rosa / morado claro
    //    e iniciar el conteo de 10 segundos para el parpadeo intermitente.
    this->parpadeo_linterna.establecerLinternaActiva(true);
    if (HaloAtmosferaController* halo = resolver_halo()) {
        halo->establecer_halo_jugador_apagado(false);
        halo->activar_linterna_led(true);
    }

    // 4. Cargar texturas/posiciones y revelar unicamente las pistas del culpable activo
    configurar_pistas_reveladas_desde_designar();
    actualizar_visibilidad_objetos();
    mostrar_mensaje_feedback(
        String("Linterna LED activada. La luz rosa/morada ha revelado pistas ocultas en los pasillos.")
    );
}

void Habitacion3Controller::_on_pausa_cambiada(bool en_pausa) {
    // Pausamos/reanudamos explicitamente la IA del monstruo cuando se abre/cierra el menu de Pausa
    if (MounstruoPersecutorController* mounstruo = resolver_mounstruo()) {
        if (mounstruo->esta_activo()) {
            mounstruo->pausar_persecucion(en_pausa);
        }
    }
}

void Habitacion3Controller::_on_puzzle_instantanea_completado(int /*movimientos*/) {
    // Registramos en Designar::AVLTree de EstadoHabitacion3 (evita duplicados en O(log n))
    this->estado.registrarPistaEncontrada("instantanea");
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    // Reanudamos persecucion del monstruo al terminar el minijuego
    if (MounstruoPersecutorController* mounstruo = resolver_mounstruo()) {
        mounstruo->pausar_persecucion(false);
    }

    const String mensaje_instantanea("pista encontrada foto Damian y Alice de pequenios");
    if (VisorPistasController* visor = resolver_visor()) {
        visor->agregar_pista_visual(
            String("instantanea"),
            this->ruta_imagen_instantanea,
            mensaje_instantanea
        );
        visor->mostrar_modal_imagen(
            this->ruta_imagen_instantanea,
            String("Pista encontrada"),
            mensaje_instantanea + String(" - guardada en pistas...")
        );
    }
    if (this->estado.estaHabitacion3Completa()) {
        mostrar_mensaje_feedback(mensaje_instantanea + String(". Ya puedes avanzar a la Habitacion 4."));
    } else {
        int faltan = this->estado.contarPistasPendientes();
        mostrar_mensaje_feedback(
            mensaje_instantanea + String(" (guardada en pistas...). Te falta(n) ") +
            String::num_int64(faltan) + String(" pista(s) en la Habitacion 3.")
        );
    }
}

void Habitacion3Controller::_on_memory_llave_completado(int /*turnos*/) {
    if (MounstruoPersecutorController* mounstruo = resolver_mounstruo()) {
        mounstruo->pausar_persecucion(false);
    }

    // 1. DAMIAN -> `huellas`: desbloquea y muestra `huellas.png` en grande y guarda en pistas
    if (this->pista_memory_activa == String("huellas") && es_culpable_damian()) {
        this->estado.registrarPistaEncontrada("huellas");
        actualizar_visibilidad_objetos();
        actualizar_visibilidad_siguiente_habitacion();

        if (VisorPistasController* visor = resolver_visor()) {
            visor->agregar_pista_visual(
                String("huellas"),
                this->ruta_imagen_huellas,
                String("Huellas descubiertas tras encontrar el par de lupas en el minijuego de memoria.")
            );
            visor->mostrar_modal_imagen(
                this->ruta_imagen_huellas,
                String("Pista encontrada: huellas"),
                String("Encontraste el par de lupas. Pista huellas guardada en pistas...")
            );
        }
        if (this->estado.estaHabitacion3Completa()) {
            mostrar_mensaje_feedback(String("Pista huellas guardada en pistas... Ya puedes avanzar a la Habitacion 4."));
        } else {
            int faltan = this->estado.contarPistasPendientes();
            mostrar_mensaje_feedback(
                String("Pista huellas guardada en pistas... Te falta(n) ") +
                String::num_int64(faltan) + String(" pista(s) en la Habitacion 3.")
            );
        }
        return;
    }

    // 2. KAEL -> `llave`: se guarda UNICAMENTE en el Inventario (NO en Pistas)
    if (!es_culpable_kael()) {
        return;
    }

    this->estado.registrarPistaEncontrada("llave");
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();

    // Guardamos `llave` unicamente en el Inventario (Tabla Hash DeSiGNAR)
    if (GameBridge* bridge = resolver_bridge()) {
        bridge->collect_item(
            String("llave"),
            String("llave"),
            String("Llave recuperada del minijuego de memoria. Usala encima del cofre de la Habitacion 4.")
        );
    }

    if (VisorPistasController* visor = resolver_visor()) {
        visor->mostrar_modal_imagen(
            this->ruta_imagen_llave,
            String("Llave encontrada"),
            String("Encontraste el par de lupas. La llave se ha guardado en tu inventario.")
        );
    }
    if (this->estado.estaHabitacion3Completa()) {
        mostrar_mensaje_feedback(String("Llave guardada en el inventario. Ya puedes avanzar a la Habitacion 4."));
    } else {
        int faltan = this->estado.contarPistasPendientes();
        mostrar_mensaje_feedback(
            String("Llave guardada en el inventario. Te falta(n) ") +
            String::num_int64(faltan) + String(" pista(s) en la Habitacion 3.")
        );
    }
}

void Habitacion3Controller::_on_memory_llave_cancelado() {
    this->estaba_en_pista_oculta = true;
    this->cooldown_reabrir_pista = 0.6;
    if (MounstruoPersecutorController* mounstruo = resolver_mounstruo()) {
        mounstruo->pausar_persecucion(false);
    }
    if (this->pista_memory_activa == String("huellas")) {
        mostrar_mensaje_feedback(String("Saliste del minijuego de memoria. Puedes volver a acercarte a las huellas."));
    } else {
        mostrar_mensaje_feedback(String("Saliste del minijuego de memoria. Puedes volver a acercarte a la llave."));
    }
}

void Habitacion3Controller::_on_puzzle_instantanea_cancelado() {
    // CORRECCION DE SALIDA LIBRE:
    // Mantenemos `estaba_en_pista_oculta = true` y aplicamos un cooldown breve para que
    // al pulsar "Salir" el puzzle NO se vuelva a abrir instantaneamente en el siguiente frame.
    // Cuando Elara salga del radio de la pista y vuelva a pasar por encima, se abrira de nuevo.
    this->estaba_en_pista_oculta = true;
    this->cooldown_reabrir_pista = 0.6;
    if (MounstruoPersecutorController* mounstruo = resolver_mounstruo()) {
        mounstruo->pausar_persecucion(false);
    }
    mostrar_mensaje_feedback(String("Saliste del puzzle. Puedes volver a acercarte a la pista cuando quieras."));
}

void Habitacion3Controller::reiniciar_habitacion_desde_cero(const String& motivo, bool eliminar_pistas_hab3) {
    // Si el monstruo atrapo a la detective, eliminamos del Designar::AVLTree global
    // (VisorPistasController / GestorPistasVisuales) UNICAMENTE las pistas
    // recolectadas en habitacion3, conservando intactas las de habitacion1,
    // habitacion2 y habitacion4.
    if (eliminar_pistas_hab3) {
        String culpable_gd = obtener_culpable_actual();
        CharString culpable_utf8 = culpable_gd.utf8();
        std::string culpable_std(culpable_utf8.get_data() ? culpable_utf8.get_data() : "damian");

        Designar::DynArray<std::string> pistasHab3ParaEliminar =
            this->estado.obtenerNombresPistasHabitacion3ParaEliminar(culpable_std);
        if (!pistasHab3ParaEliminar.is_empty()) {
            if (VisorPistasController* visor = resolver_visor()) {
                visor->eliminar_pistas_visuales_por_lista(pistasHab3ParaEliminar);
            }
        }
    }

    this->estado.reiniciar();
    this->estaba_en_pista_oculta = false;
    this->cooldown_reabrir_pista = 0.0;
    this->estrella_en_vuelo = false;
    this->estrella_desvaneciendo = false;
    this->tiempo_fade_estrella = 0.0;

    if (this->sprite_estrella_proyectil != nullptr) {
        this->sprite_estrella_proyectil->set_visible(false);
    }

    if (Node2D* jugador = resolver_jugador()) {
        jugador->set_global_position(this->spawn_jugador);
    }

    // Restauramos el sprite a `detective caminando`
    if (Sprite2D* sp = resolver_sprite_jugador()) {
        ResourceLoader* loader = ResourceLoader::get_singleton();
        if (loader != nullptr && loader->exists(this->ruta_sprite_normal)) {
            Ref<Texture2D> tex = loader->load(this->ruta_sprite_normal);
            if (tex.is_valid()) {
                sp->set_texture(tex);
            }
        }
    }

    this->parpadeo_linterna.reiniciar();
    if (HaloAtmosferaController* halo = resolver_halo()) {
        halo->establecer_halo_jugador_apagado(false);
        halo->activar_linterna_led(false);
        halo->activar_halo_mounstruo(false);
    }

    if (MounstruoPersecutorController* mounstruo = resolver_mounstruo()) {
        mounstruo->reiniciar_oculto();
    }

    actualizar_hud_estrellas();
    actualizar_visibilidad_objetos();
    actualizar_visibilidad_siguiente_habitacion();
    mostrar_mensaje_feedback(motivo);
}

void Habitacion3Controller::_on_siguiente_habitacion_pressed() {
    if (!this->estado.estaHabitacion3Completa()) {
        return;
    }
    if (GameBridge* bridge = resolver_bridge()) {
        bridge->mark_room_resolved(3);
        bridge->set_current_room_id(4);
        bridge->save_progress();
    }
    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->ruta_siguiente_escena.is_empty()) {
        tree->change_scene_to_file(this->ruta_siguiente_escena);
    }
}

// ---- Getters / Setters ----
void Habitacion3Controller::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath Habitacion3Controller::get_player_path() const { return this->player_path; }

void Habitacion3Controller::set_player_sprite_path(const NodePath& path) { this->player_sprite_path = path; }
NodePath Habitacion3Controller::get_player_sprite_path() const { return this->player_sprite_path; }

void Habitacion3Controller::set_mounstruo_path(const NodePath& path) { this->mounstruo_path = path; }
NodePath Habitacion3Controller::get_mounstruo_path() const { return this->mounstruo_path; }

void Habitacion3Controller::set_walls_body_path(const NodePath& path) { this->walls_body_path = path; }
NodePath Habitacion3Controller::get_walls_body_path() const { return this->walls_body_path; }

void Habitacion3Controller::set_aviso_node_path(const NodePath& path) { this->aviso_node_path = path; }
NodePath Habitacion3Controller::get_aviso_node_path() const { return this->aviso_node_path; }

void Habitacion3Controller::set_pista_oculta_node_path(const NodePath& path) { this->pista_oculta_node_path = path; }
NodePath Habitacion3Controller::get_pista_oculta_node_path() const { return this->pista_oculta_node_path; }

void Habitacion3Controller::set_reloj_node_path(const NodePath& path) { this->reloj_node_path = path; }
NodePath Habitacion3Controller::get_reloj_node_path() const { return this->reloj_node_path; }

void Habitacion3Controller::set_guante_node_path(const NodePath& path) { this->guante_node_path = path; }
NodePath Habitacion3Controller::get_guante_node_path() const { return this->guante_node_path; }

void Habitacion3Controller::set_llave_node_path(const NodePath& path) { this->llave_node_path = path; }
NodePath Habitacion3Controller::get_llave_node_path() const { return this->llave_node_path; }

void Habitacion3Controller::set_perfume_node_path(const NodePath& path) { this->perfume_node_path = path; }
NodePath Habitacion3Controller::get_perfume_node_path() const { return this->perfume_node_path; }

void Habitacion3Controller::set_huellas_node_path(const NodePath& path) { this->huellas_node_path = path; }
NodePath Habitacion3Controller::get_huellas_node_path() const { return this->huellas_node_path; }

void Habitacion3Controller::set_cinta_node_path(const NodePath& path) { this->cinta_node_path = path; }
NodePath Habitacion3Controller::get_cinta_node_path() const { return this->cinta_node_path; }

void Habitacion3Controller::set_halo_atmosfera_path(const NodePath& path) { this->halo_atmosfera_path = path; }
NodePath Habitacion3Controller::get_halo_atmosfera_path() const { return this->halo_atmosfera_path; }

void Habitacion3Controller::set_hud_controller_path(const NodePath& path) { this->hud_controller_path = path; }
NodePath Habitacion3Controller::get_hud_controller_path() const { return this->hud_controller_path; }

void Habitacion3Controller::set_visor_pistas_path(const NodePath& path) { this->visor_pistas_path = path; }
NodePath Habitacion3Controller::get_visor_pistas_path() const { return this->visor_pistas_path; }

void Habitacion3Controller::set_puzzle_instantanea_path(const NodePath& path) { this->puzzle_instantanea_path = path; }
NodePath Habitacion3Controller::get_puzzle_instantanea_path() const { return this->puzzle_instantanea_path; }

void Habitacion3Controller::set_minijuego_memory_path(const NodePath& path) { this->minijuego_memory_path = path; }
NodePath Habitacion3Controller::get_minijuego_memory_path() const { return this->minijuego_memory_path; }

void Habitacion3Controller::set_feedback_label_path(const NodePath& path) { this->feedback_label_path = path; }
NodePath Habitacion3Controller::get_feedback_label_path() const { return this->feedback_label_path; }

void Habitacion3Controller::set_game_bridge_path(const NodePath& path) { this->game_bridge_path = path; }
NodePath Habitacion3Controller::get_game_bridge_path() const { return this->game_bridge_path; }

void Habitacion3Controller::set_siguiente_habitacion_button_path(const NodePath& path) {
    this->siguiente_habitacion_button_path = path;
}
NodePath Habitacion3Controller::get_siguiente_habitacion_button_path() const {
    return this->siguiente_habitacion_button_path;
}

void Habitacion3Controller::set_contenedor_estrellas_path(const NodePath& path) {
    this->contenedor_estrellas_path = path;
}
NodePath Habitacion3Controller::get_contenedor_estrellas_path() const {
    return this->contenedor_estrellas_path;
}

void Habitacion3Controller::set_ruta_siguiente_escena(const String& ruta) {
    this->ruta_siguiente_escena = ruta;
}
String Habitacion3Controller::get_ruta_siguiente_escena() const {
    return this->ruta_siguiente_escena;
}
