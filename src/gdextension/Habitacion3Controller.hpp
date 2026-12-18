#ifndef HABITACION3_CONTROLLER_HPP
#define HABITACION3_CONTROLLER_HPP

// ============================================================================
// Habitacion3Controller.hpp
// Controlador GDExtension (C++17, Godot 4.7) que orquesta habitacion3:
//   1) Limites de pasillos generados desde MapaPasillosHab3 (Designar::DynArray
//      + Designar::AVLTree) para que el jugador camine solo por pasillos.
//   2) `aviso` oculto: al pasar encima se muestra en grande y se guarda en
//      Inventario (DeSiGNAR Hash) como "aviso" (NO en Pistas).
//   3) Persecucion de `mounstruo`: aparece detras del jugador tras avanzar un
//      poco, con aro de luz propio en HaloAtmosferaController; si atrapa al
//      jugador, habitacion3 se reinicia desde cero.
//   4) 2 estrellas (`oportunidad`) arriba controladas por Designar::DynStack:
//      al pulsar E o Espacio cuando `mounstruo` esta cerca, se lanza una
//      estrella hacia el; al impactar ambos se desvanecen, `mounstruo`
//      reaparece donde comenzo y queda 1 estrella menos.
//   5) Uso de linterna desde Inventario ("Usar linterna"): cambia el sprite a
//      `detective_con_linterna`, activa aro LED rosa/morado claro y revela la
//      pista oculta segun el culpable activo:
//        - Damian: `reloj` (en grande + Pistas AVLTree)
//        - Alice: `instantanea` en puzzle (pausa a `mounstruo` mientras
//          se arma y reanuda al terminar + Pistas AVLTree)
//        - Kael: `Guante` (en grande + Pistas AVLTree)
//   6) Al completar la pista de habitacion3, habilita "Siguiente habitacion".
// ============================================================================

#include "EstilizadorBotonSiguiente.hpp"
#include "structures/ControladorParpadeoLinterna.hpp"
#include "structures/EstadoHabitacion3.hpp"
#include "structures/MapaPasillosHab3.hpp"
#include <array.hpp>
#include <godot_cpp/classes/base_button.hpp>
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/h_box_container.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/sprite2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

class GameBridge;
class HUDController;
class HaloAtmosferaController;
class VisorPistasController;
class MinijuegoPuzzleFotoController;
class MinijuegoMemoryController;
class MounstruoPersecutorController;

class Habitacion3Controller : public godot::Node {
    GDCLASS(Habitacion3Controller, godot::Node)

private:
    godot::NodePath player_path;
    godot::NodePath player_sprite_path;
    godot::NodePath mounstruo_path;
    godot::NodePath walls_body_path;
    godot::NodePath aviso_node_path;
    godot::NodePath pista_oculta_node_path;
    godot::NodePath reloj_node_path;
    godot::NodePath guante_node_path;
    godot::NodePath llave_node_path;
    godot::NodePath perfume_node_path;
    godot::NodePath huellas_node_path;
    godot::NodePath cinta_node_path;
    godot::NodePath halo_atmosfera_path;
    godot::NodePath hud_controller_path;
    godot::NodePath visor_pistas_path;
    godot::NodePath puzzle_instantanea_path;
    godot::NodePath minijuego_memory_path;
    godot::NodePath feedback_label_path;
    godot::NodePath game_bridge_path;
    godot::NodePath siguiente_habitacion_button_path;
    godot::NodePath contenedor_estrellas_path;
    godot::String ruta_siguiente_escena;

    // Parametros ajustables desde el Inspector de Godot
    float radio_recoger_aviso;
    float radio_recoger_pista;
    float radio_atrapar_jugador;
    float radio_lanzar_estrella;
    float distancia_activar_mounstruo;
    float velocidad_estrella;

    // Rutas de recursos graficos
    godot::String ruta_sprite_normal;
    godot::String ruta_sprite_linterna;
    godot::String ruta_imagen_aviso;
    godot::String ruta_imagen_oportunidad;
    godot::String ruta_imagen_reloj;
    godot::String ruta_imagen_instantanea;
    godot::String ruta_imagen_guante;
    godot::String ruta_imagen_llave;
    godot::String ruta_imagen_perfume;
    godot::String ruta_imagen_huellas;
    godot::String ruta_imagen_memory;
    godot::String ruta_imagen_cinta;

    // Estructuras DeSiGNAR de habitacion3
    EstadoHabitacion3 estado;
    MapaPasillosHab3 mapa_pasillos;
    ControladorParpadeoLinterna parpadeo_linterna;
    EstilizadorBotonSiguiente estilizador_boton_siguiente;
    godot::BaseButton* boton_siguiente_cache;

    // Estado runtime de persecucion, minijuego memory y proyectil de estrella
    godot::Vector2 spawn_jugador;
    godot::Vector2 spawn_mounstruo;
    godot::String pista_memory_activa; // "llave" (Kael) o "huellas" (Damian)
    bool estaba_en_pista_oculta;
    double cooldown_reabrir_pista;
    bool estrella_en_vuelo;
    bool estrella_desvaneciendo;
    double tiempo_fade_estrella;
    godot::Sprite2D* sprite_estrella_proyectil;

