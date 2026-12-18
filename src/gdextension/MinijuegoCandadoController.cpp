#include "MinijuegoCandadoController.hpp"

#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MinijuegoCandadoController::MinijuegoCandadoController() {
    this->ruta_imagen_candado = String("res://assets/candado.png");
    this->ruta_imagen_llave = String("res://assets/llave.png");
    this->ruta_imagen_arana = String("res://assets/arana.png");
    this->ruta_imagen_perfume = String("res://assets/perfume.png");
    this->ruta_imagen_calabera = String("res://assets/calabera.png");
    this->ruta_imagen_pergamino = String("res://assets/pergamino.png");
    this->activo = false;
    this->contador_semilla = 1u;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->imagen_referencia_candado = nullptr;
    this->label_estado = nullptr;
    this->boton_salir = nullptr;

    this->iconos_arriba.clear();
    this->botones_centro.clear();
    this->iconos_abajo.clear();
    this->texturas_simbolos.clear();
}

void MinijuegoCandadoController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_ruta_imagen_candado", "ruta"),
                         &MinijuegoCandadoController::set_ruta_imagen_candado);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_candado"),
                         &MinijuegoCandadoController::get_ruta_imagen_candado);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_candado"),
                 "set_ruta_imagen_candado", "get_ruta_imagen_candado");

    ClassDB::bind_method(D_METHOD("iniciar_candado"), &MinijuegoCandadoController::iniciar_candado);
    ClassDB::bind_method(D_METHOD("cerrar_candado", "cancelado"), &MinijuegoCandadoController::cerrar_candado);
    ClassDB::bind_method(D_METHOD("esta_activo"), &MinijuegoCandadoController::esta_activo);
    ClassDB::bind_method(D_METHOD("_on_girar_disco_pressed", "indice_disco", "delta"),
                         &MinijuegoCandadoController::_on_girar_disco_pressed);
    ClassDB::bind_method(D_METHOD("_on_salir_pressed"), &MinijuegoCandadoController::_on_salir_pressed);

    ADD_SIGNAL(MethodInfo("candado_resuelto", PropertyInfo(Variant::INT, "giros")));
    ADD_SIGNAL(MethodInfo("candado_cancelado"));
}

void MinijuegoCandadoController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }
    set_anchors_preset(PRESET_FULL_RECT);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    set_visible(false);
}

Ref<Texture2D> MinijuegoCandadoController::cargar_textura(const String& ruta) const {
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
    if (ProjectSettings* ps = ProjectSettings::get_singleton()) {
        Ref<Image> img = Image::load_from_file(ps->globalize_path(ruta));
        if (img.is_valid() && !img->is_empty()) {
            return ImageTexture::create_from_image(img);
        }
    }
    return Ref<Texture2D>();
}

