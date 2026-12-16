#ifndef GESTOR_PROGRESO_HABITACIONES_HPP
#define GESTOR_PROGRESO_HABITACIONES_HPP

// ============================================================================
// GestorProgresoHabitaciones.hpp
// Módulo encargado de administrar el estado y desbloqueo secuencial de las
// habitaciones 1 a 5 del juego de misterio usando exclusivamente estructuras
// de datos de la librería DeSiGNAR (sin std::vector, std::map ni std::set):
//   - Designar::DynArray<EstadoHabitacion>               : catálogo ordenado 1..5
//   - Designar::SeparateChainingHashTable<...>           : búsqueda O(1) por ID
//   - Designar::DLList<std::string>                      : pistas requeridas y halladas
//   - Designar::DynStack<int>                            : historial LIFO de visitas
//   - Designar::DynQueue<std::string>                    : cola FIFO de feedback al mapa
// ============================================================================

#include <string>
#include <array.hpp>
#include <chainedhash.hpp>
#include <hash.hpp>
#include <list.hpp>
#include <queue.hpp>
#include <stack.hpp>

// ============================================================================
// Enumeración del ciclo de vida de cada habitación en el mapa de nivel.
// ============================================================================
enum class EstadoAccesoHabitacion {
    BLOQUEADA,      // Aún no se puede entrar (falta resolver la habitación anterior)
    DESBLOQUEADA,   // Disponible para explorar, pero todavía no se han hallado todas las pistas
    RESUELTA        // Investigación completada; habilita la siguiente habitación
};

// ============================================================================
// EstadoHabitacion: modelo de dominio para cada habitación (1 a 5).
// Usa Designar::DLList<std::string> para almacenar las pistas requeridas
// y las pistas ya recolectadas dentro de esa habitación.
// ============================================================================
struct EstadoHabitacion {
    int id;                                      // Identificador numérico (1..5)
    std::string nombre;                          // Título visible en el mapa y HUD
    std::string rutaEscena;                      // Ruta de escena en Godot (ej. res://scenes/Habitacion1.tscn)
    EstadoAccesoHabitacion estado;               // BLOQUEADA, DESBLOQUEADA o RESUELTA
    Designar::DLList<std::string> pistasRequeridas;   // IDs de pistas/evidencias necesarias para resolverla
    Designar::DLList<std::string> pistasRecolectadas; // IDs de pistas/evidencias ya obtenidas

    EstadoHabitacion();
    EstadoHabitacion(int idHabitacion, const std::string& nombreHabitacion,
                     const std::string& rutaEscenaGodot, EstadoAccesoHabitacion estadoInicial);

    bool operator==(const EstadoHabitacion& otra) const;

    // Helpers de consulta sobre las listas DeSiGNAR internas
    bool contienePistaRequerida(const std::string& pistaId) const;
    bool contienePistaRecolectada(const std::string& pistaId) const;
    int contarPistasRequeridas() const;
    int contarPistasRecolectadas() const;
};

// ============================================================================
// IndiceHabitacion: registro liviano almacenado en la Tabla Hash de DeSiGNAR
// que asocia el ID de habitación (1..5) con su índice dentro del DynArray.
// ============================================================================
struct IndiceHabitacion {
    int idHabitacion;
    Designar::nat_t indiceArray;

    IndiceHabitacion();
    IndiceHabitacion(int id, Designar::nat_t indice);

    bool operator==(const IndiceHabitacion& otro) const;
};

// ============================================================================
// ResultadoAccesoHabitacion: respuesta estructurada al intentar entrar a una
// habitación desde el mapa de nivel.
// ============================================================================
struct ResultadoAccesoHabitacion {
    bool permitido;
    int idHabitacion;
    std::string rutaEscena;
    std::string mensaje;

    ResultadoAccesoHabitacion();
};

// ============================================================================
// GestorProgresoHabitaciones:
// Controla el progreso secuencial 1 -> 2 -> 3 -> 4 -> 5 con DeSiGNAR.
// ============================================================================
class GestorProgresoHabitaciones {
public:
    static const int TOTAL_HABITACIONES = 5;

