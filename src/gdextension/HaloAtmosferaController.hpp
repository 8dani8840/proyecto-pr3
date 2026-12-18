#ifndef HALO_ATMOSFERA_CONTROLLER_HPP
#define HALO_ATMOSFERA_CONTROLLER_HPP

// ============================================================================
// HaloAtmosferaController.hpp
// Efecto visual nativo en C++17 (GDExtension, Godot 4.7) que proyecta un
// oscurecimiento suave en los bordes / lejania y un halo luminoso centrado
// dinamicamente sobre la posicion del jugador en pantalla.
//
// Construye su ShaderMaterial directamente en C++ (sin archivos externos ni
// GDScript) y deja pasar todos los clics del mouse (MOUSE_FILTER_IGNORE).
// ============================================================================

#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>

class HaloAtmosferaController : public godot::ColorRect {
    GDCLASS(HaloAtmosferaController, godot::ColorRect)

private:
    godot::NodePath player_path;
    godot::NodePath monster_path;
    float radio_interior;
    float radio_exterior;
    float intensidad_oscuridad;

    // Estado de linterna LED (tono rosa / morado claro alrededor del detective)
    bool linterna_led_activa;
    bool halo_jugador_apagado;
    float aclarado_ambiental_linterna; // Reduccion minima de oscuridad ambiental (0.01 = 1%)
    godot::Color color_linterna_led;

    // Ventana de visibilidad limpia para distinguir a `mounstruo` en habitacion3
    // sin tinte rojo intenso que tape su textura real
    bool halo_mounstruo_activo;
    float radio_mounstruo;
    float intensidad_glow_mounstruo;
    godot::Color color_halo_mounstruo;

    godot::Ref<godot::ShaderMaterial> material_halo;

    godot::Node2D* resolver_jugador() const;
    godot::Node2D* resolver_mounstruo() const;
    void inicializar_shader_halo();
    void sincronizar_parametros_shader();

protected:
    static void _bind_methods();

public:
    HaloAtmosferaController();
    ~HaloAtmosferaController() override = default;

    void _ready() override;
    void _process(double delta) override;

    // Metodos publicos para habitacion3 (linterna LED, parpadeo a oscuras y aro del monstruo)
    void activar_linterna_led(bool activa);
    bool esta_linterna_led_activa() const;
    void establecer_halo_jugador_apagado(bool apagado);
    bool esta_halo_jugador_apagado() const;
    void activar_halo_mounstruo(bool activo);
    bool esta_halo_mounstruo_activo() const;

    // Getters / Setters exportados al Inspector de Godot
    void set_player_path(const godot::NodePath& path);
    godot::NodePath get_player_path() const;

    void set_monster_path(const godot::NodePath& path);
    godot::NodePath get_monster_path() const;

    void set_radio_interior(float r);
    float get_radio_interior() const;

    void set_radio_exterior(float r);
    float get_radio_exterior() const;

    void set_intensidad_oscuridad(float val);
    float get_intensidad_oscuridad() const;

    void set_aclarado_ambiental_linterna(float val);
    float get_aclarado_ambiental_linterna() const;

    void set_color_linterna_led(const godot::Color& color);
    godot::Color get_color_linterna_led() const;

    void set_radio_mounstruo(float r);
    float get_radio_mounstruo() const;

    void set_intensidad_glow_mounstruo(float val);
    float get_intensidad_glow_mounstruo() const;

    void set_color_halo_mounstruo(const godot::Color& color);
    godot::Color get_color_halo_mounstruo() const;
};

#endif // HALO_ATMOSFERA_CONTROLLER_HPP
