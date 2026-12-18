#include "MusicaAmbienteController.hpp"

#include <godot_cpp/classes/audio_stream_ogg_vorbis.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace {
inline std::string gd_to_std(const String& texto) {
    CharString utf8 = texto.utf8();
    return std::string(utf8.get_data() ? utf8.get_data() : "");
}

inline String std_to_gd(const std::string& texto) {
    return String::utf8(texto.c_str());
}
} // namespace

// Estado compartido entre escenas: inicia solo al entrar en mapa_nivel
double MusicaAmbienteController::posicion_reproduccion_compartida = 0.0;
bool MusicaAmbienteController::musica_iniciada_en_mapa_nivel = false;
bool MusicaAmbienteController::reproduccion_detenida_manualmente = false;
float MusicaAmbienteController::volumen_compartido_db = GestorMusicaAmbiente::VOLUMEN_DEFECTO_DB;
bool MusicaAmbienteController::volumen_compartido_inicializado = false;

// ============================================================================
// Constructor con asignaciones explicitas en el cuerpo
// ============================================================================
MusicaAmbienteController::MusicaAmbienteController() {
    this->audio_player_path = NodePath();
    this->ruta_musica = String("res://assets/audio/misterio_fondo.ogg");
    this->volumen_db = GestorMusicaAmbiente::VOLUMEN_DEFECTO_DB; // -14.0 dB suave/moderado
    this->reproducir_al_iniciar = false;
    this->solo_iniciar_en_mapa_nivel = true;
    this->bucle_activo = true;
    this->continuar_entre_escenas = true;
    this->reproductor_cache = nullptr;
    this->senal_finished_conectada = false;
}

void MusicaAmbienteController::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_audio_player_path", "path"),
                         &MusicaAmbienteController::set_audio_player_path);
    ClassDB::bind_method(D_METHOD("get_audio_player_path"),
                         &MusicaAmbienteController::get_audio_player_path);
    ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "audio_player_path"),
                 "set_audio_player_path", "get_audio_player_path");

    ClassDB::bind_method(D_METHOD("set_ruta_musica", "ruta"),
                         &MusicaAmbienteController::set_ruta_musica);
    ClassDB::bind_method(D_METHOD("get_ruta_musica"),
                         &MusicaAmbienteController::get_ruta_musica);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "ruta_musica"),
                 "set_ruta_musica", "get_ruta_musica");

    ClassDB::bind_method(D_METHOD("set_volumen_db", "db"),
                         &MusicaAmbienteController::set_volumen_db);
    ClassDB::bind_method(D_METHOD("get_volumen_db"),
                         &MusicaAmbienteController::get_volumen_db);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "volumen_db", PROPERTY_HINT_RANGE, "-80.0,6.0,0.5"),
                 "set_volumen_db", "get_volumen_db");

    ClassDB::bind_method(D_METHOD("set_reproducir_al_iniciar", "activo"),
                         &MusicaAmbienteController::set_reproducir_al_iniciar);
    ClassDB::bind_method(D_METHOD("get_reproducir_al_iniciar"),
                         &MusicaAmbienteController::get_reproducir_al_iniciar);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "reproducir_al_iniciar"),
                 "set_reproducir_al_iniciar", "get_reproducir_al_iniciar");

    ClassDB::bind_method(D_METHOD("set_solo_iniciar_en_mapa_nivel", "activo"),
                         &MusicaAmbienteController::set_solo_iniciar_en_mapa_nivel);
    ClassDB::bind_method(D_METHOD("get_solo_iniciar_en_mapa_nivel"),
                         &MusicaAmbienteController::get_solo_iniciar_en_mapa_nivel);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "solo_iniciar_en_mapa_nivel"),
                 "set_solo_iniciar_en_mapa_nivel", "get_solo_iniciar_en_mapa_nivel");

    ClassDB::bind_method(D_METHOD("set_bucle_activo", "activo"),
                         &MusicaAmbienteController::set_bucle_activo);
    ClassDB::bind_method(D_METHOD("get_bucle_activo"),
                         &MusicaAmbienteController::get_bucle_activo);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "bucle_activo"),
                 "set_bucle_activo", "get_bucle_activo");

    ClassDB::bind_method(D_METHOD("set_continuar_entre_escenas", "activo"),
                         &MusicaAmbienteController::set_continuar_entre_escenas);
    ClassDB::bind_method(D_METHOD("get_continuar_entre_escenas"),
                         &MusicaAmbienteController::get_continuar_entre_escenas);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "continuar_entre_escenas"),
                 "set_continuar_entre_escenas", "get_continuar_entre_escenas");

    // Metodos publicos de control seguro de musica
    ClassDB::bind_method(D_METHOD("iniciar_musica"), &MusicaAmbienteController::iniciar_musica);
    ClassDB::bind_method(D_METHOD("detener_musica"), &MusicaAmbienteController::detener_musica);
    ClassDB::bind_method(D_METHOD("establecer_volumen_db", "nuevo_volumen_db"),
                         &MusicaAmbienteController::establecer_volumen_db);
    ClassDB::bind_method(D_METHOD("obtener_volumen_db"),
                         &MusicaAmbienteController::obtener_volumen_db);
    ClassDB::bind_method(D_METHOD("cambiar_pista", "clave", "ruta_res"),
                         &MusicaAmbienteController::cambiar_pista);
    ClassDB::bind_method(D_METHOD("esta_reproduciendo"),
                         &MusicaAmbienteController::esta_reproduciendo);
    ClassDB::bind_method(D_METHOD("_on_audio_finished"),
                         &MusicaAmbienteController::_on_audio_finished);
}

