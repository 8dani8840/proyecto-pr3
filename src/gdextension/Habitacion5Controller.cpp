#include "Habitacion5Controller.hpp"
#include "GameBridge.hpp"
#include "VisorPistasController.hpp"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/margin_container.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
Habitacion5Controller::Habitacion5Controller() {
    this->game_bridge_path = NodePath();
    this->visor_pistas_path = NodePath();
    this->hud_layer_path = NodePath();

    this->sillon_kael_button_path = NodePath();
    this->sillon_alice_button_path = NodePath();
    this->sillon_damian_button_path = NodePath();

    this->info_sospechoso_panel_path = NodePath();
    this->info_sospechoso_nombre_label_path = NodePath();
    this->info_sospechoso_detalle_label_path = NodePath();
    this->info_sospechoso_cerrar_button_path = NodePath();

    this->acusar_button_path = NodePath();
    this->panel_eleccion_path = NodePath();
    this->elegir_kael_button_path = NodePath();
    this->elegir_alice_button_path = NodePath();
    this->elegir_damian_button_path = NodePath();

    this->ruta_menu_principal = String("res://scenes/MainScene.tscn");

    this->botones_estilo_tetrico.clear();
    this->overlay_final = nullptr;
    this->imagen_final = nullptr;
    this->label_titulo_final = nullptr;
    this->label_frase_final = nullptr;
    this->label_historia_final = nullptr;
    this->boton_menu_final = nullptr;
    this->panel_nota_sospechosos = nullptr;
    this->label_nota_sospechosos = nullptr;
}

