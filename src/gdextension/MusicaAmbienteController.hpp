#ifndef MUSICA_AMBIENTE_CONTROLLER_HPP
#define MUSICA_AMBIENTE_CONTROLLER_HPP

// ============================================================================
// MusicaAmbienteController.hpp
// Controlador GDExtension (C++17, Godot 4.7) para reproducir y controlar la
// musica de misterio en bucle desde `res://assets/audio/misterio_fondo.ogg`
// usando un nodo `AudioStreamPlayer`, sin GDScript y compatible con Windows,
// macOS y GNU/Linux (usando exclusivamente rutas portables `res://`).
//
// Estructuras de DeSiGNAR utilizadas (a traves de GestorMusicaAmbiente):
//   - Designar::AVLTree<PistaAudioAmbiente>: catalogo de pistas O(log n).
//   - Designar::DynArray<std::string>: listado ordenado de claves de pistas.
//   - Designar::DynQueue<ComandoAudioAmbiente>: cola FIFO de comandos de audio.
//
// Que revisar en la escena de mapa_nivel (`MapaNivel.tscn`) y en AudioStreamPlayer:
//   1) Nodo `MusicaFondo` (AudioStreamPlayer) hijo directo de `MapaNivel`:
//        - `autoplay`  = false (el inicio lo controla C++17 para evitar reinicios).
//        - `volume_db` = -14.0 (volumen moderado/suave que no satura ni tapa el ambiente).
//        - `bus`       = "Master" (o un bus "Music" si se crea en Audio -> Bus Layout).
//   2) Nodo `MusicaAmbienteController` hijo directo de `MapaNivel`:
//        - `audio_player_path`        = NodePath("../MusicaFondo")
//        - `ruta_musica`              = "res://assets/audio/misterio_fondo.ogg"
//        - `volumen_db`               = -14.0 (configurable entre -80.0 y +6.0 dB)
//        - `solo_iniciar_en_mapa_nivel` = true
//        - `reproducir_al_iniciar`    = true (solo en MapaNivel.tscn; false en Menu/Comienzo)
//        - `bucle_activo`             = true
//        - `continuar_entre_escenas`  = true (mantiene la musica sin reiniciar al navegar)
//
// Como activar el bucle (Loop) en el importador de Godot 4.7:
//   1) En el panel Sistema de Archivos (FileSystem), selecciona
//      `res://assets/audio/misterio_fondo.ogg`.
//   2) Abre la pestana "Importar" (Import) junto a "Escena".
//   3) Marca la casilla "Bucle" / "Loop" en las opciones de Ogg Vorbis.
//   4) Haz clic en "Reimportar" (Reimport) para guardar el .import.
//   Nota: ademas, este controlador activa `set_loop(true)` por codigo sobre
//   `AudioStreamOggVorbis` y conecta la senal `finished` como respaldo.
// ============================================================================

#include "structures/GestorMusicaAmbiente.hpp"
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/string.hpp>

class MusicaAmbienteController : public godot::Node {
    GDCLASS(MusicaAmbienteController, godot::Node)

private:
    godot::NodePath audio_player_path;
    godot::String ruta_musica;
    float volumen_db;
    bool reproducir_al_iniciar;
    bool solo_iniciar_en_mapa_nivel;
    bool bucle_activo;
    bool continuar_entre_escenas;

    // Gestor de dominio 100% C++17 + DeSiGNAR (AVLTree + DynArray + DynQueue)
    GestorMusicaAmbiente gestor_musica;
    godot::AudioStreamPlayer* reproductor_cache;
    bool senal_finished_conectada;

    // Estado de continuidad entre cambios de escena: la musica solo se activa
    // al entrar en mapa_nivel y luego continua sin reiniciarse desde 0.0s.
    static double posicion_reproduccion_compartida;
    static bool musica_iniciada_en_mapa_nivel;
    static bool reproduccion_detenida_manualmente;
    static float volumen_compartido_db;
    static bool volumen_compartido_inicializado;

    godot::String obtener_nombre_escena_actual() const;
    godot::AudioStreamPlayer* resolver_o_crear_reproductor();
    godot::Ref<godot::AudioStream> cargar_stream_portable(const godot::String& ruta_res) const;
    void configurar_bucle_en_stream(const godot::Ref<godot::AudioStream>& stream) const;
    void conectar_senal_bucle(godot::AudioStreamPlayer* player);
    void procesar_cola_comandos();

protected:
    static void _bind_methods();

public:
    MusicaAmbienteController();
    ~MusicaAmbienteController() override = default;

    void _ready() override;
    void _exit_tree() override;

    // Metodos publicos para controlar la musica de misterio de forma segura
    void iniciar_musica();
    void detener_musica();
    void establecer_volumen_db(float nuevo_volumen_db);
    float obtener_volumen_db() const;
    bool cambiar_pista(const godot::String& clave, const godot::String& ruta_res);
    bool esta_reproduciendo() const;

    // Callback de respaldo conectado a la senal `finished` del AudioStreamPlayer
    void _on_audio_finished();

    // Getters / Setters exportados al Inspector de Godot 4.7
    void set_audio_player_path(const godot::NodePath& path);
    godot::NodePath get_audio_player_path() const;

    void set_ruta_musica(const godot::String& ruta);
    godot::String get_ruta_musica() const;

    void set_volumen_db(float db);
    float get_volumen_db() const;

    void set_reproducir_al_iniciar(bool activo);
    bool get_reproducir_al_iniciar() const;

    void set_solo_iniciar_en_mapa_nivel(bool activo);
    bool get_solo_iniciar_en_mapa_nivel() const;

    void set_bucle_activo(bool activo);
    bool get_bucle_activo() const;

    void set_continuar_entre_escenas(bool activo);
    bool get_continuar_entre_escenas() const;
};

#endif // MUSICA_AMBIENTE_CONTROLLER_HPP
