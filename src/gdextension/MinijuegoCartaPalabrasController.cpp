#include "MinijuegoCartaPalabrasController.hpp"

#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

namespace {
inline String std_to_gd(const std::string& s) {
    return String::utf8(s.c_str());
}

inline std::string gd_to_std(const String& s) {
    CharString utf8 = s.utf8();
    return std::string(utf8.get_data() ? utf8.get_data() : "");
}
} // namespace

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MinijuegoCartaPalabrasController::MinijuegoCartaPalabrasController() {
    // Frase exacta que aparece en res://assets/carta.png
    this->frase_objetivo = String("LO QUE SE OCULTA TARDE O TEMPRANO SALE A LA LUZ.");
    this->activo = false;

    this->fondo_oscuro = nullptr;
    this->panel_principal = nullptr;
    this->label_titulo = nullptr;
    this->label_estado = nullptr;
    this->flujo_respuesta = nullptr;
    this->flujo_banco = nullptr;
    this->boton_reiniciar = nullptr;
    this->boton_salir = nullptr;
}

void MinijuegoCartaPalabrasController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_frase_objetivo", "frase"),
                         &MinijuegoCartaPalabrasController::set_frase_objetivo);
    ClassDB::bind_method(D_METHOD("get_frase_objetivo"),
                         &MinijuegoCartaPalabrasController::get_frase_objetivo);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "frase_objetivo"),
                 "set_frase_objetivo", "get_frase_objetivo");

    ClassDB::bind_method(D_METHOD("iniciar_rompecabezas"),
                         &MinijuegoCartaPalabrasController::iniciar_rompecabezas);
    ClassDB::bind_method(D_METHOD("cancelar_rompecabezas"),
                         &MinijuegoCartaPalabrasController::cancelar_rompecabezas);
    ClassDB::bind_method(D_METHOD("esta_activo"),
                         &MinijuegoCartaPalabrasController::esta_activo);

    ClassDB::bind_method(D_METHOD("_on_palabra_banco_pulsada", "indice_palabra"),
                         &MinijuegoCartaPalabrasController::_on_palabra_banco_pulsada);
    ClassDB::bind_method(D_METHOD("_on_palabra_respuesta_pulsada", "posicion_respuesta"),
                         &MinijuegoCartaPalabrasController::_on_palabra_respuesta_pulsada);
    ClassDB::bind_method(D_METHOD("_on_reiniciar_pulsado"),
                         &MinijuegoCartaPalabrasController::_on_reiniciar_pulsado);
    ClassDB::bind_method(D_METHOD("_on_salir_pulsado"),
                         &MinijuegoCartaPalabrasController::_on_salir_pulsado);

    ADD_SIGNAL(MethodInfo("carta_completada", PropertyInfo(Variant::STRING, "frase")));
    ADD_SIGNAL(MethodInfo("carta_cancelada"));
}

void MinijuegoCartaPalabrasController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    set_anchors_preset(Control::PRESET_FULL_RECT);
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    set_visible(false);

    construir_interfaz_si_es_necesario();
}