#define BIND_H5_PATH(NAME)                                                               \
    ClassDB::bind_method(D_METHOD("set_" #NAME, "path"), &Habitacion5Controller::set_##NAME); \
    ClassDB::bind_method(D_METHOD("get_" #NAME), &Habitacion5Controller::get_##NAME);         \
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, #NAME), "set_" #NAME, "get_" #NAME)

void Habitacion5Controller::_bind_methods() {
    BIND_H5_PATH(game_bridge_path);
    BIND_H5_PATH(visor_pistas_path);
    BIND_H5_PATH(hud_layer_path);

    BIND_H5_PATH(sillon_kael_button_path);
    BIND_H5_PATH(sillon_alice_button_path);
    BIND_H5_PATH(sillon_damian_button_path);

    BIND_H5_PATH(info_sospechoso_panel_path);
    BIND_H5_PATH(info_sospechoso_nombre_label_path);
    BIND_H5_PATH(info_sospechoso_detalle_label_path);
    BIND_H5_PATH(info_sospechoso_cerrar_button_path);

    BIND_H5_PATH(acusar_button_path);
    BIND_H5_PATH(panel_eleccion_path);
    BIND_H5_PATH(elegir_kael_button_path);
    BIND_H5_PATH(elegir_alice_button_path);
    BIND_H5_PATH(elegir_damian_button_path);

    ClassDB::bind_method(D_METHOD("set_ruta_menu_principal", "ruta"),
                         &Habitacion5Controller::set_ruta_menu_principal);
    ClassDB::bind_method(D_METHOD("get_ruta_menu_principal"),
                         &Habitacion5Controller::get_ruta_menu_principal);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_menu_principal"),
                 "set_ruta_menu_principal", "get_ruta_menu_principal");

    ClassDB::bind_method(D_METHOD("_on_sillon_pressed", "sospechoso_id"),
                         &Habitacion5Controller::_on_sillon_pressed);
    ClassDB::bind_method(D_METHOD("_on_cerrar_info_sospechoso_pressed"),
                         &Habitacion5Controller::_on_cerrar_info_sospechoso_pressed);
    ClassDB::bind_method(D_METHOD("_on_acusar_toggle_pressed"),
                         &Habitacion5Controller::_on_acusar_toggle_pressed);
    ClassDB::bind_method(D_METHOD("_on_acusar_sospechoso_pressed", "sospechoso_id"),
                         &Habitacion5Controller::_on_acusar_sospechoso_pressed);
    ClassDB::bind_method(D_METHOD("_on_menu_principal_final_pressed"),
                         &Habitacion5Controller::_on_menu_principal_final_pressed);
}

#undef BIND_H5_PATH

// ============================================================================
// Resolucion segura de nodos y recursos
// ============================================================================

GameBridge* Habitacion5Controller::resolver_bridge() const {
    if (!this->game_bridge_path.is_empty()) {
        if (GameBridge* b = Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path))) {
            return b;
        }
    }
    if (SceneTree* tree = get_tree()) {
        if (Node* raiz = tree->get_current_scene()) {
            return Object::cast_to<GameBridge>(raiz->get_node_or_null(NodePath("GameBridge")));
        }
    }
    return nullptr;
}

VisorPistasController* Habitacion5Controller::resolver_visor() const {
    if (this->visor_pistas_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<VisorPistasController>(get_node_or_null(this->visor_pistas_path));
}

String Habitacion5Controller::obtener_culpable_real() const {
    if (GameBridge* bridge = resolver_bridge()) {
        return bridge->get_culprit_id().to_lower();
    }
    return String("damian");
}

Ref<Texture2D> Habitacion5Controller::cargar_textura_segura(const String& ruta_res) const {
    if (ruta_res.is_empty()) {
        return Ref<Texture2D>();
    }

    // Fallback de extensiones usando Designar::DynArray (cero arreglos crudos)
    Designar::DynArray<String> candidatas;
    candidatas.append(ruta_res);
    int punto = ruta_res.rfind(".");
    if (punto > 0) {
        String base = ruta_res.substr(0, punto);
        candidatas.append(base + String(".png"));
        candidatas.append(base + String(".jpeg"));
        candidatas.append(base + String(".jpg"));
        candidatas.append(base + String(".webp"));
    }

    ResourceLoader* loader = ResourceLoader::get_singleton();
    ProjectSettings* settings = ProjectSettings::get_singleton();

    for (Designar::nat_t i = 0; i < candidatas.size(); ++i) {
        const String& ruta = candidatas[i];
        if (loader != nullptr && loader->exists(ruta)) {
            Ref<Texture2D> tex = loader->load(ruta);
            if (tex.is_valid()) {
                return tex;
            }
        }
        if (settings != nullptr) {
            Ref<Image> img = Image::load_from_file(settings->globalize_path(ruta));
            if (img.is_valid() && !img->is_empty()) {
                return ImageTexture::create_from_image(img);
            }
        }
    }

    return Ref<Texture2D>();
}

// ============================================================================
// Estetica oscura y tetrica para botones de acusacion y menu principal
// ============================================================================

Ref<StyleBoxFlat> Habitacion5Controller::crear_estilo_boton_tetrico(bool es_hover, bool es_pressed) const {
    Ref<StyleBoxFlat> sb;
    sb.instantiate();
    if (es_pressed) {
        sb->set_bg_color(Color(0.04f, 0.04f, 0.04f, 0.98f));
        sb->set_border_color(Color(0.28f, 0.24f, 0.24f, 0.95f));
        sb->set_border_width_all(2);
    } else if (es_hover) {
        sb->set_bg_color(Color(0.15f, 0.12f, 0.13f, 0.98f));
        sb->set_border_color(Color(0.48f, 0.36f, 0.34f, 1.0f));
        sb->set_border_width_all(2);
    } else {
        sb->set_bg_color(Color(0.08f, 0.07f, 0.08f, 0.96f));
        sb->set_border_color(Color(0.32f, 0.26f, 0.26f, 0.95f));
        sb->set_border_width_all(2);
    }
    sb->set_corner_radius_all(8);
    sb->set_content_margin(SIDE_LEFT, 20.0f);
    sb->set_content_margin(SIDE_RIGHT, 20.0f);
    sb->set_content_margin(SIDE_TOP, 10.0f);
    sb->set_content_margin(SIDE_BOTTOM, 10.0f);
    sb->set_shadow_color(Color(0.0f, 0.0f, 0.0f, 0.85f));
    sb->set_shadow_size(8);
    return sb;
}

void Habitacion5Controller::aplicar_estilo_tetrico_a_boton(Button* btn, int tam_fuente) {
    if (btn == nullptr) {
        return;
    }
    btn->set_focus_mode(Control::FOCUS_NONE);
    btn->set_default_cursor_shape(Control::CURSOR_POINTING_HAND);
    btn->add_theme_stylebox_override("normal", crear_estilo_boton_tetrico(false, false));
    btn->add_theme_stylebox_override("hover", crear_estilo_boton_tetrico(true, false));
    btn->add_theme_stylebox_override("pressed", crear_estilo_boton_tetrico(false, true));
    btn->add_theme_stylebox_override("focus", crear_estilo_boton_tetrico(true, false));
    btn->add_theme_font_size_override("font_size", tam_fuente);
    btn->add_theme_color_override("font_color", Color(0.88f, 0.86f, 0.82f, 1.0f));
    btn->add_theme_color_override("font_hover_color", Color(0.96f, 0.94f, 0.90f, 1.0f));
    btn->add_theme_color_override("font_pressed_color", Color(0.74f, 0.72f, 0.68f, 1.0f));

    this->botones_estilo_tetrico.append(btn);
}

void Habitacion5Controller::aplicar_estilo_sillon_transparente(Button* btn) {
    if (btn == nullptr) {
        return;
    }
    btn->set_focus_mode(Control::FOCUS_NONE);
    btn->set_default_cursor_shape(Control::CURSOR_POINTING_HAND);

    Ref<StyleBoxFlat> normal;
    normal.instantiate();
    normal->set_bg_color(Color(0.0f, 0.0f, 0.0f, 0.0f));
    normal->set_border_color(Color(0.0f, 0.0f, 0.0f, 0.0f));
    normal->set_border_width_all(0);

    Ref<StyleBoxFlat> hover;
    hover.instantiate();
    hover->set_bg_color(Color(0.08f, 0.07f, 0.09f, 0.18f));
    hover->set_border_color(Color(0.55f, 0.48f, 0.42f, 0.55f));
    hover->set_border_width_all(2);
    hover->set_corner_radius_all(12);

    btn->add_theme_stylebox_override("normal", normal);
    btn->add_theme_stylebox_override("hover", hover);
    btn->add_theme_stylebox_override("pressed", hover);
    btn->add_theme_stylebox_override("focus", normal);
}

// ============================================================================
// Ciclo de vida Godot 4.7
// ============================================================================

void Habitacion5Controller::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    this->estado_hab5.reiniciar();
    this->botones_estilo_tetrico.clear();

    // 1. Conectar los 3 sillones (izquierda = Kael, centro = Alice, derecha = Damian)
    if (!this->sillon_kael_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->sillon_kael_button_path))) {
            aplicar_estilo_sillon_transparente(btn);
            btn->connect("pressed", Callable(this, "_on_sillon_pressed").bind(String("kael")));
        }
    }
    if (!this->sillon_alice_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->sillon_alice_button_path))) {
            aplicar_estilo_sillon_transparente(btn);
            btn->connect("pressed", Callable(this, "_on_sillon_pressed").bind(String("alice")));
        }
    }
    if (!this->sillon_damian_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->sillon_damian_button_path))) {
            aplicar_estilo_sillon_transparente(btn);
            btn->connect("pressed", Callable(this, "_on_sillon_pressed").bind(String("damian")));
        }
    }

    // 2. Panel de ficha de sospechoso (oculto hasta hacer clic en un sillon)
    if (!this->info_sospechoso_panel_path.is_empty()) {
        if (CanvasItem* panel = Object::cast_to<CanvasItem>(get_node_or_null(this->info_sospechoso_panel_path))) {
            panel->set_visible(false);
        }
    }
    if (!this->info_sospechoso_cerrar_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->info_sospechoso_cerrar_button_path))) {
            aplicar_estilo_tetrico_a_boton(btn, 15);
            btn->connect("pressed", Callable(this, "_on_cerrar_info_sospechoso_pressed"));
        }
    }

    // 3. Boton inferior "Acusar al culpable" y panel de eleccion ordenado de
    //    derecha a izquierda como Damian, Alice y Kael (izquierda -> derecha: Kael, Alice, Damian)
    if (!this->acusar_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->acusar_button_path))) {
            aplicar_estilo_tetrico_a_boton(btn, 21);
            btn->set_text(String("Acusar al culpable"));
            btn->connect("pressed", Callable(this, "_on_acusar_toggle_pressed"));
        }
    }
    if (!this->panel_eleccion_path.is_empty()) {
        if (CanvasItem* panel = Object::cast_to<CanvasItem>(get_node_or_null(this->panel_eleccion_path))) {
            panel->set_visible(false);
        }
    }
    Button* btn_kael = nullptr;
    Button* btn_alice = nullptr;
    Button* btn_damian = nullptr;
    if (!this->elegir_kael_button_path.is_empty()) {
        btn_kael = Object::cast_to<Button>(get_node_or_null(this->elegir_kael_button_path));
        if (btn_kael != nullptr) {
            aplicar_estilo_tetrico_a_boton(btn_kael, 18);
            btn_kael->set_text(String("Kael"));
            btn_kael->connect("pressed", Callable(this, "_on_acusar_sospechoso_pressed").bind(String("kael")));
        }
    }
    if (!this->elegir_alice_button_path.is_empty()) {
        btn_alice = Object::cast_to<Button>(get_node_or_null(this->elegir_alice_button_path));
        if (btn_alice != nullptr) {
            aplicar_estilo_tetrico_a_boton(btn_alice, 18);
            btn_alice->set_text(String("Alice"));
            btn_alice->connect("pressed", Callable(this, "_on_acusar_sospechoso_pressed").bind(String("alice")));
        }
    }
    if (!this->elegir_damian_button_path.is_empty()) {
        btn_damian = Object::cast_to<Button>(get_node_or_null(this->elegir_damian_button_path));
        if (btn_damian != nullptr) {
            aplicar_estilo_tetrico_a_boton(btn_damian, 18);
            btn_damian->set_text(String("Damian"));
            btn_damian->connect("pressed", Callable(this, "_on_acusar_sospechoso_pressed").bind(String("damian")));
        }
    }

    // Garantizamos mediante Designar::DynArray<Button*> el orden visual en HBoxContainer:
    // izquierda -> derecha: [Kael, Alice, Damian] => derecha -> izquierda: [Damian, Alice, Kael].
    Designar::DynArray<Button*> orden_botones_acusacion;
    if (btn_kael != nullptr) orden_botones_acusacion.append(btn_kael);
    if (btn_alice != nullptr) orden_botones_acusacion.append(btn_alice);
    if (btn_damian != nullptr) orden_botones_acusacion.append(btn_damian);
    if (!orden_botones_acusacion.is_empty()) {
        Node* contenedor_botones = orden_botones_acusacion[0]->get_parent();
        if (contenedor_botones != nullptr) {
            for (Designar::nat_t i = 0; i < orden_botones_acusacion.size(); ++i) {
                Button* b = orden_botones_acusacion[i];
                if (b != nullptr && b->get_parent() == contenedor_botones) {
                    contenedor_botones->move_child(b, static_cast<int32_t>(i));
                }
            }
        }
    }

    // 4. Aseguramos la nota fija visible para cualquier culpable sobre los sospechosos
    asegurar_nota_sospechosos();

    // 5. Refrescamos el panel lateral de pistas desde el Designar::AVLTree global
    if (VisorPistasController* visor = resolver_visor()) {
        visor->refrescar_lista_pistas();
    }

    if (GameBridge* bridge = resolver_bridge()) {
        UtilityFunctions::print("[Habitacion5] Sala final lista para acusacion.");
    }
}

