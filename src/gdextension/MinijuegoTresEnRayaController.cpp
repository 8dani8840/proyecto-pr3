#include "MinijuegoTresEnRayaController.hpp"

#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <cmath>

using namespace godot;

// ============================================================================
// Implementacion de ExplosionVisualActiva
// ============================================================================
ExplosionVisualActiva::ExplosionVisualActiva() {
    this->nodoContenedor = nullptr;
    this->tiempoRestante = 0.0;
}

ExplosionVisualActiva::ExplosionVisualActiva(Control* nodo, double duracion) {
    this->nodoContenedor = nodo;
    this->tiempoRestante = duracion;
}

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MinijuegoTresEnRayaController::MinijuegoTresEnRayaController() {
    this->filas = 6;
    this->columnas = 6;
    this->puntaje_objetivo = 2000;
    this->puntos_por_acierto = 200;
    this->ruta_atlas_fichas = String("res://assets/tres_en_raya.jpg");

    this->activo = false;
    this->temporizador_fase = 0.0;
    this->fase_animacion = FaseAnimacionMinijuego::INACTIVO;
    this->fila_seleccionada = -1;
    this->col_seleccionada = -1;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->fondo_referencia = nullptr;
    this->label_objetivo = nullptr;
    this->label_puntaje = nullptr;
    this->label_estado_combo = nullptr;
    this->barra_progreso_puntaje = nullptr;
    this->grilla_tablero = nullptr;
    this->capa_explosiones = nullptr;
    this->boton_cerrar = nullptr;
}

void MinijuegoTresEnRayaController::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_filas", "filas"), &MinijuegoTresEnRayaController::set_filas);
    ClassDB::bind_method(D_METHOD("get_filas"), &MinijuegoTresEnRayaController::get_filas);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "filas", PROPERTY_HINT_RANGE, "5,8,1"),
                 "set_filas", "get_filas");

    ClassDB::bind_method(D_METHOD("set_columnas", "columnas"), &MinijuegoTresEnRayaController::set_columnas);
    ClassDB::bind_method(D_METHOD("get_columnas"), &MinijuegoTresEnRayaController::get_columnas);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "columnas", PROPERTY_HINT_RANGE, "5,8,1"),
                 "set_columnas", "get_columnas");

    ClassDB::bind_method(D_METHOD("set_puntaje_objetivo", "objetivo"),
                         &MinijuegoTresEnRayaController::set_puntaje_objetivo);
    ClassDB::bind_method(D_METHOD("get_puntaje_objetivo"),
                         &MinijuegoTresEnRayaController::get_puntaje_objetivo);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "puntaje_objetivo", PROPERTY_HINT_RANGE, "200,10000,200"),
                 "set_puntaje_objetivo", "get_puntaje_objetivo");

    ClassDB::bind_method(D_METHOD("set_puntos_por_acierto", "puntos"),
                         &MinijuegoTresEnRayaController::set_puntos_por_acierto);
    ClassDB::bind_method(D_METHOD("get_puntos_por_acierto"),
                         &MinijuegoTresEnRayaController::get_puntos_por_acierto);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "puntos_por_acierto", PROPERTY_HINT_RANGE, "50,1000,50"),
                 "set_puntos_por_acierto", "get_puntos_por_acierto");

    ClassDB::bind_method(D_METHOD("set_ruta_atlas_fichas", "ruta"),
                         &MinijuegoTresEnRayaController::set_ruta_atlas_fichas);
    ClassDB::bind_method(D_METHOD("get_ruta_atlas_fichas"),
                         &MinijuegoTresEnRayaController::get_ruta_atlas_fichas);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_atlas_fichas"),
                 "set_ruta_atlas_fichas", "get_ruta_atlas_fichas");

    // Metodos publicos y callbacks
    ClassDB::bind_method(D_METHOD("iniciar_minijuego"), &MinijuegoTresEnRayaController::iniciar_minijuego);
    ClassDB::bind_method(D_METHOD("cancelar_minijuego"), &MinijuegoTresEnRayaController::cancelar_minijuego);
    ClassDB::bind_method(D_METHOD("esta_activo"), &MinijuegoTresEnRayaController::esta_activo);
    ClassDB::bind_method(D_METHOD("_on_celda_pulsada", "fila", "columna"),
                         &MinijuegoTresEnRayaController::_on_celda_pulsada);
    ClassDB::bind_method(D_METHOD("_on_cerrar_pulsado"),
                         &MinijuegoTresEnRayaController::_on_cerrar_pulsado);

    // Señales emitidas al terminar con exito, fallar sin movimientos o cancelar
    ADD_SIGNAL(MethodInfo("minijuego_completado",
                          PropertyInfo(Variant::INT, "puntaje"),
                          PropertyInfo(Variant::INT, "combinaciones")));
    ADD_SIGNAL(MethodInfo("minijuego_fallido",
                          PropertyInfo(Variant::STRING, "motivo")));
    ADD_SIGNAL(MethodInfo("minijuego_cancelado"));
}

