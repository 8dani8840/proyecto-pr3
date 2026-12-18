#include "MinijuegoRetratoController.hpp"

#include <cmath>
#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MinijuegoRetratoController::MinijuegoRetratoController() {
    this->ruta_imagen_retrato = String("res://assets/retrato.png");
    this->activo = false;
    this->actualizando_ui = false;
    this->cierre_pendiente = false;
    this->tiempo_shader = 0.0;
    this->temporizador_cierre = 0.0;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->marco_retrato = nullptr;
    this->rect_retrato = nullptr;
    this->label_titulo = nullptr;
    this->label_progreso = nullptr;
    this->label_estado = nullptr;
    this->boton_continuar = nullptr;
    this->boton_salir = nullptr;
    this->reproductor_fx = nullptr;

    this->sliders_controles.clear();
    this->labels_valor_controles.clear();
    this->puntos_indicadores.clear();
    this->tarjetas_controles.clear();
}

void MinijuegoRetratoController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_ruta_imagen_retrato", "ruta"),
                         &MinijuegoRetratoController::set_ruta_imagen_retrato);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_retrato"),
                         &MinijuegoRetratoController::get_ruta_imagen_retrato);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_retrato"),
                 "set_ruta_imagen_retrato", "get_ruta_imagen_retrato");

    ClassDB::bind_method(D_METHOD("iniciar_restauracion"),
                         &MinijuegoRetratoController::iniciar_restauracion);
    ClassDB::bind_method(D_METHOD("cerrar_restauracion", "cancelado"),
                         &MinijuegoRetratoController::cerrar_restauracion);
    ClassDB::bind_method(D_METHOD("esta_activo"),
                         &MinijuegoRetratoController::esta_activo);

    ClassDB::bind_method(D_METHOD("_on_slider_changed", "nuevo_valor", "indice_control"),
                         &MinijuegoRetratoController::_on_slider_changed);
    ClassDB::bind_method(D_METHOD("_on_continuar_pressed"),
                         &MinijuegoRetratoController::_on_continuar_pressed);
    ClassDB::bind_method(D_METHOD("_on_salir_pressed"),
                         &MinijuegoRetratoController::_on_salir_pressed);

    ADD_SIGNAL(MethodInfo("retrato_restaurado"));
    ADD_SIGNAL(MethodInfo("retrato_cancelado"));
}

void MinijuegoRetratoController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    set_anchors_preset(Control::PRESET_FULL_RECT);
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    set_visible(false);
}

void MinijuegoRetratoController::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint() || !this->activo) {
        return;
    }

    this->tiempo_shader = this->tiempo_shader + delta;
    if (this->material_restauracion.is_valid() && !this->restaurador.estaRestaurado()) {
        this->material_restauracion->set_shader_parameter(StringName("u_tiempo"), static_cast<float>(this->tiempo_shader));
    }

    if (this->cierre_pendiente) {
        this->temporizador_cierre = this->temporizador_cierre - delta;
        if (this->temporizador_cierre <= 0.0) {
            finalizar_y_emitir_restaurado();
        }
    }
}

void MinijuegoRetratoController::_unhandled_input(const Ref<InputEvent>& event) {
    if (!this->activo || event.is_null()) {
        return;
    }
    Ref<InputEventKey> key = event;
    if (key.is_valid() && key->is_pressed() && key->get_keycode() == KEY_ESCAPE) {
        if (this->restaurador.estaRestaurado()) {
            finalizar_y_emitir_restaurado();
        } else {
            cerrar_restauracion(true);
        }
    }
}