void MinijuegoCandadoController::construir_ui_si_es_necesario() {
    if (this->panel_principal != nullptr) {
        return;
    }

    // Cargamos todas las imagenes del candado en Designar::DynArray (sin joya):
    // 0 = llave, 1 = arana, 2 = perfume, 3 = calabera, 4 = pergamino
    this->texturas_simbolos.clear();
    this->texturas_simbolos.append(cargar_textura(this->ruta_imagen_llave));     // 0: LLAVE
    this->texturas_simbolos.append(cargar_textura(this->ruta_imagen_arana));     // 1: ARANA
    this->texturas_simbolos.append(cargar_textura(this->ruta_imagen_perfume));   // 2: PERFUME
    this->texturas_simbolos.append(cargar_textura(this->ruta_imagen_calabera));  // 3: CALABERA
    this->texturas_simbolos.append(cargar_textura(this->ruta_imagen_pergamino)); // 4: PERGAMINO

    this->fondo_oscuro = memnew(ColorRect);
    this->fondo_oscuro->set_anchors_preset(PRESET_FULL_RECT);
    this->fondo_oscuro->set_color(Color(0.03f, 0.02f, 0.05f, 0.85f));
    this->fondo_oscuro->set_mouse_filter(MOUSE_FILTER_STOP);
    add_child(this->fondo_oscuro);

    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(PRESET_FULL_RECT);
    centro->set_mouse_filter(MOUSE_FILTER_IGNORE);
    this->fondo_oscuro->add_child(centro);

    this->panel_principal = memnew(PanelContainer);
    this->panel_principal->set_custom_minimum_size(Vector2(660.0f, 540.0f));
    Ref<StyleBoxFlat> estilo_panel;
    estilo_panel.instantiate();
    estilo_panel->set_bg_color(Color(0.11f, 0.08f, 0.06f, 0.97f));
    estilo_panel->set_border_color(Color(0.82f, 0.63f, 0.30f, 0.98f));
    estilo_panel->set_border_width_all(3);
    estilo_panel->set_corner_radius_all(12);
    estilo_panel->set_content_margin_all(18.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo_panel);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 12);
    this->panel_principal->add_child(vbox);

    HBoxContainer* cabecera = memnew(HBoxContainer);
    cabecera->add_theme_constant_override("separation", 10);
    vbox->add_child(cabecera);

    Label* titulo = memnew(Label);
    titulo->set_text(String("Candado del Cofre - Alinea 3 LLAVES en la linea central"));
    titulo->set_h_size_flags(SIZE_EXPAND_FILL);
    titulo->add_theme_color_override("font_color", Color(0.98f, 0.86f, 0.56f, 1.0f));
    titulo->add_theme_font_size_override("font_size", 20);
    cabecera->add_child(titulo);

    this->boton_salir = memnew(Button);
    this->boton_salir->set_text(String("Salir"));
    this->boton_salir->set_focus_mode(FOCUS_NONE);
    this->boton_salir->set_custom_minimum_size(Vector2(88.0f, 34.0f));
    this->boton_salir->connect("pressed", Callable(this, "_on_salir_pressed"));
    cabecera->add_child(this->boton_salir);

    // Imagen de referencia del candado (`candado.png`)
    CenterContainer* centro_ref = memnew(CenterContainer);
    vbox->add_child(centro_ref);

    this->imagen_referencia_candado = memnew(TextureRect);
    this->imagen_referencia_candado->set_custom_minimum_size(Vector2(150.0f, 150.0f));
    this->imagen_referencia_candado->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->imagen_referencia_candado->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    Ref<Texture2D> tex_candado = cargar_textura(this->ruta_imagen_candado);
    if (tex_candado.is_valid()) {
        this->imagen_referencia_candado->set_texture(tex_candado);
    }
    centro_ref->add_child(this->imagen_referencia_candado);

    this->label_estado = memnew(Label);
    this->label_estado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado->add_theme_color_override("font_color", Color(0.94f, 0.90f, 0.80f, 1.0f));
    this->label_estado->add_theme_font_size_override("font_size", 15);
    vbox->add_child(this->label_estado);

    // Fila de 3 ruedas/discos giratorios respaldados por Designar::DynArray
    CenterContainer* centro_discos = memnew(CenterContainer);
    centro_discos->set_v_size_flags(SIZE_EXPAND_FILL);
    vbox->add_child(centro_discos);

    HBoxContainer* fila_discos = memnew(HBoxContainer);
    fila_discos->add_theme_constant_override("separation", 24);
    centro_discos->add_child(fila_discos);

    this->iconos_arriba.clear();
    this->botones_centro.clear();
    this->iconos_abajo.clear();

    for (int i = 0; i < CandadoTresLlaves::TOTAL_DISCOS; ++i) {
        PanelContainer* marco_disco = memnew(PanelContainer);
        Ref<StyleBoxFlat> estilo_marco;
        estilo_marco.instantiate();
        estilo_marco->set_bg_color(Color(0.14f, 0.11f, 0.09f, 0.96f));
        estilo_marco->set_border_color(Color(0.62f, 0.46f, 0.24f, 0.95f));
        estilo_marco->set_border_width_all(2);
        estilo_marco->set_corner_radius_all(8);
        estilo_marco->set_content_margin_all(10.0f);
        marco_disco->add_theme_stylebox_override("panel", estilo_marco);
        fila_discos->add_child(marco_disco);

        VBoxContainer* col = memnew(VBoxContainer);
        col->add_theme_constant_override("separation", 6);
        marco_disco->add_child(col);

        Button* btn_up = memnew(Button);
        btn_up->set_text(String("^"));
        btn_up->set_focus_mode(FOCUS_NONE);
        btn_up->set_custom_minimum_size(Vector2(128.0f, 30.0f));
        btn_up->connect("pressed", Callable(this, "_on_girar_disco_pressed").bind(i, -1));
        col->add_child(btn_up);

        // Vista previa visual del simbolo anterior en la secuencia de la rueda
        CenterContainer* cont_top = memnew(CenterContainer);
        col->add_child(cont_top);
        TextureRect* ico_top = memnew(TextureRect);
        ico_top->set_custom_minimum_size(Vector2(52.0f, 44.0f));
        ico_top->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
        ico_top->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
        ico_top->set_modulate(Color(0.85f, 0.82f, 0.78f, 0.58f));
        cont_top->add_child(ico_top);
        this->iconos_arriba.append(ico_top);

        Button* btn_mid = memnew(Button);
        btn_mid->set_custom_minimum_size(Vector2(128.0f, 92.0f));
        btn_mid->set_focus_mode(FOCUS_NONE);
        btn_mid->set_expand_icon(true);
        btn_mid->set_icon_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        btn_mid->add_theme_font_size_override("font_size", 16);
        btn_mid->connect("pressed", Callable(this, "_on_girar_disco_pressed").bind(i, 1));
        col->add_child(btn_mid);
        this->botones_centro.append(btn_mid);

        // Vista previa visual del simbolo siguiente en la secuencia de la rueda
        CenterContainer* cont_bot = memnew(CenterContainer);
        col->add_child(cont_bot);
        TextureRect* ico_bot = memnew(TextureRect);
        ico_bot->set_custom_minimum_size(Vector2(52.0f, 44.0f));
        ico_bot->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
        ico_bot->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
        ico_bot->set_modulate(Color(0.85f, 0.82f, 0.78f, 0.58f));
        cont_bot->add_child(ico_bot);
        this->iconos_abajo.append(ico_bot);

        Button* btn_down = memnew(Button);
        btn_down->set_text(String("v"));
        btn_down->set_focus_mode(FOCUS_NONE);
        btn_down->set_custom_minimum_size(Vector2(128.0f, 30.0f));
        btn_down->connect("pressed", Callable(this, "_on_girar_disco_pressed").bind(i, 1));
        col->add_child(btn_down);
    }
}