void MinijuegoTresEnRayaController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    set_anchors_preset(Control::PRESET_FULL_RECT);
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    set_visible(false);

    construir_interfaz_si_es_necesario();
    cargar_texturas_desde_atlas();
}

void MinijuegoTresEnRayaController::construir_interfaz_si_es_necesario() {
    if (this->fondo_oscuro != nullptr) {
        return;
    }

    // 1. Fondo semitransparente que bloquea clics hacia la habitacion mientras juegas
    this->fondo_oscuro = memnew(ColorRect);
    this->fondo_oscuro->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_oscuro->set_color(Color(0.03f, 0.02f, 0.05f, 0.86f));
    this->fondo_oscuro->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    add_child(this->fondo_oscuro);

    // 2. Imagen tres_en_raya.jpg atenuada en el fondo como referencia tematica de la pared
    this->fondo_referencia = memnew(TextureRect);
    this->fondo_referencia->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_referencia->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->fondo_referencia->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_COVERED);
    this->fondo_referencia->set_modulate(Color(1.0f, 1.0f, 1.0f, 0.16f));
    this->fondo_referencia->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    this->fondo_oscuro->add_child(this->fondo_referencia);

    // 3. Contenedor centrado para el tablero del sello
    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_oscuro->add_child(centro);

    this->panel_principal = memnew(PanelContainer);
    this->panel_principal->set_custom_minimum_size(Vector2(660.0f, 600.0f));

    Ref<StyleBoxFlat> estilo_panel;
    estilo_panel.instantiate();
    estilo_panel->set_bg_color(Color(0.08f, 0.08f, 0.11f, 0.96f));
    estilo_panel->set_border_color(Color(0.58f, 0.39f, 0.22f, 1.0f));
    estilo_panel->set_border_width_all(4);
    estilo_panel->set_corner_radius_all(10);
    estilo_panel->set_content_margin_all(18.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo_panel);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 10);
    this->panel_principal->add_child(vbox);

    // 4. Encabezado narrativo del objetivo por puntos (sin limite de tiempo)
    this->label_objetivo = memnew(Label);
    this->label_objetivo->set_text(
        "Combina 3 o mas fichas iguales (fila, columna o diagonal): +200 puntos por acierto hasta llegar a 2000."
    );
    this->label_objetivo->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_objetivo->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    this->label_objetivo->add_theme_font_size_override("font_size", 16);
    this->label_objetivo->add_theme_color_override("font_color", Color(0.96f, 0.87f, 0.58f, 1.0f));
    vbox->add_child(this->label_objetivo);

    // 5. Fila de HUD: puntaje acumulado y boton salir (sin contador de tiempo)
    HBoxContainer* barra_info = memnew(HBoxContainer);
    barra_info->add_theme_constant_override("separation", 16);
    vbox->add_child(barra_info);

    this->label_puntaje = memnew(Label);
    this->label_puntaje->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    this->label_puntaje->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_puntaje->add_theme_font_size_override("font_size", 19);
    this->label_puntaje->add_theme_color_override("font_color", Color(0.70f, 0.94f, 0.75f, 1.0f));
    barra_info->add_child(this->label_puntaje);

    this->boton_cerrar = memnew(Button);
    this->boton_cerrar->set_text("Salir");
    this->boton_cerrar->set_focus_mode(Control::FOCUS_NONE);
    this->boton_cerrar->connect("pressed", Callable(this, "_on_cerrar_pulsado"));
    barra_info->add_child(this->boton_cerrar);

    // 6. Barra de progreso de puntaje hacia la meta de 2000 puntos
    this->barra_progreso_puntaje = memnew(ProgressBar);
    this->barra_progreso_puntaje->set_min(0.0);
    this->barra_progreso_puntaje->set_max(static_cast<double>(this->puntaje_objetivo));
    this->barra_progreso_puntaje->set_value(0.0);
    this->barra_progreso_puntaje->set_show_percentage(false);
    this->barra_progreso_puntaje->set_custom_minimum_size(Vector2(0.0f, 16.0f));
    vbox->add_child(this->barra_progreso_puntaje);

    // 7. Etiqueta de combos / estado
    this->label_estado_combo = memnew(Label);
    this->label_estado_combo->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado_combo->add_theme_font_size_override("font_size", 15);
    this->label_estado_combo->add_theme_color_override("font_color", Color(0.86f, 0.76f, 1.0f, 1.0f));
    this->label_estado_combo->set_text("Selecciona una ficha y luego una adyacente para intercambiar.");
    vbox->add_child(this->label_estado_combo);

    // 8. Contenedor centrado para la cuadricula del tablero
    CenterContainer* centro_grilla = memnew(CenterContainer);
    centro_grilla->set_v_size_flags(Control::SIZE_EXPAND_FILL);
    vbox->add_child(centro_grilla);

    this->grilla_tablero = memnew(GridContainer);
    this->grilla_tablero->set_columns(this->columnas);
    this->grilla_tablero->add_theme_constant_override("h_separation", 6);
    this->grilla_tablero->add_theme_constant_override("v_separation", 6);
    centro_grilla->add_child(this->grilla_tablero);

    // 9. Capa superior para dibujar las mini-explosiones (CPUParticles2D + destellos)
    this->capa_explosiones = memnew(Control);
    this->capa_explosiones->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->capa_explosiones->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    add_child(this->capa_explosiones);
}