void Habitacion5Controller::asegurar_nota_sospechosos() {
    // Mantiene visible una nota fija en habitacion5 sea quien sea el culpable
    // (Damian, Alice o Kael), indicando que al hacer clic en cada sospechoso
    // se muestra su informacion.
    Node* hud_node = nullptr;
    if (!this->hud_layer_path.is_empty()) {
        if (Node* layer = get_node_or_null(this->hud_layer_path)) {
            hud_node = layer->get_node_or_null(NodePath("HUD"));
            if (hud_node == nullptr) {
                hud_node = layer;
            }
        }
    }
    if (hud_node == nullptr && get_parent() != nullptr) {
        hud_node = get_parent()->get_node_or_null(NodePath("HUDLayer/HUD"));
    }
    if (hud_node == nullptr) {
        return;
    }

    if (PanelContainer* existente = Object::cast_to<PanelContainer>(
            hud_node->get_node_or_null(NodePath("NotaSospechososPanel")))) {
        this->panel_nota_sospechosos = existente;
        this->panel_nota_sospechosos->set_visible(true);
        if (Label* lbl = Object::cast_to<Label>(existente->get_node_or_null(NodePath("NotaLabel")))) {
            this->label_nota_sospechosos = lbl;
            lbl->set_text(String("Nota: Haz clic sobre cada uno de los sospechosos para ver su informacion."));
        }
        return;
    }

    this->panel_nota_sospechosos = memnew(PanelContainer);
    this->panel_nota_sospechosos->set_name("NotaSospechososPanel");
    this->panel_nota_sospechosos->set_anchors_preset(Control::PRESET_TOP_LEFT);
    this->panel_nota_sospechosos->set_offset(SIDE_LEFT, 20.0f);
    this->panel_nota_sospechosos->set_offset(SIDE_TOP, 80.0f);
    this->panel_nota_sospechosos->set_offset(SIDE_RIGHT, 520.0f);
    this->panel_nota_sospechosos->set_offset(SIDE_BOTTOM, 134.0f);
    this->panel_nota_sospechosos->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);

    Ref<StyleBoxFlat> estilo_nota;
    estilo_nota.instantiate();
    estilo_nota->set_bg_color(Color(0.06f, 0.05f, 0.08f, 0.92f));
    estilo_nota->set_border_color(Color(0.72f, 0.56f, 0.30f, 0.92f));
    estilo_nota->set_border_width_all(2);
    estilo_nota->set_corner_radius_all(8);
    estilo_nota->set_content_margin_all(10.0f);
    this->panel_nota_sospechosos->add_theme_stylebox_override("panel", estilo_nota);

    this->label_nota_sospechosos = memnew(Label);
    this->label_nota_sospechosos->set_name("NotaLabel");
    this->label_nota_sospechosos->set_text(
        String("Nota: Haz clic sobre cada uno de los sospechosos para ver su informacion.")
    );
    this->label_nota_sospechosos->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    this->label_nota_sospechosos->add_theme_font_size_override("font_size", 15);
    this->label_nota_sospechosos->add_theme_color_override("font_color", Color(0.96f, 0.88f, 0.64f, 1.0f));
    this->panel_nota_sospechosos->add_child(this->label_nota_sospechosos);

    hud_node->add_child(this->panel_nota_sospechosos);
}

