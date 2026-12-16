#ifndef MINIJUEGO_TOCADOR_CONTROLLER_HPP
#define MINIJUEGO_TOCADOR_CONTROLLER_HPP

// ============================================================================
// MinijuegoTocadorController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del minijuego del espejo del
// tocador en habitacion4 cuando Damián es el culpable.
//
// Flujo exacto:
//   1) Vista previa inicial (`abrir_vista_previa_tocador()`):
//        Al pasar cerca del tocador (NO de la cama), muestra únicamente la
//        imagen `res://assets/tocador.png` en grande y clicable.
//   2) Entrada al minijuego por clic sobre `tocador`:
//        Usa `tocador.png` como marco/fondo y carga directamente los 4 archivos
//        individuales (`perfum.png`, `arana.png`, `pintalabios.png`, `calabera.png`)
//        en un Designar::DynArray<Ref<Texture2D>>.
//   3) Fase 1 (Espejo — Designar::DynQueue):
//        Reproduce uno por uno en el espejo los implementos extraídos de la cola.
//   4) Fase 2 (Respuesta — Designar::DynArray + SeparateChainingHashTable):
//        El jugador hace clic en los 4 implementos en el orden y cantidad exactos.
//        Si falla, se cierra el minijuego y debe volver a pasar por el tocador.
//        Si acierta, emite `tocador_completado` -> `diario_damian` en Pistas (AVLTree).
// ============================================================================

#include "structures/SecuenciaEspejoTocador.hpp"
#include <array.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class MinijuegoTocadorController : public godot::Control {
    GDCLASS(MinijuegoTocadorController, godot::Control)

private:
    // Rutas de los recursos individuales en godot_project/assets/
    godot::String ruta_imagen_tocador;
    godot::String ruta_imagen_perfum;
    godot::String ruta_imagen_arana;
    godot::String ruta_imagen_pintalabios;
    godot::String ruta_imagen_calabera;

    // Modelo lógico 100% DeSiGNAR (DynQueue + DynArray + SeparateChainingHashTable)
    SecuenciaEspejoTocador secuencia;
    bool activo;
    bool en_vista_previa;
    bool mostrando_en_espejo;
    double temporizador_espejo;
    int paso_espejo_actual;
    unsigned int contador_semilla;

    // Nodos UI construidos en C++ (cero GDScript)
    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::Label* label_titulo;
    godot::Label* label_estado;
    godot::Button* boton_salir;

    // Vista previa inicial: solo imagen de `tocador` clicable
    godot::Button* boton_preview_tocador;

    // Fase de minijuego: marco de `tocador` + reflejo en espejo + 4 botones de implementos
    godot::Control* contenedor_minijuego;
    godot::TextureRect* imagen_tocador;
    godot::TextureRect* reflejo_espejo;
    godot::Label* label_reflejo_nombre;
    godot::HBoxContainer* fila_botones_implementos;

    // Colecciones UI 100% DeSiGNAR (cero std::vector)
    Designar::DynArray<godot::Button*> botones_implementos;
    Designar::DynArray<godot::Ref<godot::Texture2D>> texturas_implementos;

    godot::Ref<godot::Texture2D> cargar_textura_asset(const godot::String& ruta) const;
    void construir_ui_si_es_necesario();
    void cargar_texturas_implementos();
    void habilitar_botones_implementos(bool habilitar);

protected:
    static void _bind_methods();

public:
    MinijuegoTocadorController();
    ~MinijuegoTocadorController() override = default;

    void _ready() override;
    void _process(double delta) override;

    // Paso 1: muestra únicamente la imagen clicable de `tocador`
    void abrir_vista_previa_tocador();

    // Paso 2: al hacer clic en `tocador`, inicia el minijuego del espejo
    void iniciar_minijuego_tocador();

    void cerrar_minijuego_tocador(bool cancelado);
    bool esta_activo() const;

    // Callbacks de señales de Godot
    void _on_tocador_preview_pressed();
    void _on_implemento_pressed(int id_implemento);
    void _on_salir_pressed();

    void set_ruta_imagen_tocador(const godot::String& ruta);
    godot::String get_ruta_imagen_tocador() const;
};

#endif // MINIJUEGO_TOCADOR_CONTROLLER_HPP
