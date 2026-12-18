#ifndef HABITACION1_CONTROLLER_HPP
#define HABITACION1_CONTROLLER_HPP

// ============================================================================
// Habitacion1Controller.hpp
// Controlador GDExtension (C++17, Godot 4.7) que orquesta las mecanicas
// completas de habitacion1 (Sala del Podio / Mazmorra):
//   1) Proximidad natural (sin "E / Espacio" ni letreros flotantes "Examina"):
//      El jugador camina hasta las pistas para interactuar con ellas.
//   2) Pista 1 (pista1.png - Copa caida con liquido morado y anillo):
//      - Al acercarse/pulsar en proximidad, muestra el texto exacto y guarda
//        "Copa y anillo brillante" en el AVLTree de pistas.
//   3) Cofre escondido (cofre.png):
//      - 1er clic en proximidad: muestra cofre.png en grande ("Pista encontrada").
//      - 2do clic en proximidad: abre el minijuego 3 en raya / Candy Crush.
//   4) Recompensa del minijuego (daga.png):
//      - Muestra daga.png en grande ("Pista encontrada") y guarda "Daga" en AVL.
//   5) Poder oculto "oportunidad" (res://assets/oportunidad.png):
//      - Camuflado en la esquina inferior izquierda oscura de habitacion1.
//      - Al pasar por encima caminando, se recoge directamente como poder
//        utilizable en otra habitacion (DeSiGNAR Hash + DLList) y muestra el
//        aviso exacto: "poder obtenido".
// ============================================================================

#include "EstilizadorBotonSiguiente.hpp"
#include "structures/EstadoHabitacion1.hpp"
#include <godot_cpp/classes/base_button.hpp>
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/sprite2d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

class GameBridge;
class VisorPistasController;
class MinijuegoTresEnRayaController;

class Habitacion1Controller : public godot::Node {
    GDCLASS(Habitacion1Controller, godot::Node)

private:
    // Rutas exportadas al Inspector de Godot para conectar la escena Habitacion1.tscn
    godot::NodePath player_path;
    godot::NodePath pista1_button_path;
    godot::NodePath picaporte_node_path;
    godot::NodePath jarron_node_path;
    godot::NodePath cofre_button_path;
    godot::NodePath oportunidad_node_path;
    godot::NodePath visor_pistas_path;
    godot::NodePath minijuego_path;
    godot::NodePath feedback_label_path;
    godot::NodePath game_bridge_path;
    godot::NodePath siguiente_habitacion_button_path;
    godot::String ruta_siguiente_escena;

    // Radios de proximidad configurables en el Inspector
    float rango_proximidad;
    float radio_auto_pista;
    float radio_recoger_oportunidad;

    // Rutas de los assets visuales de habitacion1
    godot::String ruta_imagen_pista1;
    godot::String ruta_imagen_picaporte;
    godot::String ruta_imagen_jarron;
    godot::String ruta_imagen_cofre;
    godot::String ruta_imagen_daga;
    godot::String ruta_imagen_oportunidad;

    // Banderas de flanco de entrada para evitar re-disparos continuos al caminar
    bool estaba_en_rango_pista1;
    bool estaba_en_rango_picaporte;
    bool estaba_en_rango_jarron;
    bool estaba_en_rango_cofre;

    // Aviso flotante temporal para mostrar "poder obtenido" sin interrumpir el juego
    godot::PanelContainer* banner_poder;
    godot::Label* label_banner_poder;
    double tiempo_banner_poder;
    EstilizadorBotonSiguiente estilizador_boton_siguiente;
    godot::BaseButton* boton_siguiente_cache;

    // Estado de habitacion1 compartido mientras corre la partida (DeSiGNAR Hash + Stack)
    static EstadoHabitacion1& estado_compartido();

