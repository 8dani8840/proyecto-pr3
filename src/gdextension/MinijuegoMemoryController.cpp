#include "MinijuegoMemoryController.hpp"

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
#include <godot_cpp/variant/rect2i.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MinijuegoMemoryController::MinijuegoMemoryController() {
    this->ruta_imagen_memory = String("res://assets/memory.png");
    this->activo = false;
    this->temporizador_cierre = 0.0;
    this->temporizador_resolucion_par_jugador = 0.0;
    this->temporizador_resolucion_par_ia = 0.0;
    this->temporizador_turno_ia = 0.0;
    this->ia_mostrando_primera_carta = false;
    this->ia_carta_pendiente_a = -1;
    this->ia_carta_pendiente_b = -1;
    this->contador_semilla = 1u;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->label_titulo = nullptr;
    this->label_estado = nullptr;
    this->grid_cartas = nullptr;
    this->boton_salir = nullptr;

    this->botones_cartas.clear();
    this->texturas_cartas.clear();
}

void MinijuegoMemoryController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_ruta_imagen_memory", "ruta"),
                         &MinijuegoMemoryController::set_ruta_imagen_memory);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_memory"),
                         &MinijuegoMemoryController::get_ruta_imagen_memory);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_memory"),
                 "set_ruta_imagen_memory", "get_ruta_imagen_memory");

    ClassDB::bind_method(D_METHOD("iniciar_minijuego"), &MinijuegoMemoryController::iniciar_minijuego);
    ClassDB::bind_method(D_METHOD("iniciar_minijuego_con_titulo", "titulo", "instruccion"),
                         &MinijuegoMemoryController::iniciar_minijuego_con_titulo);
    ClassDB::bind_method(D_METHOD("cerrar_minijuego", "cancelado"), &MinijuegoMemoryController::cerrar_minijuego);
    ClassDB::bind_method(D_METHOD("esta_activo"), &MinijuegoMemoryController::esta_activo);
    ClassDB::bind_method(D_METHOD("_on_carta_pressed", "indice"), &MinijuegoMemoryController::_on_carta_pressed);
    ClassDB::bind_method(D_METHOD("_on_salir_pressed"), &MinijuegoMemoryController::_on_salir_pressed);

    ADD_SIGNAL(MethodInfo("memory_completado", PropertyInfo(Variant::INT, "turnos")));
    ADD_SIGNAL(MethodInfo("memory_cancelado"));
}

void MinijuegoMemoryController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }
    set_anchors_preset(PRESET_FULL_RECT);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    set_visible(false);
}