// ============================================================================
// Interaccion con sillones, acusacion y pantalla final
// ============================================================================

void Habitacion5Controller::_on_sillon_pressed(const String& sospechoso_id) {
    if (this->estado_hab5.estaResuelta()) {
        return;
    }

    CharString utf8 = sospechoso_id.utf8();
    std::string id_std(utf8.get_data() != nullptr ? utf8.get_data() : "");
    this->estado_hab5.registrarInspeccionSospechoso(id_std);

    GameBridge* bridge = resolver_bridge();
    if (bridge == nullptr) {
        return;
    }

    Dictionary info = bridge->get_suspect_by_id(sospechoso_id);
    if (!bool(info.get("valid", false))) {
        return;
    }

    String nombre = String(info.get("nombre", ""));
    String rol = String(info.get("rol", ""));
    String declaracion = String(info.get("declaracion", ""));
    String dato_clave = String(info.get("dato_clave", ""));

    if (!this->info_sospechoso_nombre_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->info_sospechoso_nombre_label_path))) {
            lbl->set_text(nombre + String(" - ") + rol);
        }
    }
    if (!this->info_sospechoso_detalle_label_path.is_empty()) {
        if (Label* lbl = Object::cast_to<Label>(get_node_or_null(this->info_sospechoso_detalle_label_path))) {
            lbl->set_text(
                String("Declaracion: ") + declaracion +
                String("\n\nDato clave: ") + dato_clave
            );
        }
    }
    if (!this->info_sospechoso_panel_path.is_empty()) {
        if (CanvasItem* panel = Object::cast_to<CanvasItem>(get_node_or_null(this->info_sospechoso_panel_path))) {
            panel->set_visible(true);
        }
    }
}

