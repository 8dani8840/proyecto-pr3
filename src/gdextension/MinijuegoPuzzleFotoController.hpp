#ifndef MINIJUEGO_PUZZLE_FOTO_CONTROLLER_HPP
#define MINIJUEGO_PUZZLE_FOTO_CONTROLLER_HPP

// ============================================================================
// MinijuegoPuzzleFotoController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del minijuego de puzzle de piezas
// en biblioteca (habitacion2), reutilizable sin cruces por culpable:
//   - Damian -> "res://assets/foto.png"
//   - Alice  -> "res://assets/herencia.png"
//   - Kael   -> "res://assets/mapa_joyas.png"
//
// Funcionamiento:
//   - Carga la imagen completa configurada y la divide dinamicamente en
//     filas x columnas recortes AtlasTexture guardados en Designar::DynArray.
//   - Rastrea `ruta_imagen_recortada`, `filas_recortadas` y `columnas_recortadas`
//     para invalidar y volver a recortar las piezas siempre que cambie la imagen
//     (evitando que quede en cache `foto.png` al abrir `herencia.png` o `mapa_joyas.png`).
//   - Respaldado por PuzzlePiezasFoto (DynArray + DynStack de DeSiGNAR).
//   - El jugador selecciona dos ranuras para intercambiarlas hasta armar la imagen.
//   - Al completarla, emite `puzzle_foto_completado(movimientos)`.
// ============================================================================

#include "structures/PuzzlePiezasFoto.hpp"
#include <array.hpp>
#include <godot_cpp/classes/atlas_texture.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/grid_container.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class MinijuegoPuzzleFotoController : public godot::Control {
    GDCLASS(MinijuegoPuzzleFotoController, godot::Control)

private:
    int filas;
    int columnas;
    godot::String ruta_imagen_foto;
    godot::String titulo_puzzle;

    // Cache de recorte: evita reutilizar piezas de una imagen anterior (ej. foto.png)
    godot::String ruta_imagen_recortada;
    int filas_recortadas;
    int columnas_recortadas;
    float relacion_aspecto_imagen;

    PuzzlePiezasFoto puzzle;
    bool activo;
    int ranura_seleccionada;

    // Colecciones UI 100% DeSiGNAR (cero std::vector)
    Designar::DynArray<godot::Ref<godot::AtlasTexture>> piezas_textura;
    Designar::DynArray<godot::Button*> botones_ranuras;

    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::Label* label_titulo;
    godot::Label* label_estado;
    godot::GridContainer* grilla_piezas;
    godot::Button* boton_salir;

    void construir_interfaz_si_es_necesario();
    void recortar_piezas_de_foto();
    void reconstruir_grilla();
    void refrescar_ranuras();

protected:
    static void _bind_methods();

public:
    MinijuegoPuzzleFotoController();
    ~MinijuegoPuzzleFotoController() override = default;

    void _ready() override;

    void iniciar_puzzle();
    void iniciar_puzzle_con_imagen(const godot::String& ruta_imagen, const godot::String& titulo);
    void cancelar_puzzle();
    bool esta_activo() const;

    void _on_ranura_pulsada(int indice_ranura);
    void _on_salir_pulsado();

    // Propiedades exportadas al Inspector
    void set_filas(int f);
    int get_filas() const;

    void set_columnas(int c);
    int get_columnas() const;

    void set_ruta_imagen_foto(const godot::String& ruta);
    godot::String get_ruta_imagen_foto() const;

    void set_titulo_puzzle(const godot::String& titulo);
    godot::String get_titulo_puzzle() const;
};

#endif // MINIJUEGO_PUZZLE_FOTO_CONTROLLER_HPP
