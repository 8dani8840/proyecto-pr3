#include "MinijuegoPuzzleFotoController.hpp"

#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MinijuegoPuzzleFotoController::MinijuegoPuzzleFotoController() {
    this->filas = 3;
    this->columnas = 3;
    this->ruta_imagen_foto = String("res://assets/foto.png");
    this->titulo_puzzle = String("Arma la imagen intercambiando las piezas");
    this->ruta_imagen_recortada = String("");
    this->filas_recortadas = 0;
    this->columnas_recortadas = 0;
    this->relacion_aspecto_imagen = 360.0f / 460.0f;
    this->activo = false;
    this->ranura_seleccionada = -1;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->label_titulo = nullptr;
    this->label_estado = nullptr;
    this->grilla_piezas = nullptr;
    this->boton_salir = nullptr;
}

void MinijuegoPuzzleFotoController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_filas", "f"), &MinijuegoPuzzleFotoController::set_filas);
    ClassDB::bind_method(D_METHOD("get_filas"), &MinijuegoPuzzleFotoController::get_filas);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "filas", PROPERTY_HINT_RANGE, "2,4,1"),
                 "set_filas", "get_filas");

    ClassDB::bind_method(D_METHOD("set_columnas", "c"), &MinijuegoPuzzleFotoController::set_columnas);
    ClassDB::bind_method(D_METHOD("get_columnas"), &MinijuegoPuzzleFotoController::get_columnas);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "columnas", PROPERTY_HINT_RANGE, "2,4,1"),
                 "set_columnas", "get_columnas");

    ClassDB::bind_method(D_METHOD("set_ruta_imagen_foto", "ruta"),
                         &MinijuegoPuzzleFotoController::set_ruta_imagen_foto);
    ClassDB::bind_method(D_METHOD("get_ruta_imagen_foto"),
                         &MinijuegoPuzzleFotoController::get_ruta_imagen_foto);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_imagen_foto"),
                 "set_ruta_imagen_foto", "get_ruta_imagen_foto");

    ClassDB::bind_method(D_METHOD("set_titulo_puzzle", "titulo"),
                         &MinijuegoPuzzleFotoController::set_titulo_puzzle);
    ClassDB::bind_method(D_METHOD("get_titulo_puzzle"),
                         &MinijuegoPuzzleFotoController::get_titulo_puzzle);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "titulo_puzzle"),
                 "set_titulo_puzzle", "get_titulo_puzzle");

    ClassDB::bind_method(D_METHOD("iniciar_puzzle"), &MinijuegoPuzzleFotoController::iniciar_puzzle);
    ClassDB::bind_method(D_METHOD("iniciar_puzzle_con_imagen", "ruta_imagen", "titulo"),
                         &MinijuegoPuzzleFotoController::iniciar_puzzle_con_imagen);
    ClassDB::bind_method(D_METHOD("cancelar_puzzle"), &MinijuegoPuzzleFotoController::cancelar_puzzle);
    ClassDB::bind_method(D_METHOD("esta_activo"), &MinijuegoPuzzleFotoController::esta_activo);
    ClassDB::bind_method(D_METHOD("_on_ranura_pulsada", "indice_ranura"),
                         &MinijuegoPuzzleFotoController::_on_ranura_pulsada);
    ClassDB::bind_method(D_METHOD("_on_salir_pulsado"),
                         &MinijuegoPuzzleFotoController::_on_salir_pulsado);

    ADD_SIGNAL(MethodInfo("puzzle_foto_completado", PropertyInfo(Variant::INT, "movimientos")));
    ADD_SIGNAL(MethodInfo("puzzle_foto_cancelado"));
}

void MinijuegoPuzzleFotoController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    set_anchors_preset(Control::PRESET_FULL_RECT);
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    set_visible(false);

    // Construimos la UI base, pero NO precargamos foto.png de forma fija:
    // cada culpable (Damian/Alice/Kael) inyecta su propia imagen al iniciar el puzzle.
    construir_interfaz_si_es_necesario();
}

