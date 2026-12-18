#include "VisorPistasController.hpp"
#include "GameBridge.hpp"

#include <godot_cpp/classes/center_container.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/input_event_mouse_button.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/tree_item.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/global_constants.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

namespace {
inline String std_to_godot(const std::string& texto) {
    return String::utf8(texto.c_str());
}

inline std::string godot_to_std(const String& texto) {
    CharString utf8 = texto.utf8();
    return std::string(utf8.get_data() ? utf8.get_data() : "");
}
} // namespace

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
VisorPistasController::VisorPistasController() {
    this->clue_tree_path = NodePath();
    this->id_contexto_modal = String("");
    this->ultimo_clic_tarjeta_msec = 0;
    this->overlay_fondo = nullptr;
    this->contenedor_imagen = nullptr;
    this->label_encabezado = nullptr;
    this->rect_imagen_grande = nullptr;
    this->label_descripcion = nullptr;
    this->boton_accion_modal = nullptr;
    this->label_ayuda_cierre = nullptr;
}

GestorPistasVisuales& VisorPistasController::gestor_compartido() {
    // Instancia unica del AVLTree de pistas visuales mientras corre el juego
    static GestorPistasVisuales instancia;
    return instancia;
}

void VisorPistasController::_bind_methods() {
    // Propiedad NodePath para vincular el Tree del panel de pistas en el Inspector
    ClassDB::bind_method(D_METHOD("set_clue_tree_path", "path"), &VisorPistasController::set_clue_tree_path);
    ClassDB::bind_method(D_METHOD("get_clue_tree_path"), &VisorPistasController::get_clue_tree_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "clue_tree_path"),
                 "set_clue_tree_path", "get_clue_tree_path");

    // Metodos publicos expuestos a Godot
    ClassDB::bind_method(D_METHOD("agregar_pista_visual", "nombre", "ruta_imagen", "texto_corto"),
                         &VisorPistasController::agregar_pista_visual);
    ClassDB::bind_method(D_METHOD("tiene_pista_visual", "nombre"),
                         &VisorPistasController::tiene_pista_visual);
    ClassDB::bind_method(D_METHOD("refrescar_lista_pistas"),
                         &VisorPistasController::refrescar_lista_pistas);
    ClassDB::bind_method(D_METHOD("mostrar_modal_imagen", "ruta_imagen", "encabezado", "texto_corto"),
                         &VisorPistasController::mostrar_modal_imagen);
    ClassDB::bind_method(D_METHOD("mostrar_modal_imagen_con_contexto", "ruta_imagen", "encabezado", "texto_corto", "contexto"),
                         &VisorPistasController::mostrar_modal_imagen_con_contexto);
    ClassDB::bind_method(D_METHOD("mostrar_modal_imagen_con_accion", "ruta_imagen", "encabezado", "texto_corto", "contexto", "texto_boton_accion"),
                         &VisorPistasController::mostrar_modal_imagen_con_accion);
    ClassDB::bind_method(D_METHOD("ocultar_modal"), &VisorPistasController::ocultar_modal);
    ClassDB::bind_method(D_METHOD("esta_modal_abierto"), &VisorPistasController::esta_modal_abierto);
    ClassDB::bind_method(D_METHOD("limpiar_pistas_visuales"), &VisorPistasController::limpiar_pistas_visuales);

    // Callbacks internos
    ClassDB::bind_method(D_METHOD("_on_clue_tree_item_selected"),
                         &VisorPistasController::_on_clue_tree_item_selected);
    ClassDB::bind_method(D_METHOD("_on_overlay_gui_input", "event"),
                         &VisorPistasController::_on_overlay_gui_input);
    ClassDB::bind_method(D_METHOD("_on_tarjeta_gui_input", "event"),
                         &VisorPistasController::_on_tarjeta_gui_input);
    ClassDB::bind_method(D_METHOD("_on_boton_accion_modal_pressed"),
                         &VisorPistasController::_on_boton_accion_modal_pressed);

    // Senales reactivas
    ADD_SIGNAL(MethodInfo("pista_visual_agregada", PropertyInfo(Variant::STRING, "nombre")));
    ADD_SIGNAL(MethodInfo("modal_cerrado"));
    ADD_SIGNAL(MethodInfo("modal_imagen_pulsada",
                          PropertyInfo(Variant::STRING, "contexto"),
                          PropertyInfo(Variant::BOOL, "doble_clic")));
    ADD_SIGNAL(MethodInfo("modal_accion_pulsada",
                          PropertyInfo(Variant::STRING, "contexto")));
}