Ref<Texture2D> MinijuegoRetratoController::cargar_textura_retrato() const {
    if (this->ruta_imagen_retrato.is_empty()) {
        return Ref<Texture2D>();
    }

    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && loader->exists(this->ruta_imagen_retrato)) {
        Ref<Texture2D> tex = loader->load(this->ruta_imagen_retrato);
        if (tex.is_valid()) {
            return tex;
        }
    }

    ProjectSettings* ps = ProjectSettings::get_singleton();
    if (ps != nullptr) {
        Ref<Image> img = Image::load_from_file(ps->globalize_path(this->ruta_imagen_retrato));
        if (img.is_valid() && !img->is_empty()) {
            return ImageTexture::create_from_image(img);
        }
    }
    return Ref<Texture2D>();
}

Ref<AudioStreamWAV> MinijuegoRetratoController::sintetizar_tono(
    float freq_hz, float freq_armonica_hz, float duracion_seg, float amplitud) const {
    const int mix_rate = 22050;
    const int num_muestras = static_cast<int>(duracion_seg * static_cast<float>(mix_rate));
    if (num_muestras <= 0) {
        return Ref<AudioStreamWAV>();
    }

    PackedByteArray bytes;
    bytes.resize(num_muestras * 2);
    uint8_t* ptr = bytes.ptrw();

    const float dos_pi = 6.2831853f;
    for (int i = 0; i < num_muestras; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(mix_rate);
        float env = std::exp(-t * (6.5f / duracion_seg));
        float onda = std::sin(dos_pi * freq_hz * t);
        if (freq_armonica_hz > 0.0f) {
            onda = (onda * 0.65f) + (std::sin(dos_pi * freq_armonica_hz * t) * 0.35f);
        }
        float muestra = onda * env * amplitud;
        if (muestra > 1.0f) muestra = 1.0f;
        if (muestra < -1.0f) muestra = -1.0f;

        int16_t pcm = static_cast<int16_t>(muestra * 32767.0f);
        ptr[i * 2] = static_cast<uint8_t>(pcm & 0xFF);
        ptr[i * 2 + 1] = static_cast<uint8_t>((pcm >> 8) & 0xFF);
    }

    Ref<AudioStreamWAV> wav;
    wav.instantiate();
    wav->set_format(AudioStreamWAV::FORMAT_16_BITS);
    wav->set_mix_rate(mix_rate);
    wav->set_stereo(false);
    wav->set_data(bytes);
    return wav;
}

void MinijuegoRetratoController::crear_shader_restauracion() {
    if (this->material_restauracion.is_valid()) {
        return;
    }

    // Shader 2D independiente por canal de defecto:
    //   1) u_error_enfoque  -> pixelado + desenfoque de 9 muestras
    //   2) u_error_color / u_desfase_color -> canales RGB corridos + tinte/brillo alterado
    //   3) u_error_sintonia -> estatica animada, rayas horizontales y desenfoque de movimiento
    //   4) u_resuelto == 1  -> imagen original intacta sin ningun filtro
    const char* codigo_shader = R"(
shader_type canvas_item;

uniform float u_error_enfoque = 1.0;
uniform float u_error_color = 1.0;
uniform float u_desfase_color = 0.0;
uniform float u_error_sintonia = 1.0;
uniform float u_tiempo = 0.0;
uniform float u_resuelto = 0.0;

float ruido_hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}

vec4 muestrear_con_enfoque(sampler2D tex, vec2 uv, float err_enfoque) {
    if (err_enfoque <= 0.001) {
        return texture(tex, uv);
    }
    // Pixelado progresivo: de bloques gruesos (24x24) hasta nitido
    float resolucion = mix(190.0, 22.0, err_enfoque);
    vec2 uv_pix = floor(uv * resolucion) / resolucion;

    // Desenfoque 3x3 proporcional al error de enfoque
    float radio = err_enfoque * 0.016;
    vec4 acum = vec4(0.0);
    acum += texture(tex, clamp(uv_pix + vec2(-radio, -radio), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix + vec2(0.0,    -radio), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix + vec2(radio,  -radio), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix + vec2(-radio,  0.0  ), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix,                        vec2(0.001), vec2(0.999))) * 2.0;
    acum += texture(tex, clamp(uv_pix + vec2(radio,   0.0  ), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix + vec2(-radio,  radio), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix + vec2(0.0,     radio), vec2(0.001), vec2(0.999)));
    acum += texture(tex, clamp(uv_pix + vec2(radio,   radio), vec2(0.001), vec2(0.999)));
    return acum / 10.0;
}