void MinijuegoTresEnRayaController::cargar_texturas_desde_atlas() {
    this->texturas_fichas.clear();

    Ref<Resource> res = ResourceLoader::get_singleton()->load(this->ruta_atlas_fichas);
    Ref<Texture2D> atlas_base = res;
    if (atlas_base.is_null()) {
        return;
    }

    if (this->fondo_referencia != nullptr) {
        this->fondo_referencia->set_texture(atlas_base);
    }

    // Recortamos los 6 iconos goticos de la cuadricula 10x7 en tres_en_raya.jpg:
    //   0 = Calavera (fila 0, col 0)
    //   1 = Pocion morada (fila 0, col 1)
    //   2 = Corazon oscuro (fila 0, col 2)
    //   3 = Ojo (fila 0, col 3)
    //   4 = Diente (fila 0, col 5)
    //   5 = Arana (fila 0, col 9)
    const double ancho_img = static_cast<double>(atlas_base->get_width());
    const double alto_img = static_cast<double>(atlas_base->get_height());

    const double inicio_x = ancho_img * 0.172;
    const double inicio_y = alto_img * 0.098;
    const double ancho_celda = (ancho_img * 0.656) / 10.0;
    const double alto_celda = (alto_img * 0.804) / 7.0;
    const double margen_x = ancho_celda * 0.08;
    const double margen_y = alto_celda * 0.08;

    // Coordenadas de columna en la fila 0 almacenadas en DynArray de DeSiGNAR
    Designar::DynArray<int> columnas_iconos;
    columnas_iconos.append(0);
    columnas_iconos.append(1);
    columnas_iconos.append(2);
    columnas_iconos.append(3);
    columnas_iconos.append(5);
    columnas_iconos.append(9);

    for (Designar::nat_t i = 0; i < columnas_iconos.size(); ++i) {
        int col = columnas_iconos[i];
        Ref<AtlasTexture> recorte;
        recorte.instantiate();
        recorte->set_atlas(atlas_base);

        double rx = inicio_x + (static_cast<double>(col) * ancho_celda) + margen_x;
        double ry = inicio_y + margen_y;
        double rw = ancho_celda - (2.0 * margen_x);
        double rh = alto_celda - (2.0 * margen_y);
        recorte->set_region(Rect2(static_cast<float>(rx), static_cast<float>(ry),
                                  static_cast<float>(rw), static_cast<float>(rh)));

        this->texturas_fichas.append(recorte);
    }
}