void VisorPistasController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Este Control ocupa toda la pantalla pero deja pasar clics cuando el modal esta oculto
    set_anchors_preset(Control::PRESET_FULL_RECT);
    set_mouse_filter(Control::MOUSE_FILTER_IGNORE);

    construir_modal_si_es_necesario();

    // Conectamos el Tree del panel de pistas para abrir la imagen al hacer clic en un nombre
    if (!this->clue_tree_path.is_empty()) {
        Tree* tree = Object::cast_to<Tree>(get_node_or_null(this->clue_tree_path));
        if (tree != nullptr) {
            tree->set_hide_root(true);
            tree->connect("item_selected", Callable(this, "_on_clue_tree_item_selected"));
        }
    }

    refrescar_lista_pistas();
}

void VisorPistasController::_unhandled_input(const Ref<InputEvent>& event) {
    if (!esta_modal_abierto() || event.is_null()) {
        return;
    }

    // Tambien permitimos cerrar la vista grande con la tecla ESC
    Ref<InputEventKey> key_event = event;
    if (key_event.is_valid() && key_event->is_pressed() && key_event->get_keycode() == KEY_ESCAPE) {
        ocultar_modal();
    }
}

void VisorPistasController::construir_modal_si_es_necesario() {
    if (this->overlay_fondo != nullptr) {
        return;
    }

    // 1. Fondo semitransparente a pantalla completa que intercepta clics fuera de la imagen
    this->overlay_fondo = memnew(ColorRect);
    this->overlay_fondo->set_name("OverlayFondoPista");
    this->overlay_fondo->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->overlay_fondo->set_color(Color(0.02f, 0.02f, 0.04f, 0.80f));
    this->overlay_fondo->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    this->overlay_fondo->set_visible(false);
    this->overlay_fondo->connect("gui_input", Callable(this, "_on_overlay_gui_input"));
    add_child(this->overlay_fondo);

    // 2. CenterContainer para centrar la tarjeta modal en cualquier resolucion
    CenterContainer* centro = memnew(CenterContainer);
    centro->set_anchors_preset(Control::PRESET_FULL_RECT);
    centro->set_mouse_filter(Control::MOUSE_FILTER_PASS);
    this->overlay_fondo->add_child(centro);

    // 3. Tarjeta central con borde dorado/gotico (detecta clic/doble clic directo sobre la imagen)
    this->contenedor_imagen = memnew(PanelContainer);
    this->contenedor_imagen->set_name("TarjetaImagenPista");
    this->contenedor_imagen->set_custom_minimum_size(Vector2(620.0f, 470.0f));
    this->contenedor_imagen->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    this->contenedor_imagen->connect("gui_input", Callable(this, "_on_tarjeta_gui_input"));

    Ref<StyleBoxFlat> estilo;
    estilo.instantiate();
    estilo->set_bg_color(Color(0.07f, 0.06f, 0.09f, 0.96f));
    estilo->set_border_color(Color(0.75f, 0.56f, 0.28f, 0.95f));
    estilo->set_border_width_all(3);
    estilo->set_corner_radius_all(10);
    estilo->set_content_margin_all(20.0f);
    this->contenedor_imagen->add_theme_stylebox_override("panel", estilo);
    centro->add_child(this->contenedor_imagen);

    // 4. Layout vertical dentro de la tarjeta
    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 12);
    this->contenedor_imagen->add_child(vbox);

    // 5. Encabezado ("Pista encontrada" o el nombre de la pista)
    this->label_encabezado = memnew(Label);
    this->label_encabezado->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_encabezado->add_theme_font_size_override("font_size", 26);
    this->label_encabezado->add_theme_color_override("font_color", Color(0.98f, 0.85f, 0.48f, 1.0f));
    vbox->add_child(this->label_encabezado);

    // 6. TextureRect grande manteniendo proporcion original de la imagen
    this->rect_imagen_grande = memnew(TextureRect);
    this->rect_imagen_grande->set_custom_minimum_size(Vector2(540.0f, 320.0f));
    this->rect_imagen_grande->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->rect_imagen_grande->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    this->rect_imagen_grande->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    vbox->add_child(this->rect_imagen_grande);

    // 7. Descripcion breve opcional
    this->label_descripcion = memnew(Label);
    this->label_descripcion->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_descripcion->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    this->label_descripcion->add_theme_font_size_override("font_size", 17);
    this->label_descripcion->add_theme_color_override("font_color", Color(0.93f, 0.91f, 0.86f, 1.0f));
    vbox->add_child(this->label_descripcion);

    // 7B. Boton de accion destacado sobre la tarjeta grande (oculto salvo cuando se solicita, ej. "usar llave")
    this->boton_accion_modal = memnew(Button);
    this->boton_accion_modal->set_name("BotonAccionModal");
    this->boton_accion_modal->set_custom_minimum_size(Vector2(240.0f, 46.0f));
    this->boton_accion_modal->set_h_size_flags(Control::SIZE_SHRINK_CENTER);
    this->boton_accion_modal->set_focus_mode(Control::FOCUS_NONE);
    this->boton_accion_modal->set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
    this->boton_accion_modal->set_visible(false);
    this->boton_accion_modal->add_theme_font_size_override("font_size", 20);
    this->boton_accion_modal->add_theme_color_override("font_color", Color(1.0f, 0.95f, 0.78f, 1.0f));

    Ref<StyleBoxFlat> estilo_btn_accion;
    estilo_btn_accion.instantiate();
    estilo_btn_accion->set_bg_color(Color(0.24f, 0.16f, 0.06f, 0.98f));
    estilo_btn_accion->set_border_color(Color(0.96f, 0.78f, 0.34f, 1.0f));
    estilo_btn_accion->set_border_width_all(2);
    estilo_btn_accion->set_corner_radius_all(8);
    estilo_btn_accion->set_content_margin_all(10.0f);
    this->boton_accion_modal->add_theme_stylebox_override("normal", estilo_btn_accion);

    Ref<StyleBoxFlat> estilo_btn_hover;
    estilo_btn_hover.instantiate();
    estilo_btn_hover->set_bg_color(Color(0.36f, 0.24f, 0.09f, 1.0f));
    estilo_btn_hover->set_border_color(Color(1.0f, 0.88f, 0.48f, 1.0f));
    estilo_btn_hover->set_border_width_all(3);
    estilo_btn_hover->set_corner_radius_all(8);
    estilo_btn_hover->set_content_margin_all(10.0f);
    this->boton_accion_modal->add_theme_stylebox_override("hover", estilo_btn_hover);
    this->boton_accion_modal->add_theme_stylebox_override("pressed", estilo_btn_hover);

    this->boton_accion_modal->connect("pressed", Callable(this, "_on_boton_accion_modal_pressed"));
    vbox->add_child(this->boton_accion_modal);

    // 8. Indicacion discreta de cierre
    this->label_ayuda_cierre = memnew(Label);
    this->label_ayuda_cierre->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    this->label_ayuda_cierre->add_theme_font_size_override("font_size", 13);
    this->label_ayuda_cierre->add_theme_color_override("font_color", Color(0.68f, 0.68f, 0.72f, 0.9f));
    this->label_ayuda_cierre->set_text("Haz clic en cualquier otro lado para cerrar y continuar");
    vbox->add_child(this->label_ayuda_cierre);
}