void fragment() {
    if (u_resuelto > 0.5) {
        COLOR = texture(TEXTURE, UV);
    } else {
        vec2 uv = UV;

        // 1. Desplazamiento sutil de sintonia (rayas / desenfoque horizontal)
        if (u_error_sintonia > 0.001) {
            float banda = sin(uv.y * 95.0 + u_tiempo * 14.0) * 0.5 + 0.5;
            float desplazamiento = (ruido_hash(vec2(floor(uv.y * 70.0), floor(u_tiempo * 18.0))) - 0.5)
                                   * 0.032 * u_error_sintonia;
            uv.x = clamp(uv.x + desplazamiento * banda, 0.001, 0.999);
        }

        // 2. Muestra base con enfoque + separacion cromatica por error de color
        vec4 base_col = muestrear_con_enfoque(TEXTURE, uv, u_error_enfoque);
        vec3 rgb = base_col.rgb;

        if (u_error_color > 0.001) {
            float sep = u_desfase_color * 0.022;
            vec2 uv_r = clamp(uv + vec2(sep, 0.0), vec2(0.001), vec2(0.999));
            vec2 uv_b = clamp(uv - vec2(sep, 0.0), vec2(0.001), vec2(0.999));
            float r_canal = muestrear_con_enfoque(TEXTURE, uv_r, u_error_enfoque).r;
            float b_canal = muestrear_con_enfoque(TEXTURE, uv_b, u_error_enfoque).b;
            rgb = vec3(r_canal, rgb.g, b_canal);

            // Lavado / brillo quemado o tinte frio-calido segun el signo del desfase
            float gris = dot(rgb, vec3(0.299, 0.587, 0.114));
            rgb = mix(rgb, vec3(gris), u_error_color * 0.42);
            if (u_desfase_color > 0.0) {
                rgb = rgb * vec3(1.0 + 0.45 * u_desfase_color, 1.0 + 0.12 * u_desfase_color, 1.0 - 0.35 * u_desfase_color);
                rgb += vec3(0.18 * u_desfase_color);
            } else {
                float neg = -u_desfase_color;
                rgb = rgb * vec3(1.0 - 0.35 * neg, 1.0 + 0.10 * neg, 1.0 + 0.48 * neg);
                rgb -= vec3(0.10 * neg);
            }
        }

        // 3. Estatica, rayas horizontales y arrastre de sintonia
        if (u_error_sintonia > 0.001) {
            vec2 uv_arrastre = clamp(uv + vec2(0.014 * u_error_sintonia, 0.0), vec2(0.001), vec2(0.999));
            vec3 arrastre = muestrear_con_enfoque(TEXTURE, uv_arrastre, u_error_enfoque).rgb;
            rgb = mix(rgb, arrastre, 0.35 * u_error_sintonia);

            float grano = ruido_hash(floor(uv * vec2(180.0, 140.0)) + vec2(floor(u_tiempo * 24.0)));
            float linea = step(0.86, sin(uv.y * 210.0 + u_tiempo * 12.0) * 0.5 + 0.5);
            rgb = mix(rgb, vec3(grano), 0.38 * u_error_sintonia);
            rgb -= vec3(0.18 * linea * u_error_sintonia);
        }

        COLOR = vec4(clamp(rgb, vec3(0.0), vec3(1.0)), base_col.a);
    }
}
)";

    Ref<Shader> shader;
    shader.instantiate();
    shader->set_code(String(codigo_shader));

    this->material_restauracion.instantiate();
    this->material_restauracion->set_shader(shader);
}

