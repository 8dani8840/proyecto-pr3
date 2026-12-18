#ifndef RECONSTRUCTOR_PROGRESO_PREVIO_HPP
#define RECONSTRUCTOR_PROGRESO_PREVIO_HPP

// ============================================================================
// ReconstructorProgresoPrevio.hpp
// Modulo de dominio en C++17 + DeSiGNAR encargado de garantizar que, al cerrar
// y volver a abrir el juego en una habitacion avanzada (por ejemplo habitacion3
// o habitacion4), todas las pistas visuales (Designar::AVLTree) y objetos de
// inventario (Designar::SeparateChainingHashTable) de las habitaciones previas
// ya superadas se restauren de forma consistente y filtradas estrictamente
// por el culpable activo ("kael", "damian" o "alice"), sin mezclar pistas.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - Designar::DynArray<PistaVisual>
//   - Designar::DynArray<SnapshotItemInventario>
// ============================================================================

#include "structures/GestorPistasVisuales.hpp"
#include "structures/SerializadorProgreso.hpp"
#include <array.hpp>
#include <string>

class ReconstructorProgresoPrevio {
public:
    ReconstructorProgresoPrevio();
    ~ReconstructorProgresoPrevio() = default;

    // Genera en un Designar::DynArray UNICAMENTE las pistas visuales de las
    // habitaciones estrictamente anteriores (1 .. habitacionActual - 1),
    // excluyendo siempre la habitacion actual y filtrando por culpable activo.
    static Designar::DynArray<PistaVisual> generarPistasVisualesPrevias(
        int habitacionActual,
        const std::string& culpableId
    );

    // Genera en un Designar::DynArray UNICAMENTE los objetos de inventario de las
    // habitaciones estrictamente anteriores (1 .. habitacionActual - 1),
    // excluyendo siempre la habitacion actual y filtrando por culpable activo.
    static Designar::DynArray<SnapshotItemInventario> generarInventarioPrevio(
        int habitacionActual,
        const std::string& culpableId
    );

    // Determina el limite de habitacion actual de referencia a partir del snapshot
    // guardado para restaurar solo las salas previas (1 .. limite - 1).
    static int determinarHabitacionObjetivoRestauracion(int habitacionActualGuardada,
                                                        int maximaHabitacionDesbloqueada);
};

#endif // RECONSTRUCTOR_PROGRESO_PREVIO_HPP