void Habitacion5Controller::_on_cerrar_info_sospechoso_pressed() {
    if (!this->info_sospechoso_panel_path.is_empty()) {
        if (CanvasItem* panel = Object::cast_to<CanvasItem>(get_node_or_null(this->info_sospechoso_panel_path))) {
            panel->set_visible(false);
        }
    }
}

void Habitacion5Controller::_on_acusar_toggle_pressed() {
    if (this->estado_hab5.estaResuelta() || this->panel_eleccion_path.is_empty()) {
        return;
    }
    if (CanvasItem* panel = Object::cast_to<CanvasItem>(get_node_or_null(this->panel_eleccion_path))) {
        panel->set_visible(!panel->is_visible());
    }
}

void Habitacion5Controller::_on_acusar_sospechoso_pressed(const String& sospechoso_id) {
    if (this->estado_hab5.estaResuelta()) {
        return;
    }

    // Cerramos paneles abiertos antes de proyectar el cierre del caso
    if (!this->panel_eleccion_path.is_empty()) {
        if (CanvasItem* p = Object::cast_to<CanvasItem>(get_node_or_null(this->panel_eleccion_path))) {
            p->set_visible(false);
        }
    }
    if (!this->info_sospechoso_panel_path.is_empty()) {
        if (CanvasItem* p = Object::cast_to<CanvasItem>(get_node_or_null(this->info_sospechoso_panel_path))) {
            p->set_visible(false);
        }
    }
    if (VisorPistasController* visor = resolver_visor()) {
        visor->ocultar_modal();
    }

    CharString elegido_utf8 = sospechoso_id.to_lower().utf8();
    std::string elegido_std(elegido_utf8.get_data() != nullptr ? elegido_utf8.get_data() : "");

    String real_gd = obtener_culpable_real();
    CharString real_utf8 = real_gd.utf8();
    std::string real_std(real_utf8.get_data() != nullptr ? real_utf8.get_data() : "damian");

    const FinalCasoHab5* resultado = this->estado_hab5.evaluarAcusacion(elegido_std, real_std);
    if (resultado != nullptr) {
        mostrar_pantalla_final(*resultado);
    }
}

