#include "MounstruoPersecutorController.hpp"

#include <godot_cpp/classes/collision_shape2d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/color.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MounstruoPersecutorController::MounstruoPersecutorController() {
    this->player_path = NodePath();
    this->ruta_textura_mounstruo = String("res://assets/mounstruo.png");
    // Velocidad aumentada (126.0f -> 148.0f) para volver al monstruo mas
    // amenazante en los pasillos estrechos de habitacion3, manteniendo
    // ruta BFS con Designar::DynQueue/DynArray y pausa en minijuegos/pausa.
    this->velocidad_persecucion = 148.0f;
    this->altura_objetivo_sprite = 72.0f; // Altura visual ajustada a los pasillos de habitacion3

    this->activo = false;
    this->pausado = false;
    this->desvaneciendo = false;
    this->tiempo_desvanecimiento = 0.0;
    this->duracion_desvanecimiento = 0.55;
    this->tiempo_recalculo_bfs = 0.0;

    this->posicion_inicio = Vector2(64.0f, 668.0f);
    this->objetivo_actual_bfs = Vector2(64.0f, 668.0f);
    this->posicion_anterior_fisica = Vector2(64.0f, 668.0f);
    this->tiempo_sin_avance = 0.0;
    this->sprite_mounstruo = nullptr;
}

void MounstruoPersecutorController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_player_path", "path"),
                         &MounstruoPersecutorController::set_player_path);
    ClassDB::bind_method(D_METHOD("get_player_path"),
                         &MounstruoPersecutorController::get_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"),
                 "set_player_path", "get_player_path");

    ClassDB::bind_method(D_METHOD("set_ruta_textura_mounstruo", "ruta"),
                         &MounstruoPersecutorController::set_ruta_textura_mounstruo);
    ClassDB::bind_method(D_METHOD("get_ruta_textura_mounstruo"),
                         &MounstruoPersecutorController::get_ruta_textura_mounstruo);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_textura_mounstruo"),
                 "set_ruta_textura_mounstruo", "get_ruta_textura_mounstruo");

    ClassDB::bind_method(D_METHOD("set_velocidad_persecucion", "vel"),
                         &MounstruoPersecutorController::set_velocidad_persecucion);
    ClassDB::bind_method(D_METHOD("get_velocidad_persecucion"),
                         &MounstruoPersecutorController::get_velocidad_persecucion);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "velocidad_persecucion", PROPERTY_HINT_RANGE, "40,220,2"),
                 "set_velocidad_persecucion", "get_velocidad_persecucion");

    ClassDB::bind_method(D_METHOD("set_altura_objetivo_sprite", "altura"),
                         &MounstruoPersecutorController::set_altura_objetivo_sprite);
    ClassDB::bind_method(D_METHOD("get_altura_objetivo_sprite"),
                         &MounstruoPersecutorController::get_altura_objetivo_sprite);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "altura_objetivo_sprite", PROPERTY_HINT_RANGE, "32,160,2"),
                 "set_altura_objetivo_sprite", "get_altura_objetivo_sprite");

    ClassDB::bind_method(D_METHOD("pausar_persecucion", "estado_pausa"),
                         &MounstruoPersecutorController::pausar_persecucion);
    ClassDB::bind_method(D_METHOD("iniciar_desvanecimiento_y_reaparicion"),
                         &MounstruoPersecutorController::iniciar_desvanecimiento_y_reaparicion);
    ClassDB::bind_method(D_METHOD("reiniciar_oculto"),
                         &MounstruoPersecutorController::reiniciar_oculto);
}