void MinijuegoMemoryController::construir_ui_si_es_necesario() {
    if (this->panel_principal != nullptr) {
        return;
    }

    this->fondo_oscuro = memnew(ColorRect);
    this->fondo_oscuro->set_anchors_preset(PRESET_FULL_RECT);
    this->fondo_oscuro->set_color(Color(0.03f, 0.02f, 0.05f, 0.84f));
    this->fondo_oscuro->set_mouse_filter(MOUSE_FILTER_STOP);
    add_child(this->fondo_oscuro);

    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(PRESET_FULL_RECT);
    centro->set_mouse_filter(MOUSE_FILTER_IGNORE);
    this->fondo_oscuro->add_child(centro);

    this->panel_principal = memnew(PanelContainer);
    this->panel_principal->set_custom_minimum_size(Vector2(760.0f, 590.0f));
    Ref<StyleBoxFlat> estilo_panel;
    estilo_panel.instantiate();
    estilo_panel->set_bg_color(Color(0.08f, 0.06f, 0.11f, 0.96f));
    estilo_panel->set_border_color(Color(0.76f, 0.58f, 0.30f, 0.95f));
    estilo_panel->set_border_width_all(3);
    estilo_panel->set_corner_radius_all(12);
    estilo_panel->set_content_margin_all(18.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo_panel);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 10);
    this->panel_principal->add_child(vbox);

    HBoxContainer* cabecera = memnew(HBoxContainer);
    cabecera->add_theme_constant_override("separation", 12);
    vbox->add_child(cabecera);

    this->label_titulo = memnew(Label);
    this->label_titulo->set_text(String("Memoria de la Llave - Encuentra 1 par de LUPAS"));
    this->label_titulo->set_h_size_flags(SIZE_EXPAND_FILL);
    this->label_titulo->add_theme_color_override("font_color", Color(0.97f, 0.87f, 0.62f, 1.0f));
    this->label_titulo->add_theme_font_size_override("font_size", 21);
    cabecera->add_child(this->label_titulo);

    this->boton_salir = memnew(Button);
    this->boton_salir->set_text(String("Salir"));
    this->boton_salir->set_focus_mode(FOCUS_NONE);
    this->boton_salir->set_custom_minimum_size(Vector2(92.0f, 36.0f));
    this->boton_salir->connect("pressed", Callable(this, "_on_salir_pressed"));
    cabecera->add_child(this->boton_salir);

    this->label_estado = memnew(Label);
    this->label_estado->add_theme_color_override("font_color", Color(0.90f, 0.88f, 0.96f, 1.0f));
    this->label_estado->add_theme_font_size_override("font_size", 15);
    this->label_estado->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    vbox->add_child(this->label_estado);

    CenterContainer* centro_grid = memnew(CenterContainer);
    centro_grid->set_v_size_flags(SIZE_EXPAND_FILL);
    vbox->add_child(centro_grid);

    this->grid_cartas = memnew(GridContainer);
    this->grid_cartas->set_columns(JuegoMemoria::COLUMNAS);
    this->grid_cartas->add_theme_constant_override("h_separation", 10);
    this->grid_cartas->add_theme_constant_override("v_separation", 10);
    centro_grid->add_child(this->grid_cartas);

    // Creamos los 24 botones del tablero 4x6 y los almacenamos en Designar::DynArray
    this->botones_cartas.clear();
    for (int i = 0; i < JuegoMemoria::TOTAL_CARTAS; ++i) {
        Button* btn = memnew(Button);
        btn->set_custom_minimum_size(Vector2(96.0f, 108.0f));
        btn->set_focus_mode(FOCUS_NONE);
        btn->set_expand_icon(true);
        btn->set_icon_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        btn->add_theme_font_size_override("font_size", 26);

        Ref<StyleBoxFlat> estilo_carta;
        estilo_carta.instantiate();
        estilo_carta->set_bg_color(Color(0.16f, 0.12f, 0.22f, 0.96f));
        estilo_carta->set_border_color(Color(0.68f, 0.52f, 0.28f, 0.95f));
        estilo_carta->set_border_width_all(2);
        estilo_carta->set_corner_radius_all(8);
        btn->add_theme_stylebox_override("normal", estilo_carta);

        Ref<StyleBoxFlat> estilo_hover;
        estilo_hover.instantiate();
        estilo_hover->set_bg_color(Color(0.24f, 0.17f, 0.34f, 1.0f));
        estilo_hover->set_border_color(Color(0.95f, 0.78f, 0.42f, 1.0f));
        estilo_hover->set_border_width_all(2);
        estilo_hover->set_corner_radius_all(8);
        btn->add_theme_stylebox_override("hover", estilo_hover);

        // Estilo explicito para botones deshabilitados (cartas descubiertas o turno IA):
        // evita que Godot 4 atenue los iconos de las cartas volteadas, garantizando que
        // el jugador vea con total nitidez el par descubierto por la IA antes de retirarlo.
        Ref<StyleBoxFlat> estilo_disabled;
        estilo_disabled.instantiate();
        estilo_disabled->set_bg_color(Color(0.18f, 0.14f, 0.25f, 0.98f));
        estilo_disabled->set_border_color(Color(0.84f, 0.68f, 0.36f, 0.98f));
        estilo_disabled->set_border_width_all(2);
        estilo_disabled->set_corner_radius_all(8);
        btn->add_theme_stylebox_override("disabled", estilo_disabled);
        btn->add_theme_color_override("icon_disabled_color", Color(1.0f, 1.0f, 1.0f, 1.0f));
        btn->add_theme_color_override("font_disabled_color", Color(0.92f, 0.88f, 0.78f, 1.0f));

        btn->connect("pressed", Callable(this, "_on_carta_pressed").bind(i));
        this->grid_cartas->add_child(btn);
        this->botones_cartas.append(btn);
    }
}