// ============================================================================
// Resolucion de escena actual, AudioStreamPlayer y carga portable
// ============================================================================
String MusicaAmbienteController::obtener_nombre_escena_actual() const {
    if (SceneTree* tree = get_tree()) {
        if (Node* escena = tree->get_current_scene()) {
            String archivo = escena->get_scene_file_path();
            if (!archivo.is_empty()) {
                return archivo;
            }
            return escena->get_name();
        }
    }
    if (Node* padre = get_parent()) {
        return padre->get_name();
    }
    return String("");
}

AudioStreamPlayer* MusicaAmbienteController::resolver_o_crear_reproductor() {
    if (this->reproductor_cache != nullptr) {
        return this->reproductor_cache;
    }

    AudioStreamPlayer* player = nullptr;
    if (!this->audio_player_path.is_empty()) {
        player = Object::cast_to<AudioStreamPlayer>(get_node_or_null(this->audio_player_path));
    }
    if (player == nullptr && get_parent() != nullptr) {
        player = Object::cast_to<AudioStreamPlayer>(get_parent()->get_node_or_null(NodePath("MusicaFondo")));
    }
    if (player == nullptr) {
        player = Object::cast_to<AudioStreamPlayer>(get_node_or_null(NodePath("MusicaFondo")));
    }
    if (player == nullptr) {
        // Respaldo automatico: si la escena no trae AudioStreamPlayer, se crea como hijo
        player = memnew(AudioStreamPlayer);
        player->set_name("MusicaFondo");
        add_child(player);
    }

    this->reproductor_cache = player;
    conectar_senal_bucle(player);
    return player;
}