void MinijuegoTresEnRayaController::reconstruir_grilla_botones() {
    if (this->grilla_tablero == nullptr) {
        return;
    }

    // Limpiamos botones previos
    int hijos = this->grilla_tablero->get_child_count();
    for (int i = hijos - 1; i >= 0; --i) {
        Node* hijo = this->grilla_tablero->get_child(i);
        this->grilla_tablero->remove_child(hijo);
        hijo->queue_free();
    }
    this->botones_celdas.clear();
    this->grilla_tablero->set_columns(this->columnas);

    // Creamos un boton clickable por cada celda (fila, columna) y lo guardamos en DynArray
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            Button* btn = memnew(Button);
            btn->set_custom_minimum_size(Vector2(66.0f, 66.0f));
            btn->set_focus_mode(Control::FOCUS_NONE);
            btn->set_expand_icon(true);
            btn->set_icon_alignment(HORIZONTAL_ALIGNMENT_CENTER);
            btn->connect("pressed", Callable(this, "_on_celda_pulsada").bind(f, c));

            this->grilla_tablero->add_child(btn);
            this->botones_celdas.append(btn);
        }
    }
}

Color MinijuegoTresEnRayaController::obtener_color_ficha(int tipo_ficha) const {
    switch (tipo_ficha) {
        case 0: return Color(0.92f, 0.88f, 0.72f, 1.0f); // Calavera: marfil dorado
        case 1: return Color(0.75f, 0.30f, 0.98f, 1.0f); // Pocion: morado brillante
        case 2: return Color(0.90f, 0.35f, 0.45f, 1.0f); // Corazon: carmesi oscuro
        case 3: return Color(0.35f, 0.85f, 1.00f, 1.0f); // Ojo: celeste electrico
        case 4: return Color(1.00f, 0.95f, 0.82f, 1.0f); // Diente: hueso luminoso
        case 5: return Color(1.00f, 0.32f, 0.28f, 1.0f); // Arana: rojo rubi
        default: return Color(1.0f, 0.85f, 0.40f, 1.0f);
    }
}