void MinijuegoMemoryController::cargar_texturas_desde_memory() {
    this->texturas_cartas.clear();

    Ref<Image> img_origen;
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && loader->exists(this->ruta_imagen_memory)) {
        Ref<Texture2D> tex = loader->load(this->ruta_imagen_memory);
        if (tex.is_valid()) {
            img_origen = tex->get_image();
        }
    }
    if (img_origen.is_null() || img_origen->is_empty()) {
        if (ProjectSettings* ps = ProjectSettings::get_singleton()) {
            img_origen = Image::load_from_file(ps->globalize_path(this->ruta_imagen_memory));
        }
    }
    if (img_origen.is_null() || img_origen->is_empty()) {
        return;
    }

    int ancho = img_origen->get_width();
    int alto = img_origen->get_height();

    // Detectamos automaticamente los margenes blancos exteriores de `memory.png`
    // para recortar exactamente la cuadricula 4x6 de cartas.
    int min_x = ancho;
    int max_x = 0;
    int min_y = alto;
    int max_y = 0;
    int paso = 4;
    for (int y = 0; y < alto; y += paso) {
        for (int x = 0; x < ancho; x += paso) {
            Color px = img_origen->get_pixel(x, y);
            bool es_blanco = (px.a < 0.1f) || (px.r > 0.94f && px.g > 0.94f && px.b > 0.94f);
            if (!es_blanco) {
                if (x < min_x) min_x = x;
                if (x > max_x) max_x = x;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
    }

    if (min_x >= max_x || min_y >= max_y) {
        min_x = 0;
        max_x = ancho - 1;
        min_y = 0;
        max_y = alto - 1;
    }

    float ancho_grid = static_cast<float>(max_x - min_x + 1);
    float alto_grid = static_cast<float>(max_y - min_y + 1);
    float ancho_celda = ancho_grid / static_cast<float>(JuegoMemoria::COLUMNAS);
    float alto_celda = alto_grid / static_cast<float>(JuegoMemoria::FILAS);

    // Recortamos cada una de las 24 cartas y las guardamos en Designar::DynArray
    for (int f = 0; f < JuegoMemoria::FILAS; ++f) {
        for (int c = 0; c < JuegoMemoria::COLUMNAS; ++c) {
            int rx = min_x + static_cast<int>(c * ancho_celda);
            int ry = min_y + static_cast<int>(f * alto_celda);
            int rw = static_cast<int>(ancho_celda);
            int rh = static_cast<int>(alto_celda);

            // Margen interno minimo para retirar bordes blancos entre cartas
            int pad_x = static_cast<int>(ancho_celda * 0.04f);
            int pad_y = static_cast<int>(alto_celda * 0.04f);
            rx += pad_x;
            ry += pad_y;
            rw -= (pad_x * 2);
            rh -= (pad_y * 2);

            if (rx < 0) rx = 0;
            if (ry < 0) ry = 0;
            if (rx + rw > ancho) rw = ancho - rx;
            if (ry + rh > alto) rh = alto - ry;

            Ref<Image> recorte = img_origen->get_region(Rect2i(rx, ry, rw, rh));
            Ref<Texture2D> tex_carta = ImageTexture::create_from_image(recorte);
            this->texturas_cartas.append(tex_carta);
        }
    }
}

void MinijuegoMemoryController::refrescar_tablero_ui() {
    for (Designar::nat_t i = 0; i < this->botones_cartas.size(); ++i) {
        Button* btn = this->botones_cartas[i];
        const CartaMemoria* carta = this->juego.getCarta(static_cast<int>(i));
        if (btn == nullptr || carta == nullptr) {
            continue;
        }

        if (carta->eliminada) {
            // Carta emparejada -> retirada visualmente del tablero manteniendo la cuadricula
            btn->set_disabled(true);
            btn->set_button_icon(Ref<Texture2D>());
            btn->set_text(String(""));
            btn->set_modulate(Color(1.0f, 1.0f, 1.0f, 0.0f));
            continue;
        }

        btn->set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));

        if (carta->bocaArriba) {
            // Resaltado sutil mientras el jugador o la IA muestran el par recien encontrado antes de retirarlo
            if (this->juego.estaEsperandoResolucionParIA() ||
                this->juego.estaEsperandoResolucionParJugador()) {
                btn->set_modulate(Color(1.0f, 0.94f, 0.68f, 1.0f));
            }
            int idx_tex = carta->srcFila * JuegoMemoria::COLUMNAS + carta->srcCol;
            if (idx_tex >= 0 && idx_tex < static_cast<int>(this->texturas_cartas.size())) {
                btn->set_button_icon(this->texturas_cartas[static_cast<Designar::nat_t>(idx_tex)]);
                btn->set_text(String(""));
            } else {
                btn->set_button_icon(Ref<Texture2D>());
                btn->set_text(carta->esLupa ? String("LUPA") : String::num_int64(carta->tipoSimbolo));
            }
            btn->set_disabled(true);
        } else {
            btn->set_button_icon(Ref<Texture2D>());
            btn->set_text(String("?"));
            bool habilitado = (this->juego.getTurnoActual() == TurnoMemoria::JUGADOR) &&
                              !this->juego.estaEsperandoCierre() &&
                              !this->juego.estaEsperandoResolucionParJugador() &&
                              !this->juego.estaEsperandoResolucionParIA() &&
                              !this->juego.ganoJugador();
            btn->set_disabled(!habilitado);
        }
    }
}