void Habitacion5Controller::construir_overlay_final_si_es_necesario() {
    if (this->overlay_final != nullptr) {
        return;
    }

    Node* destino = nullptr;
    if (!this->hud_layer_path.is_empty()) {
        destino = get_node_or_null(this->hud_layer_path);
    }
    if (destino == nullptr && get_parent() != nullptr) {
        destino = get_parent()->get_node_or_null(NodePath("HUDLayer"));
    }
    if (destino == nullptr) {
        destino = this;
    }

    // 1. Fondo negro a pantalla completa que bloquea interaccion con la sala de atras
    this->overlay_final = memnew(ColorRect);
    this->overlay_final->set_name("PantallaFinalCaso");
    this->overlay_final->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->overlay_final->set_color(Color(0.02f, 0.02f, 0.03f, 1.0f));
    this->overlay_final->set_mouse_filter(Control::MOUSE_FILTER_STOP);
    this->overlay_final->set_z_index(60);
    this->overlay_final->set_visible(false);
    destino->add_child(this->overlay_final);

    // 2. Imagen de fondo final (gameover.png, damian.png, alice.png o kael.png)
    this->imagen_final = memnew(TextureRect);
    this->imagen_final->set_anchors_preset(Control::PRESET_FULL_RECT);
    this->imagen_final->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    this->imagen_final->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_COVERED);
    this->imagen_final->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    this->overlay_final->add_child(this->imagen_final);

    // 3. Caja narrativa oscura abajo para mostrar la frase y mini historia exactas
    MarginContainer* margen_texto = memnew(MarginContainer);
    margen_texto->set_anchors_preset(Control::PRESET_BOTTOM_WIDE);
    margen_texto->set_offset(SIDE_TOP, -235.0f);
    margen_texto->set_offset(SIDE_BOTTOM, -18.0f);
    margen_texto->add_theme_constant_override("margin_left", 42);
    margen_texto->add_theme_constant_override("margin_right", 42);
    margen_texto->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    this->overlay_final->add_child(margen_texto);

    PanelContainer* panel_texto = memnew(PanelContainer);
    Ref<StyleBoxFlat> sb_panel;
    sb_panel.instantiate();
    sb_panel->set_bg_color(Color(0.05f, 0.04f, 0.06f, 0.90f));
    sb_panel->set_border_color(Color(0.36f, 0.30f, 0.30f, 0.92f));
    sb_panel->set_border_width_all(2);
    sb_panel->set_corner_radius_all(10);
    sb_panel->set_content_margin(SIDE_LEFT, 26.0f);
    sb_panel->set_content_margin(SIDE_RIGHT, 26.0f);
    sb_panel->set_content_margin(SIDE_TOP, 16.0f);
    sb_panel->set_content_margin(SIDE_BOTTOM, 16.0f);
    panel_texto->add_theme_stylebox_override("panel", sb_panel);
    margen_texto->add_child(panel_texto);

    VBoxContainer* vbox = memnew(VBoxContainer);
    vbox->add_theme_constant_override("separation", 10);
    panel_texto->add_child(vbox);

    this->label_titulo_final = memnew(Label);
    this->label_titulo_final->add_theme_font_size_override("font_size", 22);
    this->label_titulo_final->add_theme_color_override("font_color", Color(0.86f, 0.80f, 0.72f, 1.0f));
    vbox->add_child(this->label_titulo_final);

    this->label_frase_final = memnew(Label);
    this->label_frase_final->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    this->label_frase_final->add_theme_font_size_override("font_size", 19);
    this->label_frase_final->add_theme_color_override("font_color", Color(0.95f, 0.93f, 0.88f, 1.0f));
    vbox->add_child(this->label_frase_final);

    this->label_historia_final = memnew(Label);
    this->label_historia_final->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    this->label_historia_final->add_theme_font_size_override("font_size", 16);
    this->label_historia_final->add_theme_color_override("font_color", Color(0.84f, 0.82f, 0.78f, 1.0f));
    vbox->add_child(this->label_historia_final);

    // 4. Boton "Menu principal" en la esquina superior derecha (estilo oscuro y tetrico)
    this->boton_menu_final = memnew(Button);
    this->boton_menu_final->set_name("MenuPrincipalFinalBtn");
    this->boton_menu_final->set_text(String("Menu principal"));
    this->boton_menu_final->set_anchors_preset(Control::PRESET_TOP_RIGHT);
    this->boton_menu_final->set_anchor(SIDE_LEFT, 1.0f);
    this->boton_menu_final->set_anchor(SIDE_TOP, 0.0f);
    this->boton_menu_final->set_anchor(SIDE_RIGHT, 1.0f);
    this->boton_menu_final->set_anchor(SIDE_BOTTOM, 0.0f);
    this->boton_menu_final->set_offset(SIDE_LEFT, -230.0f);
    this->boton_menu_final->set_offset(SIDE_TOP, 22.0f);
    this->boton_menu_final->set_offset(SIDE_RIGHT, -24.0f);
    this->boton_menu_final->set_offset(SIDE_BOTTOM, 74.0f);
    this->boton_menu_final->set_custom_minimum_size(Vector2(206.0f, 52.0f));
    aplicar_estilo_tetrico_a_boton(this->boton_menu_final, 19);
    this->boton_menu_final->connect("pressed", Callable(this, "_on_menu_principal_final_pressed"));
    this->overlay_final->add_child(this->boton_menu_final);
}