    // Referencias a los iconos de estrellas en la barra superior (DeSiGNAR DynArray)
    Designar::DynArray<godot::TextureRect*> iconos_estrellas;

    godot::Node2D* resolver_jugador() const;
    godot::Sprite2D* resolver_sprite_jugador() const;
    MounstruoPersecutorController* resolver_mounstruo() const;
    HaloAtmosferaController* resolver_halo() const;
    HUDController* resolver_hud() const;
    VisorPistasController* resolver_visor() const;
    MinijuegoPuzzleFotoController* resolver_puzzle_instantanea() const;
    MinijuegoMemoryController* resolver_minijuego_memory() const;
    GameBridge* resolver_bridge() const;

    godot::String obtener_culpable_actual() const;
    bool es_culpable_damian() const;
    bool es_culpable_alice() const;
    bool es_culpable_kael() const;

    void generar_paredes_pasillos_desde_designar();
    void inicializar_hud_estrellas();
    void actualizar_hud_estrellas();
    godot::Ref<godot::Texture2D> cargar_textura_desde_assets(const godot::String& ruta_res) const;
    godot::Sprite2D* resolver_nodo_pista_linterna(const PistaLinternaHab3& pista) const;
    void configurar_pistas_reveladas_desde_designar();
    void configurar_pista_oculta_por_culpable();
    void actualizar_visibilidad_objetos() const;
    void actualizar_visibilidad_siguiente_habitacion();
    godot::BaseButton* resolver_boton_siguiente() const;
    void mostrar_mensaje_feedback(const godot::String& mensaje) const;

    void intentar_lanzar_estrella();
    void actualizar_proyectil_estrella(double delta);
    void reiniciar_habitacion_desde_cero(const godot::String& motivo, bool eliminar_pistas_hab3);

protected:
    static void _bind_methods();

public:
    Habitacion3Controller();
    ~Habitacion3Controller() override = default;

    void _ready() override;
    void _process(double delta) override;
    void _unhandled_input(const godot::Ref<godot::InputEvent>& event) override;

    // Consulta el estado DeSiGNAR de `aviso` en habitacion3 (requerido para encender la linterna)
    bool esta_aviso_encontrado() const;

    // Callbacks de senales de Godot
    void _on_linterna_usada();
    void _on_pausa_cambiada(bool en_pausa);
    void _on_puzzle_instantanea_completado(int movimientos);
    void _on_puzzle_instantanea_cancelado();
    void _on_memory_llave_completado(int turnos);
    void _on_memory_llave_cancelado();
    void _on_siguiente_habitacion_pressed();

    // Getters / Setters exportados al Inspector de Godot 4.7
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_player_sprite_path(const godot::NodePath& path);
    godot::NodePath get_player_sprite_path() const;

    void set_mounstruo_path(const godot::NodePath& path);
    godot::NodePath get_mounstruo_path() const;

    void set_walls_body_path(const godot::NodePath& path);
    godot::NodePath get_walls_body_path() const;

    void set_aviso_node_path(const godot::NodePath& path);
    godot::NodePath get_aviso_node_path() const;

    void set_pista_oculta_node_path(const godot::NodePath& path);
    godot::NodePath get_pista_oculta_node_path() const;

    void set_reloj_node_path(const godot::NodePath& path);
    godot::NodePath get_reloj_node_path() const;

    void set_guante_node_path(const godot::NodePath& path);
    godot::NodePath get_guante_node_path() const;

    void set_llave_node_path(const godot::NodePath& path);
    godot::NodePath get_llave_node_path() const;

    void set_perfume_node_path(const godot::NodePath& path);
    godot::NodePath get_perfume_node_path() const;

    void set_huellas_node_path(const godot::NodePath& path);
    godot::NodePath get_huellas_node_path() const;

    void set_cinta_node_path(const godot::NodePath& path);
    godot::NodePath get_cinta_node_path() const;

    void set_halo_atmosfera_path(const godot::NodePath& path);
    godot::NodePath get_halo_atmosfera_path() const;

    void set_hud_controller_path(const godot::NodePath& path);
    godot::NodePath get_hud_controller_path() const;

    void set_visor_pistas_path(const godot::NodePath& path);
    godot::NodePath get_visor_pistas_path() const;

    void set_puzzle_instantanea_path(const godot::NodePath& path);
    godot::NodePath get_puzzle_instantanea_path() const;

    void set_minijuego_memory_path(const godot::NodePath& path);
    godot::NodePath get_minijuego_memory_path() const;

    void set_feedback_label_path(const godot::NodePath& path);
    godot::NodePath get_feedback_label_path() const;

    void set_game_bridge_path(const godot::NodePath& path);
    godot::NodePath get_game_bridge_path() const;

    void set_siguiente_habitacion_button_path(const godot::NodePath& path);
    godot::NodePath get_siguiente_habitacion_button_path() const;

    void set_contenedor_estrellas_path(const godot::NodePath& path);
    godot::NodePath get_contenedor_estrellas_path() const;

    void set_ruta_siguiente_escena(const godot::String& ruta);
    godot::String get_ruta_siguiente_escena() const;
};

#endif // HABITACION3_CONTROLLER_HPP
