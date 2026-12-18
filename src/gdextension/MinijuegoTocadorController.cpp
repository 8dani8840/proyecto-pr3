#include "MinijuegoTocadorController.hpp"

#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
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
MinijuegoTocadorController::MinijuegoTocadorController() {
    this->ruta_imagen_tocador = String("res://assets/tocador.png");
    this->ruta_imagen_perfum = String("res://assets/perfum.png");
    this->ruta_imagen_arana = String("res://assets/arana.png");
    this->ruta_imagen_pintalabios = String("res://assets/pintalabios.png");
    this->ruta_imagen_calabera = String("res://assets/calabera.png");

    this->activo = false;
    this->en_vista_previa = false;
    this->mostrando_en_espejo = false;
    this->temporizador_espejo = 0.0;
    this->paso_espejo_actual = 0;
    this->contador_semilla = 1u;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->label_titulo = nullptr;
    this->label_estado = nullptr;
    this->boton_salir = nullptr;
    this->boton_preview_tocador = nullptr;
    this->contenedor_minijuego = nullptr;
    this->imagen_tocador = nullptr;
    this->reflejo_espejo = nullptr;
    this->label_reflejo_nombre = nullptr;
    this->fila_botones_implementos = nullptr;

    this->botones_implementos.clear();
    this->texturas_implementos.clear();
}

void MinijuegoTocadorController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_ruta_imagen_tocador", "ruta"),
                         &MinijuegoTocadorController::set_ruta_imagen_tocador);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_tocador"),
                         &MinijuegoTocadorController::get_ruta_imagen_tocador);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_tocador"),
                 "set_ruta_imagen_tocador", "get_ruta_imagen_tocador");

    ClassDB::bind_method(D_METHOD("abrir_vista_previa_tocador"),
                         &MinijuegoTocadorController::abrir_vista_previa_tocador);
    ClassDB::bind_method(D_METHOD("iniciar_minijuego_tocador"),
                         &MinijuegoTocadorController::iniciar_minijuego_tocador);
    ClassDB::bind_method(D_METHOD("cerrar_minijuego_tocador", "cancelado"),
                         &MinijuegoTocadorController::cerrar_minijuego_tocador);
    ClassDB::bind_method(D_METHOD("esta_activo"), &MinijuegoTocadorController::esta_activo);
    ClassDB::bind_method(D_METHOD("_on_tocador_preview_pressed"),
                         &MinijuegoTocadorController::_on_tocador_preview_pressed);
    ClassDB::bind_method(D_METHOD("_on_implemento_pressed", "id_implemento"),
                         &MinijuegoTocadorController::_on_implemento_pressed);
    ClassDB::bind_method(D_METHOD("_on_salir_pressed"), &MinijuegoTocadorController::_on_salir_pressed);

    ADD_SIGNAL(MethodInfo("tocador_completado"));
    ADD_SIGNAL(MethodInfo("tocador_fallado"));
    ADD_SIGNAL(MethodInfo("tocador_cancelado"));
}

void MinijuegoTocadorController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }
    set_anchors_preset(PRESET_FULL_RECT);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    set_visible(false);
}