void MinijuegoCartaPalabrasController::construir_interfaz_si_es_necesario() {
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
    this->panel_principal->set_custom_minimum_size(Vector2(680.0f, 440.0f));

    Ref<StyleBoxFlat> estilo_panel;
    estilo_panel.instantiate();
    estilo_panel->set_bg_color(Color(0.11f, 0.09f, 0.07f, 0.97f));
    estilo_panel->set_border_color(Color(0.76f, 0.58f, 0.30f, 1.0f));
    estilo_panel->set_border_width_all(3);
    estilo_panel->set_corner_radius_all(10);
    estilo_panel->set_content_margin_all(20.0f);
    this->panel_principal->add_theme_stylebox_override("panel", estilo_panel);
    centro->add_child(this->panel_principal);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 14);
    this->panel_principal->add_child(vbox);

    // Cabecera con titulo y botones de control
    HBoxContainer* cabecera = memnew(HBoxContainer);
    cabecera->add_theme_constant_override("separation", 10);
    vbox->add_child(cabecera);

    this->label_titulo = memnew(Label);
    this->label_titulo->set_text("Ordena las palabras para reconstruir la carta");
    this->label_titulo->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    this->label_titulo->add_theme_font_size_override("font_size", 19);
    this->label_titulo->add_theme_color_override("font_color", Color(0.98f, 0.88f, 0.56f, 1.0f));
    cabecera->add_child(this->label_titulo);

    this->boton_reiniciar = memnew(Button);
    this->boton_reiniciar->set_text("Reiniciar");
    this->boton_reiniciar->set_focus_mode(Control::FOCUS_NONE);
    this->boton_reiniciar->connect("pressed", Callable(this, "_on_reiniciar_pulsado"));
    cabecera->add_child(this->boton_reiniciar);

    this->boton_salir = memnew(Button);
    this->boton_salir->set_text("Salir");
    this->boton_salir->set_focus_mode(Control::FOCUS_NONE);
    this->boton_salir->connect("pressed", Callable(this, "_on_salir_pulsado"));
    cabecera->add_child(this->boton_salir);

    this->label_estado = memnew(Label);
    this->label_estado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_estado->add_theme_font_size_override("font_size", 14);
    this->label_estado->add_theme_color_override("font_color", Color(0.88f, 0.84f, 0.76f, 1.0f));
    this->label_estado->set_text("Pulsa las palabras en el orden correcto. Pulsa arriba para quitar una palabra.");
    vbox->add_child(this->label_estado);

    // Zona tipo pergamino donde se va formando la oracion
    PanelContainer* panel_pergamino = memnew(PanelContainer);
    panel_pergamino->set_custom_minimum_size(Vector2(0.0f, 120.0f));
    Ref<StyleBoxFlat> estilo_pergamino;
    estilo_pergamino.instantiate();
    estilo_pergamino->set_bg_color(Color(0.86f, 0.76f, 0.58f, 0.96f));
    estilo_pergamino->set_border_color(Color(0.45f, 0.32f, 0.18f, 1.0f));
    estilo_pergamino->set_border_width_all(2);
    estilo_pergamino->set_corner_radius_all(8);
    estilo_pergamino->set_content_margin_all(12.0f);
    panel_pergamino->add_theme_stylebox_override("panel", estilo_pergamino);
    vbox->add_child(panel_pergamino);

    this->flujo_respuesta = memnew(HFlowContainer);
    this->flujo_respuesta->add_theme_constant_override("h_separation", 8);
    this->flujo_respuesta->add_theme_constant_override("v_separation", 8);
    panel_pergamino->add_child(this->flujo_respuesta);

    // Banco de palabras desordenadas
    Label* lbl_banco = memnew(Label);
    lbl_banco->set_text("Palabras disponibles:");
    lbl_banco->add_theme_font_size_override("font_size", 15);
    lbl_banco->add_theme_color_override("font_color", Color(0.92f, 0.85f, 0.65f, 1.0f));
    vbox->add_child(lbl_banco);

    this->flujo_banco = memnew(HFlowContainer);
    this->flujo_banco->set_v_size_flags(Control::SIZE_EXPAND_FILL);
    this->flujo_banco->add_theme_constant_override("h_separation", 10);
    this->flujo_banco->add_theme_constant_override("v_separation", 10);
    vbox->add_child(this->flujo_banco);
}

void MinijuegoCartaPalabrasController::limpiar_hijos(Node* contenedor) const {
    if (contenedor == nullptr) {
        return;
    }
    int n = contenedor->get_child_count();
    for (int i = n - 1; i >= 0; --i) {
        Node* hijo = contenedor->get_child(i);
        contenedor->remove_child(hijo);
        hijo->queue_free();
    }
}

