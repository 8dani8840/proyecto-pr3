#include "EstilizadorBotonSiguiente.hpp"

#include <cmath>
#include <godot_cpp/classes/box_container.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Implementacion de PerfilEstiloBoton con asignaciones explicitas en el cuerpo
// ============================================================================

PerfilEstiloBoton::PerfilEstiloBoton() {
    this->estado = "normal";
    this->bgR = 0.08f;
    this->bgG = 0.05f;
    this->bgB = 0.06f;
    this->bgA = 0.96f;
    this->bordeR = 0.45f;
    this->bordeG = 0.22f;
    this->bordeB = 0.20f;
    this->bordeA = 0.95f;
    this->grosorBorde = 2;
}

PerfilEstiloBoton::PerfilEstiloBoton(const std::string& p_estado,
                                     float p_bgR, float p_bgG, float p_bgB, float p_bgA,
                                     float p_bR, float p_bG, float p_bB, float p_bA,
                                     int p_grosor) {
    this->estado = p_estado;
    this->bgR = p_bgR;
    this->bgG = p_bgG;
    this->bgB = p_bgB;
    this->bgA = p_bgA;
    this->bordeR = p_bR;
    this->bordeG = p_bG;
    this->bordeB = p_bB;
    this->bordeA = p_bA;
    this->grosorBorde = p_grosor;
}

// ============================================================================
// Implementacion de EstilizadorBotonSiguiente (100% DeSiGNAR + Godot 4.7)
// ============================================================================

EstilizadorBotonSiguiente::EstilizadorBotonSiguiente() {
    this->perfilesEstilo.clear();
    this->estadosTema.clear();
    this->tiempoPulso = 0.0;
    this->velocidadPulso = 2.2f;
    this->configurado = false;

    inicializarPerfilesDeSiGNAR();
}

void EstilizadorBotonSiguiente::inicializarPerfilesDeSiGNAR() {
    this->perfilesEstilo.clear();
    this->estadosTema.clear();

    // Paleta oscura y tetrica (carbon/negro vino apagado + borde carmesi sombrio)
    // almacenada en Designar::AVLTree para busqueda O(log n).
    this->perfilesEstilo.insert(PerfilEstiloBoton(
        "normal",
        0.08f, 0.05f, 0.06f, 0.96f,
        0.46f, 0.22f, 0.20f, 0.96f,
        2
    ));
    this->perfilesEstilo.insert(PerfilEstiloBoton(
        "hover",
        0.15f, 0.08f, 0.09f, 0.98f,
        0.64f, 0.32f, 0.28f, 1.00f,
        3
    ));
    this->perfilesEstilo.insert(PerfilEstiloBoton(
        "pressed",
        0.04f, 0.03f, 0.04f, 0.99f,
        0.38f, 0.18f, 0.16f, 0.95f,
        2
    ));
    this->perfilesEstilo.insert(PerfilEstiloBoton(
        "focus",
        0.13f, 0.07f, 0.08f, 0.98f,
        0.58f, 0.28f, 0.25f, 1.00f,
        3
    ));

    // Estados de Godot a inyectar, gestionados en Designar::DynArray
    this->estadosTema.append("normal");
    this->estadosTema.append("hover");
    this->estadosTema.append("pressed");
    this->estadosTema.append("focus");
}

const PerfilEstiloBoton* EstilizadorBotonSiguiente::buscarPerfil(const std::string& estado) const {
    PerfilEstiloBoton clave;
    clave.estado = estado;
    Designar::AVLTree<PerfilEstiloBoton, CmpPerfilEstiloBoton>& arbolMutable =
        const_cast<Designar::AVLTree<PerfilEstiloBoton, CmpPerfilEstiloBoton>&>(
            this->perfilesEstilo);
    return arbolMutable.search(clave);
}

Ref<StyleBoxFlat> EstilizadorBotonSiguiente::construirStyleBox(const PerfilEstiloBoton& perfil) const {
    Ref<StyleBoxFlat> sb;
    sb.instantiate();
    sb->set_bg_color(Color(perfil.bgR, perfil.bgG, perfil.bgB, perfil.bgA));
    sb->set_border_color(Color(perfil.bordeR, perfil.bordeG, perfil.bordeB, perfil.bordeA));
    sb->set_border_width_all(perfil.grosorBorde);
    sb->set_corner_radius_all(8);
    sb->set_content_margin(SIDE_LEFT, 22.0f);
    sb->set_content_margin(SIDE_RIGHT, 22.0f);
    sb->set_content_margin(SIDE_TOP, 12.0f);
    sb->set_content_margin(SIDE_BOTTOM, 12.0f);
    sb->set_shadow_color(Color(0.0f, 0.0f, 0.0f, 0.85f));
    sb->set_shadow_size(10);
    sb->set_shadow_offset(Vector2(0.0f, 4.0f));
    return sb;
}