Ref<Texture2D> MinijuegoTocadorController::cargar_textura_asset(const String& ruta) const {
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

void MinijuegoTocadorController::cargar_texturas_implementos() {
    // Cargamos los 4 archivos individuales directamente en Designar::DynArray (cero std::vector)
    // Orden alineado con enum ImplementoTocador:
    //   0: PERFUME     -> res://assets/perfum.png
    //   1: ARANA       -> res://assets/arana.png
    //   2: PINTALABIOS -> res://assets/pintalabios.png
    //   3: CALAVERA    -> res://assets/calabera.png
    this->texturas_implementos.clear();
    this->texturas_implementos.append(cargar_textura_asset(this->ruta_imagen_perfum));
    this->texturas_implementos.append(cargar_textura_asset(this->ruta_imagen_arana));
    this->texturas_implementos.append(cargar_textura_asset(this->ruta_imagen_pintalabios));
    this->texturas_implementos.append(cargar_textura_asset(this->ruta_imagen_calabera));
}

void MinijuegoTocadorController::construir_ui_si_es_necesario() {
    if (this->panel_principal != nullptr) {
        return;
    }

    cargar_texturas_implementos();
    Ref<Texture2D> tex_tocador = cargar_textura_asset(this->ruta_imagen_tocador);

    this->fondo_oscuro = memnew(ColorRect);
    this->fondo_oscuro->set_anchors_preset(PRESET_FULL_RECT);
    this->fondo_oscuro->set_color(Color(0.03f, 0.02f, 0.05f, 0.86f));
    this->fondo_oscuro->set_mouse_filter(MOUSE_FILTER_STOP);
    add_child(this->fondo_oscuro);

    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(PRESET_FULL_RECT);
    centro->set_mouse_filter(MOUSE_FILTER_IGNORE);
    this->fondo_oscuro->add_child(centro);

    this->panel_principal = memnew(PanelContainer);
    this->panel_principal->set_custom_minimum_size(Vector2(690.0f, 620.0f));
    Ref<StyleBoxFlat> estilo_panel;
    estilo_panel.instantiate();
    estilo_panel->set_bg_color(Color(0.09f, 0.06f, 0.10f, 0.97f));
    estilo_panel->set_border_color(Color(0.75f, 0.56f, 0.30f, 0.96f));
    estilo_panel->set_border_width_all(3);
    estilo_panel->set_corner_radius_all(12);
    estilo_panel->set_content_margin_all(16.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo_panel);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 10);
    this->panel_principal->add_child(vbox);

    HBoxContainer* cabecera = memnew(HBoxContainer);
    cabecera->add_theme_constant_override("separation", 10);
    vbox->add_child(cabecera);

    this->label_titulo = memnew(Label);
    this->label_titulo->set_text(String("Tocador de Eleanor"));
    this->label_titulo->set_h_size_flags(SIZE_EXPAND_FILL);
    this->label_titulo->add_theme_color_override("font_color", Color(0.97f, 0.86f, 0.60f, 1.0f));
    this->label_titulo->add_theme_font_size_override("font_size", 20);
    cabecera->add_child(this->label_titulo);

    this->boton_salir = memnew(Button);
    this->boton_salir->set_text(String("Salir"));
    this->boton_salir->set_focus_mode(FOCUS_NONE);
    this->boton_salir->set_custom_minimum_size(Vector2(84.0f, 32.0f));
    this->boton_salir->connect("pressed", Callable(this, "_on_salir_pressed"));
    cabecera->add_child(this->boton_salir);

    this->label_estado = memnew(Label);
    this->label_estado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado->add_theme_color_override("font_color", Color(0.92f, 0.88f, 0.98f, 1.0f));
    this->label_estado->add_theme_font_size_override("font_size", 15);
    this->label_estado->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    vbox->add_child(this->label_estado);

    // ------------------------------------------------------------------------
    // 1. Vista previa inicial: SOLO la imagen clicable de `tocador.png`
    // ------------------------------------------------------------------------
    CenterContainer* centro_contenido = memnew(CenterContainer);
    centro_contenido->set_v_size_flags(SIZE_EXPAND_FILL);
    vbox->add_child(centro_contenido);

    this->boton_preview_tocador = memnew(Button);
    this->boton_preview_tocador->set_custom_minimum_size(Vector2(430.0f, 460.0f));
    this->boton_preview_tocador->set_focus_mode(FOCUS_NONE);
    this->boton_preview_tocador->set_flat(true);
    this->boton_preview_tocador->set_expand_icon(true);
    this->boton_preview_tocador->set_icon_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    if (tex_tocador.is_valid()) {
        this->boton_preview_tocador->set_button_icon(tex_tocador);
    }
    this->boton_preview_tocador->connect("pressed", Callable(this, "_on_tocador_preview_pressed"));
    centro_contenido->add_child(this->boton_preview_tocador);

    // ------------------------------------------------------------------------
    // 2. Minijuego del espejo: marco `tocador.png` + reflejo animado en espejo
    // ------------------------------------------------------------------------
    this->contenedor_minijuego = memnew(Control);
    this->contenedor_minijuego->set_custom_minimum_size(Vector2(370.0f, 390.0f));
    this->contenedor_minijuego->set_visible(false);
    centro_contenido->add_child(this->contenedor_minijuego);

    this->imagen_tocador = memnew(TextureRect);
    this->imagen_tocador->set_anchors_preset(PRESET_FULL_RECT);
    this->imagen_tocador->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->imagen_tocador->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    if (tex_tocador.is_valid()) {
        this->imagen_tocador->set_texture(tex_tocador);
    }
    this->contenedor_minijuego->add_child(this->imagen_tocador);

    // Area del espejo ovalado donde aparecen `arana`, `pintalabios`, `calabera` y `perfum`
    this->reflejo_espejo = memnew(TextureRect);
    this->reflejo_espejo->set_position(Vector2(126.0f, 98.0f));
    this->reflejo_espejo->set_size(Vector2(118.0f, 118.0f));
    this->reflejo_espejo->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->reflejo_espejo->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    this->reflejo_espejo->set_visible(false);
    this->contenedor_minijuego->add_child(this->reflejo_espejo);

    this->label_reflejo_nombre = memnew(Label);
    this->label_reflejo_nombre->set_position(Vector2(95.0f, 218.0f));
    this->label_reflejo_nombre->set_size(Vector2(180.0f, 26.0f));
    this->label_reflejo_nombre->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_reflejo_nombre->add_theme_color_override("font_color", Color(1.0f, 0.90f, 0.62f, 1.0f));
    this->label_reflejo_nombre->add_theme_font_size_override("font_size", 16);
    this->label_reflejo_nombre->set_visible(false);
    this->contenedor_minijuego->add_child(this->label_reflejo_nombre);

    // ------------------------------------------------------------------------
    // 3. Botones de respuesta con los 4 archivos individuales en Designar::DynArray
    // ------------------------------------------------------------------------
    this->fila_botones_implementos = memnew(HBoxContainer);
    this->fila_botones_implementos->add_theme_constant_override("separation", 12);
    this->fila_botones_implementos->set_alignment(BoxContainer::ALIGNMENT_CENTER);
    this->fila_botones_implementos->set_visible(false);
    vbox->add_child(this->fila_botones_implementos);

    this->botones_implementos.clear();
    for (int i = 0; i < 4; ++i) {
        ImplementoTocador impl = static_cast<ImplementoTocador>(i);
        Button* btn = memnew(Button);
        btn->set_custom_minimum_size(Vector2(148.0f, 70.0f));
        btn->set_focus_mode(FOCUS_NONE);
        btn->set_text(String::utf8(SecuenciaEspejoTocador::nombreImplemento(impl).c_str()));
        btn->set_expand_icon(true);
        btn->add_theme_font_size_override("font_size", 15);
        if (i < static_cast<int>(this->texturas_implementos.size())) {
            btn->set_button_icon(this->texturas_implementos[static_cast<Designar::nat_t>(i)]);
        }
        btn->connect("pressed", Callable(this, "_on_implemento_pressed").bind(i));
        this->fila_botones_implementos->add_child(btn);
        this->botones_implementos.append(btn);
    }
}