Ref<AudioStream> MusicaAmbienteController::cargar_stream_portable(const String& ruta_res) const {
    if (ruta_res.is_empty()) {
        return Ref<AudioStream>();
    }

    // 1. Carga estandar de Godot via ResourceLoader (funciona con PCK exportado
    //    y con recursos importados en Windows, macOS y GNU/Linux).
    ResourceLoader* loader = ResourceLoader::get_singleton();
    if (loader != nullptr && loader->exists(ruta_res)) {
        Ref<Resource> res = loader->load(ruta_res);
        Ref<AudioStream> stream = res;
        if (stream.is_valid()) {
            return stream;
        }
    }

    // 2. Respaldo portable si el .ogg aun no tiene .import generado por el editor:
    //    traducimos `res://...` de forma relativa al proyecto con ProjectSettings.
    ProjectSettings* ps = ProjectSettings::get_singleton();
    if (ps != nullptr) {
        String ruta_sistema = ps->globalize_path(ruta_res);
        Ref<AudioStreamOggVorbis> ogg = AudioStreamOggVorbis::load_from_file(ruta_sistema);
        if (ogg.is_valid()) {
            return ogg;
        }
    }

    UtilityFunctions::push_warning(
        String("[MusicaAmbiente] No se pudo cargar la pista de audio: ") + ruta_res
    );
    return Ref<AudioStream>();
}

void MusicaAmbienteController::configurar_bucle_en_stream(const Ref<AudioStream>& stream) const {
    if (stream.is_null()) {
        return;
    }
    // Si el recurso es Ogg Vorbis, activamos el bucle directamente en memoria
    // ademas de respetar la configuracion del importador de Godot.
    AudioStreamOggVorbis* ogg = Object::cast_to<AudioStreamOggVorbis>(stream.ptr());
    if (ogg != nullptr) {
        ogg->set_loop(this->bucle_activo);
    }
}

void MusicaAmbienteController::conectar_senal_bucle(AudioStreamPlayer* player) {
    if (player == nullptr || this->senal_finished_conectada) {
        return;
    }
    Callable cb(this, "_on_audio_finished");
    if (!player->is_connected("finished", cb)) {
        player->connect("finished", cb);
    }
    this->senal_finished_conectada = true;
}

void MusicaAmbienteController::procesar_cola_comandos() {
    AudioStreamPlayer* player = resolver_o_crear_reproductor();
    if (player == nullptr) {
        this->gestor_musica.limpiarColaComandos();
        return;
    }

    // Vaciamos la Designar::DynQueue<ComandoAudioAmbiente> en orden FIFO
    ComandoAudioAmbiente cmd;
    while (this->gestor_musica.extraerSiguienteComando(cmd)) {
        if (cmd.tipo == TipoComandoAudio::AJUSTAR_VOLUMEN) {
            this->volumen_db = cmd.valorDb;
            volumen_compartido_db = cmd.valorDb;
            volumen_compartido_inicializado = true;
            player->set_volume_db(cmd.valorDb);
        } else if (cmd.tipo == TipoComandoAudio::DETENER) {
            reproduccion_detenida_manualmente = true;
            musica_iniciada_en_mapa_nivel = false;
            posicion_reproduccion_compartida = 0.0;
            if (player->is_playing()) {
                player->stop();
            }
        } else if (cmd.tipo == TipoComandoAudio::CAMBIAR_PISTA) {
            String ruta_activa = std_to_gd(this->gestor_musica.getRutaPistaActiva());
            Ref<AudioStream> stream = cargar_stream_portable(ruta_activa);
            if (stream.is_valid()) {
                configurar_bucle_en_stream(stream);
                player->set_stream(stream);
                posicion_reproduccion_compartida = 0.0;
            }
        } else if (cmd.tipo == TipoComandoAudio::INICIAR) {
            reproduccion_detenida_manualmente = false;
            String ruta_activa = std_to_gd(this->gestor_musica.getRutaPistaActiva());
            if (player->get_stream().is_null()) {
                Ref<AudioStream> stream = cargar_stream_portable(ruta_activa);
                if (stream.is_valid()) {
                    configurar_bucle_en_stream(stream);
                    player->set_stream(stream);
                }
            } else {
                configurar_bucle_en_stream(player->get_stream());
            }

            player->set_volume_db(this->gestor_musica.getVolumenActualDb());
            if (player->get_stream().is_valid() && !player->is_playing()) {
                double inicio_seg = 0.0;
                if (this->continuar_entre_escenas && posicion_reproduccion_compartida > 0.0) {
                    double duracion = player->get_stream()->get_length();
                    if (duracion > 0.0 && posicion_reproduccion_compartida < duracion) {
                        inicio_seg = posicion_reproduccion_compartida;
                    }
                }
                player->play(static_cast<float>(inicio_seg));
            }
        }
    }
}