void MinijuegoRetratoController::construir_ui_si_es_necesario() {
    if (this->fondo_oscuro != nullptr) {
        return;
    }

    crear_shader_restauracion();

    // Audio procedural para el leve clic de encaje y la resolucion final
    this->reproductor_fx = memnew(AudioStreamPlayer);
    this->reproductor_fx->set_name("AudioEncajeRetrato");
    this->reproductor_fx->set_volume_db(-8.0f);
    add_child(this->reproductor_fx);
    this->sonido_clic_encaje = sintetizar_tono(880.0f, 1320.0f, 0.065f, 0.45f);
    this->sonido_restaurado = sintetizar_tono(660.0f, 990.0f, 0.24f, 0.50f);

    // 1. Fondo oscuro semitransparente
    this->fondo_oscuro = memnew(ColorRect);
    this->fondo_oscuro->set_name("FondoOscuroRetrato");
    this->fondo_oscuro->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_oscuro->set_color(Color(0.02f, 0.02f, 0.04f, 0.88f));
    this->fondo_oscuro->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    add_child(this->fondo_oscuro);

    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_oscuro->add_child(centro);

    // 2. Tarjeta principal del minijuego de restauracion
    this->panel_principal = memnew(PanelContainer);
    this->panel_principal->set_custom_minimum_size(Vector2(760.0f, 620.0f));
    Ref<StyleBoxFlat> estilo_panel;
    estilo_panel.instantiate();
    estilo_panel->set_bg_color(Color(0.06f, 0.05f, 0.08f, 0.97f));
    estilo_panel->set_border_color(Color(0.72f, 0.54f, 0.28f, 0.95f));
    estilo_panel->set_border_width_all(3);
    estilo_panel->set_corner_radius_all(10);
    estilo_panel->set_content_margin_all(18.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo_panel);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 10);
    this->panel_principal->add_child(vbox);

    // 3. Encabezado + contador de progreso parcial (0/3 .. 3/3)
    HBoxContainer* fila_header = memnew(HBoxContainer);
    vbox->add_child(fila_header);

    this->label_titulo = memnew(Label);
    this->label_titulo->set_text(String("Restauracion del retrato"));
    this->label_titulo->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    this->label_titulo->add_theme_font_size_override("font_size", 24);
    this->label_titulo->add_theme_color_override("font_color", Color(0.98f, 0.86f, 0.50f, 1.0f));
    fila_header->add_child(this->label_titulo);

    this->label_progreso = memnew(Label);
    this->label_progreso->set_text(String("Encaje: 0 / 3"));
    this->label_progreso->add_theme_font_size_override("font_size", 18);
    this->label_progreso->add_theme_color_override("font_color", Color(0.84f, 0.78f, 0.66f, 1.0f));
    fila_header->add_child(this->label_progreso);

    // 4. Marco central con la imagen del retrato danada/desenfocada
    this->marco_retrato = memnew(PanelContainer);
    this->marco_retrato->set_custom_minimum_size(Vector2(680.0f, 295.0f));
    Ref<StyleBoxFlat> estilo_marco;
    estilo_marco.instantiate();
    estilo_marco->set_bg_color(Color(0.03f, 0.03f, 0.05f, 1.0f));
    estilo_marco->set_border_color(Color(0.45f, 0.35f, 0.24f, 0.90f));
    estilo_marco->set_border_width_all(2);
    estilo_marco->set_corner_radius_all(6);
    estilo_marco->set_content_margin_all(8.0f);
    this->marco_retrato->add_theme_stylebox_override("panel", estilo_marco);
    vbox->add_child(this->marco_retrato);

    this->rect_retrato = memnew(TextureRect);
    this->rect_retrato->set_custom_minimum_size(Vector2(660.0f, 275.0f));
    this->rect_retrato->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->rect_retrato->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    this->marco_retrato->add_child(this->rect_retrato);

    // 5. Controles deslizantes independientes (desde RestauradorRetrato DeSiGNAR)
    this->sliders_controles.clear();
    this->labels_valor_controles.clear();
    this->puntos_indicadores.clear();
    this->tarjetas_controles.clear();

    int total = this->restaurador.getTotalControles();
    for (int i = 0; i < total; ++i) {
        const ControlRestauracion* ctrl = this->restaurador.obtenerControl(i);
        if (ctrl == nullptr) continue;

        PanelContainer* tarjeta = memnew(PanelContainer);
        Ref<StyleBoxFlat> estilo_tarjeta;
        estilo_tarjeta.instantiate();
        estilo_tarjeta->set_bg_color(Color(0.10f, 0.09f, 0.13f, 0.92f));
        estilo_tarjeta->set_border_color(Color(0.32f, 0.28f, 0.25f, 0.85f));
        estilo_tarjeta->set_border_width_all(2);
        estilo_tarjeta->set_corner_radius_all(6);
        estilo_tarjeta->set_content_margin_all(8.0f);
        tarjeta->add_theme_stylebox_override("panel", estilo_tarjeta);
        vbox->add_child(tarjeta);
        this->tarjetas_controles.append(tarjeta);

        HBoxContainer* fila = memnew(HBoxContainer);
        fila->add_theme_constant_override("separation", 12);
        tarjeta->add_child(fila);

        // Indicador circular tipo perilla con punto luminoso de encaje
        PanelContainer* punto = memnew(PanelContainer);
        punto->set_custom_minimum_size(Vector2(18.0f, 18.0f));
        punto->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
        Ref<StyleBoxFlat> estilo_punto;
        estilo_punto.instantiate();
        estilo_punto->set_bg_color(Color(0.35f, 0.28f, 0.22f, 1.0f));
        estilo_punto->set_border_color(Color(0.60f, 0.50f, 0.38f, 1.0f));
        estilo_punto->set_border_width_all(2);
        estilo_punto->set_corner_radius_all(9);
        punto->add_theme_stylebox_override("panel", estilo_punto);
        fila->add_child(punto);
        this->puntos_indicadores.append(punto);

        Label* lbl_nombre = memnew(Label);
        lbl_nombre->set_text(String::utf8(ctrl->etiqueta.c_str()));
        lbl_nombre->set_custom_minimum_size(Vector2(165.0f, 0.0f));
        lbl_nombre->add_theme_font_size_override("font_size", 16);
        lbl_nombre->add_theme_color_override("font_color", Color(0.94f, 0.90f, 0.82f, 1.0f));
        fila->add_child(lbl_nombre);

        HSlider* slider = memnew(HSlider);
        slider->set_min(0.0);
        slider->set_max(100.0);
        slider->set_step(0.5);
        slider->set_value(ctrl->valorActual);
        slider->set_h_size_flags(Control::SIZE_EXPAND_FILL);
        slider->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
        slider->set_focus_mode(Control::FOCUS_NONE);
        slider->connect("value_changed", Callable(this, "_on_slider_changed").bind(i));
        fila->add_child(slider);
        this->sliders_controles.append(slider);

        Label* lbl_val = memnew(Label);
        lbl_val->set_custom_minimum_size(Vector2(105.0f, 0.0f));
        lbl_val->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
        lbl_val->add_theme_font_size_override("font_size", 15);
        lbl_val->add_theme_color_override("font_color", Color(0.86f, 0.82f, 0.72f, 1.0f));
        fila->add_child(lbl_val);
        this->labels_valor_controles.append(lbl_val);
    }

    // 6. Mensaje de estado y botones inferiores
    this->label_estado = memnew(Label);
    this->label_estado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    this->label_estado->add_theme_font_size_override("font_size", 15);
    this->label_estado->add_theme_color_override("font_color", Color(0.92f, 0.88f, 0.76f, 1.0f));
    vbox->add_child(this->label_estado);

    HBoxContainer* fila_botones = memnew(HBoxContainer);
    fila_botones->set_alignment(BoxContainer::ALIGNMENT_CENTER);
    fila_botones->add_theme_constant_override("separation", 18);
    vbox->add_child(fila_botones);

    this->boton_continuar = memnew(Button);
    this->boton_continuar->set_text(String("Guardar pista"));
    this->boton_continuar->set_custom_minimum_size(Vector2(180.0f, 40.0f));
    this->boton_continuar->set_focus_mode(Control::FOCUS_NONE);
    this->boton_continuar->set_visible(false);
    this->boton_continuar->connect("pressed", Callable(this, "_on_continuar_pressed"));
    fila_botones->add_child(this->boton_continuar);

    this->boton_salir = memnew(Button);
    this->boton_salir->set_text(String("Salir"));
    this->boton_salir->set_custom_minimum_size(Vector2(140.0f, 40.0f));
    this->boton_salir->set_focus_mode(Control::FOCUS_NONE);
    this->boton_salir->connect("pressed", Callable(this, "_on_salir_pressed"));
    fila_botones->add_child(this->boton_salir);
}