void MinijuegoTocadorController::habilitar_botones_implementos(bool habilitar) {
    for (Designar::nat_t i = 0; i < this->botones_implementos.size(); ++i) {
        if (this->botones_implementos[i] != nullptr) {
            this->botones_implementos[i]->set_disabled(!habilitar);
        }
    }
}

void MinijuegoTocadorController::abrir_vista_previa_tocador() {
    construir_ui_si_es_necesario();

    this->activo = true;
    this->en_vista_previa = true;
    this->mostrando_en_espejo = false;

    set_visible(true);
    set_mouse_filter(MOUSE_FILTER_STOP);

    if (this->label_titulo != nullptr) {
        this->label_titulo->set_text(String("Tocador de Eleanor"));
    }
    if (this->label_estado != nullptr) {
        this->label_estado->set_text(
            String("Haz clic sobre la imagen del tocador para observar el espejo e iniciar el minijuego.")
        );
    }
    if (this->boton_preview_tocador != nullptr) {
        this->boton_preview_tocador->set_visible(true);
    }
    if (this->contenedor_minijuego != nullptr) {
        this->contenedor_minijuego->set_visible(false);
    }
    if (this->fila_botones_implementos != nullptr) {
        this->fila_botones_implementos->set_visible(false);
    }
}

void MinijuegoTocadorController::_on_tocador_preview_pressed() {
    if (!this->activo || !this->en_vista_previa) {
        return;
    }
    iniciar_minijuego_tocador();
}

void MinijuegoTocadorController::iniciar_minijuego_tocador() {
    construir_ui_si_es_necesario();

    unsigned int semilla = this->contador_semilla * 149u;
    if (Time* t = Time::get_singleton()) {
        semilla = static_cast<unsigned int>(t->get_ticks_msec()) + this->contador_semilla * 59u;
    }
    this->contador_semilla = this->contador_semilla + 1u;

    this->secuencia.inicializar(semilla, SecuenciaEspejoTocador::LONGITUD_SECUENCIA);
    this->activo = true;
    this->en_vista_previa = false;
    this->mostrando_en_espejo = false;
    this->temporizador_espejo = 0.60;
    this->paso_espejo_actual = 0;

    set_visible(true);
    set_mouse_filter(MOUSE_FILTER_STOP);

    if (this->label_titulo != nullptr) {
        this->label_titulo->set_text(String("Espejo del Tocador - Repite el orden y cantidad exactos"));
    }
    if (this->boton_preview_tocador != nullptr) {
        this->boton_preview_tocador->set_visible(false);
    }
    if (this->contenedor_minijuego != nullptr) {
        this->contenedor_minijuego->set_visible(true);
    }
    if (this->fila_botones_implementos != nullptr) {
        this->fila_botones_implementos->set_visible(true);
    }
    habilitar_botones_implementos(false);

    if (this->reflejo_espejo != nullptr) {
        this->reflejo_espejo->set_visible(false);
    }
    if (this->label_reflejo_nombre != nullptr) {
        this->label_reflejo_nombre->set_visible(false);
    }
    if (this->label_estado != nullptr) {
        this->label_estado->set_text(
            String("Observa el espejo: memoriza que implementos aparecen, su orden exacto y cuantas veces...")
        );
    }
}