bool VisorPistasController::agregar_pista_visual(const String& nombre,
                                                 const String& ruta_imagen,
                                                 const String& texto_corto) {
    // Limpiamos el nombre visible antes de insertar en Designar::AVLTree
    // para separar el nombre limpio ("diario", "joya") de la ruta real del archivo.
    std::string nombre_limpio_std = GestorPistasVisuales::limpiarNombreVisible(godot_to_std(nombre));
    String nombre_limpio_gd = std_to_godot(nombre_limpio_std);

    // Insertamos en Designar::AVLTree (evita duplicados automaticamente por clave `nombre`)
    bool insertada = gestor_compartido().insertarPista(
        nombre_limpio_std,
        godot_to_std(ruta_imagen),
        godot_to_std(texto_corto)
    );

    // Actualizamos el panel visual para que aparezca el nombre limpio en orden alfabetico
    refrescar_lista_pistas();

    if (insertada) {
        // Persistimos inmediatamente el AVLTree acumulado en user://cold_case_save.json
        if (SceneTree* tree = get_tree()) {
            if (Node* raiz = tree->get_current_scene()) {
                if (GameBridge* bridge = Object::cast_to<GameBridge>(raiz->get_node_or_null(NodePath("GameBridge")))) {
                    bridge->save_progress();
                }
            }
        }
        emit_signal("pista_visual_agregada", nombre_limpio_gd);
    }
    return insertada;
}