Node2D* MounstruoPersecutorController::resolver_jugador() const {
    if (this->player_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

void MounstruoPersecutorController::asegurar_visual_mounstruo() {
    // 1. Buscamos el Sprite2D hijo en escena; si no existe, lo creamos dinamicamente
    if (this->sprite_mounstruo == nullptr) {
        this->sprite_mounstruo = Object::cast_to<Sprite2D>(get_node_or_null(NodePath("Sprite2D")));
    }
    if (this->sprite_mounstruo == nullptr) {
        this->sprite_mounstruo = memnew(Sprite2D);
        this->sprite_mounstruo->set_name("Sprite2D");
        add_child(this->sprite_mounstruo);
    }

    // 2. Cargamos la textura real res://assets/mounstruo.png:
    //    - Primero mediante ResourceLoader (cuando Godot ya genero el .import).
    //    - Si aun no existe .import, cargamos el PNG directo desde disco con Image::load_from_file
    //      para que `mounstruo` NUNCA aparezca vacio ni con cuadro por defecto.
    Ref<Texture2D> tex_real;
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && !this->ruta_textura_mounstruo.is_empty() &&
        loader->exists(this->ruta_textura_mounstruo)) {
        Ref<Resource> res = loader->load(this->ruta_textura_mounstruo);
        tex_real = res;
    }

    if (tex_real.is_null() && !this->ruta_textura_mounstruo.is_empty()) {
        ProjectSettings* settings = ProjectSettings::get_singleton();
        if (settings != nullptr) {
            String ruta_absoluta = settings->globalize_path(this->ruta_textura_mounstruo);
            Ref<Image> img_disco = Image::load_from_file(ruta_absoluta);
            if (img_disco.is_valid() && !img_disco->is_empty()) {
                tex_real = ImageTexture::create_from_image(img_disco);
            }
        }
    }

    if (tex_real.is_valid()) {
        this->sprite_mounstruo->set_texture(tex_real);
        // Ajustamos la escala proporcionalmente a la altura real del PNG (ej. 2348x1728 -> ~98x72 px)
        int alto_px = tex_real->get_height();
        if (alto_px > 0) {
            float factor = this->altura_objetivo_sprite / static_cast<float>(alto_px);
            this->sprite_mounstruo->set_scale(Vector2(factor, factor));
        }
        this->sprite_mounstruo->set_visible(true);
        return;
    }

    if (this->sprite_mounstruo->get_texture().is_null()) {
        const int tam = 48;
        Ref<Image> img = Image::create_empty(tam, tam, false, Image::FORMAT_RGBA8);
        img->fill(Color(0.0f, 0.0f, 0.0f, 0.0f));
        for (int y = 0; y < tam; ++y) {
            for (int x = 0; x < tam; ++x) {
                float dx = (static_cast<float>(x) - 24.0f) / 18.0f;
                float dy = (static_cast<float>(y) - 24.0f) / 20.0f;
                float d2 = (dx * dx) + (dy * dy);
                if (d2 <= 1.0f) {
                    // Cuerpo sombrio con borde rojo tenue
                    Color c = (d2 > 0.72f) ? Color(0.55f, 0.08f, 0.16f, 0.90f)
                                           : Color(0.08f, 0.03f, 0.10f, 0.96f);
                    img->set_pixel(x, y, c);
                }
            }
        }
        // Ojos brillantes rojos para distinguirlo en los pasillos
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                img->set_pixel(17 + dx, 20 + dy, Color(1.0f, 0.22f, 0.28f, 1.0f));
                img->set_pixel(31 + dx, 20 + dy, Color(1.0f, 0.22f, 0.28f, 1.0f));
            }
        }
        Ref<ImageTexture> tex_proc = ImageTexture::create_from_image(img);
        this->sprite_mounstruo->set_texture(tex_proc);
    }
}

void MounstruoPersecutorController::actualizar_colision_fisica(bool habilitada) {
    // Desactivamos el CollisionShape2D cuando el monstruo esta oculto para que
    // JAMAS atrape fisicamente al jugador (Elara) en el punto de spawn (64, 668).
    if (CollisionShape2D* col = Object::cast_to<CollisionShape2D>(get_node_or_null(NodePath("CollisionShape2D")))) {
        col->set_disabled(!habilitada);
    }
}