void MinijuegoRetratoController::actualizar_uniformes_shader() {
    if (this->rect_retrato == nullptr) {
        return;
    }

    if (this->restaurador.estaRestaurado()) {
        // Mostramos `retrato.png` completamente original sin ningun filtro
        this->rect_retrato->set_material(Ref<Material>());
        return;
    }

    if (this->material_restauracion.is_valid()) {
        this->rect_retrato->set_material(this->material_restauracion);
        this->material_restauracion->set_shader_parameter(
            StringName("u_error_enfoque"), this->restaurador.getErrorNormalizado("enfoque"));
        this->material_restauracion->set_shader_parameter(
            StringName("u_error_color"), this->restaurador.getErrorNormalizado("color"));
        this->material_restauracion->set_shader_parameter(
            StringName("u_desfase_color"), this->restaurador.getDesfaseNormalizado("color"));
        this->material_restauracion->set_shader_parameter(
            StringName("u_error_sintonia"), this->restaurador.getErrorNormalizado("sintonia"));
        this->material_restauracion->set_shader_parameter(
            StringName("u_tiempo"), static_cast<float>(this->tiempo_shader));
        this->material_restauracion->set_shader_parameter(
            StringName("u_resuelto"), 0.0f);
    }
}

void MinijuegoRetratoController::refrescar_indicadores_ui() {
    int total = this->restaurador.getTotalControles();
    int encajados = this->restaurador.contarControlesEncajados();
    bool completo = this->restaurador.estaRestaurado();

    if (this->label_progreso != nullptr) {
        String texto_prog = String("Encaje: ") + String::num_int64(encajados) +
                            String(" / ") + String::num_int64(total);
        this->label_progreso->set_text(texto_prog);
        this->label_progreso->add_theme_color_override(
            "font_color",
            completo ? Color(0.45f, 0.96f, 0.58f, 1.0f)
                     : (encajados > 0 ? Color(0.98f, 0.85f, 0.44f, 1.0f)
                                      : Color(0.84f, 0.78f, 0.66f, 1.0f))
        );
    }

    if (this->marco_retrato != nullptr) {
        Ref<StyleBoxFlat> estilo_marco;
        estilo_marco.instantiate();
        estilo_marco->set_bg_color(Color(0.03f, 0.03f, 0.05f, 1.0f));
        estilo_marco->set_border_width_all(completo ? 3 : 2);
        estilo_marco->set_corner_radius_all(6);
        estilo_marco->set_content_margin_all(8.0f);
        if (completo) {
            estilo_marco->set_border_color(Color(0.42f, 0.94f, 0.56f, 1.0f));
        } else if (encajados > 0) {
            estilo_marco->set_border_color(Color(0.88f, 0.72f, 0.34f, 0.95f));
        } else {
            estilo_marco->set_border_color(Color(0.45f, 0.35f, 0.24f, 0.90f));
        }
        this->marco_retrato->add_theme_stylebox_override("panel", estilo_marco);
    }

    for (int i = 0; i < total; ++i) {
        const ControlRestauracion* ctrl = this->restaurador.obtenerControl(i);
        if (ctrl == nullptr) continue;

        bool ok = ctrl->enRangoObjetivo;
        int pct = static_cast<int>(std::round(ctrl->valorActual));

        if (static_cast<Designar::nat_t>(i) < this->labels_valor_controles.size()) {
            Label* lbl = this->labels_valor_controles[static_cast<Designar::nat_t>(i)];
            if (lbl != nullptr) {
                String txt = String::num_int64(pct) + String("%");
                if (ok) {
                    txt += String("  [OK]");
                }
                lbl->set_text(txt);
                lbl->add_theme_color_override(
                    "font_color",
                    ok ? Color(0.45f, 0.96f, 0.58f, 1.0f) : Color(0.86f, 0.82f, 0.72f, 1.0f)
                );
            }
        }

        if (static_cast<Designar::nat_t>(i) < this->puntos_indicadores.size()) {
            PanelContainer* punto = this->puntos_indicadores[static_cast<Designar::nat_t>(i)];
            if (punto != nullptr) {
                Ref<StyleBoxFlat> ep;
                ep.instantiate();
                ep->set_corner_radius_all(9);
                ep->set_border_width_all(2);
                if (ok) {
                    ep->set_bg_color(Color(0.38f, 0.95f, 0.52f, 1.0f));
                    ep->set_border_color(Color(0.96f, 0.92f, 0.62f, 1.0f));
                } else {
                    ep->set_bg_color(Color(0.30f, 0.24f, 0.20f, 1.0f));
                    ep->set_border_color(Color(0.56f, 0.46f, 0.36f, 1.0f));
                }
                punto->add_theme_stylebox_override("panel", ep);
            }
        }

        if (static_cast<Designar::nat_t>(i) < this->tarjetas_controles.size()) {
            PanelContainer* tarj = this->tarjetas_controles[static_cast<Designar::nat_t>(i)];
            if (tarj != nullptr) {
                Ref<StyleBoxFlat> et;
                et.instantiate();
                et->set_bg_color(ok ? Color(0.08f, 0.14f, 0.10f, 0.94f) : Color(0.10f, 0.09f, 0.13f, 0.92f));
                et->set_border_color(ok ? Color(0.45f, 0.90f, 0.56f, 0.95f) : Color(0.32f, 0.28f, 0.25f, 0.85f));
                et->set_border_width_all(2);
                et->set_corner_radius_all(6);
                et->set_content_margin_all(8.0f);
                tarj->add_theme_stylebox_override("panel", et);
            }
        }

        if (static_cast<Designar::nat_t>(i) < this->sliders_controles.size()) {
            HSlider* sl = this->sliders_controles[static_cast<Designar::nat_t>(i)];
            if (sl != nullptr) {
                sl->set_editable(!completo);
            }
        }
    }

    if (this->label_estado != nullptr) {
        if (completo) {
            this->label_estado->set_text(
                String("Retrato restaurado por completo. Pista desbloqueada: guardada en pistas...")
            );
            this->label_estado->add_theme_color_override("font_color", Color(0.48f, 0.96f, 0.60f, 1.0f));
        } else if (encajados > 0) {
            this->label_estado->set_text(
                String("Progreso parcial: un defecto se ha limpiado. Ajusta los controles restantes hasta encajar los 3.")
            );
            this->label_estado->add_theme_color_override("font_color", Color(0.98f, 0.86f, 0.50f, 1.0f));
        } else {
            this->label_estado->set_text(
                String("Desliza Enfoque, Color y Sintonia de forma independiente hasta restaurar el retrato original.")
            );
            this->label_estado->add_theme_color_override("font_color", Color(0.92f, 0.88f, 0.76f, 1.0f));
        }
    }

    if (this->boton_continuar != nullptr) {
        this->boton_continuar->set_visible(completo);
    }
    if (this->boton_salir != nullptr) {
        this->boton_salir->set_visible(!completo);
    }
}