void MinijuegoPuzzleFotoController::construir_interfaz_si_es_necesario() {
    if (this->fondo_oscuro != nullptr) {
        return;
    }

    this->fondo_oscuro = memnew(ColorRect);
    this->fondo_oscuro->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_oscuro->set_color(Color(0.03f, 0.02f, 0.05f, 0.86f));
    this->fondo_oscuro->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    add_child(this->fondo_oscuro);

    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->fondo_oscuro->add_child(centro);

    this->panel_principal = memnew(PanelContainer);
    this->panel_principal->set_custom_minimum_size(Vector2(540.0f, 600.0f));

    Ref<StyleBoxFlat> estilo;
    estilo.instantiate();
    estilo->set_bg_color(Color(0.08f, 0.07f, 0.10f, 0.96f));
    estilo->set_border_color(Color(0.72f, 0.54f, 0.28f, 1.0f));
    estilo->set_border_width_all(3);
    estilo->set_corner_radius_all(10);
    estilo->set_content_margin_all(18.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 10);
    this->panel_principal->add_child(vbox);

    HBoxContainer* cabecera = memnew(HBoxContainer);
    vbox->add_child(cabecera);

    this->label_titulo = memnew(Label);
    this->label_titulo->set_text(this->titulo_puzzle);
    this->label_titulo->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    this->label_titulo->add_theme_font_size_override("font_size", 19);
    this->label_titulo->add_theme_color_override("font_color", Color(0.98f, 0.86f, 0.52f, 1.0f));
    cabecera->add_child(this->label_titulo);

    this->boton_salir = memnew(Button);
    this->boton_salir->set_text("Salir");
    this->boton_salir->set_focus_mode(Control::FOCUS_NONE);
    this->boton_salir->connect("pressed", Callable(this, "_on_salir_pulsado"));
    cabecera->add_child(this->boton_salir);

    this->label_estado = memnew(Label);
    this->label_estado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado->add_theme_font_size_override("font_size", 14);
    this->label_estado->add_theme_color_override("font_color", Color(0.86f, 0.84f, 0.80f, 1.0f));
    this->label_estado->set_text("Selecciona una pieza y luego otra para intercambiarlas.");
    vbox->add_child(this->label_estado);

    CenterContainer* centro_grilla = memnew(CenterContainer);
    centro_grilla->set_v_size_flags(Control::SIZE_EXPAND_FILL);
    vbox->add_child(centro_grilla);

    this->grilla_piezas = memnew(GridContainer);
    this->grilla_piezas->set_columns(this->columnas);
    this->grilla_piezas->add_theme_constant_override("h_separation", 4);
    this->grilla_piezas->add_theme_constant_override("v_separation", 4);
    centro_grilla->add_child(this->grilla_piezas);
}

void MinijuegoPuzzleFotoController::recortar_piezas_de_foto() {
    // Limpiamos el DynArray de DeSiGNAR para descartar cualquier textura previa
    this->piezas_textura.clear();
    this->ruta_imagen_recortada = String("");
    this->filas_recortadas = 0;
    this->columnas_recortadas = 0;

    // Cargamos la imagen completa asignada al culpable activo (foto, herencia o mapa_joyas)
    Ref<Resource> res = ResourceLoader::get_singleton()->load(this->ruta_imagen_foto);
    Ref<Texture2D> tex_completa = res;
    if (tex_completa.is_null()) {
        return;
    }

    float ancho = static_cast<float>(tex_completa->get_width());
    float alto = static_cast<float>(tex_completa->get_height());
    if (ancho <= 0.0f || alto <= 0.0f) {
        return;
    }

    // Guardamos la relacion de aspecto real para evitar deformaciones al escalar la grilla
    this->relacion_aspecto_imagen = ancho / alto;
    float paso_x = ancho / static_cast<float>(this->columnas);
    float paso_y = alto / static_cast<float>(this->filas);

    // Dividimos la imagen completa en filas x columnas recortes AtlasTexture
    // y los almacenamos secuencialmente en Designar::DynArray
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            Ref<AtlasTexture> pieza;
            pieza.instantiate();
            pieza->set_atlas(tex_completa);
            pieza->set_region(Rect2(static_cast<float>(c) * paso_x,
                                    static_cast<float>(f) * paso_y,
                                    paso_x, paso_y));
            this->piezas_textura.append(pieza);
        }
    }

    // Registramos exactamente que imagen y dimensiones estan en cache
    this->ruta_imagen_recortada = this->ruta_imagen_foto;
    this->filas_recortadas = this->filas;
    this->columnas_recortadas = this->columnas;
}