void Habitacion5Controller::mostrar_pantalla_final(const FinalCasoHab5& final_caso) {
    construir_overlay_final_si_es_necesario();

    Ref<Texture2D> tex = cargar_textura_segura(String::utf8(final_caso.rutaImagen.c_str()));
    if (this->imagen_final != nullptr && tex.is_valid()) {
        this->imagen_final->set_texture(tex);
    }

    if (this->label_titulo_final != nullptr) {
        this->label_titulo_final->set_text(String::utf8(final_caso.titulo.c_str()));
    }
    if (this->label_frase_final != nullptr) {
        this->label_frase_final->set_text(String::utf8(final_caso.frasePrincipal.c_str()));
    }
    if (this->label_historia_final != nullptr) {
        bool tiene_historia = !final_caso.miniHistoria.empty();
        this->label_historia_final->set_visible(tiene_historia);
        this->label_historia_final->set_text(String::utf8(final_caso.miniHistoria.c_str()));
    }

    if (this->overlay_final != nullptr) {
        this->overlay_final->set_visible(true);
    }
}

void Habitacion5Controller::_on_menu_principal_final_pressed() {
    // Regla estricta: UNICAMENTE borramos todo el progreso cuando el jugador
    // ya llego a gameover o acerto al culpable real.
    if (this->estado_hab5.debeBorrarProgresoAlSalir()) {
        if (GameBridge* bridge = resolver_bridge()) {
            bridge->reset_game();
        }
    }

    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->ruta_menu_principal.is_empty()) {
        tree->change_scene_to_file(this->ruta_menu_principal);
    }
}

