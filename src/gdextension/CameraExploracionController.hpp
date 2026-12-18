#ifndef CAMERA_EXPLORACION_CONTROLLER_HPP
#define CAMERA_EXPLORACION_CONTROLLER_HPP

// ============================================================================
// CameraExploracionController.hpp
// Camara 2D nativa en C++17 (GDExtension, Godot 4.7) que:
//   1) Sigue suavemente al jugador dentro de los limites de la habitacion.
//   2) Almacena los puntos de interes (pistas, cofre, poder oculto) en un
//      Designar::DynArray<godot::NodePath> (cero std::vector).
//   3) Aplica un zoom suave (lerp) al acercarse a cualquier punto de interes
//      para que caminar y explorar cada rincon valga la pena visualmente.
// ============================================================================

#include <array.hpp>
#include <godot_cpp/classes/camera2d.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/typed_array.hpp>

class CameraExploracionController : public godot::Camera2D {
    GDCLASS(CameraExploracionController, godot::Camera2D)

private:
    godot::NodePath player_path;
    float zoom_normal;
    float zoom_interes;
    float velocidad_zoom;
    float radio_zoom_poi;
    int limite_ancho;
    int limite_alto;

    // Lista de puntos de interes almacenada en DynArray de DeSiGNAR
    Designar::DynArray<godot::NodePath> puntos_interes;

    godot::Node2D* resolver_jugador() const;
    bool obtener_centro_nodo(const godot::NodePath& ruta, godot::Vector2& out_centro) const;

protected:
    static void _bind_methods();

public:
    CameraExploracionController();
    ~CameraExploracionController() override = default;

    void _ready() override;
    void _process(double delta) override;

    // Agrega un punto de interes al DynArray de DeSiGNAR
    void agregar_punto_interes(const godot::NodePath& path);
    void limpiar_puntos_interes();

    // Actualiza en caliente los limites de la camara segun el tamaño real encuadrado
    void actualizar_limites_habitacion(int ancho, int alto);

    // Getters / Setters expuestos al Inspector de Godot
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_poi_paths(const godot::TypedArray<godot::NodePath>& paths);
    godot::TypedArray<godot::NodePath> get_poi_paths() const;

    void set_zoom_normal(float z);
    float get_zoom_normal() const;

    void set_zoom_interes(float z);
    float get_zoom_interes() const;

    void set_velocidad_zoom(float v);
    float get_velocidad_zoom() const;

    void set_radio_zoom_poi(float r);
    float get_radio_zoom_poi() const;

    void set_limite_ancho(int w);
    int get_limite_ancho() const;

    void set_limite_alto(int h);
    int get_limite_alto() const;
};

#endif // CAMERA_EXPLORACION_CONTROLLER_HPP