void MinijuegoMemoryController::actualizar_texto_estado(const String& mensaje_extra) {
    if (this->label_estado == nullptr) {
        return;
    }
    String turno_txt = (this->juego.getTurnoActual() == TurnoMemoria::JUGADOR)
                           ? String("Turno: ELARA")
                           : String("Turno: IA");
    String base = turno_txt +
                  String("  |  Pares de lupas disponibles: ") +
                  String::num_int64(this->juego.getParesLupasDisponibles()) +
                  String("  |  Pares retirados: ") +
                  String::num_int64(this->juego.getParesTotalesEliminados());
    if (!mensaje_extra.is_empty()) {
        base = base + String("\n") + mensaje_extra;
    }
    this->label_estado->set_text(base);
}

void MinijuegoMemoryController::iniciar_minijuego() {
    iniciar_minijuego_con_titulo(
        String("Memoria - Encuentra 1 par de LUPAS"),
        String("Voltea 2 cartas por turno. Encuentra 1 par de LUPAS para desbloquear la pista.")
    );
}

void MinijuegoMemoryController::iniciar_minijuego_con_titulo(const String& titulo,
                                                             const String& instruccion) {
    construir_ui_si_es_necesario();
    if (this->texturas_cartas.is_empty()) {
        cargar_texturas_desde_memory();
    }

    if (this->label_titulo != nullptr && !titulo.is_empty()) {
        this->label_titulo->set_text(titulo);
    }

    unsigned int semilla = this->contador_semilla * 131u;
    if (Time* t = Time::get_singleton()) {
        semilla = static_cast<unsigned int>(t->get_ticks_msec()) + this->contador_semilla * 97u;
    }
    this->contador_semilla = this->contador_semilla + 1u;

    this->juego.inicializar(semilla);
    this->activo = true;
    this->temporizador_cierre = 0.0;
    this->temporizador_resolucion_par_jugador = 0.0;
    this->temporizador_resolucion_par_ia = 0.0;
    this->temporizador_turno_ia = 0.0;
    this->ia_mostrando_primera_carta = false;
    this->ia_carta_pendiente_a = -1;
    this->ia_carta_pendiente_b = -1;

    set_visible(true);
    set_mouse_filter(MOUSE_FILTER_STOP);
    refrescar_tablero_ui();
    actualizar_texto_estado(instruccion);
}

