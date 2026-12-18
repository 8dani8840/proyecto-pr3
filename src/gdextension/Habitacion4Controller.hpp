#ifndef HABITACION4_CONTROLLER_HPP
#define HABITACION4_CONTROLLER_HPP

// ============================================================================
// Habitacion4Controller.hpp
// Controlador GDExtension (C++17, Godot 4.7) para la cuarta habitacion
// (`habitacion4` - Dormitorio de Eleanor / Dormitorio Gotico).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - MapaHabitacion4 (DynArray + AVLTree + SeparateChainingHashTable + DynStack):
//       Colisiones reales de muebles (cama, tocador, armario, chimenea,
//       escritorio, cajas, cofre, librero) y limites exteriores en StaticBody2D.
//   - EstadoHabitacion4 (DLList + AVLTree + SeparateChainingHashTable + DynArray):
//       Administra las pistas por culpable sin cruces:
//         * Kael:   `diario_kael` (AVL), `cofre_llave` (modal), `cofre` ->
//                   `Usar llave` -> `MinijuegoCandadoController` -> `joya_kael` (AVL).
//         * Damian: `vestido` (AVL), `cinta` (AVL), zona tocador/cama ->
//                   `MinijuegoTocadorController` -> `diario_damian` (AVL).
//         * Alice:  `amenazas` / `amenzas` (AVL).
// ============================================================================

#include "EstilizadorBotonSiguiente.hpp"
#include "structures/EstadoHabitacion4.hpp"
#include "structures/GestorFondosHabitacion.hpp"
#include "structures/MapaHabitacion4.hpp"
#include <godot_cpp/classes/base_button.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/sprite2d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;
class HUDController;
class HaloAtmosferaController;
class VisorPistasController;
class MinijuegoCandadoController;
class MinijuegoTocadorController;
class MinijuegoPuzzleFotoController;
class MinijuegoRetratoController;

class Habitacion4Controller : public godot::Node {
    GDCLASS(Habitacion4Controller, godot::Node)

private:
    godot::NodePath player_path;
    godot::NodePath walls_body_path;
    godot::NodePath background_sprite_path;
    godot::NodePath halo_atmosfera_path;
    godot::NodePath hud_controller_path;
    godot::NodePath visor_pistas_path;
    godot::NodePath minijuego_candado_path;
    godot::NodePath minijuego_tocador_path;
    godot::NodePath puzzle_vestido_path;
    godot::NodePath minijuego_retrato_path;
    godot::NodePath feedback_label_path;
    godot::NodePath game_bridge_path;
    godot::NodePath siguiente_habitacion_button_path;

    // Nodos ocultos de pistas por culpable en Habitacion4.tscn
    godot::NodePath diario_kael_node_path;
    godot::NodePath cofre_llave_node_path;
    godot::NodePath cofre_node_path;
    godot::NodePath vestido_node_path;
    godot::NodePath cinta_node_path;
    godot::NodePath amenazas_node_path;
    godot::NodePath retrato_node_path;
    godot::NodePath zona_tocador_node_path;
    godot::NodePath zona_cama_node_path;

    godot::String ruta_fondo_hab4;
    godot::String ruta_siguiente_escena;

    // Parametros de proximidad (sin letreros flotantes "Examina")
    float radio_proximidad_pista;
    float radio_proximidad_cofre;
    float radio_proximidad_tocador;

    // Flancos para evitar re-disparos continuos en cofre / tocador / vestido_doblado / retrato
    bool estaba_en_cofre;
    bool estaba_en_tocador_cama;
    bool estaba_en_vestido;
    bool estaba_en_retrato;
    double cooldown_reabrir;

    // Modelos de dominio 100% DeSiGNAR
    MapaHabitacion4 mapa_hab4;
    EstadoHabitacion4 estado_hab4;
    GestorFondosHabitacion gestor_fondos_hab4;
    EstilizadorBotonSiguiente estilizador_boton_siguiente;
    godot::BaseButton* boton_siguiente_cache;

    godot::Node2D* resolver_jugador() const;
    GameBridge* resolver_bridge() const;
    HUDController* resolver_hud() const;
    VisorPistasController* resolver_visor() const;
    MinijuegoCandadoController* resolver_candado() const;
    MinijuegoTocadorController* resolver_tocador() const;
    MinijuegoPuzzleFotoController* resolver_puzzle_vestido() const;
    MinijuegoRetratoController* resolver_minijuego_retrato() const;

