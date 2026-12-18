#ifndef SERIALIZADOR_PROGRESO_HPP
#define SERIALIZADOR_PROGRESO_HPP

// ============================================================================
// SerializadorProgreso.hpp
// Modulo de persistencia en C++17 respaldado 100% por DeSiGNAR.
//
// Define el modelo de instantanea (SnapshotProgreso) que desacopla la logica
// de dominio (GestorProgresoHabitaciones) del almacenamiento fisico en disco
// (SaveManager con godot::FileAccess en user://).
//
// Estructuras de DeSiGNAR utilizadas (sin std::vector, std::map ni std::set):
//   - Designar::DynArray<SnapshotHabitacion> : coleccion ordenada de salas 1..5
//   - Designar::DLList<std::string>          : pistas recolectadas por sala
//   - Designar::DynArray<int>                : historial serializable del DynStack
// ============================================================================

#include "structures/GestorProgresoHabitaciones.hpp"
#include "structures/GestorPistasVisuales.hpp"
#include <array.hpp>
#include <list.hpp>
#include <string>

// ============================================================================
// SnapshotHabitacion: estado persistible de una habitacion individual (1..5).
// ============================================================================
struct SnapshotHabitacion {
    int id;                                           // Identificador 1..5
    EstadoAccesoHabitacion estado;                    // BLOQUEADA, DESBLOQUEADA o RESUELTA
    Designar::DLList<std::string> pistasRecolectadas; // Evidencias halladas en esta sala

    SnapshotHabitacion();
    SnapshotHabitacion(int idHabitacion, EstadoAccesoHabitacion estadoAcceso);
};

// ============================================================================
// SnapshotItemInventario: objeto persistible del inventario (InventarioHash).
// ============================================================================
struct SnapshotItemInventario {
    std::string clave;
    std::string nombre;
    std::string descripcion;
    bool usado;

    SnapshotItemInventario();
    SnapshotItemInventario(const std::string& p_clave,
                           const std::string& p_nombre,
                           const std::string& p_descripcion,
                           bool p_usado = false);
};

// ============================================================================
// SnapshotProgreso: fotografia completa y persistible del avance del jugador.
// ============================================================================
struct SnapshotProgreso {
    int versionFormato;                                 // Version del esquema de guardado (2)
    int habitacionActual;                               // 0 = Mapa, 1..5 = Sala activa
    int maximaHabitacionDesbloqueada;                   // Mayor ID desbloqueado (1..5)
    std::string culpableActualId;                       // Culpable activo ("kael", "alice", "damian")
    Designar::DynArray<SnapshotHabitacion> habitaciones;// Estado de las 5 habitaciones
    Designar::DynArray<int> historialNavegacion;        // Historial de salas visitadas
    Designar::DynArray<PistaVisual> pistasVisuales;     // Pistas acumuladas del AVLTree global (Hab 1..4+)
    Designar::DynArray<SnapshotItemInventario> inventario; // Objetos acumulados del InventarioHash

    SnapshotProgreso();
};

// ============================================================================
// SerializadorProgreso:
// Convierte de forma bidireccional entre GestorProgresoHabitaciones y
// SnapshotProgreso, validando las reglas secuenciales (1 -> 2 -> 3 -> 4 -> 5).
// ============================================================================
class SerializadorProgreso {
public:
    static const int VERSION_ACTUAL = 1;

    // Extrae una instantanea completa desde las estructuras DeSiGNAR del gestor
    static SnapshotProgreso extraerSnapshot(const GestorProgresoHabitaciones& gestor);

    // Aplica una instantanea cargada desde disco sobre el gestor, garantizando
    // integridad secuencial (la habitacion 1 nunca queda bloqueada, y resolver N
    // asegura que N+1 este al menos desbloqueada).
    static bool aplicarSnapshot(GestorProgresoHabitaciones& gestor,
                                const SnapshotProgreso& snapshot);

    // Conversion segura entre EstadoAccesoHabitacion y texto estable para JSON
    static std::string estadoACodigo(EstadoAccesoHabitacion estado);
    static EstadoAccesoHabitacion codigoAEstado(const std::string& codigo);
};

#endif // SERIALIZADOR_PROGRESO_HPP