Designar::DynArray<PistaVisual> VisorPistasController::exportar_pistas_visuales_avl() {
    return gestor_compartido().obtenerPistasOrdenadas();
}

void VisorPistasController::importar_pistas_visuales_avl(const Designar::DynArray<PistaVisual>& pistas) {
    // Limpiamos primero el Designar::AVLTree global antes de importar las pistas
    // del caso cargado para impedir que se mezclen pistas de culpables anteriores.
    gestor_compartido().limpiar();
    for (Designar::nat_t i = 0; i < pistas.size(); ++i) {
        const PistaVisual& pv = pistas[i];
        gestor_compartido().insertarPista(pv.nombre, pv.rutaImagen, pv.textoCorto);
    }
}

void VisorPistasController::fusionar_pistas_visuales_avl(const Designar::DynArray<PistaVisual>& pistas) {
    // Inserta sin borrar las pistas ya presentes (Designar::AVLTree evita duplicados en O(log n))
    for (Designar::nat_t i = 0; i < pistas.size(); ++i) {
        const PistaVisual& pv = pistas[i];
        gestor_compartido().insertarPista(pv.nombre, pv.rutaImagen, pv.textoCorto);
    }
}

void VisorPistasController::limpiar_gestor_compartido() {
    gestor_compartido().limpiar();
}

bool VisorPistasController::tiene_pista_visual(const String& nombre) const {
    return gestor_compartido().contienePista(godot_to_std(nombre));
}

void VisorPistasController::refrescar_lista_pistas() {
    if (this->clue_tree_path.is_empty()) {
        return;
    }

    Tree* tree = Object::cast_to<Tree>(get_node_or_null(this->clue_tree_path));
    if (tree == nullptr) {
        return;
    }

    tree->clear();
    TreeItem* root = tree->create_item();
    root->set_text(0, String("Pistas"));

    // Obtenemos las pistas ordenadas mediante InorderIterator del AVLTree en un DynArray
    Designar::DynArray<PistaVisual> pistas = gestor_compartido().obtenerPistasOrdenadas();
    for (Designar::nat_t i = 0; i < pistas.size(); ++i) {
        const PistaVisual& pista = pistas[i];
        TreeItem* item = tree->create_item(root);

        // Requisito clave: en el panel de pistas SOLO se muestra el nombre de la pista
        String nombre_gd = std_to_godot(pista.nombre);
        item->set_text(0, nombre_gd);
        // Guardamos el nombre como metadata para buscar en el AVLTree en O(log n) al hacer clic
        item->set_metadata(0, nombre_gd);
    }
}