void MinijuegoRetratoController::reproducir_sonido_encaje(bool completo) {
    if (this->reproductor_fx == nullptr) {
        return;
    }
    Ref<AudioStreamWAV> clip = completo ? this->sonido_restaurado : this->sonido_clic_encaje;
    if (clip.is_valid()) {
        this->reproductor_fx->set_stream(clip);
        this->reproductor_fx->play();
    }
}

void MinijuegoRetratoController::iniciar_restauracion() {
    construir_ui_si_es_necesario();

    this->restaurador.reiniciar();
    this->textura_retrato_original = cargar_textura_retrato();
    if (this->rect_retrato != nullptr && this->textura_retrato_original.is_valid()) {
        this->rect_retrato->set_texture(this->textura_retrato_original);
    }

    this->actualizando_ui = true;
    int total = this->restaurador.getTotalControles();
    for (int i = 0; i < total; ++i) {
        const ControlRestauracion* ctrl = this->restaurador.obtenerControl(i);
        if (ctrl != nullptr && static_cast<Designar::nat_t>(i) < this->sliders_controles.size()) {
            if (HSlider* sl = this->sliders_controles[static_cast<Designar::nat_t>(i)]) {
                sl->set_editable(true);
                sl->set_value(ctrl->valorActual);
            }
        }
    }
    this->actualizando_ui = false;

    this->activo = true;
    this->cierre_pendiente = false;
    this->temporizador_cierre = 0.0;
    this->tiempo_shader = 0.0;

    actualizar_uniformes_shader();
    refrescar_indicadores_ui();

    set_visible(true);
    move_to_front();
}

