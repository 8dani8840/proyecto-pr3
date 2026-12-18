#include "HaloAtmosferaController.hpp"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
HaloAtmosferaController::HaloAtmosferaController() {
    this->player_path = NodePath();
    this->monster_path = NodePath();
    this->radio_interior = 0.20f;
    this->radio_exterior = 0.62f;
    this->intensidad_oscuridad = 0.68f;

    // Tono rosa / morado claro LED cuando el jugador activa "Usar linterna"
    // y aclarado ambiental minimo del 2% (0.02) para el resto de la sala.
    this->linterna_led_activa = false;
    this->halo_jugador_apagado = false;
    this->aclarado_ambiental_linterna = 0.02f;
    this->color_linterna_led = Color(0.92f, 0.50f, 1.0f, 1.0f);

    // Ventana limpia para `mounstruo`: sin tinte rojo intenso (intensidad_glow = 0.0)
    // para que se vea nitida la textura res://assets/mounstruo.png sin saturacion.
    this->halo_mounstruo_activo = false;
    this->radio_mounstruo = 0.09f;
    this->intensidad_glow_mounstruo = 0.0f;
    this->color_halo_mounstruo = Color(0.95f, 0.22f, 0.34f, 1.0f);
}

void HaloAtmosferaController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_player_path", "path"), &HaloAtmosferaController::set_player_path);
    ClassDB::bind_method(D_METHOD("get_player_path"), &HaloAtmosferaController::get_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "player_path"),
                 "set_player_path", "get_player_path");

    ClassDB::bind_method(D_METHOD("set_monster_path", "path"), &HaloAtmosferaController::set_monster_path);
    ClassDB::bind_method(D_METHOD("get_monster_path"), &HaloAtmosferaController::get_monster_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "monster_path"),
                 "set_monster_path", "get_monster_path");

    ClassDB::bind_method(D_METHOD("set_radio_interior", "r"), &HaloAtmosferaController::set_radio_interior);
    ClassDB::bind_method(D_METHOD("get_radio_interior"), &HaloAtmosferaController::get_radio_interior);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_interior", PROPERTY_HINT_RANGE, "0.03,0.6,0.01"),
                 "set_radio_interior", "get_radio_interior");

    ClassDB::bind_method(D_METHOD("set_radio_exterior", "r"), &HaloAtmosferaController::set_radio_exterior);
    ClassDB::bind_method(D_METHOD("get_radio_exterior"), &HaloAtmosferaController::get_radio_exterior);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_exterior", PROPERTY_HINT_RANGE, "0.08,1.2,0.01"),
                 "set_radio_exterior", "get_radio_exterior");

    ClassDB::bind_method(D_METHOD("set_intensidad_oscuridad", "val"),
                         &HaloAtmosferaController::set_intensidad_oscuridad);
    ClassDB::bind_method(D_METHOD("get_intensidad_oscuridad"),
                         &HaloAtmosferaController::get_intensidad_oscuridad);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "intensidad_oscuridad", PROPERTY_HINT_RANGE, "0.1,0.98,0.01"),
                 "set_intensidad_oscuridad", "get_intensidad_oscuridad");

    ClassDB::bind_method(D_METHOD("set_aclarado_ambiental_linterna", "val"),
                         &HaloAtmosferaController::set_aclarado_ambiental_linterna);
    ClassDB::bind_method(D_METHOD("get_aclarado_ambiental_linterna"),
                         &HaloAtmosferaController::get_aclarado_ambiental_linterna);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "aclarado_ambiental_linterna", PROPERTY_HINT_RANGE, "0.0,0.25,0.005"),
                 "set_aclarado_ambiental_linterna", "get_aclarado_ambiental_linterna");

    ClassDB::bind_method(D_METHOD("set_color_linterna_led", "color"),
                         &HaloAtmosferaController::set_color_linterna_led);
    ClassDB::bind_method(D_METHOD("get_color_linterna_led"),
                         &HaloAtmosferaController::get_color_linterna_led);
    ADD_PROPERTY(PropertyInfo(Variant::COLOR, "color_linterna_led"),
                 "set_color_linterna_led", "get_color_linterna_led");

    ClassDB::bind_method(D_METHOD("set_radio_mounstruo", "r"), &HaloAtmosferaController::set_radio_mounstruo);
    ClassDB::bind_method(D_METHOD("get_radio_mounstruo"), &HaloAtmosferaController::get_radio_mounstruo);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "radio_mounstruo", PROPERTY_HINT_RANGE, "0.03,0.45,0.01"),
                 "set_radio_mounstruo", "get_radio_mounstruo");

    ClassDB::bind_method(D_METHOD("set_intensidad_glow_mounstruo", "val"),
                         &HaloAtmosferaController::set_intensidad_glow_mounstruo);
    ClassDB::bind_method(D_METHOD("get_intensidad_glow_mounstruo"),
                         &HaloAtmosferaController::get_intensidad_glow_mounstruo);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "intensidad_glow_mounstruo", PROPERTY_HINT_RANGE, "0.0,0.4,0.01"),
                 "set_intensidad_glow_mounstruo", "get_intensidad_glow_mounstruo");

    ClassDB::bind_method(D_METHOD("set_color_halo_mounstruo", "color"),
                         &HaloAtmosferaController::set_color_halo_mounstruo);
    ClassDB::bind_method(D_METHOD("get_color_halo_mounstruo"),
                         &HaloAtmosferaController::get_color_halo_mounstruo);
    ADD_PROPERTY(PropertyInfo(Variant::COLOR, "color_halo_mounstruo"),
                 "set_color_halo_mounstruo", "get_color_halo_mounstruo");

    ClassDB::bind_method(D_METHOD("activar_linterna_led", "activa"),
                         &HaloAtmosferaController::activar_linterna_led);
    ClassDB::bind_method(D_METHOD("esta_linterna_led_activa"),
                         &HaloAtmosferaController::esta_linterna_led_activa);
    ClassDB::bind_method(D_METHOD("establecer_halo_jugador_apagado", "apagado"),
                         &HaloAtmosferaController::establecer_halo_jugador_apagado);
    ClassDB::bind_method(D_METHOD("esta_halo_jugador_apagado"),
                         &HaloAtmosferaController::esta_halo_jugador_apagado);
    ClassDB::bind_method(D_METHOD("activar_halo_mounstruo", "activo"),
                         &HaloAtmosferaController::activar_halo_mounstruo);
    ClassDB::bind_method(D_METHOD("esta_halo_mounstruo_activo"),
                         &HaloAtmosferaController::esta_halo_mounstruo_activo);
}

