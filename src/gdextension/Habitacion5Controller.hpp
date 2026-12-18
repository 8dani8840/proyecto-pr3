#ifndef HABITACION5_CONTROLLER_HPP
#define HABITACION5_CONTROLLER_HPP

// ============================================================================
// Habitacion5Controller.hpp
// Controlador GDExtension (C++17, Godot 4.7) para la sala de cierre final
// (`habitacion5` - res://assets/habitacion5.jpeg).
//
// Responsabilidades:
//   1) Conectar los tres sillones interactivos sobre la imagen de habitacion5
//      (izquierda = Kael, centro = Alice, derecha = Damian) para mostrar la
//      ficha del sospechoso al hacer clic sobre cada uno.
//   2) Mantener visible y legible el panel lateral de pistas recolectadas
//      (Designar::AVLTree via VisorPistasController) para abrir cada imagen
//      en grande al pulsar su nombre y cerrarla al hacer clic fuera.
//   3) Mostrar abajo el boton oscuro/tetrico `Acusar al culpable` que despliega
//      los botones de eleccion `Kael`, `Alice` y `Damian` con el mismo estilo.
//   4) Evaluar la acusacion con EstadoHabitacion5 (Designar::AVLTree + DynArray
//      + DynStack) y proyectar la vista final correspondiente (`gameover.png`,
//      `damian.png`, `alice.png` o `kael.png`) con frase, mini historia y el
//      boton `Menu principal` en la esquina.
//   5) Borrar todo el progreso UNICAMENTE cuando el jugador ya paso por
//      `gameover` o acerto al culpable real y regresa al menu principal.
// ============================================================================

#include "structures/EstadoHabitacion5.hpp"
#include <array.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class GameBridge;
class VisorPistasController;

class Habitacion5Controller : public godot::Node {
    GDCLASS(Habitacion5Controller, godot::Node)

private:
    godot::NodePath game_bridge_path;
    godot::NodePath visor_pistas_path;
    godot::NodePath hud_layer_path;

    // Botones de sillones sobre habitacion5 (izquierda = Kael, centro = Alice, derecha = Damian)
    godot::NodePath sillon_kael_button_path;
    godot::NodePath sillon_alice_button_path;
    godot::NodePath sillon_damian_button_path;

    // Panel de informacion del sospechoso seleccionado en su sillon
    godot::NodePath info_sospechoso_panel_path;
    godot::NodePath info_sospechoso_nombre_label_path;
    godot::NodePath info_sospechoso_detalle_label_path;
    godot::NodePath info_sospechoso_cerrar_button_path;

    // Boton "Acusar al culpable" y panel de seleccion (Kael, Alice, Damian)
    godot::NodePath acusar_button_path;
    godot::NodePath panel_eleccion_path;
    godot::NodePath elegir_kael_button_path;
    godot::NodePath elegir_alice_button_path;
    godot::NodePath elegir_damian_button_path;

    godot::String ruta_menu_principal;

    // Modelo de dominio 100% DeSiGNAR (AVLTree + DynArray + DynStack)
    EstadoHabitacion5 estado_hab5;

    // Coleccion DeSiGNAR de botones oscuros estilizados dinamicamente (cero std::vector)
    Designar::DynArray<godot::Button*> botones_estilo_tetrico;

    // Pantalla final construida en C++ (gameover, damian, alice o kael)
    godot::ColorRect* overlay_final;
    godot::TextureRect* imagen_final;
    godot::Label* label_titulo_final;
    godot::Label* label_frase_final;
    godot::Label* label_historia_final;
    godot::Button* boton_menu_final;

    // Nota fija visible en habitacion5 para cualquier culpable sobre como ver a cada sospechoso
    godot::PanelContainer* panel_nota_sospechosos;
    godot::Label* label_nota_sospechosos;

    GameBridge* resolver_bridge() const;
    VisorPistasController* resolver_visor() const;
    godot::String obtener_culpable_real() const;

    godot::Ref<godot::Texture2D> cargar_textura_segura(const godot::String& ruta_res) const;
    godot::Ref<godot::StyleBoxFlat> crear_estilo_boton_tetrico(bool es_hover, bool es_pressed) const;
    void aplicar_estilo_tetrico_a_boton(godot::Button* btn, int tam_fuente);
    void aplicar_estilo_sillon_transparente(godot::Button* btn);
    void asegurar_nota_sospechosos();
    void construir_overlay_final_si_es_necesario();
    void mostrar_pantalla_final(const FinalCasoHab5& final_caso);

protected:
    static void _bind_methods();

public:
    Habitacion5Controller();
    ~Habitacion5Controller() override = default;

    void _ready() override;

    // Callbacks conectados a Godot 4.7
    void _on_sillon_pressed(const godot::String& sospechoso_id);
    void _on_cerrar_info_sospechoso_pressed();
    void _on_acusar_toggle_pressed();
    void _on_acusar_sospechoso_pressed(const godot::String& sospechoso_id);
    void _on_menu_principal_final_pressed();

    // Propiedades exportadas al Inspector
    void set_game_bridge_path(const godot::NodePath& p);
    godot::NodePath get_game_bridge_path() const;

    void set_visor_pistas_path(const godot::NodePath& p);
    godot::NodePath get_visor_pistas_path() const;

    void set_hud_layer_path(const godot::NodePath& p);
    godot::NodePath get_hud_layer_path() const;

    void set_sillon_kael_button_path(const godot::NodePath& p);
    godot::NodePath get_sillon_kael_button_path() const;

    void set_sillon_alice_button_path(const godot::NodePath& p);
    godot::NodePath get_sillon_alice_button_path() const;

    void set_sillon_damian_button_path(const godot::NodePath& p);
    godot::NodePath get_sillon_damian_button_path() const;

    void set_info_sospechoso_panel_path(const godot::NodePath& p);
    godot::NodePath get_info_sospechoso_panel_path() const;

    void set_info_sospechoso_nombre_label_path(const godot::NodePath& p);
    godot::NodePath get_info_sospechoso_nombre_label_path() const;

    void set_info_sospechoso_detalle_label_path(const godot::NodePath& p);
    godot::NodePath get_info_sospechoso_detalle_label_path() const;

    void set_info_sospechoso_cerrar_button_path(const godot::NodePath& p);
    godot::NodePath get_info_sospechoso_cerrar_button_path() const;

    void set_acusar_button_path(const godot::NodePath& p);
    godot::NodePath get_acusar_button_path() const;

    void set_panel_eleccion_path(const godot::NodePath& p);
    godot::NodePath get_panel_eleccion_path() const;

    void set_elegir_kael_button_path(const godot::NodePath& p);
    godot::NodePath get_elegir_kael_button_path() const;

    void set_elegir_alice_button_path(const godot::NodePath& p);
    godot::NodePath get_elegir_alice_button_path() const;

    void set_elegir_damian_button_path(const godot::NodePath& p);
    godot::NodePath get_elegir_damian_button_path() const;

    void set_ruta_menu_principal(const godot::String& ruta);
    godot::String get_ruta_menu_principal() const;
};

#endif // HABITACION5_CONTROLLER_HPP