void MinijuegoTresEnRayaController::refrescar_fichas_visuales() {
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            int idx = (f * this->columnas) + c;
            if (static_cast<Designar::nat_t>(idx) >= this->botones_celdas.size()) {
                continue;
            }

            Button* btn = this->botones_celdas[static_cast<Designar::nat_t>(idx)];
            int tipo = this->tablero.getFicha(f, c);

            // Estilo visual de la celda (resaltado dorado si esta seleccionada)
            Ref<StyleBoxFlat> estilo;
            estilo.instantiate();
            bool es_seleccionada = (f == this->fila_seleccionada && c == this->col_seleccionada);

            if (tipo == TableroTresEnRaya::CELDA_VACIA) {
                estilo->set_bg_color(Color(0.28f, 0.16f, 0.36f, 0.45f));
                estilo->set_border_color(Color(1.0f, 0.85f, 0.35f, 0.9f));
                estilo->set_border_width_all(2);
                btn->set_button_icon(Ref<Texture2D>());
                btn->set_text("*");
            } else {
                estilo->set_bg_color(es_seleccionada
                                         ? Color(0.34f, 0.28f, 0.14f, 0.98f)
                                         : Color(0.18f, 0.24f, 0.22f, 0.95f));
                estilo->set_border_color(es_seleccionada
                                             ? Color(1.0f, 0.88f, 0.32f, 1.0f)
                                             : Color(0.32f, 0.38f, 0.36f, 0.9f));
                estilo->set_border_width_all(es_seleccionada ? 3 : 2);
                estilo->set_corner_radius_all(6);

                if (static_cast<Designar::nat_t>(tipo) < this->texturas_fichas.size()) {
                    btn->set_button_icon(this->texturas_fichas[static_cast<Designar::nat_t>(tipo)]);
                    btn->set_text("");
                } else {
                    btn->set_text(String::num_int64(tipo + 1));
                }
            }

            btn->add_theme_stylebox_override("normal", estilo);
            btn->add_theme_stylebox_override("hover", estilo);
            btn->add_theme_stylebox_override("pressed", estilo);
        }
    }
}

void MinijuegoTresEnRayaController::actualizar_hud_minijuego() {
    int puntaje_actual = this->tablero.getPuntaje();
    int meta = this->tablero.getPuntajeObjetivo();
    int aciertos = this->tablero.getTotalAciertosAVL();
    int aciertos_meta = (this->tablero.getPuntosPorAcierto() > 0)
                            ? (meta / this->tablero.getPuntosPorAcierto())
                            : 10;

    if (this->label_puntaje != nullptr) {
        this->label_puntaje->set_text(
            String("Puntos: ") + String::num_int64(puntaje_actual) +
            String(" / ") + String::num_int64(meta) +
            String("  |  Aciertos: ") + String::num_int64(aciertos) +
            String(" / ") + String::num_int64(aciertos_meta)
        );
    }
    if (this->barra_progreso_puntaje != nullptr) {
        this->barra_progreso_puntaje->set_max(static_cast<double>(meta));
        double valor_barra = (puntaje_actual > meta) ? static_cast<double>(meta)
                                                     : static_cast<double>(puntaje_actual);
        this->barra_progreso_puntaje->set_value(valor_barra);
    }
}

void MinijuegoTresEnRayaController::procesar_cola_explosiones() {
    // Consumimos en orden FIFO todos los eventos de mini-explosion encolados en DynQueue
    while (this->tablero.hayExplosionesPendientes()) {
        EventoExplosion ev = this->tablero.extraerSiguienteExplosion();
        crear_mini_explosion_en_celda(ev.fila, ev.columna, ev.tipoFicha, ev.nivelCombo);
    }
}

