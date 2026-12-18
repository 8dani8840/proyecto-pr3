#ifndef HABITACION2_CONTROLLER_HPP
#define HABITACION2_CONTROLLER_HPP

// ============================================================================
// Habitacion2Controller.hpp
// Controlador GDExtension (C++17, Godot 4.7) que orquesta habitacion2:
//   1) Objetos GENERALES (siempre presentes para Damian, Kael o Alice):
//      - "foco" (res://assets/foco.png): escondida; al pasar por encima se
//        guarda en Inventario como "Linterna" (clave "linterna").
//      - "oportunidad" (res://assets/oportunidad.png): oculta; al pasar por
//        encima se guarda en Inventario y GestorPoderes con aviso "poder obtenido".
//   2) Pistas EXCLUSIVAS por culpable en biblioteca (cero cruces):
//      - Damian:
//          * "sobre" (res://assets/sobre.png) -> doble clic -> puzzle de "foto".
//          * "pergamino" (res://assets/pergamino.png) -> doble clic -> palabras "carta".
//      - Alice:
//          * "envoltorio" (res://assets/envoltorio.png) -> doble clic -> palabras "Frase".
//          * "pergamino" (res://assets/pergamino.png) -> doble clic -> puzzle de "herencia".
//      - Kael:
//          * "nota" (res://assets/nota.png) -> doble clic -> palabras "nota".
//          * "mapa_joyas" (res://assets/mapa_joyas.png) -> doble clic -> puzzle de "mapa_joyas".
//
// Estado interno 100% DeSiGNAR (EstadoHabitacion2: Hash Table + DynStack,
// Pistas en VisorPistasController: Designar::AVLTree).
// ============================================================================

#include "EstilizadorBotonSiguiente.hpp"
#include "structures/EstadoHabitacion2.hpp"
#include <godot_cpp/classes/base_button.hpp>
#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

class GameBridge;
class VisorPistasController;
class MinijuegoPuzzleFotoController;
class MinijuegoCartaPalabrasController;

class Habitacion2Controller : public godot::Node {
    GDCLASS(Habitacion2Controller, godot::Node)

private:
    godot::NodePath player_path;
    godot::NodePath foco_node_path;
    godot::NodePath oportunidad_node_path;
    godot::NodePath sobre_node_path;
    godot::NodePath pergamino_node_path;
    godot::NodePath envoltorio_node_path;
    godot::NodePath nota_node_path;
    godot::NodePath mapa_joyas_node_path;
    godot::NodePath visor_pistas_path;
    godot::NodePath puzzle_foto_path;
    godot::NodePath puzzle_carta_path;
    godot::NodePath feedback_label_path;
    godot::NodePath game_bridge_path;
    godot::NodePath siguiente_habitacion_button_path;
    godot::String ruta_siguiente_escena;

    float radio_recoger_objeto;
    float radio_activar_pista;

    godot::String ruta_imagen_foco;
    godot::String ruta_imagen_oportunidad;
    godot::String ruta_imagen_sobre;
    godot::String ruta_imagen_foto;
    godot::String ruta_imagen_pergamino;
    godot::String ruta_imagen_carta;
    godot::String ruta_imagen_envoltorio;
    godot::String ruta_imagen_frase;
    godot::String ruta_imagen_herencia;
    godot::String ruta_imagen_nota;
    godot::String ruta_imagen_mapa_joyas;

    bool estaba_en_sobre;
    bool estaba_en_pergamino;
    bool estaba_en_envoltorio;
    bool estaba_en_nota;
    bool estaba_en_mapa_joyas;
    godot::String modo_palabras_activo; // "carta", "frase" o "nota"
    godot::String modo_puzzle_activo;   // "foto" (Damian), "herencia" (Alice) o "mapa_joyas" (Kael)

    godot::PanelContainer* banner_aviso;
    godot::Label* label_banner_aviso;
    double tiempo_banner_aviso;
    EstilizadorBotonSiguiente estilizador_boton_siguiente;
    godot::BaseButton* boton_siguiente_cache;

    static EstadoHabitacion2& estado_compartido();

    godot::Node2D* resolver_jugador() const;
    VisorPistasController* resolver_visor() const;
    MinijuegoPuzzleFotoController* resolver_puzzle_foto() const;
    MinijuegoCartaPalabrasController* resolver_puzzle_carta() const;
    GameBridge* resolver_bridge() const;

    godot::String obtener_culpable_actual() const;
    bool es_culpable_damian() const;
    bool es_culpable_alice() const;
    bool es_culpable_kael() const;
    bool obtener_centro_nodo(const godot::NodePath& ruta, godot::Vector2& out_centro) const;
    bool esta_jugador_en_rango(const godot::NodePath& ruta_objetivo, float radio_maximo) const;
    void mostrar_mensaje_feedback(const godot::String& mensaje) const;
    void mostrar_banner_temporal(const godot::String& texto);
    void actualizar_visibilidad_objetos() const;
    bool esta_biblioteca_completa() const;
    godot::BaseButton* resolver_boton_siguiente() const;
    void actualizar_visibilidad_siguiente_habitacion();

protected:
    static void _bind_methods();

public:
    Habitacion2Controller();
    ~Habitacion2Controller() override = default;

    void _ready() override;
    void _process(double delta) override;

    void _on_visor_imagen_pulsada(const godot::String& contexto, bool doble_clic);
    void _on_puzzle_foto_completado(int movimientos);
    void _on_carta_completada(const godot::String& frase);
    void _on_siguiente_habitacion_pressed();

    // Getters / Setters exportados al Inspector de Godot
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_foco_node_path(const godot::NodePath& path);
    godot::NodePath get_foco_node_path() const;

    void set_oportunidad_node_path(const godot::NodePath& path);
    godot::NodePath get_oportunidad_node_path() const;

    void set_sobre_node_path(const godot::NodePath& path);
    godot::NodePath get_sobre_node_path() const;

    void set_pergamino_node_path(const godot::NodePath& path);
    godot::NodePath get_pergamino_node_path() const;

    void set_envoltorio_node_path(const godot::NodePath& path);
    godot::NodePath get_envoltorio_node_path() const;

    void set_nota_node_path(const godot::NodePath& path);
    godot::NodePath get_nota_node_path() const;

    void set_mapa_joyas_node_path(const godot::NodePath& path);
    godot::NodePath get_mapa_joyas_node_path() const;

    void set_siguiente_habitacion_button_path(const godot::NodePath& path);
    godot::NodePath get_siguiente_habitacion_button_path() const;

    void set_ruta_siguiente_escena(const godot::String& ruta);
    godot::String get_ruta_siguiente_escena() const;

    void set_visor_pistas_path(const godot::NodePath& path);
    godot::NodePath get_visor_pistas_path() const;

    void set_puzzle_foto_path(const godot::NodePath& path);
    godot::NodePath get_puzzle_foto_path() const;

    void set_puzzle_carta_path(const godot::NodePath& path);
    godot::NodePath get_puzzle_carta_path() const;

    void set_feedback_label_path(const godot::NodePath& path);
    godot::NodePath get_feedback_label_path() const;

    void set_game_bridge_path(const godot::NodePath& path);
    godot::NodePath get_game_bridge_path() const;

    void set_radio_recoger_objeto(float r);
    float get_radio_recoger_objeto() const;

    void set_radio_activar_pista(float r);
    float get_radio_activar_pista() const;
};

#endif // HABITACION2_CONTROLLER_HPP