void VisorPistasController::mostrar_modal_imagen(const String& ruta_imagen,
                                                 const String& encabezado,
                                                 const String& texto_corto) {
    mostrar_modal_imagen_con_contexto(ruta_imagen, encabezado, texto_corto, String(""));
}

void VisorPistasController::mostrar_modal_imagen_con_contexto(const String& ruta_imagen,
                                                              const String& encabezado,
                                                              const String& texto_corto,
                                                              const String& contexto) {
    mostrar_modal_imagen_con_accion(ruta_imagen, encabezado, texto_corto, contexto, String(""));
}

void VisorPistasController::mostrar_modal_imagen_con_accion(const String& ruta_imagen,
                                                            const String& encabezado,
                                                            const String& texto_corto,
                                                            const String& contexto,
                                                            const String& texto_boton_accion) {
    construir_modal_si_es_necesario();
    this->id_contexto_modal = contexto;

    // Si tiene contexto interactivo (ej. "cofre_hab1"), mostramos cursor de mano sobre la imagen
    if (this->contenedor_imagen != nullptr) {
        this->contenedor_imagen->set_default_cursor_shape(
            contexto.is_empty() ? Control::CURSOR_ARROW : Control::CURSOR_POINTING_HAND
        );
    }

    if (this->boton_accion_modal != nullptr) {
        bool mostrar_btn = !texto_boton_accion.is_empty();
        this->boton_accion_modal->set_text(texto_boton_accion);
        this->boton_accion_modal->set_visible(mostrar_btn);
    }

    // Cargamos la textura desde res://assets/... usando ResourceLoader con respaldo directo desde disco
    if (!ruta_imagen.is_empty()) {
        Ref<Texture2D> textura;
        ResourceLoader* loader = ResourceLoader::get_singleton();
        if (loader != nullptr && loader->exists(ruta_imagen)) {
            Ref<Resource> res = loader->load(ruta_imagen);
            textura = res;
        }
        if (!textura.is_valid()) {
            ProjectSettings* ps = ProjectSettings::get_singleton();
            if (ps != nullptr) {
                Ref<Image> img = Image::load_from_file(ps->globalize_path(ruta_imagen));
                if (img.is_valid() && !img->is_empty()) {
                    textura = ImageTexture::create_from_image(img);
                }
            }
        }
        if (textura.is_valid()) {
            this->rect_imagen_grande->set_texture(textura);
        }
    }

    this->label_encabezado->set_text(encabezado);
    this->label_descripcion->set_text(texto_corto);
    this->label_descripcion->set_visible(!texto_corto.is_empty());

    // Mostramos el overlay en primer plano
    this->overlay_fondo->set_visible(true);
    move_to_front();
}

void VisorPistasController::ocultar_modal() {
    this->id_contexto_modal = String("");
    this->ultimo_clic_tarjeta_msec = 0;
    if (this->boton_accion_modal != nullptr) {
        this->boton_accion_modal->set_visible(false);
    }
    if (this->overlay_fondo != nullptr && this->overlay_fondo->is_visible()) {
        this->overlay_fondo->set_visible(false);
        emit_signal("modal_cerrado");
    }

    // Deseleccionamos el item del Tree para poder volver a hacer clic en la misma pista luego
    if (!this->clue_tree_path.is_empty()) {
        if (Tree* tree = Object::cast_to<Tree>(get_node_or_null(this->clue_tree_path))) {
            tree->deselect_all();
        }
    }
}

