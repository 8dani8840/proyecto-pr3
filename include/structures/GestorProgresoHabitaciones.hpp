#ifndef GESTOR_PROGRESO_HABITACIONES_HPP
#define GESTOR_PROGRESO_HABITACIONES_HPP

// ============================================================================
// GestorProgresoHabitaciones.hpp
// Modulo encargado de administrar el estado y desbloqueo secuencial de las
// habitaciones 1 a 5 del juego de misterio usando exclusivamente estructuras
// de datos de la libreria DeSiGNAR (sin std::vector, std::map ni std::set):
//   - Designar::DynArray<EstadoHabitacion>               : catalogo ordenado 1..5
//   - Designar::SeparateChainingHashTable<...>           : busqueda O(1) por ID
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
// Enumeracion del ciclo de vida de cada habitacion en el mapa de nivel.
// ============================================================================
enum class EstadoAccesoHabitacion {
    BLOQUEADA,      // Aun no se puede entrar (falta resolver la habitacion anterior)
    DESBLOQUEADA,   // Disponible para explorar, pero todavia no se han hallado todas las pistas
    RESUELTA        // Investigacion completada; habilita la siguiente habitacion
};

// ============================================================================
// EstadoHabitacion: modelo de dominio para cada habitacion (1 a 5).
// Usa Designar::DLList<std::string> para almacenar las pistas requeridas
// y las pistas ya recolectadas dentro de esa habitacion.
// ============================================================================
struct EstadoHabitacion {
    int id;                                      // Identificador numerico (1..5)
    std::string nombre;                          // Titulo visible en el mapa y HUD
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
// que asocia el ID de habitacion (1..5) con su indice dentro del DynArray.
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
// habitacion desde el mapa de nivel.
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
    // Funcion hash compatible con Designar::SeparateChainingHashTable
    static Designar::nat_t hashIndiceHabitacion(const IndiceHabitacion& reg) {
        return Designar::super_fast_hash(std::to_string(reg.idHabitacion));
    }

    // Catalogo secuencial de habitaciones 1..5 (acceso O(1) por posicion)
    Designar::DynArray<EstadoHabitacion> habitaciones;

    // Indice Hash O(1) de idHabitacion -> posicion en `habitaciones`
    Designar::SeparateChainingHashTable<IndiceHabitacion, CmpIndiceHabitacion> indicePorId;

    // Historial LIFO de habitaciones visitadas por el jugador
    Designar::DynStack<int> historialNavegacion;

    // Cola FIFO de mensajes de retroalimentacion (bloqueos, desbloqueos, progreso)
    Designar::DynQueue<std::string> colaMensajesMapa;

    // Habitacion actualmente activa (0 indica que el jugador esta en el mapa o menu)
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

    // Reinicia el progreso: solo la Habitacion 1 queda desbloqueada; 2..5 bloqueadas
    void reiniciar();

    // Consultas de estado de una habitacion
    bool existeHabitacion(int idHabitacion) const;
    bool estaDesbloqueada(int idHabitacion) const;
    bool estaResuelta(int idHabitacion) const;
    const EstadoHabitacion* obtenerHabitacion(int idHabitacion) const;
    const Designar::DynArray<EstadoHabitacion>& obtenerTodas() const;
    int getHabitacionActual() const;
    void setHabitacionActual(int idHabitacion);

    // Intento de entrada desde el Mapa de Nivel
    ResultadoAccesoHabitacion intentarEntrar(int idHabitacion);

    // Permite registrar dinamicamente que pistas/objetivos requerira una habitacion (1..5)
    bool registrarPistaRequerida(int idHabitacion, const std::string& pistaId);

    // Registro de pistas recolectadas y resolucion secuencial
    // Retorna true si la pista era nueva y se registro en alguna habitacion.
    bool registrarPistaRecolectada(const std::string& pistaId, int* outHabitacionResuelta = nullptr,
                                   int* outHabitacionDesbloqueada = nullptr);

    // Permite resolver explicitamente una habitacion (por ejemplo, al completar su puzzle final)
    bool marcarHabitacionResuelta(int idHabitacion, int* outHabitacionDesbloqueada = nullptr);

    // Cola FIFO de mensajes del mapa
    bool hayMensajesMapa() const;
    std::string extraerMensajeMapa();

    // Pila LIFO de historial de navegacion (retorna una copia en DynArray DeSiGNAR)
    Designar::DynArray<int> obtenerHistorialNavegacion(int maxElementos = 10) const;

    // Helpers de persistencia utilizados por SerializadorProgreso / SaveManager
    bool restaurarEstadoHabitacion(int idHabitacion, EstadoAccesoHabitacion estado,
                                   const Designar::DLList<std::string>& pistasGuardadas);
    void asegurarConsistenciaSecuencial();
    void restaurarHistorialNavegacion(const Designar::DynArray<int>& historialRecientePrimero);
    int obtenerMaximaHabitacionDesbloqueada() const;

    // Utilidad de texto para depuracion o UI
    static std::string estadoAString(EstadoAccesoHabitacion estado);
};

#endif // GESTOR_PROGRESO_HABITACIONES_HPP
