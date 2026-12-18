#ifndef VISOR_PISTAS_CONTROLLER_HPP
#define VISOR_PISTAS_CONTROLLER_HPP

// ============================================================================
// VisorPistasController.hpp
// Controlador GDExtension (C++17, Godot 4.7) para:
//   1) Gestionar las pistas recolectadas dentro de un Arbol AVL de DeSiGNAR
//      (GestorPistasVisuales -> Designar::AVLTree<PistaVisual>).
//   2) Mostrar UNICAMENTE el nombre de cada pista en el panel/arbol de pistas.
//   3) Abrir la imagen correspondiente en grande (modal/overlay) al pulsar
//      sobre el nombre de la pista o al mostrar hallazgos ("Pista encontrada").
//   4) Cerrar la vista grande al hacer clic en cualquier otro lado fuera de
//      la imagen (o presionar Escape), permitiendo que el juego continue.
// ============================================================================

#include "structures/GestorPistasVisuales.hpp"
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/panel_container.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/classes/tree.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class VisorPistasController : public godot::Control {
    GDCLASS(VisorPistasController, godot::Control)

private:
    // Rutas exportables al Inspector de Godot para conectar con el panel de pistas
    godot::NodePath clue_tree_path;
    godot::String id_contexto_modal;
    uint64_t ultimo_clic_tarjeta_msec;

    // Nodos internos del modal/overlay (creados automaticamente si no existen en escena)
    godot::ColorRect* overlay_fondo;
    godot::PanelContainer* contenedor_imagen;
    godot::Label* label_encabezado;
    godot::TextureRect* rect_imagen_grande;
    godot::Label* label_descripcion;
    godot::Button* boton_accion_modal;
    godot::Label* label_ayuda_cierre;

    // Instancia compartida del GestorPistasVisuales (Designar::AVLTree) para
    // conservar las pistas recolectadas entre cambios de escena.
    static GestorPistasVisuales& gestor_compartido();

    // Construye dinamicamente el overlay modal si no fue armado manualmente en la escena
    void construir_modal_si_es_necesario();

protected:
    static void _bind_methods();

public:
    VisorPistasController();
    ~VisorPistasController() override = default;

    void _ready() override;
    void _unhandled_input(const godot::Ref<godot::InputEvent>& event) override;

    // Inserta una pista en el AVLTree de DeSiGNAR (sin duplicados) y refresca el panel
    bool agregar_pista_visual(const godot::String& nombre,
                              const godot::String& ruta_imagen,
                              const godot::String& texto_corto);

    // Consulta en O(log n) si una pista ya esta guardada en el AVLTree
    bool tiene_pista_visual(const godot::String& nombre) const;

    // Reconstruye el Tree de Godot mostrando SOLO el nombre de cada pista (in-order AVL)
    void refrescar_lista_pistas();

    // Abre el visor modal grande con la imagen, encabezado ("Pista encontrada" o nombre) y texto
    void mostrar_modal_imagen(const godot::String& ruta_imagen,
                              const godot::String& encabezado,
                              const godot::String& texto_corto);

    // Variante que asigna un identificador de contexto (ej. "cofre_hab1") para detectar
    // clic o doble clic directo sobre la imagen grande
    void mostrar_modal_imagen_con_contexto(const godot::String& ruta_imagen,
                                           const godot::String& encabezado,
                                           const godot::String& texto_corto,
                                           const godot::String& contexto);

    // Variante que ademas muestra un boton de accion destacado sobre la tarjeta grande
    // (ej. "usar llave" sobre la imagen ampliada de `llave.png`)
    void mostrar_modal_imagen_con_accion(const godot::String& ruta_imagen,
                                         const godot::String& encabezado,
                                         const godot::String& texto_corto,
                                         const godot::String& contexto,
                                         const godot::String& texto_boton_accion);

    // Oculta la vista modal grande para continuar el juego sin interrupciones
    void ocultar_modal();

    // Indica si el modal de imagen grande esta actualmente visible
    bool esta_modal_abierto() const;

    // Elimina del AVLTree unicamente las pistas cuyos nombres esten en `nombres`
    // (usado por ejemplo en habitacion3 al ser atrapada sin tocar otras habitaciones).
    int eliminar_pistas_visuales_por_lista(const Designar::DynArray<std::string>& nombres);

    // Reinicia el AVLTree de pistas visuales
    void limpiar_pistas_visuales();

    // Sincronizacion con SaveManager / GameBridge usando Designar::DynArray<PistaVisual>
    static Designar::DynArray<PistaVisual> exportar_pistas_visuales_avl();
    static void importar_pistas_visuales_avl(const Designar::DynArray<PistaVisual>& pistas);
    static void fusionar_pistas_visuales_avl(const Designar::DynArray<PistaVisual>& pistas);
    static void limpiar_gestor_compartido();

    // Callbacks de Godot
    void _on_clue_tree_item_selected();
    void _on_overlay_gui_input(const godot::Ref<godot::InputEvent>& event);
    void _on_tarjeta_gui_input(const godot::Ref<godot::InputEvent>& event);
    void _on_boton_accion_modal_pressed();

    // Propiedades exportadas al Inspector
    void set_clue_tree_path(const godot::NodePath& path);
    godot::NodePath get_clue_tree_path() const;
};

#endif // VISOR_PISTAS_CONTROLLER_HPP