void MinijuegoPuzzleFotoController::reconstruir_grilla() {
    if (this->grilla_piezas == nullptr) {
        return;
    }

    int hijos = this->grilla_piezas->get_child_count();
    for (int i = hijos - 1; i >= 0; --i) {
        Node* hijo = this->grilla_piezas->get_child(i);
        this->grilla_piezas->remove_child(hijo);
        hijo->queue_free();
    }
    this->botones_ranuras.clear();
    this->grilla_piezas->set_columns(this->columnas);

    // Calculamos el tamaño total del tablero respetando la relacion de aspecto
    // de la imagen activa (foto, herencia o mapa_joyas) dentro de un area maxima 420x440
    float max_ancho = 420.0f;
    float max_alto = 440.0f;
    float aspecto = (this->relacion_aspecto_imagen > 0.1f) ? this->relacion_aspecto_imagen : (360.0f / 460.0f);
    float ancho_total = max_ancho;
    float alto_total = ancho_total / aspecto;
    if (alto_total > max_alto) {
        alto_total = max_alto;
        ancho_total = alto_total * aspecto;
    }

    float ancho_btn = ancho_total / static_cast<float>(this->columnas);
    float alto_btn = alto_total / static_cast<float>(this->filas);

    int total = this->filas * this->columnas;
    for (int i = 0; i < total; ++i) {
        Button* btn = memnew(Button);
        btn->set_custom_minimum_size(Vector2(ancho_btn, alto_btn));
        btn->set_focus_mode(Control::FOCUS_NONE);
        btn->set_expand_icon(true);
        btn->set_icon_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        btn->connect("pressed", Callable(this, "_on_ranura_pulsada").bind(i));

        this->grilla_piezas->add_child(btn);
        this->botones_ranuras.append(btn);
    }
}

void MinijuegoPuzzleFotoController::refrescar_ranuras() {
    int total = this->puzzle.getTotalRanuras();
    for (int i = 0; i < total; ++i) {
        if (static_cast<Designar::nat_t>(i) >= this->botones_ranuras.size()) {
            continue;
        }
        Button* btn = this->botones_ranuras[static_cast<Designar::nat_t>(i)];
        int id_pieza = this->puzzle.getPiezaEnRanura(i);

        if (id_pieza >= 0 && static_cast<Designar::nat_t>(id_pieza) < this->piezas_textura.size()) {
            btn->set_button_icon(this->piezas_textura[static_cast<Designar::nat_t>(id_pieza)]);
        }

        // Borde dorado para la ranura seleccionada; borde sutil para el resto
        bool sel = (i == this->ranura_seleccionada);
        Ref<StyleBoxFlat> st;
        st.instantiate();
        st->set_bg_color(Color(0.10f, 0.10f, 0.12f, 1.0f));
        st->set_border_color(sel ? Color(1.0f, 0.88f, 0.28f, 1.0f) : Color(0.28f, 0.25f, 0.22f, 0.9f));
        st->set_border_width_all(sel ? 4 : 1);
        st->set_content_margin_all(2.0f);
        btn->add_theme_stylebox_override("normal", st);
        btn->add_theme_stylebox_override("hover", st);
        btn->add_theme_stylebox_override("pressed", st);
    }
}