    godot::String obtener_culpable_actual() const;
    godot::Ref<godot::Texture2D> cargar_textura_con_respaldo(const godot::String& ruta_principal,
                                                             const godot::String& ruta_respaldo = godot::String("")) const;
    godot::String resolver_ruta_amenazas() const;

    void configurar_fondo_habitacion4();
    void generar_colisiones_muebles_desde_designar();
    void configurar_objetos_por_culpable();
    void actualizar_visibilidad_objetos() const;
    godot::BaseButton* resolver_boton_siguiente() const;
    void actualizar_visibilidad_siguiente_habitacion();
    void mostrar_mensaje_feedback(const godot::String& mensaje) const;

protected:
    static void _bind_methods();

public:
    Habitacion4Controller();
    ~Habitacion4Controller() override = default;

    void _ready() override;
    void _process(double delta) override;

    // Callbacks de señales de Godot
    void _on_llave_usada();
    void _on_candado_resuelto(int giros);
    void _on_candado_cancelado();
    void _on_tocador_completado();
    void _on_tocador_fallado();
    void _on_tocador_cancelado();
    void _on_visor_imagen_pulsada(const godot::String& contexto, bool doble_clic);
    void _on_puzzle_vestido_completado(int movimientos);
    void _on_puzzle_vestido_cancelado();
    void _on_retrato_restaurado();
    void _on_retrato_cancelado();
    void _on_siguiente_habitacion_pressed();

    // Getters / Setters exportados al Inspector de Godot 4.7
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_walls_body_path(const godot::NodePath& path);
    godot::NodePath get_walls_body_path() const;

    void set_background_sprite_path(const godot::NodePath& path);
    godot::NodePath get_background_sprite_path() const;

    void set_halo_atmosfera_path(const godot::NodePath& path);
    godot::NodePath get_halo_atmosfera_path() const;

    void set_hud_controller_path(const godot::NodePath& path);
    godot::NodePath get_hud_controller_path() const;

    void set_visor_pistas_path(const godot::NodePath& path);
    godot::NodePath get_visor_pistas_path() const;

    void set_minijuego_candado_path(const godot::NodePath& path);
    godot::NodePath get_minijuego_candado_path() const;

    void set_minijuego_tocador_path(const godot::NodePath& path);
    godot::NodePath get_minijuego_tocador_path() const;

    void set_puzzle_vestido_path(const godot::NodePath& path);
    godot::NodePath get_puzzle_vestido_path() const;

    void set_minijuego_retrato_path(const godot::NodePath& path);
    godot::NodePath get_minijuego_retrato_path() const;

    void set_feedback_label_path(const godot::NodePath& path);
    godot::NodePath get_feedback_label_path() const;

    void set_game_bridge_path(const godot::NodePath& path);
    godot::NodePath get_game_bridge_path() const;

    void set_siguiente_habitacion_button_path(const godot::NodePath& path);
    godot::NodePath get_siguiente_habitacion_button_path() const;

    void set_diario_kael_node_path(const godot::NodePath& path);
    godot::NodePath get_diario_kael_node_path() const;

    void set_cofre_llave_node_path(const godot::NodePath& path);
    godot::NodePath get_cofre_llave_node_path() const;

    void set_cofre_node_path(const godot::NodePath& path);
    godot::NodePath get_cofre_node_path() const;

    void set_vestido_node_path(const godot::NodePath& path);
    godot::NodePath get_vestido_node_path() const;

    void set_cinta_node_path(const godot::NodePath& path);
    godot::NodePath get_cinta_node_path() const;

    void set_amenazas_node_path(const godot::NodePath& path);
    godot::NodePath get_amenazas_node_path() const;

    void set_retrato_node_path(const godot::NodePath& path);
    godot::NodePath get_retrato_node_path() const;

    void set_zona_tocador_node_path(const godot::NodePath& path);
    godot::NodePath get_zona_tocador_node_path() const;

    void set_zona_cama_node_path(const godot::NodePath& path);
    godot::NodePath get_zona_cama_node_path() const;

    void set_ruta_fondo_hab4(const godot::String& ruta);
    godot::String get_ruta_fondo_hab4() const;

    void set_ruta_siguiente_escena(const godot::String& ruta);
    godot::String get_ruta_siguiente_escena() const;
};

#endif // HABITACION4_CONTROLLER_HPP
