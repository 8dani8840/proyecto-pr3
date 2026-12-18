#include "RoomController.hpp"
#include "CameraExploracionController.hpp"
#include "GameBridge.hpp"
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/sprite2d.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2.hpp>

using namespace godot;

RoomController::RoomController() {
    this->room_id = 1;
    this->game_bridge_path = NodePath();
    this->return_map_button_path = NodePath();
    this->room_status_label_path = NodePath();
    this->background_node_path = NodePath();
    this->camera_node_path = NodePath();
    this->map_scene_path = String("res://scenes/MapaNivel.tscn");
    this->background_override_path = String("");
    this->target_world_width = 1280.0f;
    this->target_world_height = 720.0f;
}

void RoomController::_bind_methods() {
    // Propiedades exportadas al Inspector de Godot
    ClassDB::bind_method(D_METHOD("set_room_id", "id"), &RoomController::set_room_id);
    ClassDB::bind_method(D_METHOD("get_room_id"), &RoomController::get_room_id);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "room_id", PROPERTY_HINT_RANGE, "1,5,1"),
                 "set_room_id", "get_room_id");

    ClassDB::bind_method(D_METHOD("set_game_bridge_path", "path"), &RoomController::set_game_bridge_path);
    ClassDB::bind_method(D_METHOD("get_game_bridge_path"), &RoomController::get_game_bridge_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "game_bridge_path"),
                 "set_game_bridge_path", "get_game_bridge_path");

    ClassDB::bind_method(D_METHOD("set_return_map_button_path", "path"), &RoomController::set_return_map_button_path);
    ClassDB::bind_method(D_METHOD("get_return_map_button_path"), &RoomController::get_return_map_button_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "return_map_button_path"),
                 "set_return_map_button_path", "get_return_map_button_path");

    ClassDB::bind_method(D_METHOD("set_room_status_label_path", "path"), &RoomController::set_room_status_label_path);
    ClassDB::bind_method(D_METHOD("get_room_status_label_path"), &RoomController::get_room_status_label_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "room_status_label_path"),
                 "set_room_status_label_path", "get_room_status_label_path");

    ClassDB::bind_method(D_METHOD("set_map_scene_path", "path"), &RoomController::set_map_scene_path);
    ClassDB::bind_method(D_METHOD("get_map_scene_path"), &RoomController::get_map_scene_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "map_scene_path"),
                 "set_map_scene_path", "get_map_scene_path");

    ClassDB::bind_method(D_METHOD("set_background_node_path", "path"), &RoomController::set_background_node_path);
    ClassDB::bind_method(D_METHOD("get_background_node_path"), &RoomController::get_background_node_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "background_node_path"),
                 "set_background_node_path", "get_background_node_path");

    ClassDB::bind_method(D_METHOD("set_camera_node_path", "path"), &RoomController::set_camera_node_path);
    ClassDB::bind_method(D_METHOD("get_camera_node_path"), &RoomController::get_camera_node_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "camera_node_path"),
                 "set_camera_node_path", "get_camera_node_path");

    ClassDB::bind_method(D_METHOD("set_background_override_path", "path"), &RoomController::set_background_override_path);
    ClassDB::bind_method(D_METHOD("get_background_override_path"), &RoomController::get_background_override_path);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "background_override_path"),
                 "set_background_override_path", "get_background_override_path");

    ClassDB::bind_method(D_METHOD("set_target_world_width", "width"), &RoomController::set_target_world_width);
    ClassDB::bind_method(D_METHOD("get_target_world_width"), &RoomController::get_target_world_width);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "target_world_width", PROPERTY_HINT_RANGE, "640,3840,1"),
                 "set_target_world_width", "get_target_world_width");

    ClassDB::bind_method(D_METHOD("set_target_world_height", "height"), &RoomController::set_target_world_height);
    ClassDB::bind_method(D_METHOD("get_target_world_height"), &RoomController::get_target_world_height);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "target_world_height", PROPERTY_HINT_RANGE, "360,2160,1"),
                 "set_target_world_height", "get_target_world_height");

    // Metodos publicos y callbacks
    ClassDB::bind_method(D_METHOD("refresh_room_status"), &RoomController::refresh_room_status);
    ClassDB::bind_method(D_METHOD("reload_room_background"), &RoomController::reload_room_background);
    ClassDB::bind_method(D_METHOD("resolve_current_room"), &RoomController::resolve_current_room);
    ClassDB::bind_method(D_METHOD("_on_room_progress_changed", "changed_room_id"),
                         &RoomController::_on_room_progress_changed);
    ClassDB::bind_method(D_METHOD("_on_room_resolved", "resolved_room_id"),
                         &RoomController::_on_room_resolved);
    ClassDB::bind_method(D_METHOD("_on_return_map_pressed"),
                         &RoomController::_on_return_map_pressed);
}