void MinijuegoMemoryController::cerrar_minijuego(bool cancelado) {
    if (!this->activo) {
        return;
    }
    this->activo = false;
    set_visible(false);
    set_mouse_filter(MOUSE_FILTER_IGNORE);

    if (cancelado) {
        emit_signal("memory_cancelado");
    }
}

bool MinijuegoMemoryController::esta_activo() const {
    return this->activo;
}

void MinijuegoMemoryController::_on_carta_pressed(int indice) {
    if (!this->activo || this->juego.getTurnoActual() != TurnoMemoria::JUGADOR ||
        this->juego.estaEsperandoCierre() || this->juego.estaEsperandoResolucionParJugador() ||
        this->juego.estaEsperandoResolucionParIA()) {
        return;
    }

    ResultadoVolteoMemoria res = this->juego.voltearCartaJugador(indice);
    if (res == ResultadoVolteoMemoria::INVALIDO) {
        return;
    }

    refrescar_tablero_ui();

    if (res == ResultadoVolteoMemoria::PRIMERA_CARTA) {
        actualizar_texto_estado(String("Selecciona la segunda carta."));
    } else if (res == ResultadoVolteoMemoria::PAR_LUPA_VICTORIA_JUGADOR) {
        // Mostramos claramente el par de lupas antes de resolver y cerrar el minijuego
        this->temporizador_resolucion_par_jugador = 1.15;
        actualizar_texto_estado(
            String("Encontraste un par de LUPAS... mostrando cartas antes de completar.")
        );
    } else if (res == ResultadoVolteoMemoria::PAR_OTRO_SIMBOLO) {
        // Mostramos claramente el par del jugador antes de retirarlo del tablero
        this->temporizador_resolucion_par_jugador = 1.15;
        actualizar_texto_estado(
            String("Par encontrado... mostrando cartas antes de retirarlas.")
        );
    } else if (res == ResultadoVolteoMemoria::NO_COINCIDE) {
        this->temporizador_cierre = 0.80;
        actualizar_texto_estado(String("No coinciden. Las cartas se voltearan y jugara la IA..."));
    }
}

void MinijuegoMemoryController::_on_salir_pressed() {
    cerrar_minijuego(true);
}