void EstilizadorBotonSiguiente::configurar_en_esquina_inferior_derecha(BaseButton* boton,
                                                                       Node* contenedor_hud) {
    if (boton == nullptr) {
        return;
    }

    // 1. Si el boton todavia cuelga de un BoxContainer (ej. TopBar/HBox en escena
    //    heredada), lo movemos al nodo HUD/CanvasLayer para que aparezca UNICAMENTE
    //    en la esquina inferior derecha y nunca duplicado arriba.
    Node* padre_actual = boton->get_parent();
    if (padre_actual != nullptr && Object::cast_to<BoxContainer>(padre_actual) != nullptr) {
        Node* destino = contenedor_hud;
        if (destino == nullptr) {
            Node* cursor = padre_actual;
            while (cursor != nullptr) {
                if (Object::cast_to<CanvasLayer>(cursor->get_parent()) != nullptr) {
                    destino = cursor;
                    break;
                }
                cursor = cursor->get_parent();
            }
        }
        if (destino != nullptr && destino != padre_actual) {
            padre_actual->remove_child(boton);
            destino->add_child(boton);
        }
    }

    // 2. Anclaje exacto a la esquina inferior derecha (sobre la barra inferior de feedback
    //    para no tapar el texto de alertas ni quedar cortado por el borde de ventana).
    boton->set_anchors_preset(Control::PRESET_BOTTOM_RIGHT);
    boton->set_anchor(SIDE_LEFT, 1.0f);
    boton->set_anchor(SIDE_TOP, 1.0f);
    boton->set_anchor(SIDE_RIGHT, 1.0f);
    boton->set_anchor(SIDE_BOTTOM, 1.0f);
    boton->set_h_grow_direction(Control::GROW_DIRECTION_BEGIN);
    boton->set_v_grow_direction(Control::GROW_DIRECTION_BEGIN);

    // Dimensiones claras y sobrias: 280 x 56 px, margen de 24 px al borde derecho
    // y 74 px desde el borde inferior (encima del FeedbackPanel).
    boton->set_offset(SIDE_LEFT, -304.0f);
    boton->set_offset(SIDE_TOP, -130.0f);
    boton->set_offset(SIDE_RIGHT, -24.0f);
    boton->set_offset(SIDE_BOTTOM, -74.0f);
    boton->set_custom_minimum_size(Vector2(280.0f, 56.0f));
    boton->set_focus_mode(Control::FOCUS_NONE);
    boton->set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
    boton->set_z_index(25);

    // 3. Inyectamos los StyleBoxFlat oscuros desde el AVLTree + DynArray de DeSiGNAR
    for (Designar::nat_t i = 0; i < this->estadosTema.size(); ++i) {
        const std::string& nombre_estado = this->estadosTema[i];
        const PerfilEstiloBoton* perfil = buscarPerfil(nombre_estado);
        if (perfil == nullptr) {
            continue;
        }
        Ref<StyleBoxFlat> sb = construirStyleBox(*perfil);
        boton->add_theme_stylebox_override(String::utf8(nombre_estado.c_str()), sb);
    }

    // 4. Texto claro legible sobre fondo oscuro/tetrico (sin acentos ni emojis)
    if (Button* btn = Object::cast_to<Button>(boton)) {
        btn->set_text(String("Siguiente habitacion"));
    }
    boton->add_theme_font_size_override("font_size", 20);
    boton->add_theme_color_override("font_color", Color(0.90f, 0.86f, 0.78f, 1.0f));
    boton->add_theme_color_override("font_hover_color", Color(0.97f, 0.93f, 0.85f, 1.0f));
    boton->add_theme_color_override("font_pressed_color", Color(0.78f, 0.72f, 0.64f, 1.0f));
    boton->add_theme_color_override("font_focus_color", Color(0.95f, 0.90f, 0.82f, 1.0f));

    // 5. Siempre inicia oculto y deshabilitado hasta cumplir la condicion de pistas
    boton->set_visible(false);
    boton->set_disabled(true);

    this->configurado = true;
}

void EstilizadorBotonSiguiente::actualizar_visibilidad(BaseButton* boton, bool visible_y_habilitado) {
    if (boton == nullptr) {
        return;
    }

    bool estaba_visible = boton->is_visible();
    boton->set_visible(visible_y_habilitado);
    boton->set_disabled(!visible_y_habilitado);

    if (visible_y_habilitado && !estaba_visible) {
        this->tiempoPulso = 0.0;
        boton->set_modulate(Color(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void EstilizadorBotonSiguiente::actualizar_pulso(BaseButton* boton, double delta) {
    if (boton == nullptr || !boton->is_visible() || boton->is_disabled()) {
        return;
    }

    // Pulso atmosferico muy sutil (sin brillo chillon) para conservar el tono tetrico
    this->tiempoPulso = this->tiempoPulso + delta;
    float onda = 0.5f + (0.5f * std::sin(static_cast<float>(this->tiempoPulso) * this->velocidadPulso));
    float intensidad = 0.90f + (0.14f * onda); // Oscila sobrio entre 0.90 y 1.04
    boton->set_modulate(Color(intensidad, intensidad * 0.97f, intensidad * 0.97f, 1.0f));
}