void MinijuegoTresEnRayaController::crear_mini_explosion_en_celda(int fila, int columna,
                                                                  int tipo_ficha, int nivel_combo) {
    if (this->capa_explosiones == nullptr) {
        return;
    }

    int idx = (fila * this->columnas) + columna;
    if (static_cast<Designar::nat_t>(idx) >= this->botones_celdas.size()) {
        return;
    }

    Button* btn = this->botones_celdas[static_cast<Designar::nat_t>(idx)];
    if (btn == nullptr) {
        return;
    }

    // Calculamos el centro exacto de la celda en coordenadas globales del overlay
    Vector2 centro_celda = btn->get_global_position() + (btn->get_size() * 0.5f);
    Color color_ficha = obtener_color_ficha(tipo_ficha);

    // Contenedor temporal para la mini-explosion (destello + particulas radiales)
    Control* contenedor = memnew(Control);
    contenedor->set_position(centro_celda);
    contenedor->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    this->capa_explosiones->add_child(contenedor);

    // 1. Destello central breve
    ColorRect* flash = memnew(ColorRect);
    flash->set_size(Vector2(54.0f, 54.0f));
    flash->set_position(Vector2(-27.0f, -27.0f));
    flash->set_color(Color(color_ficha.r, color_ficha.g, color_ficha.b, 0.72f));
    flash->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    contenedor->add_child(flash);

    // 2. Particulas radiales de mini-explosion con CPUParticles2D de Godot 4.7
    CPUParticles2D* particulas = memnew(CPUParticles2D);
    particulas->set_one_shot(true);
    particulas->set_explosiveness_ratio(0.95f);
    particulas->set_amount(18 + (nivel_combo * 4));
    particulas->set_lifetime(0.42);
    particulas->set_spread(180.0f);
    particulas->set_gravity(Vector2(0.0f, 160.0f));
    particulas->set_param_min(CPUParticles2D::PARAM_INITIAL_LINEAR_VELOCITY, 75.0f);
    particulas->set_param_max(CPUParticles2D::PARAM_INITIAL_LINEAR_VELOCITY, 175.0f);
    particulas->set_param_min(CPUParticles2D::PARAM_SCALE, 3.0f);
    particulas->set_param_max(CPUParticles2D::PARAM_SCALE, 6.5f);
    particulas->set_color(color_ficha);
    particulas->set_emitting(true);
    contenedor->add_child(particulas);

    // Registramos en la DLList de DeSiGNAR para liberar el nodo al terminar la explosion
    this->explosiones_activas.append(ExplosionVisualActiva(contenedor, 0.48));
}

void MinijuegoTresEnRayaController::actualizar_explosiones_activas(double delta) {
    if (this->explosiones_activas.is_empty()) {
        return;
    }

    // Reconstruimos una DLList filtrada con las explosiones que siguen vivas
    Designar::DLList<ExplosionVisualActiva> restantes;
    for (Designar::DLList<ExplosionVisualActiva>::Iterator it(this->explosiones_activas);
         it.has_current();
         it.next()) {
        ExplosionVisualActiva item = it.get_current();
        item.tiempoRestante = item.tiempoRestante - delta;
        if (item.tiempoRestante <= 0.0) {
            if (item.nodoContenedor != nullptr) {
                item.nodoContenedor->queue_free();
            }
        } else {
            // Desvanecemos suavemente el destello mientras vuelan las particulas
            if (item.nodoContenedor != nullptr) {
                float alpha = static_cast<float>(item.tiempoRestante / 0.48);
                item.nodoContenedor->set_modulate(Color(1.0f, 1.0f, 1.0f, alpha));
            }
            restantes.append(item);
        }
    }

    this->explosiones_activas = restantes;
}

void MinijuegoTresEnRayaController::iniciar_minijuego() {
    construir_interfaz_si_es_necesario();
    if (this->texturas_fichas.is_empty()) {
        cargar_texturas_desde_atlas();
    }

    // Semilla basada en el reloj del motor para que cada partida genere un tablero distinto
    unsigned int semilla = static_cast<unsigned int>(Time::get_singleton()->get_ticks_msec());
    this->tablero.setPuntajeObjetivo(this->puntaje_objetivo);
    this->tablero.setPuntosPorAcierto(this->puntos_por_acierto);
    this->tablero.inicializar(this->filas, this->columnas, 6, semilla);

    reconstruir_grilla_botones();

    this->activo = true;
    this->temporizador_fase = 0.0;
    this->fase_animacion = FaseAnimacionMinijuego::ESPERANDO_JUGADOR;
    this->fila_seleccionada = -1;
    this->col_seleccionada = -1;

    if (this->label_estado_combo != nullptr) {
        this->label_estado_combo->set_text(
            "Sin limite de tiempo: suma 200 puntos por cada 3 en raya hasta alcanzar 2000 puntos."
        );
    }

    refrescar_fichas_visuales();
    actualizar_hud_minijuego();

    set_visible(true);
    move_to_front();
}