// ============================================================================
// Ciclo de vida Godot 4.7
// ============================================================================
void MusicaAmbienteController::_ready() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Registramos la ruta configurada en el Designar::AVLTree de GestorMusicaAmbiente
    std::string ruta_std = gd_to_std(this->ruta_musica);
    if (!ruta_std.empty()) {
        this->gestor_musica.registrarPista("misterio_fondo", ruta_std, this->volumen_db, this->bucle_activo);
    }
    this->gestor_musica.establecerBucleActivo(this->bucle_activo);

    AudioStreamPlayer* player = resolver_o_crear_reproductor();
    bool ya_sonando = (player != nullptr && player->is_playing());

    // Aplicamos volumen moderado/suave (-14.0 dB por defecto o el ultimo configurado)
    float vol_inicial = volumen_compartido_inicializado ? volumen_compartido_db : this->volumen_db;
    this->gestor_musica.solicitarAjustarVolumen(vol_inicial);

    // Consultamos en Designar::AVLTree si la escena actual es `mapa_nivel` (`MapaNivel.tscn`)
    std::string escena_std = gd_to_std(obtener_nombre_escena_actual());
    bool es_mapa_nivel = this->gestor_musica.esEscenaInicioHabilitada(escena_std);

    if (es_mapa_nivel) {
        // En mapa_nivel: iniciamos la musica si no fue detenida manualmente y
        // evitamos reiniciarla si el AudioStreamPlayer ya esta reproduciendo.
        if (this->reproducir_al_iniciar && !reproduccion_detenida_manualmente) {
            musica_iniciada_en_mapa_nivel = true;
            this->gestor_musica.solicitarIniciarSiNoSuena(escena_std, ya_sonando);
        }
    } else if (!this->solo_iniciar_en_mapa_nivel) {
        // Modo opcional si el desarrollador desactiva `solo_iniciar_en_mapa_nivel`
        if (this->reproducir_al_iniciar && !reproduccion_detenida_manualmente && !ya_sonando) {
            this->gestor_musica.solicitarIniciar("misterio_fondo");
        }
    } else if (this->continuar_entre_escenas && musica_iniciada_en_mapa_nivel && !reproduccion_detenida_manualmente) {
        // En habitaciones posteriores tras haber entrado a mapa_nivel: continua suave sin reiniciar
        if (!ya_sonando) {
            this->gestor_musica.solicitarIniciar("misterio_fondo");
        }
    } else {
        // En escenas previas (MainScene, Comienzo, Sospechosos): no inicia la musica
        if (!this->continuar_entre_escenas) {
            musica_iniciada_en_mapa_nivel = false;
            posicion_reproduccion_compartida = 0.0;
        }
        if (player != nullptr && player->is_playing()) {
            player->stop();
        }
    }

    procesar_cola_comandos();
}

void MusicaAmbienteController::_exit_tree() {
    if (Engine::get_singleton()->is_editor_hint()) {
        return;
    }

    // Guardamos la posicion actual para reanudar sin cortes al cambiar de escena
    if (this->continuar_entre_escenas &&
        this->reproductor_cache != nullptr &&
        this->reproductor_cache->is_playing()) {
        posicion_reproduccion_compartida = static_cast<double>(
            this->reproductor_cache->get_playback_position()
        );
    }
}

