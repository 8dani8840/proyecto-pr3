#ifndef MOUNSTRUO_PERSECUTOR_CONTROLLER_HPP
#define MOUNSTRUO_PERSECUTOR_CONTROLLER_HPP

// ============================================================================
// MounstruoPersecutorController.hpp
// Controlador GDExtension (C++17, Godot 4.7) para `mounstruo` en habitacion3.
//
// Caracteristicas:
//   - IA de persecucion por pasillos respaldada por MapaPasillosHab3
//     (BFS sobre rejilla con Designar::DynQueue + muros en Designar::DynArray).
//   - Velocidad moderada ("no tan rapido") para mantener tension justa.
//   - Pausa automatica durante el minijuego de `instantanea` (Alice) y
//     reanudacion automatica al terminar o cerrar el puzzle.
//   - Desvanecimiento suave al recibir el impacto de una estrella `oportunidad`
//     y reaparicion en su punto de inicio original.
// ============================================================================

#include "structures/MapaPasillosHab3.hpp"
#include <godot_cpp/classes/character_body2d.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/sprite2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

class MounstruoPersecutorController : public godot::CharacterBody2D {
    GDCLASS(MounstruoPersecutorController, godot::CharacterBody2D)

private:
    godot::NodePath player_path;
    godot::String ruta_textura_mounstruo;
    float velocidad_persecucion;
    float altura_objetivo_sprite;

    // Estado interno de la IA y animaciones
    bool activo;
    bool pausado;
    bool desvaneciendo;
    double tiempo_desvanecimiento;
    double duracion_desvanecimiento;
    double tiempo_recalculo_bfs;

    godot::Vector2 posicion_inicio;
    godot::Vector2 objetivo_actual_bfs;
    godot::Vector2 posicion_anterior_fisica;
    double tiempo_sin_avance;

    godot::Sprite2D* sprite_mounstruo;
    MapaPasillosHab3 mapa_pasillos;

    godot::Node2D* resolver_jugador() const;
    void asegurar_visual_mounstruo();
    void actualizar_colision_fisica(bool habilitada);

protected:
    static void _bind_methods();

public:
    MounstruoPersecutorController();
    ~MounstruoPersecutorController() override = default;

    void _ready() override;
    void _physics_process(double delta) override;

    // Control de ciclo de vida invocado por Habitacion3Controller
    void activar_en_posicion(const godot::Vector2& pos_inicial);
    void pausar_persecucion(bool estado_pausa);
    void iniciar_desvanecimiento_y_reaparicion();
    void reiniciar_oculto();

    bool esta_activo() const;
    bool esta_pausado() const;
    bool esta_desvaneciendo() const;
    godot::Vector2 obtener_posicion_inicio() const;

    // Propiedades exportadas al Inspector de Godot 4.7
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_ruta_textura_mounstruo(const godot::String& ruta);
    godot::String get_ruta_textura_mounstruo() const;

    void set_velocidad_persecucion(float vel);
    float get_velocidad_persecucion() const;

    void set_altura_objetivo_sprite(float altura);
    float get_altura_objetivo_sprite() const;
};

#endif // MOUNSTRUO_PERSECUTOR_CONTROLLER_HPP