GameBridge* RoomController::resolve_bridge() const {
    if (this->game_bridge_path.is_empty()) {
        return nullptr;
    }
    return Object::cast_to<GameBridge>(get_node_or_null(this->game_bridge_path));
}

void RoomController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // 1. Cargamos y encuadramos de forma robusta el fondo de la habitacion (1..5)
    //    usando GestorFondosHabitacion (DeSiGNAR) antes de activar la camara.
    configurar_fondo_y_encuadre_habitacion();

    GameBridge* bridge = resolve_bridge();
    if (bridge != nullptr) {
        // Registramos en DeSiGNAR que el jugador esta dentro de esta habitacion
        bridge->set_current_room_id(this->room_id);
        // Al entrar/volver a cualquier habitacion, restauramos UNICAMENTE las pistas
        // e inventario de las habitaciones estrictamente anteriores (1 .. room_id - 1)
        // segun el culpable activo, excluyendo las de la habitacion actual.
        bridge->ensure_previous_rooms_state(this->room_id);
        bridge->connect("room_progress_changed", Callable(this, "_on_room_progress_changed"));
        bridge->connect("room_resolved", Callable(this, "_on_room_resolved"));
    }

    // Conectar el boton de regreso al Mapa de Nivel
    if (!this->return_map_button_path.is_empty()) {
        if (Button* btn = Object::cast_to<Button>(get_node_or_null(this->return_map_button_path))) {
            btn->connect("pressed", Callable(this, "_on_return_map_pressed"));
        }
    }

    refresh_room_status();
}

// ============================================================================
// Carga robusta de fondo para habitacion1..habitacion5 con DeSiGNAR
// ============================================================================
Ref<Texture2D> RoomController::cargar_textura_habitacion(String& out_ruta_cargada) const {
    out_ruta_cargada = String("");

    std::string ruta_preferida_std = "";
    if (!this->background_override_path.is_empty()) {
        CharString utf8 = this->background_override_path.utf8();
        if (utf8.get_data() != nullptr) {
            ruta_preferida_std = std::string(utf8.get_data());
        }
    }

    // Consultamos al GestorFondosHabitacion (AVLTree + DynArray de DeSiGNAR)
    // todas las rutas candidatas (.png, .jpeg, .jpg, .webp, alias "biblioteca", etc.)
    Designar::DynArray<std::string> candidatas =
        this->gestor_fondos.generarRutasCandidatas(this->room_id, ruta_preferida_std);

    ResourceLoader* loader = ResourceLoader::get_singleton();
    ProjectSettings* settings = ProjectSettings::get_singleton();

    for (Designar::nat_t i = 0; i < candidatas.size(); ++i) {
        String ruta_gd = String::utf8(candidatas[i].c_str());
        if (ruta_gd.is_empty()) {
            continue;
        }

        // Intento A: Carga nativa de Godot si el recurso ya esta importado (.import)
        if (loader != nullptr && loader->exists(ruta_gd)) {
            Ref<Texture2D> tex = loader->load(ruta_gd);
            if (tex.is_valid() && tex->get_width() > 0 && tex->get_height() > 0) {
                out_ruta_cargada = ruta_gd;
                return tex;
            }
        }

        // Intento B: Fallback directo desde disco (Image::load_from_file)
        // Evita que la sala quede en blanco si el archivo cambio de extension
        // (ej. habitacion5.jpeg) o aun no ha sido reimportado por el editor.
        if (settings != nullptr) {
            String ruta_absoluta = settings->globalize_path(ruta_gd);
            Ref<Image> img = Image::load_from_file(ruta_absoluta);
            if (img.is_valid() && !img->is_empty()) {
                Ref<ImageTexture> tex_disco = ImageTexture::create_from_image(img);
                if (tex_disco.is_valid()) {
                    out_ruta_cargada = ruta_gd;
                    return tex_disco;
                }
            }
        }
    }

    return Ref<Texture2D>();
}