void MinijuegoTocadorController::cerrar_minijuego_tocador(bool cancelado) {
    if (!this->activo) {
        return;
    }
    this->activo = false;
    this->en_vista_previa = false;
    set_visible(false);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    if (cancelado) {
        emit_signal("tocador_cancelado");
    }
}

bool MinijuegoTocadorController::esta_activo() const {
    return this->activo;
}

void MinijuegoTocadorController::_process(double delta) {
    if (!this->activo || this->en_vista_previa || Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    if (!this->secuencia.estaEnDemostracion()) {
        return;
    }

    this->temporizador_espejo = this->temporizador_espejo - delta;
    if (this->temporizador_espejo > 0.0) {
        return;
    }

    if (this->mostrando_en_espejo) {
        // Pausa breve en blanco entre apariciones para distinguir implementos repetidos
        this->mostrando_en_espejo = false;
        this->temporizador_espejo = 0.35;
        if (this->reflejo_espejo != nullptr) {
            this->reflejo_espejo->set_visible(false);
        }
        if (this->label_reflejo_nombre != nullptr) {
            this->label_reflejo_nombre->set_visible(false);
        }
        return;
    }

    // Fase 1: extraemos el siguiente implemento de la Designar::DynQueue
    if (this->secuencia.haySiguienteEnEspejo()) {
        ImplementoTocador actual = this->secuencia.extraerSiguienteDeEspejo();
        this->paso_espejo_actual = this->paso_espejo_actual + 1;
        this->mostrando_en_espejo = true;
        this->temporizador_espejo = 0.90;

        int idx = static_cast<int>(actual);
        if (this->reflejo_espejo != nullptr && idx >= 0 && idx < static_cast<int>(this->texturas_implementos.size())) {
            this->reflejo_espejo->set_texture(this->texturas_implementos[static_cast<Designar::nat_t>(idx)]);
            this->reflejo_espejo->set_visible(true);
        }
        String nombre = String::utf8(SecuenciaEspejoTocador::nombreImplemento(actual).c_str());
        if (this->label_reflejo_nombre != nullptr) {
            this->label_reflejo_nombre->set_text(nombre);
            this->label_reflejo_nombre->set_visible(true);
        }
        if (this->label_estado != nullptr) {
            this->label_estado->set_text(
                String("Reflejo ") + String::num_int64(this->paso_espejo_actual) +
                String(" de ") + String::num_int64(this->secuencia.getLongitudSecuencia()) +
                String(": ") + nombre
            );
        }
        return;
    }

    // Fase 2: habilitamos los 4 implementos para que Elara responda en orden y cantidad exactos
    this->secuencia.finalizarDemostracionEspejo();
    habilitar_botones_implementos(true);
    if (this->label_estado != nullptr) {
        this->label_estado->set_text(
            String("¡Tu turno! Haz clic en los implementos en el MISMO orden y cantidad (0 / ") +
            String::num_int64(this->secuencia.getLongitudSecuencia()) + String(").")
        );
    }
}

void MinijuegoTocadorController::_on_implemento_pressed(int id_implemento) {
    if (!this->activo || this->en_vista_previa || this->secuencia.estaEnDemostracion()) {
        return;
    }

    ImplementoTocador impl = static_cast<ImplementoTocador>(id_implemento);
    ResultadoPasoTocador res = this->secuencia.registrarSeleccionJugador(impl);

    if (res == ResultadoPasoTocador::FALLO) {
        // Si falla el orden o cantidad, se cierra el minijuego y debe volver a pasar por el tocador
        cerrar_minijuego_tocador(false);
        emit_signal("tocador_fallado");
        return;
    }

    if (res == ResultadoPasoTocador::SECUENCIA_COMPLETADA) {
        cerrar_minijuego_tocador(false);
        emit_signal("tocador_completado");
        return;
    }

    if (res == ResultadoPasoTocador::CORRECTO_CONTINUA && this->label_estado != nullptr) {
        this->label_estado->set_text(
            String("¡Correcto! Progreso: ") +
            String::num_int64(this->secuencia.getAciertosActuales()) +
            String(" / ") + String::num_int64(this->secuencia.getLongitudSecuencia())
        );
    }
}

void MinijuegoTocadorController::_on_salir_pressed() {
    cerrar_minijuego_tocador(true);
}

void MinijuegoTocadorController::set_ruta_imagen_tocador(const String& ruta) {
    this->ruta_imagen_tocador = ruta;
}

String MinijuegoTocadorController::get_ruta_imagen_tocador() const {
    return this->ruta_imagen_tocador;
}
