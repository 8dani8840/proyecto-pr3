#ifndef MINIJUEGO_CARTA_PALABRAS_CONTROLLER_HPP
#define MINIJUEGO_CARTA_PALABRAS_CONTROLLER_HPP

// ============================================================================
// MinijuegoCartaPalabrasController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del rompecabezas de palabras
// basado en "res://assets/carta.png" en habitacion2 (exclusivo de Damián).
//
// Funcionamiento:
//   - Toma la frase original de carta.png:
//       "LO QUE SE OCULTA TARDE O TEMPRANO SALE A LA LUZ."
//   - La desordena en RompecabezasPalabras (DynArray + DLList de DeSiGNAR).
//   - El jugador pulsa las palabras del banco para armar la oración en orden;
//     puede pulsar una palabra ya colocada para devolverla al banco o reiniciar.
//   - Cuando la oración coincide exactamente con carta.png, emite
//     `carta_completada(frase_original)`.
// ============================================================================

#include "structures/RompecabezasPalabras.hpp"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/h_flow_container.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class MinijuegoCartaPalabrasController : public godot::Control {
    GDCLASS(MinijuegoCartaPalabrasController, godot::Control)

private:
    godot::String frase_objetivo;
    RompecabezasPalabras rompecabezas;
    bool activo;

    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::Label* label_titulo;
    godot::Label* label_estado;
    godot::HFlowContainer* flujo_respuesta;
    godot::HFlowContainer* flujo_banco;
    godot::Button* boton_reiniciar;
    godot::Button* boton_salir;

    void construir_interfaz_si_es_necesario();
    void limpiar_hijos(godot::Node* contenedor) const;
    void refrescar_palabras();

protected:
    static void _bind_methods();

public:
    MinijuegoCartaPalabrasController();
    ~MinijuegoCartaPalabrasController() override = default;

    void _ready() override;

    void iniciar_rompecabezas();
    void cancelar_rompecabezas();
    bool esta_activo() const;

    void _on_palabra_banco_pulsada(int indice_palabra);
    void _on_palabra_respuesta_pulsada(int posicion_respuesta);
    void _on_reiniciar_pulsado();
    void _on_salir_pulsado();

    void set_frase_objetivo(const godot::String& frase);
    godot::String get_frase_objetivo() const;
};

#endif // MINIJUEGO_CARTA_PALABRAS_CONTROLLER_HPP
