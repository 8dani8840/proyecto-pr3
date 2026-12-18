#ifndef MINIJUEGO_RETRATO_CONTROLLER_HPP
#define MINIJUEGO_RETRATO_CONTROLLER_HPP

// ============================================================================
// MinijuegoRetratoController.hpp
// Controlador GDExtension (C++17, Godot 4.7) del minijuego de restauracion
// del retrato oculto (`res://assets/retrato.png`) en habitacion4 (exclusivo
// cuando Alice es la culpable).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - RestauradorRetrato (Designar::DynArray + SeparateChainingHashTable +
//     AVLTree + DynStack):
//       Administra los 3 controles independientes (Enfoque, Color, Sintonia),
//       sus rangos objetivos distintos con tolerancia comoda (+-9%) y el
//       progreso parcial/final.
//   - Designar::DynArray<godot::HSlider*>, Designar::DynArray<godot::Label*>,
//     Designar::DynArray<godot::PanelContainer*>:
//       Colecciones UI de controles deslizantes e indicadores visuales.
//
// Conexion con Godot 4.7:
//   - Aplica un ShaderMaterial en tiempo real sobre TextureRect que separa
//     de forma independiente pixelado/desenfoque, tinte/desfase RGB y ruido.
//   - Sintetiza en memoria un clic sonoro sutil (AudioStreamWAV) al encajar
//     cada control en su rango objetivo.
//   - Al encajar todos los controles simultaneamente, muestra `retrato.png`
//     original sin defectos y emite la senal `retrato_restaurado`.
// ============================================================================

#include "structures/RestauradorRetrato.hpp"
#include <array.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/h_slider.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class MinijuegoRetratoController : public godot::Control {
    GDCLASS(MinijuegoRetratoController, godot::Control)

private:
    godot::String ruta_imagen_retrato;
    RestauradorRetrato restaurador;

    bool activo;
    bool actualizando_ui;
    bool cierre_pendiente;
    double tiempo_shader;
    double temporizador_cierre;

    // Nodos principales del modal de restauracion
    godot::ColorRect* fondo_oscuro;
    godot::PanelContainer* panel_principal;
    godot::PanelContainer* marco_retrato;
    godot::TextureRect* rect_retrato;
    godot::Label* label_titulo;
    godot::Label* label_progreso;
    godot::Label* label_estado;
    godot::Button* boton_continuar;
    godot::Button* boton_salir;

    // Shader de restauracion y audio procedural de clic de encaje
    godot::Ref<godot::ShaderMaterial> material_restauracion;
    godot::Ref<godot::Texture2D> textura_retrato_original;
    godot::AudioStreamPlayer* reproductor_fx;
    godot::Ref<godot::AudioStreamWAV> sonido_clic_encaje;
    godot::Ref<godot::AudioStreamWAV> sonido_restaurado;

    // Colecciones UI 100% DeSiGNAR (cero std::vector)
    Designar::DynArray<godot::HSlider*> sliders_controles;
    Designar::DynArray<godot::Label*> labels_valor_controles;
    Designar::DynArray<godot::PanelContainer*> puntos_indicadores;
    Designar::DynArray<godot::PanelContainer*> tarjetas_controles;

    godot::Ref<godot::Texture2D> cargar_textura_retrato() const;
    godot::Ref<godot::AudioStreamWAV> sintetizar_tono(float freq_hz, float freq_armonica_hz, float duracion_seg, float amplitud) const;
    void construir_ui_si_es_necesario();
    void crear_shader_restauracion();
    void actualizar_uniformes_shader();
    void refrescar_indicadores_ui();
    void reproducir_sonido_encaje(bool completo);
    void finalizar_y_emitir_restaurado();

protected:
    static void _bind_methods();

public:
    MinijuegoRetratoController();
    ~MinijuegoRetratoController() override = default;

    void _ready() override;
    void _process(double delta) override;
    void _unhandled_input(const godot::Ref<godot::InputEvent>& event) override;

    // Inicia o cierra el minijuego de restauracion del retrato
    void iniciar_restauracion();
    void cerrar_restauracion(bool cancelado);
    bool esta_activo() const;

    // Callbacks de controles deslizantes y botones
    void _on_slider_changed(double nuevo_valor, int indice_control);
    void _on_continuar_pressed();
    void _on_salir_pressed();

    void set_ruta_imagen_retrato(const godot::String& ruta);
    godot::String get_ruta_imagen_retrato() const;
};

#endif // MINIJUEGO_RETRATO_CONTROLLER_HPP