void MinijuegoRetratoController::finalizar_y_emitir_restaurado() {
    this->cierre_pendiente = false;
    this->activo = false;
    set_visible(false);
    emit_signal("retrato_restaurado");
}

void MinijuegoRetratoController::cerrar_restauracion(bool cancelado) {
    if (!this->activo) {
        return;
    }
    this->activo = false;
    this->cierre_pendiente = false;
    set_visible(false);
    if (cancelado) {
        emit_signal("retrato_cancelado");
    }
}

bool MinijuegoRetratoController::esta_activo() const {
    return this->activo;
}

void MinijuegoRetratoController::_on_slider_changed(double nuevo_valor, int indice_control) {
    if (!this->activo || this->actualizando_ui || this->restaurador.estaRestaurado()) {
        return;
    }

    ResultadoAjusteRetrato res =
        this->restaurador.actualizarControlPorIndice(indice_control, static_cast<float>(nuevo_valor));
    if (!res.valido) {
        return;
    }

    actualizar_uniformes_shader();
    refrescar_indicadores_ui();

    if (res.restauracionCompleta) {
        reproducir_sonido_encaje(true);
        this->cierre_pendiente = true;
        this->temporizador_cierre = 1.6;
    } else if (res.recienEncajado) {
        reproducir_sonido_encaje(false);
    }
}

void MinijuegoRetratoController::_on_continuar_pressed() {
    if (this->restaurador.estaRestaurado()) {
        finalizar_y_emitir_restaurado();
    }
}

void MinijuegoRetratoController::_on_salir_pressed() {
    cerrar_restauracion(true);
}

void MinijuegoRetratoController::set_ruta_imagen_retrato(const String& ruta) {
    this->ruta_imagen_retrato = ruta;
}

String MinijuegoRetratoController::get_ruta_imagen_retrato() const {
    return this->ruta_imagen_retrato;
}