void MounstruoPersecutorController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Capa 2 para el monstruo y mascara 1 para que colisione solo con Walls (capa 1),
    // sin bloquear fisicamente el CharacterBody2D de Elara (capa 1, mascara 1).
    set_collision_layer(2);
    set_collision_mask(1);

    asegurar_visual_mounstruo();
    reiniciar_oculto();
}

void MounstruoPersecutorController::activar_en_posicion(const Vector2& pos_inicial) {
    this->posicion_inicio = pos_inicial;
    this->objetivo_actual_bfs = pos_inicial;
    this->posicion_anterior_fisica = pos_inicial;
    this->tiempo_sin_avance = 0.0;
    this->activo = true;
    this->pausado = false;
    this->desvaneciendo = false;
    this->tiempo_desvanecimiento = 0.0;
    this->tiempo_recalculo_bfs = 0.0;

    set_global_position(pos_inicial);
    set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
    actualizar_colision_fisica(true);
    set_visible(true);
}

void MounstruoPersecutorController::pausar_persecucion(bool estado_pausa) {
    this->pausado = estado_pausa;
    if (estado_pausa) {
        set_velocity(Vector2(0.0f, 0.0f));
    }
}

void MounstruoPersecutorController::iniciar_desvanecimiento_y_reaparicion() {
    if (!this->activo || this->desvaneciendo) {
        return;
    }
    this->desvaneciendo = true;
    this->tiempo_desvanecimiento = 0.0;
    set_velocity(Vector2(0.0f, 0.0f));
}

void MounstruoPersecutorController::reiniciar_oculto() {
    this->activo = false;
    this->pausado = false;
    this->desvaneciendo = false;
    this->tiempo_desvanecimiento = 0.0;
    this->tiempo_recalculo_bfs = 0.0;

    set_velocity(Vector2(0.0f, 0.0f));
    set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
    actualizar_colision_fisica(false);
    set_visible(false);
}