    // Comparador de igualdad para la Tabla Hash de DeSiGNAR
    struct CmpIndiceHabitacion {
        bool operator()(const IndiceHabitacion& a, const IndiceHabitacion& b) const {
            return a.idHabitacion == b.idHabitacion;
        }
    };

private:
    // Función hash compatible con Designar::SeparateChainingHashTable
    static Designar::nat_t hashIndiceHabitacion(const IndiceHabitacion& reg) {
        return Designar::super_fast_hash(std::to_string(reg.idHabitacion));
    }

    // Catálogo secuencial de habitaciones 1..5 (acceso O(1) por posición)
    Designar::DynArray<EstadoHabitacion> habitaciones;

    // Índice Hash O(1) de idHabitacion -> posición en `habitaciones`
    Designar::SeparateChainingHashTable<IndiceHabitacion, CmpIndiceHabitacion> indicePorId;

    // Historial LIFO de habitaciones visitadas por el jugador
    Designar::DynStack<int> historialNavegacion;

    // Cola FIFO de mensajes de retroalimentación (bloqueos, desbloqueos, progreso)
    Designar::DynQueue<std::string> colaMensajesMapa;

    // Habitación actualmente activa (0 indica que el jugador está en el mapa o menú)
    int habitacionActual;

    // Helpers internos
    EstadoHabitacion* buscarHabitacion(int idHabitacion);
    const EstadoHabitacion* buscarHabitacion(int idHabitacion) const;
    void agregarMensajeMapa(const std::string& mensaje);
    void registrarHabitacionInterna(const EstadoHabitacion& habitacion);

public:
    GestorProgresoHabitaciones();
    ~GestorProgresoHabitaciones() = default;

    GestorProgresoHabitaciones(const GestorProgresoHabitaciones&) = default;
    GestorProgresoHabitaciones& operator=(const GestorProgresoHabitaciones&) = default;

    // Reinicia el progreso: solo la Habitación 1 queda desbloqueada; 2..5 bloqueadas
    void reiniciar();

    // Consultas de estado de una habitación
    bool existeHabitacion(int idHabitacion) const;
    bool estaDesbloqueada(int idHabitacion) const;
    bool estaResuelta(int idHabitacion) const;
    const EstadoHabitacion* obtenerHabitacion(int idHabitacion) const;
    const Designar::DynArray<EstadoHabitacion>& obtenerTodas() const;
    int getHabitacionActual() const;
    void setHabitacionActual(int idHabitacion);

    // Intento de entrada desde el Mapa de Nivel
    ResultadoAccesoHabitacion intentarEntrar(int idHabitacion);

    // Permite registrar dinámicamente qué pistas/objetivos requerirá una habitación (1..5)
    bool registrarPistaRequerida(int idHabitacion, const std::string& pistaId);

    // Registro de pistas recolectadas y resolución secuencial
    // Retorna true si la pista era nueva y se registró en alguna habitación.
    bool registrarPistaRecolectada(const std::string& pistaId, int* outHabitacionResuelta = nullptr,
                                   int* outHabitacionDesbloqueada = nullptr);

    // Permite resolver explícitamente una habitación (por ejemplo, al completar su puzzle final)
    bool marcarHabitacionResuelta(int idHabitacion, int* outHabitacionDesbloqueada = nullptr);

    // Cola FIFO de mensajes del mapa
    bool hayMensajesMapa() const;
    std::string extraerMensajeMapa();

    // Pila LIFO de historial de navegación (retorna una copia en DynArray DeSiGNAR)
    Designar::DynArray<int> obtenerHistorialNavegacion(int maxElementos = 10) const;

    // Helpers de persistencia utilizados por SerializadorProgreso / SaveManager
    bool restaurarEstadoHabitacion(int idHabitacion, EstadoAccesoHabitacion estado,
                                   const Designar::DLList<std::string>& pistasGuardadas);
    void asegurarConsistenciaSecuencial();
    void restaurarHistorialNavegacion(const Designar::DynArray<int>& historialRecientePrimero);
    int obtenerMaximaHabitacionDesbloqueada() const;

    // Utilidad de texto para depuración o UI
    static std::string estadoAString(EstadoAccesoHabitacion estado);
};

#endif // GESTOR_PROGRESO_HABITACIONES_HPP