void MinijuegoCartaPalabrasController::refrescar_palabras() {
    limpiar_hijos(this->flujo_respuesta);
    limpiar_hijos(this->flujo_banco);

    // 1. Pintar la oracion en construccion desde DynArray<int> respuesta
    const Designar::DynArray<int>& resp = this->rompecabezas.getRespuesta();
    for (Designar::nat_t i = 0; i < resp.size(); ++i) {
        int idx_palabra = resp[i];
        Button* btn = memnew(Button);
        btn->set_focus_mode(Control::FOCUS_NONE);
        btn->set_text(std_to_gd(this->rompecabezas.getPalabra(idx_palabra)));
        btn->add_theme_font_size_override("font_size", 17);
        btn->connect("pressed", Callable(this, "_on_palabra_respuesta_pulsada").bind(static_cast<int>(i)));
        this->flujo_respuesta->add_child(btn);
    }

    // 2. Pintar las palabras restantes desde DLList<int> banco (exportado a DynArray)
    Designar::DynArray<int> banco = this->rompecabezas.obtenerBanco();
    for (Designar::nat_t i = 0; i < banco.size(); ++i) {
        int idx_palabra = banco[i];
        Button* btn = memnew(Button);
        btn->set_focus_mode(Control::FOCUS_NONE);
        btn->set_text(std_to_gd(this->rompecabezas.getPalabra(idx_palabra)));
        btn->add_theme_font_size_override("font_size", 17);
        btn->connect("pressed", Callable(this, "_on_palabra_banco_pulsada").bind(idx_palabra));
        this->flujo_banco->add_child(btn);
    }
}

void MinijuegoCartaPalabrasController::iniciar_rompecabezas() {
    construir_interfaz_si_es_necesario();

    unsigned int semilla = static_cast<unsigned int>(Time::get_singleton()->get_ticks_msec());
    this->rompecabezas.cargarFrase(gd_to_std(this->frase_objetivo), semilla);

    this->activo = true;
    if (this->label_estado != nullptr) {
        this->label_estado->set_text("Pulsa las palabras en el orden correcto. Pulsa arriba para quitar una palabra.");
    }

    refrescar_palabras();
    set_visible(true);
    move_to_front();
}

void MinijuegoCartaPalabrasController::cancelar_rompecabezas() {
    if (!this->activo) {
        return;
    }
    this->activo = false;
    set_visible(false);
    emit_signal("carta_cancelada");
}

bool MinijuegoCartaPalabrasController::esta_activo() const {
    return this->activo;
}

void MinijuegoCartaPalabrasController::_on_palabra_banco_pulsada(int indice_palabra) {
    if (!this->activo) {
        return;
    }

    if (!this->rompecabezas.seleccionarDelBanco(indice_palabra)) {
        return;
    }

    refrescar_palabras();

    if (this->rompecabezas.estaCompleta()) {
        if (this->rompecabezas.esCorrecta()) {
            this->activo = false;
            set_visible(false);
            emit_signal("carta_completada", std_to_gd(this->rompecabezas.getFraseOriginal()));
        } else if (this->label_estado != nullptr) {
            this->label_estado->set_text(
                "El orden no coincide todavia con la carta. Pulsa una palabra arriba para devolverla o reinicia."
            );
        }
    }
}

void MinijuegoCartaPalabrasController::_on_palabra_respuesta_pulsada(int posicion_respuesta) {
    if (!this->activo) {
        return;
    }

    this->rompecabezas.devolverAlBanco(posicion_respuesta);
    if (this->label_estado != nullptr) {
        this->label_estado->set_text("Pulsa las palabras en el orden correcto. Pulsa arriba para quitar una palabra.");
    }
    refrescar_palabras();
}

void MinijuegoCartaPalabrasController::_on_reiniciar_pulsado() {
    if (!this->activo) {
        return;
    }
    this->rompecabezas.reiniciarRespuesta();
    if (this->label_estado != nullptr) {
        this->label_estado->set_text("Oracion reiniciada. Vuelve a ordenar las palabras.");
    }
    refrescar_palabras();
}

void MinijuegoCartaPalabrasController::_on_salir_pulsado() {
    cancelar_rompecabezas();
}

void MinijuegoCartaPalabrasController::set_frase_objetivo(const String& frase) { this->frase_objetivo = frase; }
String MinijuegoCartaPalabrasController::get_frase_objetivo() const { return this->frase_objetivo; }