    // Helpers de resolucion de nodos y proximidad
    godot::Node2D* resolver_jugador() const;
    VisorPistasController* resolver_visor() const;
    MinijuegoTresEnRayaController* resolver_minijuego() const;
    GameBridge* resolver_bridge() const;
    godot::String obtener_culpable_actual() const;
    godot::Ref<godot::Texture2D> cargar_textura_con_respaldo(const godot::String& ruta) const;
    void configurar_objetos_por_culpable();
    void inspeccionar_picaporte();
    void inspeccionar_jarron();
    bool obtener_centro_nodo(const godot::NodePath& ruta, godot::Vector2& out_centro) const;
    bool esta_jugador_en_rango(const godot::NodePath& ruta_objetivo, float radio_maximo) const;
    void mostrar_mensaje_feedback(const godot::String& mensaje) const;
    void mostrar_aviso_poder_obtenido();
    void actualizar_apariencia_objetos() const;
    bool esta_habitacion1_completa() const;
    godot::BaseButton* resolver_boton_siguiente() const;
    void sincronizar_progreso_habitacion() const;

protected:
    static void _bind_methods();

public:
    Habitacion1Controller();
    ~Habitacion1Controller() override = default;

    void _ready() override;
    void _process(double delta) override;

    // Evalua explicitamente (todasLasPistasObtenidas && oportunidadObtenida)
    // para mostrar y habilitar el boton "Siguiente habitacion"
    void actualizarVisibilidadSiguienteHabitacion();

    // Reinicia el estado interno de habitacion1 (objetos, cofre, historial y pistas visuales)
    void reiniciar_habitacion1();

    // Callbacks de interaccion con los objetos, el visor y el minijuego
    void _on_pista1_pressed();
    void _on_cofre_pressed();
    void _on_visor_imagen_pulsada(const godot::String& contexto, bool doble_clic);
    void _on_minijuego_completado(int puntaje, int combinaciones);
    void _on_minijuego_fallido(const godot::String& motivo);
    void _on_minijuego_cancelado();
    void _on_siguiente_habitacion_pressed();

    // Getters / Setters de propiedades exportadas al Inspector
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_pista1_button_path(const godot::NodePath& path);
    godot::NodePath get_pista1_button_path() const;

    void set_picaporte_node_path(const godot::NodePath& path);
    godot::NodePath get_picaporte_node_path() const;

    void set_jarron_node_path(const godot::NodePath& path);
    godot::NodePath get_jarron_node_path() const;

    void set_cofre_button_path(const godot::NodePath& path);
    godot::NodePath get_cofre_button_path() const;

    void set_oportunidad_node_path(const godot::NodePath& path);
    godot::NodePath get_oportunidad_node_path() const;

    void set_visor_pistas_path(const godot::NodePath& path);
    godot::NodePath get_visor_pistas_path() const;

    void set_minijuego_path(const godot::NodePath& path);
    godot::NodePath get_minijuego_path() const;

    void set_feedback_label_path(const godot::NodePath& path);
    godot::NodePath get_feedback_label_path() const;

    void set_game_bridge_path(const godot::NodePath& path);
    godot::NodePath get_game_bridge_path() const;

    void set_siguiente_habitacion_button_path(const godot::NodePath& path);
    godot::NodePath get_siguiente_habitacion_button_path() const;

    void set_ruta_siguiente_escena(const godot::String& ruta);
    godot::String get_ruta_siguiente_escena() const;

    void set_rango_proximidad(float radio);
    float get_rango_proximidad() const;

    void set_radio_auto_pista(float radio);
    float get_radio_auto_pista() const;

    void set_radio_recoger_oportunidad(float radio);
    float get_radio_recoger_oportunidad() const;

    void set_ruta_imagen_pista1(const godot::String& ruta);
    godot::String get_ruta_imagen_pista1() const;

    void set_ruta_imagen_picaporte(const godot::String& ruta);
    godot::String get_ruta_imagen_picaporte() const;

    void set_ruta_imagen_jarron(const godot::String& ruta);
    godot::String get_ruta_imagen_jarron() const;

    void set_ruta_imagen_cofre(const godot::String& ruta);
    godot::String get_ruta_imagen_cofre() const;

    void set_ruta_imagen_daga(const godot::String& ruta);
    godot::String get_ruta_imagen_daga() const;

    void set_ruta_imagen_oportunidad(const godot::String& ruta);
    godot::String get_ruta_imagen_oportunidad() const;
};

#endif // HABITACION1_CONTROLLER_HPP