void RoomController::configurar_fondo_y_encuadre_habitacion() {
    // 1. Localizamos el nodo Background (explicito o hermano "../Background")
    Node* nodo_fondo = nullptr;
    if (!this->background_node_path.is_empty()) {
        nodo_fondo = get_node_or_null(this->background_node_path);
    }
    if (nodo_fondo == nullptr && get_parent() != nullptr) {
        nodo_fondo = get_parent()->get_node_or_null(NodePath("Background"));
    }
    if (nodo_fondo == nullptr) {
        return;
    }

    // 2. Resolvemos la textura con fallback DeSiGNAR (.png/.jpeg/.jpg/.webp)
    String ruta_resuelta("");
    Ref<Texture2D> tex = cargar_textura_habitacion(ruta_resuelta);

    // Si no se hallo en disco, conservamos la textura que ya tuviera el nodo en escena
    if (tex.is_null()) {
        if (Sprite2D* sp_prev = Object::cast_to<Sprite2D>(nodo_fondo)) {
            tex = sp_prev->get_texture();
        } else if (TextureRect* tr_prev = Object::cast_to<TextureRect>(nodo_fondo)) {
            tex = tr_prev->get_texture();
        }
    }

    if (tex.is_null()) {
        UtilityFunctions::push_warning(
            String("[RoomController] No se encontro textura de fondo para Habitacion ") +
            String::num_int64(this->room_id)
        );
        return;
    }

    Vector2 tam_tex = tex->get_size();
    CharString ruta_utf8 = ruta_resuelta.utf8();
    std::string ruta_std(ruta_utf8.get_data() != nullptr ? ruta_utf8.get_data() : "");

    // 3. Calculamos el encuadre exacto para el mundo logico (1280x720) y lo registramos
    //    en la SeparateChainingHashTable de DeSiGNAR.
    RegistroFondoResuelto encuadre = this->gestor_fondos.calcularEncuadreYRegistrar(
        this->room_id,
        ruta_std,
        tam_tex.x,
        tam_tex.y,
        this->target_world_width,
        this->target_world_height
    );

    if (Sprite2D* sp = Object::cast_to<Sprite2D>(nodo_fondo)) {
        sp->set_texture(tex);
        sp->set_centered(true);
        sp->set_position(Vector2(encuadre.anchoMundo * 0.5f, encuadre.altoMundo * 0.5f));
        sp->set_scale(Vector2(encuadre.escalaX, encuadre.escalaY));
    } else if (TextureRect* tr = Object::cast_to<TextureRect>(nodo_fondo)) {
        tr->set_texture(tex);
        tr->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
        tr->set_stretch_mode(TextureRect::STRETCH_SCALE);
        tr->set_position(Vector2(0.0f, 0.0f));
        tr->set_size(Vector2(encuadre.anchoMundo, encuadre.altoMundo));
    }

    // 4. Sincronizamos los limites de CameraExploracionController (si existe en la escena)
    CameraExploracionController* cam = nullptr;
    if (!this->camera_node_path.is_empty()) {
        cam = Object::cast_to<CameraExploracionController>(get_node_or_null(this->camera_node_path));
    }
    if (cam == nullptr && get_parent() != nullptr) {
        cam = Object::cast_to<CameraExploracionController>(
            get_parent()->get_node_or_null(NodePath("CameraExploracion"))
        );
    }
    if (cam != nullptr) {
        cam->actualizar_limites_habitacion(
            static_cast<int>(encuadre.anchoMundo),
            static_cast<int>(encuadre.altoMundo)
        );
    }

    UtilityFunctions::print(
        "[RoomController] Habitacion ", this->room_id,
        " | Fondo: ", ruta_resuelta,
        " (", static_cast<int>(tam_tex.x), "x", static_cast<int>(tam_tex.y), ")",
        " -> escala (", encuadre.escalaX, ", ", encuadre.escalaY, ")"
    );
}