// ============================================================================
// Getters / Setters
// ============================================================================
void Habitacion5Controller::set_game_bridge_path(const NodePath& p) { this->game_bridge_path = p; }
NodePath Habitacion5Controller::get_game_bridge_path() const { return this->game_bridge_path; }

void Habitacion5Controller::set_visor_pistas_path(const NodePath& p) { this->visor_pistas_path = p; }
NodePath Habitacion5Controller::get_visor_pistas_path() const { return this->visor_pistas_path; }

void Habitacion5Controller::set_hud_layer_path(const NodePath& p) { this->hud_layer_path = p; }
NodePath Habitacion5Controller::get_hud_layer_path() const { return this->hud_layer_path; }

void Habitacion5Controller::set_sillon_kael_button_path(const NodePath& p) { this->sillon_kael_button_path = p; }
NodePath Habitacion5Controller::get_sillon_kael_button_path() const { return this->sillon_kael_button_path; }

void Habitacion5Controller::set_sillon_alice_button_path(const NodePath& p) { this->sillon_alice_button_path = p; }
NodePath Habitacion5Controller::get_sillon_alice_button_path() const { return this->sillon_alice_button_path; }

void Habitacion5Controller::set_sillon_damian_button_path(const NodePath& p) { this->sillon_damian_button_path = p; }
NodePath Habitacion5Controller::get_sillon_damian_button_path() const { return this->sillon_damian_button_path; }

void Habitacion5Controller::set_info_sospechoso_panel_path(const NodePath& p) { this->info_sospechoso_panel_path = p; }
NodePath Habitacion5Controller::get_info_sospechoso_panel_path() const { return this->info_sospechoso_panel_path; }

void Habitacion5Controller::set_info_sospechoso_nombre_label_path(const NodePath& p) { this->info_sospechoso_nombre_label_path = p; }
NodePath Habitacion5Controller::get_info_sospechoso_nombre_label_path() const { return this->info_sospechoso_nombre_label_path; }

void Habitacion5Controller::set_info_sospechoso_detalle_label_path(const NodePath& p) { this->info_sospechoso_detalle_label_path = p; }
NodePath Habitacion5Controller::get_info_sospechoso_detalle_label_path() const { return this->info_sospechoso_detalle_label_path; }

void Habitacion5Controller::set_info_sospechoso_cerrar_button_path(const NodePath& p) { this->info_sospechoso_cerrar_button_path = p; }
NodePath Habitacion5Controller::get_info_sospechoso_cerrar_button_path() const { return this->info_sospechoso_cerrar_button_path; }

void Habitacion5Controller::set_acusar_button_path(const NodePath& p) { this->acusar_button_path = p; }
NodePath Habitacion5Controller::get_acusar_button_path() const { return this->acusar_button_path; }

void Habitacion5Controller::set_panel_eleccion_path(const NodePath& p) { this->panel_eleccion_path = p; }
NodePath Habitacion5Controller::get_panel_eleccion_path() const { return this->panel_eleccion_path; }

void Habitacion5Controller::set_elegir_kael_button_path(const NodePath& p) { this->elegir_kael_button_path = p; }
NodePath Habitacion5Controller::get_elegir_kael_button_path() const { return this->elegir_kael_button_path; }

void Habitacion5Controller::set_elegir_alice_button_path(const NodePath& p) { this->elegir_alice_button_path = p; }
NodePath Habitacion5Controller::get_elegir_alice_button_path() const { return this->elegir_alice_button_path; }

void Habitacion5Controller::set_elegir_damian_button_path(const NodePath& p) { this->elegir_damian_button_path = p; }
NodePath Habitacion5Controller::get_elegir_damian_button_path() const { return this->elegir_damian_button_path; }

void Habitacion5Controller::set_ruta_menu_principal(const String& ruta) { this->ruta_menu_principal = ruta; }
String Habitacion5Controller::get_ruta_menu_principal() const { return this->ruta_menu_principal; }
