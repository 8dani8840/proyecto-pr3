#ifndef MINIJUEGO_CANDADO_CONTROLLER_HPP
#define MINIJUEGO_CANDADO_CONTROLLER_HPP

// ============================================================================
// MinijuegoCandadoController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del minijuego del candado
// giratorio (`candado.png`) en habitacion4 para el cofre de Kael.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - CandadoTresLlaves (Designar::DynArray<DiscoCandado> + Designar::DynStack):
//       Administra las 3 ruedas giratorias y valida cuando las 3 llaves
//       quedan alineadas en la linea central.
//   - Designar::DynArray<godot::Button*> y Designar::DynArray<godot::Label*>:
//       Referencias a los discos visuales del candado en Godot 4.7.
// ============================================================================

#include "structures/CandadoTresLlaves.hpp"
#include <array.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class MinijuegoCandadoController : public godot::Control {
    GDCLASS(MinijuegoCandadoController, godot::Control)

private:
    godot::String ruta_imagen_candado;
    godot::String ruta_imagen_llave;
    godot::String ruta_imagen_arana;
    godot::String ruta_imagen_perfume;
    godot::String ruta_imagen_calabera;
    godot::String ruta_imagen_pergamino;

    CandadoTresLlaves candado;
    bool activo;
    unsigned int contador_semilla;

    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::TextureRect* imagen_referencia_candado;
    godot::Label* label_estado;
    godot::Button* boton_salir;

    // Colecciones UI 100% DeSiGNAR (cero std::vector)
    Designar::DynArray<godot::TextureRect*> iconos_arriba;
    Designar::DynArray<godot::Button*> botones_centro;
    Designar::DynArray<godot::TextureRect*> iconos_abajo;
    Designar::DynArray<godot::Ref<godot::Texture2D>> texturas_simbolos;

    godot::Ref<godot::Texture2D> cargar_textura(const godot::String& ruta) const;
    void construir_ui_si_es_necesario();
    void refrescar_discos_ui();

protected:
    static void _bind_methods();

public:
    MinijuegoCandadoController();
    ~MinijuegoCandadoController() override = default;

    void _ready() override;

    void iniciar_candado();
    void cerrar_candado(bool cancelado);
    bool esta_activo() const;

    // Callbacks de señales de Godot
    void _on_girar_disco_pressed(int indice_disco, int delta);
    void _on_salir_pressed();

    void set_ruta_imagen_candado(const godot::String& ruta);
    godot::String get_ruta_imagen_candado() const;
};

#endif // MINIJUEGO_CANDADO_CONTROLLER_HPP