void MinijuegoTresEnRayaController::cancelar_minijuego() {
    if (!this->activo) {
        return;
    }

    this->activo = false;
    this->fase_animacion = FaseAnimacionMinijuego::INACTIVO;
    set_visible(false);
    emit_signal("minijuego_cancelado");
}

bool MinijuegoTresEnRayaController::esta_activo() const {
    return this->activo;
}

void MinijuegoTresEnRayaController::_process(double delta) {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    actualizar_explosiones_activas(delta);

    if (!this->activo) {
        return;
    }

    // 1. Fase de cierre breve al alcanzar los 2000 puntos (sin limite de tiempo)
    if (this->fase_animacion == FaseAnimacionMinijuego::FINALIZANDO_VICTORIA) {
        this->temporizador_fase = this->temporizador_fase - delta;
        if (this->temporizador_fase <= 0.0) {
            this->activo = false;
            this->fase_animacion = FaseAnimacionMinijuego::INACTIVO;
            set_visible(false);
            emit_signal("minijuego_completado",
                        this->tablero.getPuntaje(),
                        this->tablero.getCombinacionesTotales());
        }
        return;
    }

    // 2. Maquina de fases para animar explosiones -> caida/relleno -> cascadas en cadena
    if (this->fase_animacion == FaseAnimacionMinijuego::ANIMANDO_EXPLOSION) {
        this->temporizador_fase = this->temporizador_fase - delta;
        if (this->temporizador_fase <= 0.0) {
            // Si ya se alcanzaron 2000 puntos, cerramos con victoria sin requerir mas rondas
            if (this->tablero.alcanzoPuntajeObjetivo()) {
                this->tablero.aplicarGravedadYRelleno();
                refrescar_fichas_visuales();
                actualizar_hud_minijuego();
                if (this->label_estado_combo != nullptr) {
                    this->label_estado_combo->set_text("Meta alcanzada: 2000 puntos. Sello roto.");
                }
                this->fase_animacion = FaseAnimacionMinijuego::FINALIZANDO_VICTORIA;
                this->temporizador_fase = 0.35;
                return;
            }

            // Caida por gravedad y generacion de fichas nuevas en la parte superior
            this->tablero.aplicarGravedadYRelleno();
            refrescar_fichas_visuales();
            this->fase_animacion = FaseAnimacionMinijuego::EVALUANDO_CASCADA;
            this->temporizador_fase = 0.22;
        }
    } else if (this->fase_animacion == FaseAnimacionMinijuego::EVALUANDO_CASCADA) {
        this->temporizador_fase = this->temporizador_fase - delta;
        if (this->temporizador_fase <= 0.0) {
            // Revisar si las fichas nuevas formaron una combinacion en cadena
            if (this->tablero.evaluarCascada()) {
                procesar_cola_explosiones();
                refrescar_fichas_visuales();
                actualizar_hud_minijuego();

                if (this->label_estado_combo != nullptr) {
                    this->label_estado_combo->set_text(
                        String("Combo en cadena x") +
                        String::num_int64(this->tablero.getComboActual()) +
                        String(" (+200 puntos). El sello se agrieta...")
                    );
                }

                this->fase_animacion = FaseAnimacionMinijuego::ANIMANDO_EXPLOSION;
                this->temporizador_fase = 0.30;
            } else {
                // Sin mas cascadas: verificamos si alcanzo la meta o si el tablero necesita rebaraje
                if (this->tablero.alcanzoPuntajeObjetivo()) {
                    this->fase_animacion = FaseAnimacionMinijuego::FINALIZANDO_VICTORIA;
                    this->temporizador_fase = 0.25;
                    return;
                }
                if (this->tablero.rebarajarSiBloqueado()) {
                    if (this->label_estado_combo != nullptr) {
                        this->label_estado_combo->set_text("Sin movimientos posibles: fichas reordenadas.");
                    }
                    refrescar_fichas_visuales();
                }
                this->fase_animacion = FaseAnimacionMinijuego::ESPERANDO_JUGADOR;
            }
        }
    }
}