bool VisorPistasController::esta_modal_abierto() const {
    return this->overlay_fondo != nullptr && this->overlay_fondo->is_visible();
}

int VisorPistasController::eliminar_pistas_visuales_por_lista(const Designar::DynArray<std::string>& nombres) {
    int eliminadas = gestor_compartido().eliminarPistasPorLista(nombres);
    ocultar_modal();
    refrescar_lista_pistas();

    if (eliminadas > 0) {
        if (SceneTree* tree = get_tree()) {
            if (Node* raiz = tree->get_current_scene()) {
                if (GameBridge* bridge = Object::cast_to<GameBridge>(raiz->get_node_or_null(NodePath("GameBridge")))) {
                    bridge->save_progress();
                }
            }
        }
    }
    return eliminadas;
}

void VisorPistasController::limpiar_pistas_visuales() {
    gestor_compartido().limpiar();
    ocultar_modal();
    refrescar_lista_pistas();
}

void VisorPistasController::_on_clue_tree_item_selected() {
    if (this->clue_tree_path.is_empty()) {
        return;
    }

    Tree* tree = Object::cast_to<Tree>(get_node_or_null(this->clue_tree_path));
    if (tree == nullptr) {
        return;
    }

    TreeItem* seleccionado = tree->get_selected();
    if (seleccionado == nullptr) {
        return;
    }

    Variant meta = seleccionado->get_metadata(0);
    if (meta.get_type() != Variant::STRING) {
        return;
    }

    // Consultamos la pista en el AVLTree de DeSiGNAR en O(log n) usando su nombre
    String nombre_clave = String(meta);
    const PistaVisual* pista = gestor_compartido().buscarPorNombre(godot_to_std(nombre_clave));
    if (pista == nullptr) {
        return;
    }

    // Abrimos la imagen de la pista en grande (solo consulta; clic afuera cierra)
    mostrar_modal_imagen(
        std_to_godot(pista->rutaImagen),
        std_to_godot(pista->nombre),
        std_to_godot(pista->textoCorto)
    );
}

void VisorPistasController::_on_overlay_gui_input(const Ref<InputEvent>& event) {
    if (event.is_null()) {
        return;
    }

    // Al hacer clic fuera de la tarjeta de imagen (sobre el overlay de fondo), se cierra
    Ref<InputEventMouseButton> mb = event;
    if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MOUSE_BUTTON_LEFT) {
        ocultar_modal();
    }
}

void VisorPistasController::_on_tarjeta_gui_input(const Ref<InputEvent>& event) {
    if (event.is_null() || this->id_contexto_modal.is_empty()) {
        return;
    }

    // Detecta clic o doble clic directo sobre la imagen en grande (ej. cofre, sobre o pergamino)
    Ref<InputEventMouseButton> mb = event;
    if (mb.is_valid() && mb->is_pressed() && mb->get_button_index() == MOUSE_BUTTON_LEFT) {
        uint64_t ahora = Time::get_singleton()->get_ticks_msec();
        bool doble_por_tiempo = (this->ultimo_clic_tarjeta_msec > 0) &&
                                ((ahora - this->ultimo_clic_tarjeta_msec) <= 500);
        bool es_doble = mb->is_double_click() || doble_por_tiempo;
        this->ultimo_clic_tarjeta_msec = es_doble ? 0 : ahora;

        String contexto_actual = this->id_contexto_modal;
        emit_signal("modal_imagen_pulsada", contexto_actual, es_doble);
    }
}

void VisorPistasController::_on_boton_accion_modal_pressed() {
    String contexto_actual = this->id_contexto_modal;
    ocultar_modal();
    if (!contexto_actual.is_empty()) {
        emit_signal("modal_accion_pulsada", contexto_actual);
    }
}

void VisorPistasController::set_clue_tree_path(const NodePath& path) {
    this->clue_tree_path = path;
}

NodePath VisorPistasController::get_clue_tree_path() const {
    return this->clue_tree_path;
}