void HaloAtmosferaController::inicializar_shader_halo() {
    // Shader de atmosfera con:
    //   1) Halo radial principal centrado en el jugador (con tinte LED rosa/morado claro opcional)
    //   2) Aro luminoso secundario centrado en `mounstruo` cuando esta activo en habitacion3
    const char* codigo_shader = R"(
shader_type canvas_item;

uniform vec2 player_uv = vec2(0.5, 0.5);
uniform float inner_radius = 0.20;
uniform float outer_radius = 0.62;
uniform float darkness = 0.68;
uniform float aspect_ratio = 1.7777;

uniform bool led_active = false;
uniform bool player_halo_off = false;
uniform float led_ambient_lift = 0.02;
uniform vec4 led_color = vec4(0.92, 0.50, 1.0, 1.0);

uniform bool monster_active = false;
uniform vec2 monster_uv = vec2(-2.0, -2.0);
uniform float monster_radius = 0.09;
uniform float monster_glow_strength = 0.0;
uniform vec4 monster_color = vec4(0.95, 0.22, 0.34, 1.0);

void fragment() {
    vec2 diff_p = UV - player_uv;
    diff_p.x *= aspect_ratio;
    float dist_p = length(diff_p);

    // Si la linterna falla por parpadeo (player_halo_off), el jugador queda
    // completamente sin aro de luz (a oscuras) durante ese lapso intermitente.
    float eff_inner = led_active ? (inner_radius * 1.25) : inner_radius;
    float eff_outer = led_active ? (outer_radius * 1.20) : outer_radius;
    float halo_mask = player_halo_off ? 1.0 : smoothstep(eff_inner, eff_outer, dist_p);

    // Ventana de visibilidad limpia sobre `mounstruo` (sin tinte rojo por defecto)
    float monster_glow = 0.0;
    if (monster_active) {
        vec2 diff_m = UV - monster_uv;
        diff_m.x *= aspect_ratio;
        float dist_m = length(diff_m);
        float monster_clear = smoothstep(monster_radius * 0.55, monster_radius * 1.35, dist_m);
        halo_mask = min(halo_mask, monster_clear);
        // Solo dibuja tinte si monster_glow_strength > 0.0 (por defecto 0.0 para no tapar el sprite)
        if (monster_glow_strength > 0.001) {
            monster_glow = (1.0 - smoothstep(monster_radius * 0.40, monster_radius * 1.20, dist_m)) * monster_glow_strength;
        }
    }

    vec2 edge = abs(UV - vec2(0.5)) * 2.0;
    float edge_vignette = smoothstep(0.65, 1.35, length(edge)) * 0.25;
    float dark_alpha = clamp((halo_mask * darkness) + edge_vignette, 0.0, 0.985);

    // Al encender la linterna LED (y sin falla de parpadeo), aclara 2% el ambiente
    if (led_active && !player_halo_off) {
        dark_alpha = max(0.0, dark_alpha - led_ambient_lift);
    }

    // Efecto linterna LED rosa/morado claro alrededor del jugador cuando no esta apagada
    float led_glow = 0.0;
    if (led_active && !player_halo_off) {
        led_glow = (1.0 - smoothstep(eff_inner * 0.25, eff_outer * 0.72, dist_p)) * 0.28;
    }

    vec3 base_rgb = vec3(0.02, 0.015, 0.04);
    float total_alpha = clamp(dark_alpha + led_glow + monster_glow, 0.0, 0.97);
    vec3 final_rgb = base_rgb;

    if (total_alpha > 0.001) {
        final_rgb = (base_rgb * dark_alpha + led_color.rgb * led_glow + monster_color.rgb * monster_glow) / total_alpha;
    }

    COLOR = vec4(final_rgb, total_alpha);
}
)";

    Ref<Shader> shader;
    shader.instantiate();
    shader->set_code(String(codigo_shader));

    this->material_halo.instantiate();
    this->material_halo->set_shader(shader);
    sincronizar_parametros_shader();

    set_material(this->material_halo);
}