void MinijuegoTresEnRayaController::_on_celda_pulsada(int fila, int columna) {
    if (!this->activo || this->fase_animacion != FaseAnimacionMinijuego::ESPERANDO_JUGADOR) {
        return;
    }

    // Primer clic: seleccionar ficha origen
    if (this->fila_seleccionada == -1 || this->col_seleccionada == -1) {
        this->fila_seleccionada = fila;
        this->col_seleccionada = columna;
        refrescar_fichas_visuales();
        return;
    }

    // Clic sobre la misma ficha: deseleccionar
    if (this->fila_seleccionada == fila && this->col_seleccionada == columna) {
        this->fila_seleccionada = -1;
        this->col_seleccionada = -1;
        refrescar_fichas_visuales();
        return;
    }

    // Si la segunda ficha NO es adyacente, cambiamos la seleccion a la nueva ficha
    if (!this->tablero.sonAdyacentes(this->fila_seleccionada, this->col_seleccionada, fila, columna)) {
        this->fila_seleccionada = fila;
        this->col_seleccionada = columna;
        refrescar_fichas_visuales();
        return;
    }

    // Intentamos intercambiar en TableroTresEnRaya (DeSiGNAR)
    bool hubo_match = this->tablero.intentarIntercambio(
        this->fila_seleccionada, this->col_seleccionada, fila, columna
    );

    this->fila_seleccionada = -1;
    this->col_seleccionada = -1;

    if (hubo_match) {
        // Disparamos las mini-explosiones encoladas en DynQueue
        procesar_cola_explosiones();
        refrescar_fichas_visuales();
        actualizar_hud_minijuego();

        if (this->label_estado_combo != nullptr) {
            this->label_estado_combo->set_text(
                String("Combinacion lograda (+200 puntos). Llevas ") +
                String::num_int64(this->tablero.getPuntaje()) +
                String(" / ") + String::num_int64(this->tablero.getPuntajeObjetivo()) + String(".")
            );
        }

        this->fase_animacion = FaseAnimacionMinijuego::ANIMANDO_EXPLOSION;
        this->temporizador_fase = 0.30;
    } else {
        if (this->label_estado_combo != nullptr) {
            this->label_estado_combo->set_text("Esa jugada no forma 3 iguales. Intenta con otra ficha.");
        }
        refrescar_fichas_visuales();
    }
}

void MinijuegoTresEnRayaController::_on_cerrar_pulsado() {
    cancelar_minijuego();
}

// ---- Getters / Setters ----
void MinijuegoTresEnRayaController::set_filas(int p_filas) { this->filas = p_filas; }
int MinijuegoTresEnRayaController::get_filas() const { return this->filas; }

void MinijuegoTresEnRayaController::set_columnas(int p_columnas) { this->columnas = p_columnas; }
int MinijuegoTresEnRayaController::get_columnas() const { return this->columnas; }

void MinijuegoTresEnRayaController::set_puntaje_objetivo(int p_objetivo) {
    this->puntaje_objetivo = (p_objetivo >= 200) ? p_objetivo : 2000;
}
int MinijuegoTresEnRayaController::get_puntaje_objetivo() const {
    return this->puntaje_objetivo;
}

void MinijuegoTresEnRayaController::set_puntos_por_acierto(int p_puntos) {
    this->puntos_por_acierto = (p_puntos > 0) ? p_puntos : 200;
}
int MinijuegoTresEnRayaController::get_puntos_por_acierto() const {
    return this->puntos_por_acierto;
}

void MinijuegoTresEnRayaController::set_ruta_atlas_fichas(const String& p_ruta) {
    this->ruta_atlas_fichas = p_ruta;
}
String MinijuegoTresEnRayaController::get_ruta_atlas_fichas() const {
    return this->ruta_atlas_fichas;
}