// ============================================================================
// API publica para iniciar, detener y ajustar volumen de forma segura
// ============================================================================
void MusicaAmbienteController::iniciar_musica() {
    this->gestor_musica.solicitarIniciar();
    procesar_cola_comandos();
}

void MusicaAmbienteController::detener_musica() {
    this->gestor_musica.solicitarDetener();
    procesar_cola_comandos();
}

void MusicaAmbienteController::establecer_volumen_db(float nuevo_volumen_db) {
    this->gestor_musica.solicitarAjustarVolumen(nuevo_volumen_db);
    procesar_cola_comandos();
}

float MusicaAmbienteController::obtener_volumen_db() const {
    return this->gestor_musica.getVolumenActualDb();
}

bool MusicaAmbienteController::cambiar_pista(const String& clave, const String& ruta_res) {
    std::string clave_std = gd_to_std(clave);
    std::string ruta_std = gd_to_std(ruta_res);
    if (clave_std.empty() || ruta_std.empty()) {
        return false;
    }
    this->gestor_musica.registrarPista(clave_std, ruta_std, this->volumen_db, this->bucle_activo);
    this->gestor_musica.solicitarCambiarPista(clave_std);
    if (this->gestor_musica.estaReproduciendo()) {
        this->gestor_musica.solicitarIniciar(clave_std);
    }
    procesar_cola_comandos();
    return true;
}

bool MusicaAmbienteController::esta_reproduciendo() const {
    if (this->reproductor_cache != nullptr) {
        return this->reproductor_cache->is_playing();
    }
    return this->gestor_musica.estaReproduciendo();
}

void MusicaAmbienteController::_on_audio_finished() {
    // Respaldo de bucle: si la pista termina y el bucle esta activo, vuelve a sonar
    if (!this->bucle_activo || reproduccion_detenida_manualmente) {
        return;
    }
    if (AudioStreamPlayer* player = resolver_o_crear_reproductor()) {
        if (player->get_stream().is_valid()) {
            posicion_reproduccion_compartida = 0.0;
            player->play(0.0f);
        }
    }
}

// ---- Getters / Setters ----
void MusicaAmbienteController::set_audio_player_path(const NodePath& path) {
    this->audio_player_path = path;
}
NodePath MusicaAmbienteController::get_audio_player_path() const {
    return this->audio_player_path;
}

void MusicaAmbienteController::set_ruta_musica(const String& ruta) {
    this->ruta_musica = ruta;
}
String MusicaAmbienteController::get_ruta_musica() const {
    return this->ruta_musica;
}

void MusicaAmbienteController::set_volumen_db(float db) {
    this->volumen_db = db;
    if (is_inside_tree() && !Engine::get_singleton()->is_editor_hint()) {
        establecer_volumen_db(db);
    }
}
float MusicaAmbienteController::get_volumen_db() const {
    return this->volumen_db;
}

void MusicaAmbienteController::set_reproducir_al_iniciar(bool activo) {
    this->reproducir_al_iniciar = activo;
}
bool MusicaAmbienteController::get_reproducir_al_iniciar() const {
    return this->reproducir_al_iniciar;
}

void MusicaAmbienteController::set_solo_iniciar_en_mapa_nivel(bool activo) {
    this->solo_iniciar_en_mapa_nivel = activo;
}
bool MusicaAmbienteController::get_solo_iniciar_en_mapa_nivel() const {
    return this->solo_iniciar_en_mapa_nivel;
}

void MusicaAmbienteController::set_bucle_activo(bool activo) {
    this->bucle_activo = activo;
    this->gestor_musica.establecerBucleActivo(activo);
}
bool MusicaAmbienteController::get_bucle_activo() const {
    return this->bucle_activo;
}

void MusicaAmbienteController::set_continuar_entre_escenas(bool activo) {
    this->continuar_entre_escenas = activo;
}
bool MusicaAmbienteController::get_continuar_entre_escenas() const {
    return this->continuar_entre_escenas;
}
