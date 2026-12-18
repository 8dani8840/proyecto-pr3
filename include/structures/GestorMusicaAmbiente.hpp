#ifndef GESTOR_MUSICA_AMBIENTE_HPP
#define GESTOR_MUSICA_AMBIENTE_HPP

// ============================================================================
// GestorMusicaAmbiente.hpp
// Modulo de dominio 100% C++17 + DeSiGNAR (sin dependencias de Godot) para
// administrar el catalogo de musica de misterio, el volumen en decibelios y
// la cola de comandos de reproduccion de forma multiplataforma (Windows,
// macOS y GNU/Linux).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::AVLTree<PistaAudioAmbiente, CmpPistaAudioAmbiente>:
//        Catalogo balanceado O(log n) de pistas musicales indexadas por clave
//        unica (ej. "misterio_fondo" -> "res://assets/audio/misterio_fondo.ogg").
//   2) Designar::DynArray<std::string>:
//        Arreglo dinamico para exportar las claves de pistas registradas en
//        orden alfabetico hacia el controlador GDExtension.
//   3) Designar::DynQueue<ComandoAudioAmbiente>:
//        Cola FIFO que encola y procesa ordenadamente las peticiones de
//        control (iniciar, detener, ajustar volumen, cambiar pista).
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <queue.hpp>
#include <string>

enum class TipoComandoAudio {
    NINGUNO = 0,
    INICIAR = 1,
    DETENER = 2,
    AJUSTAR_VOLUMEN = 3,
    CAMBIAR_PISTA = 4
};

// Registro de una pista musical almacenada en Designar::AVLTree
struct PistaAudioAmbiente {
    std::string clave;
    std::string rutaRecurso;
    float volumenDefectoDb;
    bool bucle;

    PistaAudioAmbiente();
    PistaAudioAmbiente(const std::string& p_clave,
                       const std::string& p_rutaRecurso,
                       float p_volumenDb,
                       bool p_bucle);
};

// Comparador estricto para Designar::AVLTree<PistaAudioAmbiente>
struct CmpPistaAudioAmbiente {
    bool operator()(const PistaAudioAmbiente& a, const PistaAudioAmbiente& b) const {
        return a.clave < b.clave;
    }
};

// Comando encolado en Designar::DynQueue<ComandoAudioAmbiente>
struct ComandoAudioAmbiente {
    TipoComandoAudio tipo;
    std::string clavePista;
    float valorDb;

    ComandoAudioAmbiente();
    ComandoAudioAmbiente(TipoComandoAudio p_tipo, const std::string& p_clave, float p_valorDb);
};

class GestorMusicaAmbiente {
public:
    static constexpr float VOLUMEN_MIN_DB = -80.0f;
    static constexpr float VOLUMEN_MAX_DB = 6.0f;
    // Volumen moderado/suave por defecto (-14.0 dB) para atmosfera de misterio sin saturar
    static constexpr float VOLUMEN_DEFECTO_DB = -14.0f;

private:
    // Catalogo de pistas en Arbol AVL de DeSiGNAR (O(log n), sin duplicados)
    Designar::AVLTree<PistaAudioAmbiente, CmpPistaAudioAmbiente> catalogoPistas;

    // Arbol AVL de escenas habilitadas para iniciar la musica (por defecto: mapa_nivel)
    Designar::AVLTree<std::string> escenasInicioHabilitado;

    // Cola FIFO de comandos pendientes en DeSiGNAR
    Designar::DynQueue<ComandoAudioAmbiente> colaComandos;

    std::string clavePistaActiva;
    float volumenActualDb;
    bool reproduccionActiva;
    bool bucleActivo;

    static float limitarVolumenDb(float db);
    static std::string normalizarNombreEscena(const std::string& nombreCrudo);
    void registrarPistasPorDefecto();
    void registrarEscenasInicioPorDefecto();

public:
    GestorMusicaAmbiente();
    ~GestorMusicaAmbiente() = default;

    // Registra o actualiza una pista en el AVLTree usando rutas portables res://
    bool registrarPista(const std::string& clave,
                        const std::string& rutaRecurso,
                        float volumenDb,
                        bool bucle);

    // Consulta en O(log n) en el Designar::AVLTree
    const PistaAudioAmbiente* buscarPista(const std::string& clave) const;

    // Registra y consulta escenas habilitadas para iniciar la musica en Designar::AVLTree
    bool registrarEscenaInicio(const std::string& nombreEscena);
    bool esEscenaInicioHabilitada(const std::string& nombreEscena) const;

    // Exporta las claves del catalogo en un Designar::DynArray<std::string>
    Designar::DynArray<std::string> obtenerClavesPistasOrdenadas() const;

    // Encola comandos seguros en Designar::DynQueue
    void solicitarIniciar(const std::string& clave = "");
    void solicitarIniciarSiNoSuena(const std::string& nombreEscena, bool yaSonandoActualmente);
    void solicitarDetener();
    void solicitarAjustarVolumen(float nuevoVolumenDb);
    void solicitarCambiarPista(const std::string& clave);

    // Extrae el siguiente comando FIFO para que MusicaAmbienteController lo aplique en Godot
    bool tieneComandosPendientes() const;
    bool extraerSiguienteComando(ComandoAudioAmbiente& outComando);
    void limpiarColaComandos();

    // Consultas de estado
    std::string getClavePistaActiva() const;
    std::string getRutaPistaActiva() const;
    float getVolumenActualDb() const;
    bool estaReproduciendo() const;
    bool estaBucleActivo() const;
    void establecerBucleActivo(bool activo);
    int getTotalPistas() const;
};

#endif // GESTOR_MUSICA_AMBIENTE_HPP