void MounstruoPersecutorController::_physics_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint() || !this->activo) {
        return;
    }

    // 1. Si esta desvaneciendose tras ser golpeado por una estrella `oportunidad`,
    //    bajamos su opacidad suavemente y luego reaparece donde comenzo.
    if (this->desvaneciendo) {
        this->tiempo_desvanecimiento = this->tiempo_desvanecimiento + delta;
        double progreso = this->tiempo_desvanecimiento / this->duracion_desvanecimiento;
        if (progreso >= 1.0) {
            this->desvaneciendo = false;
            this->tiempo_desvanecimiento = 0.0;
            this->tiempo_recalculo_bfs = 0.0;
            set_global_position(this->posicion_inicio);
            set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
        } else {
            float alpha = static_cast<float>(1.0 - progreso);
            set_modulate(Color(1.0f, 0.75f, 1.0f, alpha));
        }
        return;
    }

    // 2. Si esta pausado (por ejemplo durante el puzzle de `instantanea`), no avanza
    if (this->pausado) {
        set_velocity(Vector2(0.0f, 0.0f));
        return;
    }

    Node2D* jugador = resolver_jugador();
    if (jugador == nullptr) {
        return;
    }

    Vector2 pos_actual = get_global_position();
    Vector2 pos_jugador = jugador->get_global_position();
    float dist_jugador = pos_actual.distance_to(pos_jugador);

    // 3. Persecucion fluida sin quedar trabado frente al jugador ni en esquinas:
    //    - Si hay linea directa sin muros (ej. Elara encara y camina hacia el monstruo),
    //      apuntamos directamente a la posicion real del jugador para atraparla sin dudas.
    //    - Si hay muros entre ambos, usamos BFS (Designar::DynQueue + DynArray).
    bool linea_directa = (dist_jugador <= 160.0f) &&
                         this->mapa_pasillos.tieneLineaDirectaSinMuros(
                             pos_actual.x, pos_actual.y,
                             pos_jugador.x, pos_jugador.y,
                             10.0f
                         );

    Vector2 objetivo_movimiento = pos_jugador;
    if (!linea_directa) {
        this->tiempo_recalculo_bfs = this->tiempo_recalculo_bfs - delta;
        if (this->tiempo_recalculo_bfs <= 0.0 ||
            pos_actual.distance_to(this->objetivo_actual_bfs) < 8.0f) {
            this->tiempo_recalculo_bfs = 0.10;
            Punto2DHab3 siguiente = this->mapa_pasillos.calcularSiguientePasoBFS(
                pos_actual.x, pos_actual.y, pos_jugador.x, pos_jugador.y
            );
            this->objetivo_actual_bfs = Vector2(siguiente.x, siguiente.y);
        }
        objetivo_movimiento = this->objetivo_actual_bfs;
    } else {
        this->objetivo_actual_bfs = pos_jugador;
        this->tiempo_recalculo_bfs = 0.0;
    }

    // 4. Recuperacion anti-atasco en esquinas: si move_and_slide casi no avanzo,
    //    reorientamos hacia el centro de la celda libre mas cercana del pasillo.
    if (this->tiempo_sin_avance >= 0.12 && !linea_directa) {
        Punto2DHab3 centro_libre =
            this->mapa_pasillos.obtenerCentroCeldaLibreCercana(pos_actual.x, pos_actual.y);
        objetivo_movimiento = Vector2(centro_libre.x, centro_libre.y);
        this->tiempo_recalculo_bfs = 0.0;
    }

    Vector2 direccion = objetivo_movimiento - pos_actual;
    if (direccion.length() < 4.0f) {
        direccion = pos_jugador - pos_actual;
    }

    if (direccion.length() > 0.5f) {
        direccion = direccion.normalized();
        if (this->sprite_mounstruo != nullptr) {
            if (direccion.x < -0.05f) {
                this->sprite_mounstruo->set_flip_h(true);
            } else if (direccion.x > 0.05f) {
                this->sprite_mounstruo->set_flip_h(false);
            }
        }
        set_velocity(direccion * this->velocidad_persecucion);
        move_and_slide();

        Vector2 pos_despues = get_global_position();
        if (pos_despues.distance_to(this->posicion_anterior_fisica) < 0.6f) {
            this->tiempo_sin_avance = this->tiempo_sin_avance + delta;
        } else {
            this->tiempo_sin_avance = 0.0;
        }
        this->posicion_anterior_fisica = pos_despues;
    } else {
        set_velocity(Vector2(0.0f, 0.0f));
        this->tiempo_sin_avance = 0.0;
    }
}

bool MounstruoPersecutorController::esta_activo() const { return this->activo; }
bool MounstruoPersecutorController::esta_pausado() const { return this->pausado; }
bool MounstruoPersecutorController::esta_desvaneciendo() const { return this->desvaneciendo; }
Vector2 MounstruoPersecutorController::obtener_posicion_inicio() const { return this->posicion_inicio; }

void MounstruoPersecutorController::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath MounstruoPersecutorController::get_player_path() const { return this->player_path; }

void MounstruoPersecutorController::set_ruta_textura_mounstruo(const String& ruta) {
    this->ruta_textura_mounstruo = ruta;
}
String MounstruoPersecutorController::get_ruta_textura_mounstruo() const {
    return this->ruta_textura_mounstruo;
}

void MounstruoPersecutorController::set_velocidad_persecucion(float vel) {
    this->velocidad_persecucion = vel;
}
float MounstruoPersecutorController::get_velocidad_persecucion() const {
    return this->velocidad_persecucion;
}

void MounstruoPersecutorController::set_altura_objetivo_sprite(float altura) {
    this->altura_objetivo_sprite = (altura >= 24.0f) ? altura : 72.0f;
}
float MounstruoPersecutorController::get_altura_objetivo_sprite() const {
    return this->altura_objetivo_sprite;
}
