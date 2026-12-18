#ifndef MINIJUEGO_MEMORY_CONTROLLER_HPP
#define MINIJUEGO_MEMORY_CONTROLLER_HPP

// ============================================================================
// MinijuegoMemoryController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del minijuego de memoria (`memory`)
// para la pista oculta `llave` de Kael en habitacion3.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - JuegoMemoria (DynArray + DynQueue + SeparateChainingHashTable + AVLTree + DynStack):
//       Administra las 24 cartas (2 pares de lupas + 10 pares de otros simbolos),
//       la alternancia estricta de turnos Elara / IA y la prohibicion absoluta
//       de que la IA encuentre ambos pares de lupas.
//   - Designar::DynArray<godot::Button*>:
//       Referencias a los 24 botones de carta del GridContainer (4x6).
//   - Designar::DynArray<godot::Ref<godot::Texture2D>>:
//       Texturas recortadas dinamicamente desde `res://assets/memory.png`.
// ============================================================================

#include "structures/JuegoMemoria.hpp"
#include <array.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/grid_container.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class MinijuegoMemoryController : public godot::Control {
    GDCLASS(MinijuegoMemoryController, godot::Control)

private:
    godot::String ruta_imagen_memory;

    // Motor logico 100% DeSiGNAR
    JuegoMemoria juego;
    bool activo;
    double temporizador_cierre;
    double temporizador_resolucion_par_jugador;
    double temporizador_resolucion_par_ia;
    double temporizador_turno_ia;
    bool ia_mostrando_primera_carta;
    int ia_carta_pendiente_a;
    int ia_carta_pendiente_b;
    unsigned int contador_semilla;

    // Nodos UI construidos en C++ (cero GDScript)
    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::Label* label_titulo;
    godot::Label* label_estado;
    godot::GridContainer* grid_cartas;
    godot::Button* boton_salir;

    // Colecciones UI 100% DeSiGNAR (cero std::vector)
    Designar::DynArray<godot::Button*> botones_cartas;
    Designar::DynArray<godot::Ref<godot::Texture2D>> texturas_cartas;

    void construir_ui_si_es_necesario();
    void cargar_texturas_desde_memory();
    void refrescar_tablero_ui();
    void actualizar_texto_estado(const godot::String& mensaje_extra);

protected:
    static void _bind_methods();

public:
    MinijuegoMemoryController();
    ~MinijuegoMemoryController() override = default;

    void _ready() override;
    void _process(double delta) override;

    void iniciar_minijuego();
    void iniciar_minijuego_con_titulo(const godot::String& titulo,
                                      const godot::String& instruccion);
    void cerrar_minijuego(bool cancelado);
    bool esta_activo() const;

    // Callbacks de señales de Godot
    void _on_carta_pressed(int indice);
    void _on_salir_pressed();

    void set_ruta_imagen_memory(const godot::String& ruta);
    godot::String get_ruta_imagen_memory() const;
};

#endif // MINIJUEGO_MEMORY_CONTROLLER_HPP