void MinijuegoCandadoController::refrescar_discos_ui() {
    int llaves_alineadas = 0;

    for (int i = 0; i < CandadoTresLlaves::TOTAL_DISCOS; ++i) {
        SimboloCandado sym_arriba = this->candado.getSimboloOffset(i, -1);
        SimboloCandado sym_centro = this->candado.getSimboloOffset(i, 0);
        SimboloCandado sym_abajo = this->candado.getSimboloOffset(i, 1);

        if (sym_centro == SimboloCandado::LLAVE) {
            llaves_alineadas = llaves_alineadas + 1;
        }

        auto obtener_tex_simbolo = [&](SimboloCandado sym) -> Ref<Texture2D> {
            int idx_sym = static_cast<int>(sym);
            if (idx_sym >= 0 && idx_sym < static_cast<int>(this->texturas_simbolos.size())) {
                return this->texturas_simbolos[static_cast<Designar::nat_t>(idx_sym)];
            }
            return Ref<Texture2D>();
        };

        if (i < static_cast<int>(this->iconos_arriba.size()) && this->iconos_arriba[static_cast<Designar::nat_t>(i)] != nullptr) {
            this->iconos_arriba[static_cast<Designar::nat_t>(i)]->set_texture(obtener_tex_simbolo(sym_arriba));
        }
        if (i < static_cast<int>(this->iconos_abajo.size()) && this->iconos_abajo[static_cast<Designar::nat_t>(i)] != nullptr) {
            this->iconos_abajo[static_cast<Designar::nat_t>(i)]->set_texture(obtener_tex_simbolo(sym_abajo));
        }
        if (i < static_cast<int>(this->botones_centro.size()) && this->botones_centro[static_cast<Designar::nat_t>(i)] != nullptr) {
            Button* btn = this->botones_centro[static_cast<Designar::nat_t>(i)];
            Ref<Texture2D> tex = obtener_tex_simbolo(sym_centro);
            btn->set_button_icon(tex);
            btn->set_text(tex.is_valid() ? String("") : String::utf8(CandadoTresLlaves::nombreSimbolo(sym_centro).c_str()));

            Ref<StyleBoxFlat> estilo_centro;
            estilo_centro.instantiate();
            if (sym_centro == SimboloCandado::LLAVE) {
                estilo_centro->set_bg_color(Color(0.32f, 0.24f, 0.08f, 1.0f));
                estilo_centro->set_border_color(Color(1.0f, 0.86f, 0.35f, 1.0f));
                estilo_centro->set_border_width_all(3);
            } else {
                estilo_centro->set_bg_color(Color(0.15f, 0.12f, 0.10f, 0.96f));
                estilo_centro->set_border_color(Color(0.55f, 0.44f, 0.28f, 0.9f));
                estilo_centro->set_border_width_all(2);
            }
            estilo_centro->set_corner_radius_all(6);
            btn->add_theme_stylebox_override("normal", estilo_centro);
            btn->add_theme_stylebox_override("hover", estilo_centro);
        }
    }

    if (this->label_estado != nullptr) {
        this->label_estado->set_text(
            String("Llaves alineadas en la linea central: ") +
            String::num_int64(llaves_alineadas) + String(" / 3  |  Giros: ") +
            String::num_int64(this->candado.getTotalGiros())
        );
    }
}