void RoomController::reload_room_background() {
    configurar_fondo_y_encuadre_habitacion();
}

void RoomController::refresh_room_status() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr || this->room_status_label_path.is_empty()) {
        return;
    }

    Label* lbl = Object::cast_to<Label>(get_node_or_null(this->room_status_label_path));
    if (lbl == nullptr) {
        return;
    }

    Dictionary info = bridge->get_room_info(this->room_id);
    if (!bool(info.get("valid", false))) {
        return;
    }

    String room_name = String(info.get("name", ""));
    bool resolved = bool(info.get("resolved", false));
    int collected = int(info.get("clues_collected", 0));
    int required = int(info.get("clues_required", 0));

    if (resolved) {
        String text = room_name + String("  |  RESUELTA OK");
        lbl->set_text(text);
        lbl->add_theme_color_override("font_color", Color(0.86f, 0.86f, 0.86f, 1.0f));
    } else {
        String text = room_name;
        if (required > 0) {
            text += String("  |  Pistas: ") +
                    String::num_int64(collected) + String("/") + String::num_int64(required);
        }
        text += String("  |  WASD / Flechas: Explorar");
        lbl->set_text(text);
        lbl->add_theme_color_override("font_color", Color(0.95f, 0.86f, 0.64f, 1.0f));
    }
}

bool RoomController::resolve_current_room() {
    GameBridge* bridge = resolve_bridge();
    if (bridge == nullptr) {
        return false;
    }
    return bridge->mark_room_resolved(this->room_id);
}

void RoomController::_on_room_progress_changed(int changed_room_id) {
    if (changed_room_id == this->room_id) {
        refresh_room_status();
    }
}

void RoomController::_on_room_resolved(int resolved_room_id) {
    if (resolved_room_id == this->room_id) {
        refresh_room_status();
    }
}

void RoomController::_on_return_map_pressed() {
    GameBridge* bridge = resolve_bridge();
    if (bridge != nullptr) {
        bridge->set_current_room_id(0);
    }

    SceneTree* tree = get_tree();
    if (tree != nullptr && !this->map_scene_path.is_empty()) {
        tree->change_scene_to_file(this->map_scene_path);
    }
}

// ---- Getters / Setters ----

void RoomController::set_room_id(int p_id) { this->room_id = p_id; }
int RoomController::get_room_id() const { return this->room_id; }

void RoomController::set_game_bridge_path(const NodePath& p_path) { this->game_bridge_path = p_path; }
NodePath RoomController::get_game_bridge_path() const { return this->game_bridge_path; }

void RoomController::set_return_map_button_path(const NodePath& p_path) { this->return_map_button_path = p_path; }
NodePath RoomController::get_return_map_button_path() const { return this->return_map_button_path; }

void RoomController::set_room_status_label_path(const NodePath& p_path) { this->room_status_label_path = p_path; }
NodePath RoomController::get_room_status_label_path() const { return this->room_status_label_path; }

void RoomController::set_map_scene_path(const String& p_path) { this->map_scene_path = p_path; }
String RoomController::get_map_scene_path() const { return this->map_scene_path; }

void RoomController::set_background_node_path(const NodePath& p_path) { this->background_node_path = p_path; }
NodePath RoomController::get_background_node_path() const { return this->background_node_path; }

void RoomController::set_camera_node_path(const NodePath& p_path) { this->camera_node_path = p_path; }
NodePath RoomController::get_camera_node_path() const { return this->camera_node_path; }

void RoomController::set_background_override_path(const String& p_path) { this->background_override_path = p_path; }
String RoomController::get_background_override_path() const { return this->background_override_path; }

void RoomController::set_target_world_width(float p_width) {
    this->target_world_width = (p_width > 0.0f) ? p_width : 1280.0f;
}
float RoomController::get_target_world_width() const { return this->target_world_width; }

void RoomController::set_target_world_height(float p_height) {
    this->target_world_height = (p_height > 0.0f) ? p_height : 720.0f;
}
float RoomController::get_target_world_height() const { return this->target_world_height; }
