#ifndef MINIJUEGO_TRES_EN_RAYA_CONTROLLER_HPP
#define MINIJUEGO_TRES_EN_RAYA_CONTROLLER_HPP

// ============================================================================
// MinijuegoTresEnRayaController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del minijuego tipo 3 en raya /
// Candy Crush del sello de la pared en habitacion1.
//
// Caracteristicas principales:
//   - Respaldado 100% por estructuras DeSiGNAR (TableroTresEnRaya con DynArray,
//     DLList, DynQueue y DynStack; ademas de DynArray para texturas/botones y
//     DLList para el ciclo de vida de particulas de mini-explosiones).
//   - Recorta en tiempo de ejecucion los 6 iconos goticos de res://assets/tres_en_raya.jpg
//     mediante AtlasTexture y usa la propia imagen como referencia visual.
//   - Detecta combinaciones de 3 o mas en fila, columna o diagonal, dispara
//     mini-explosiones (CPUParticles2D radiales coloreadas + destello), aplica
//     gravedad/relleno y suma 200 puntos por cada acierto sin limite de tiempo.
//   - Al alcanzar 2000 puntos (10 aciertos), emite `minijuego_completado(puntaje,
//     combinaciones)` para revelar la pista de habitacion1 y guardarla en AVL.
// ============================================================================

#include "structures/TableroTresEnRaya.hpp"
#include <array.hpp>
#include <list.hpp>
#include <godot_cpp/classes/atlas_texture.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/cpu_particles2d.hpp>
#include <godot_cpp/classes/grid_container.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/progress_bar.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>

// Fases internas de animacion del minijuego (sin bloquear el hilo principal)
enum class FaseAnimacionMinijuego {
    INACTIVO = 0,
    ESPERANDO_JUGADOR = 1,
    ANIMANDO_EXPLOSION = 2,
    EVALUANDO_CASCADA = 3,
    FINALIZANDO_VICTORIA = 4
};

// Registro en DLList de DeSiGNAR para limpiar automaticamente cada mini-explosion
struct ExplosionVisualActiva {
    godot::Control* nodoContenedor;
    double tiempoRestante;

    ExplosionVisualActiva();
    ExplosionVisualActiva(godot::Control* nodo, double duracion);
};

class MinijuegoTresEnRayaController : public godot::Control {
    GDCLASS(MinijuegoTresEnRayaController, godot::Control)

private:
    // Propiedades configurables en el Inspector de Godot (modo por puntos, sin tiempo)
    int filas;
    int columnas;
    int puntaje_objetivo;
    int puntos_por_acierto;
    godot::String ruta_atlas_fichas;

    // Motor logico 100% DeSiGNAR
    TableroTresEnRaya tablero;

    // Estado de ejecucion y seleccion del jugador
    bool activo;
    double temporizador_fase;
    FaseAnimacionMinijuego fase_animacion;
    int fila_seleccionada;
    int col_seleccionada;

    // Colecciones UI en estructuras DeSiGNAR (cero std::vector)
    Designar::DynArray<godot::Ref<godot::AtlasTexture>> texturas_fichas;
    Designar::DynArray<godot::Button*> botones_celdas;
    Designar::DLList<ExplosionVisualActiva> explosiones_activas;

    // Referencias a nodos internos de la interfaz del minijuego
    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::TextureRect* fondo_referencia;
    godot::Label* label_objetivo;
    godot::Label* label_puntaje;
    godot::Label* label_estado_combo;
    godot::ProgressBar* barra_progreso_puntaje;
    godot::GridContainer* grilla_tablero;
    godot::Control* capa_explosiones;
    godot::Button* boton_cerrar;

    // Helpers de construccion visual y efectos
    void construir_interfaz_si_es_necesario();
    void cargar_texturas_desde_atlas();
    void reconstruir_grilla_botones();
    void refrescar_fichas_visuales();
    void actualizar_hud_minijuego();
    void procesar_cola_explosiones();
    void crear_mini_explosion_en_celda(int fila, int columna, int tipo_ficha, int nivel_combo);
    void actualizar_explosiones_activas(double delta);
    godot::Color obtener_color_ficha(int tipo_ficha) const;

protected:
    static void _bind_methods();

public:
    MinijuegoTresEnRayaController();
    ~MinijuegoTresEnRayaController() override = default;

    void _ready() override;
    void _process(double delta) override;

    // Inicia una nueva partida del minijuego por puntos (meta 2000 pts, 200 por acierto)
    void iniciar_minijuego();

    // Cierra el minijuego manualmente sin completar
    void cancelar_minijuego();

    // Indica si el minijuego esta actualmente abierto y en curso
    bool esta_activo() const;

    // Callbacks de botones
    void _on_celda_pulsada(int fila, int columna);
    void _on_cerrar_pulsado();

    // Getters / Setters expuestos al Inspector de Godot
    void set_filas(int p_filas);
    int get_filas() const;

    void set_columnas(int p_columnas);
    int get_columnas() const;

    void set_puntaje_objetivo(int p_objetivo);
    int get_puntaje_objetivo() const;

    void set_puntos_por_acierto(int p_puntos);
    int get_puntos_por_acierto() const;

    void set_ruta_atlas_fichas(const godot::String& p_ruta);
    godot::String get_ruta_atlas_fichas() const;
};

#endif // MINIJUEGO_TRES_EN_RAYA_CONTROLLER_HPP