void HaloAtmosferaController::sincronizar_parametros_shader() {
    if (this->material_halo.is_null()) {
        return;
    }
    this->material_halo->set_shader_parameter("inner_radius", this->radio_interior);
    this->material_halo->set_shader_parameter("outer_radius", this->radio_exterior);
    this->material_halo->set_shader_parameter("darkness", this->intensidad_oscuridad);
    this->material_halo->set_shader_parameter("led_active", this->linterna_led_activa);
    this->material_halo->set_shader_parameter("player_halo_off", this->halo_jugador_apagado);
    this->material_halo->set_shader_parameter("led_ambient_lift", this->aclarado_ambiental_linterna);
    this->material_halo->set_shader_parameter("led_color", this->color_linterna_led);
    this->material_halo->set_shader_parameter("monster_active", this->halo_mounstruo_activo);
    this->material_halo->set_shader_parameter("monster_radius", this->radio_mounstruo);
    this->material_halo->set_shader_parameter("monster_glow_strength", this->intensidad_glow_mounstruo);
    this->material_halo->set_shader_parameter("monster_color", this->color_halo_mounstruo);
}

void HaloAtmosferaController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    set_anchors_preset(Control::PRESET_FULL_RECT);
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    set_color(Color(1.0f, 1.0f, 1.0f, 1.0f));

    inicializar_shader_halo();
}