void MinijuegoMemoryController::_process(double delta) {
    if (!this->activo || Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // 1. Pausa breve para mostrar dos cartas que no coincidieron antes de voltearlas
    if (this->juego.estaEsperandoCierre()) {
        this->temporizador_cierre = this->temporizador_cierre - delta;
        if (this->temporizador_cierre <= 0.0) {
            this->juego.cerrarCartasNoCoincidentes();
            refrescar_tablero_ui();
            if (this->juego.getTurnoActual() == TurnoMemoria::IA) {
                this->temporizador_turno_ia = 0.55;
                actualizar_texto_estado(String("La IA esta eligiendo dos cartas..."));
            } else {
                actualizar_texto_estado(String("Tu turno. Busca un par de LUPAS."));
            }
        }
        return;
    }

    // 1a. Pausa visible para mostrar las dos cartas que el jugador emparejo antes de retirarlas
    if (this->juego.estaEsperandoResolucionParJugador()) {
        this->temporizador_resolucion_par_jugador = this->temporizador_resolucion_par_jugador - delta;
        if (this->temporizador_resolucion_par_jugador <= 0.0) {
            bool fue_lupa = this->juego.esParJugadorPendienteLupa();
            this->juego.resolverParJugadorPendiente();
            refrescar_tablero_ui();
            if (fue_lupa) {
                int turnos = this->juego.getTotalTurnosJugados();
                cerrar_minijuego(false);
                emit_signal("memory_completado", turnos);
            } else {
                this->temporizador_turno_ia = 0.55;
                actualizar_texto_estado(
                    String("Par retirado. Necesitas un par de LUPAS. Ahora juega la IA...")
                );
            }
        }
        return;
    }

    // 1b. Pausa visible para mostrar las dos cartas que la IA emparejo antes de retirarlas
    if (this->juego.estaEsperandoResolucionParIA()) {
        this->temporizador_resolucion_par_ia = this->temporizador_resolucion_par_ia - delta;
        if (this->temporizador_resolucion_par_ia <= 0.0) {
            bool fue_lupa = this->juego.esParIAPendienteLupa();
            this->juego.resolverParIAPendiente();
            refrescar_tablero_ui();
            if (fue_lupa) {
                actualizar_texto_estado(
                    String("La IA retiro un par de lupas, pero aun queda 1 par de LUPAS disponible. Tu turno.")
                );
            } else {
                actualizar_texto_estado(
                    String("La IA retiro el par encontrado del tablero. Tu turno, busca las LUPAS.")
                );
            }
        }
        return;
    }

    // 2. Turno automatico de la IA en dos tiempos visibles:
    //    Paso A: voltea la primera carta y la muestra 0.55s.
    //    Paso B: voltea la segunda carta; si forman par, las deja visibles 1.35s antes de retirarlas.
    if (this->juego.getTurnoActual() == TurnoMemoria::IA && !this->juego.ganoJugador()) {
        this->temporizador_turno_ia = this->temporizador_turno_ia - delta;
        if (this->temporizador_turno_ia <= 0.0) {
            if (!this->ia_mostrando_primera_carta) {
                int cA = -1;
                int cB = -1;
                if (!this->juego.elegirJugadaIA(cA, cB)) {
                    // Si no queda jugada valida para la IA (ej. solo queda el par de lupas), cede a Elara
                    this->juego.ejecutarJugadaIA(-1, -1);
                    refrescar_tablero_ui();
                    actualizar_texto_estado(String("La IA pasa el turno. Te toca encontrar las lupas."));
                    return;
                }

                // Paso A: mostramos primero la primera carta volteada por la IA
                this->ia_carta_pendiente_a = cA;
                this->ia_carta_pendiente_b = cB;
                this->ia_mostrando_primera_carta = true;
                this->juego.revelarPrimeraCartaIA(cA);
                refrescar_tablero_ui();
                this->temporizador_turno_ia = 0.55;
                actualizar_texto_estado(String("La IA volteo su primera carta..."));
                return;
            }

            // Paso B: mostramos la segunda carta de la IA y evaluamos si formo par
            int cA = this->ia_carta_pendiente_a;
            int cB = this->ia_carta_pendiente_b;
            this->ia_mostrando_primera_carta = false;
            this->ia_carta_pendiente_a = -1;
            this->ia_carta_pendiente_b = -1;

            ResultadoVolteoMemoria res_ia = this->juego.ejecutarJugadaIA(cA, cB);
            refrescar_tablero_ui();

            if (res_ia == ResultadoVolteoMemoria::PAR_LUPA_IA) {
                // Dejamos ambas cartas visibles 1.35s para que el jugador vea el par antes de retirarlo
                this->temporizador_resolucion_par_ia = 1.35;
                actualizar_texto_estado(
                    String("La IA encontro un par de lupas... mostrando cartas antes de retirarlas.")
                );
            } else if (res_ia == ResultadoVolteoMemoria::PAR_OTRO_SIMBOLO) {
                // Dejamos ambas cartas visibles 1.35s para que el jugador vea el par antes de retirarlo
                this->temporizador_resolucion_par_ia = 1.35;
                actualizar_texto_estado(
                    String("La IA encontro un par... mostrando cartas antes de retirarlas.")
                );
            } else if (res_ia == ResultadoVolteoMemoria::NO_COINCIDE) {
                this->temporizador_cierre = 0.95;
                actualizar_texto_estado(String("La IA no acerto. Volteando cartas..."));
            }
        }
    }
}

void MinijuegoMemoryController::set_ruta_imagen_memory(const String& ruta) {
    this->ruta_imagen_memory = ruta;
}

String MinijuegoMemoryController::get_ruta_imagen_memory() const {
    return this->ruta_imagen_memory;
}