void MinijuegoPuzzleFotoController::iniciar_puzzle() {
    construir_interfaz_si_es_necesario();

    // CORRECCION DEL CRUCE:
    // Re-recortamos las piezas si cambio la ruta de imagen, el numero de filas/columnas
    // o si el DynArray de texturas aun no coincide con filas * columnas.
    bool requiere_recorte =
        (this->ruta_imagen_recortada != this->ruta_imagen_foto) ||
        (this->filas_recortadas != this->filas) ||
        (this->columnas_recortadas != this->columnas) ||
        (static_cast<int>(this->piezas_textura.size()) != (this->filas * this->columnas));
    if (requiere_recorte) {
        recortar_piezas_de_foto();
    }

    unsigned int semilla = static_cast<unsigned int>(Time::get_singleton()->get_ticks_msec());
    this->puzzle.inicializar(this->filas, this->columnas, semilla);
    reconstruir_grilla();

    this->activo = true;
    this->ranura_seleccionada = -1;
    if (this->label_titulo != nullptr) {
        this->label_titulo->set_text(this->titulo_puzzle);
    }
    if (this->label_estado != nullptr) {
        this->label_estado->set_text("Selecciona una pieza y luego otra para intercambiarlas.");
    }

    refrescar_ranuras();
    set_visible(true);
    move_to_front();
}

void MinijuegoPuzzleFotoController::iniciar_puzzle_con_imagen(const String& ruta_imagen, const String& titulo) {
    // Configuramos la imagen y el titulo especificos del culpable antes de abrir el tablero
    set_ruta_imagen_foto(ruta_imagen);
    set_titulo_puzzle(titulo);
    iniciar_puzzle();
}

void MinijuegoPuzzleFotoController::cancelar_puzzle() {
    if (!this->activo) {
        return;
    }
    this->activo = false;
    this->ranura_seleccionada = -1;
    set_visible(false);
    emit_signal("puzzle_foto_cancelado");
}

bool MinijuegoPuzzleFotoController::esta_activo() const {
    return this->activo;
}

void MinijuegoPuzzleFotoController::_on_ranura_pulsada(int indice_ranura) {
    if (!this->activo) {
        return;
    }

    if (this->ranura_seleccionada == -1) {
        this->ranura_seleccionada = indice_ranura;
        refrescar_ranuras();
        return;
    }

    if (this->ranura_seleccionada == indice_ranura) {
        this->ranura_seleccionada = -1;
        refrescar_ranuras();
        return;
    }

    // Intercambiamos las dos ranuras dentro de PuzzlePiezasFoto (DeSiGNAR DynArray + DynStack)
    this->puzzle.intercambiar(this->ranura_seleccionada, indice_ranura);
    this->ranura_seleccionada = -1;
    refrescar_ranuras();

    if (this->puzzle.estaResuelto()) {
        this->activo = false;
        set_visible(false);
        emit_signal("puzzle_foto_completado", this->puzzle.getTotalMovimientos());
    }
}

void MinijuegoPuzzleFotoController::_on_salir_pulsado() {
    cancelar_puzzle();
}

void MinijuegoPuzzleFotoController::set_filas(int f) {
    if (this->filas != f) {
        this->filas = f;
        this->piezas_textura.clear();
        this->ruta_imagen_recortada = String("");
    }
}
int MinijuegoPuzzleFotoController::get_filas() const { return this->filas; }

void MinijuegoPuzzleFotoController::set_columnas(int c) {
    if (this->columnas != c) {
        this->columnas = c;
        this->piezas_textura.clear();
        this->ruta_imagen_recortada = String("");
    }
}
int MinijuegoPuzzleFotoController::get_columnas() const { return this->columnas; }

void MinijuegoPuzzleFotoController::set_ruta_imagen_foto(const String& ruta) {
    // Si la ruta cambia (por ejemplo de foto.png a herencia.png o mapa_joyas.png),
    // invalidamos de inmediato el cache en Designar::DynArray para evitar cruces.
    if (this->ruta_imagen_foto != ruta) {
        this->ruta_imagen_foto = ruta;
        this->piezas_textura.clear();
        this->ruta_imagen_recortada = String("");
    }
}
String MinijuegoPuzzleFotoController::get_ruta_imagen_foto() const { return this->ruta_imagen_foto; }

void MinijuegoPuzzleFotoController::set_titulo_puzzle(const String& titulo) {
    this->titulo_puzzle = titulo;
    if (this->label_titulo != nullptr) {
        this->label_titulo->set_text(this->titulo_puzzle);
    }
}
String MinijuegoPuzzleFotoController::get_titulo_puzzle() const { return this->titulo_puzzle; }