Node2D* HaloAtmosferaController::resolver_jugador() const {
    if (this->player_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<Node2D>(get_node_or_null(this->player_path));
}

Node2D* HaloAtmosferaController::resolver_mounstruo() const {
    if (this->monster_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<Node2D>(get_node_or_null(this->monster_path));
}

void HaloAtmosferaController::_process(double /*delta*/) {
    if (Engine::get_singleton()->is_editor_hint() || this->material_halo.is_null()) {
        return;
    }

    Viewport* vp = get_viewport();
    Node2D* jugador = resolver_jugador();
    if (vp == nullptr || jugador == nullptr) {
        return;
    }

    Rect2 rect_vp = vp->get_visible_rect();
    Vector2 tam_vp = rect_vp.size;
    if (tam_vp.x <= 1.0f || tam_vp.y <= 1.0f) {
        return;
    }

    // Proyectamos la posicion mundial del jugador a coordenadas normalizadas [0..1] de pantalla
    Transform2D canvas_xform = vp->get_canvas_transform();
    Vector2 pos_pantalla = canvas_xform.xform(jugador->get_global_position());
    Vector2 uv_jugador(pos_pantalla.x / tam_vp.x, pos_pantalla.y / tam_vp.y);

    this->material_halo->set_shader_parameter("player_uv", uv_jugador);
    this->material_halo->set_shader_parameter("aspect_ratio", tam_vp.x / tam_vp.y);

    // Si `mounstruo` esta activo y visible, actualizamos tambien su UV para su aro propio
    Node2D* mounstruo = resolver_mounstruo();
    bool mostrar_aro_mounstruo =
        this->halo_mounstruo_activo && mounstruo != nullptr && mounstruo->is_visible();
    this->material_halo->set_shader_parameter("monster_active", mostrar_aro_mounstruo);
    if (mostrar_aro_mounstruo) {
        Vector2 pos_m = canvas_xform.xform(mounstruo->get_global_position());
        Vector2 uv_m(pos_m.x / tam_vp.x, pos_m.y / tam_vp.y);
        this->material_halo->set_shader_parameter("monster_uv", uv_m);
    }
}

void HaloAtmosferaController::activar_linterna_led(bool activa) {
    this->linterna_led_activa = activa;
    if (!activa) {
        this->halo_jugador_apagado = false;
    }
    sincronizar_parametros_shader();
}

bool HaloAtmosferaController::esta_linterna_led_activa() const {
    return this->linterna_led_activa;
}

void HaloAtmosferaController::establecer_halo_jugador_apagado(bool apagado) {
    if (this->halo_jugador_apagado == apagado) {
        return;
    }
    this->halo_jugador_apagado = apagado;
    sincronizar_parametros_shader();
}

bool HaloAtmosferaController::esta_halo_jugador_apagado() const {
    return this->halo_jugador_apagado;
}

void HaloAtmosferaController::activar_halo_mounstruo(bool activo) {
    this->halo_mounstruo_activo = activo;
    sincronizar_parametros_shader();
}

bool HaloAtmosferaController::esta_halo_mounstruo_activo() const {
    return this->halo_mounstruo_activo;
}

// ---- Getters / Setters ----
void HaloAtmosferaController::set_player_path(const NodePath& path) { this->player_path = path; }
NodePath HaloAtmosferaController::get_player_path() const { return this->player_path; }

void HaloAtmosferaController::set_monster_path(const NodePath& path) { this->monster_path = path; }
NodePath HaloAtmosferaController::get_monster_path() const { return this->monster_path; }

void HaloAtmosferaController::set_radio_interior(float r) {
    this->radio_interior = r;
    sincronizar_parametros_shader();
}
float HaloAtmosferaController::get_radio_interior() const { return this->radio_interior; }

void HaloAtmosferaController::set_radio_exterior(float r) {
    this->radio_exterior = r;
    sincronizar_parametros_shader();
}
float HaloAtmosferaController::get_radio_exterior() const { return this->radio_exterior; }

void HaloAtmosferaController::set_intensidad_oscuridad(float val) {
    this->intensidad_oscuridad = val;
    sincronizar_parametros_shader();
}
float HaloAtmosferaController::get_intensidad_oscuridad() const { return this->intensidad_oscuridad; }

void HaloAtmosferaController::set_aclarado_ambiental_linterna(float val) {
    this->aclarado_ambiental_linterna = (val >= 0.0f) ? val : 0.0f;
    sincronizar_parametros_shader();
}
float HaloAtmosferaController::get_aclarado_ambiental_linterna() const {
    return this->aclarado_ambiental_linterna;
}

void HaloAtmosferaController::set_color_linterna_led(const Color& color) {
    this->color_linterna_led = color;
    sincronizar_parametros_shader();
}
Color HaloAtmosferaController::get_color_linterna_led() const { return this->color_linterna_led; }

void HaloAtmosferaController::set_radio_mounstruo(float r) {
    this->radio_mounstruo = r;
    sincronizar_parametros_shader();
}
float HaloAtmosferaController::get_radio_mounstruo() const { return this->radio_mounstruo; }

void HaloAtmosferaController::set_intensidad_glow_mounstruo(float val) {
    this->intensidad_glow_mounstruo = (val >= 0.0f) ? val : 0.0f;
    sincronizar_parametros_shader();
}
float HaloAtmosferaController::get_intensidad_glow_mounstruo() const {
    return this->intensidad_glow_mounstruo;
}

void HaloAtmosferaController::set_color_halo_mounstruo(const Color& color) {
    this->color_halo_mounstruo = color;
    sincronizar_parametros_shader();
}
Color HaloAtmosferaController::get_color_halo_mounstruo() const { return this->color_halo_mounstruo; }
