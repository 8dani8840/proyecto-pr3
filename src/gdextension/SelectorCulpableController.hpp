#ifndef SELECTOR_CULPABLE_CONTROLLER_HPP
#define SELECTOR_CULPABLE_CONTROLLER_HPP

// ============================================================================
// SelectorCulpableController.hpp
// Modulo temporal y desacoplado (C++17 + GDExtension, Godot 4.7) para elegir
// manualmente el culpable al inicio del juego (Kael, Alice, Damian o
// Automatico) durante la etapa de pruebas de pistas.
//
// Como desactivarlo al terminar las pruebas (2 opciones ultra-simples):
//   1) Cambiar ConfigCulpable::PERMITIR_SELECCION_MANUAL_CULPABLE a `false`
//      en include/game/ConfigCulpable.hpp (un solo cambio global), O
//   2) Desmarcar `permitir_seleccion_manual` en el Inspector de MainScene.tscn
//      (o eliminar el nodo SelectorCulpable de MainScene.tscn).
//
// Cuando esta desactivado, se oculta automaticamente y asigna/rota el culpable
// en secreto mediante Designar::DynQueue sin mostrarlo al jugador.
//
// Estructura DeSiGNAR utilizada:
//   - Designar::DynArray<OpcionCulpable>: catalogo indexado de opciones del
//     selector (cero std::vector ni arreglos crudos).
// ============================================================================

#include <array.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>
#include <string>

class GameBridge;

// Registro de una opcion del selector almacenado en Designar::DynArray
struct OpcionCulpable {
    std::string id;       // "auto", "kael", "alice", "damian"
    std::string etiqueta; // Texto visible en el desplegable

    OpcionCulpable();
    OpcionCulpable(const std::string& idOpcion, const std::string& textoVisible);
};

class SelectorCulpableController : public godot::VBoxContainer {
    GDCLASS(SelectorCulpableController, godot::VBoxContainer)

private:
    godot::NodePath game_bridge_path;
    bool permitir_seleccion_manual;

    // Opciones del selector almacenadas en DynArray de DeSiGNAR
    Designar::DynArray<OpcionCulpable> opciones;

    // Nodos UI construidos internamente
    godot::Label* label_titulo;
    godot::OptionButton* desplegable_culpable;
    godot::Label* label_estado;

    static bool& asignacion_automatica_hecha();
    GameBridge* resolver_bridge() const;
    void poblar_opciones_designar();
    void construir_ui_si_es_necesario();
    void sincronizar_seleccion_actual();

protected:
    static void _bind_methods();

public:
    SelectorCulpableController();
    ~SelectorCulpableController() override = default;

    void _ready() override;
    void _on_opcion_seleccionada(int indice);

    // Propiedades exportadas al Inspector de Godot
    void set_game_bridge_path(const godot::NodePath& path);
    godot::NodePath get_game_bridge_path() const;

    void set_permitir_seleccion_manual(bool habilitado);
    bool get_permitir_seleccion_manual() const;
};

#endif // SELECTOR_CULPABLE_CONTROLLER_HPP