void MinijuegoCandadoController::iniciar_candado() {
    construir_ui_si_es_necesario();

    unsigned int semilla = this->contador_semilla * 73u;
    if (Time* t = Time::get_singleton()) {
        semilla = static_cast<unsigned int>(t->get_ticks_msec()) + this->contador_semilla * 31u;
    }
    this->contador_semilla = this->contador_semilla + 1u;

    this->candado.inicializar(semilla);
    this->activo = true;
    set_visible(true);
    set_mouse_filter(MOUSE_FILTER_STOP);
    refrescar_discos_ui();
}

void MinijuegoCandadoController::cerrar_candado(bool cancelado) {
    if (!this->activo) {
        return;
    }
    this->activo = false;
    set_visible(false);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    if (cancelado) {
        emit_signal("candado_cancelado");
    }
}

bool MinijuegoCandadoController::esta_activo() const {
    return this->activo;
}

void MinijuegoCandadoController::_on_girar_disco_pressed(int indice_disco, int delta) {
    if (!this->activo) {
        return;
    }
    if (!this->candado.girarDisco(indice_disco, delta)) {
        return;
    }
    refrescar_discos_ui();

    if (this->candado.estaResuelto()) {
        int giros = this->candado.getTotalGiros();
        cerrar_candado(false);
        emit_signal("candado_resuelto", giros);
    }
}

void MinijuegoCandadoController::_on_salir_pressed() {
    cerrar_candado(true);
}

void MinijuegoCandadoController::set_ruta_imagen_candado(const String& ruta) {
    this->ruta_imagen_candado = ruta;
}

String MinijuegoCandadoController::get_ruta_imagen_candado() const {
    return this->ruta_imagen_candado;
}
