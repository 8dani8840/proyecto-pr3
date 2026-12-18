#include "structures/ReconstructorProgresoPrevio.hpp"

// ============================================================================
// Constructor con cuerpo explicito
// ============================================================================

ReconstructorProgresoPrevio::ReconstructorProgresoPrevio() {
    // Clase de utilidad sin estado mutable
}

int ReconstructorProgresoPrevio::determinarHabitacionObjetivoRestauracion(
    int habitacionActualGuardada,
    int maximaHabitacionDesbloqueada) {
    // Si hay una habitacion actual valida (ej. 3), restauramos estrictamente
    // las habitaciones anteriores a esa sala (1 y 2). Si el jugador cerro
    // estando en el mapa (0), usamos la maxima habitacion desbloqueada como
    // sala actual de avance para restaurar unicamente sus salas previas.
    if (habitacionActualGuardada > 0) {
        return habitacionActualGuardada;
    }
    if (maximaHabitacionDesbloqueada > 0) {
        return maximaHabitacionDesbloqueada;
    }
    return 1;
}

// ============================================================================
// Reconstruccion de pistas visuales previas filtradas por culpable (DeSiGNAR)
// ============================================================================

Designar::DynArray<PistaVisual> ReconstructorProgresoPrevio::generarPistasVisualesPrevias(
    int hastaHabitacionExclusiva,
    const std::string& culpableId) {
    Designar::DynArray<PistaVisual> pistas;

    // Habitacion 1 (pista principal segun culpable + daga general)
    if (hastaHabitacionExclusiva > 1) {
        if (culpableId == "kael") {
            pistas.append(PistaVisual(
                "picaporte",
                "res://assets/picaporte.png",
                "Picaporte oculto encontrado en la Habitacion 1."
            ));
        } else if (culpableId == "alice") {
            pistas.append(PistaVisual(
                "jarron",
                "res://assets/jarron.png",
                "Jarron oculto encontrado en la Habitacion 1."
            ));
        } else {
            pistas.append(PistaVisual(
                "Copa y anillo brillante",
                "res://assets/pista1.png",
                "Copa caida con liquido morado y un anillo brillante hallados en la Habitacion 1."
            ));
        }
        pistas.append(PistaVisual(
            "Daga",
            "res://assets/daga.png",
            "Daga obtenida al abrir el cofre oculto en la Habitacion 1."
        ));
    }

    // Habitacion 2 - habitacion biblioteca (estrictamente filtrada por culpable)
    if (hastaHabitacionExclusiva > 2) {
        if (culpableId == "damian") {
            pistas.append(PistaVisual(
                "foto",
                "res://assets/foto.png",
                "Fotografia reconstruida en habitacion biblioteca (Habitacion 2)."
            ));
            pistas.append(PistaVisual(
                "carta",
                "res://assets/carta.png",
                "Carta armada en habitacion biblioteca (Habitacion 2)."
            ));
        } else if (culpableId == "alice") {
            pistas.append(PistaVisual(
                "Frase",
                "res://assets/Frase.png",
                "Frase reconstruida en habitacion biblioteca (Habitacion 2)."
            ));
            pistas.append(PistaVisual(
                "herencia",
                "res://assets/herencia.png",
                "Documento de herencia reconstruido en habitacion biblioteca (Habitacion 2)."
            ));
        } else if (culpableId == "kael") {
            pistas.append(PistaVisual(
                "nota",
                "res://assets/nota.png",
                "Nota armada en habitacion biblioteca (Habitacion 2)."
            ));
            pistas.append(PistaVisual(
                "mapa_joyas",
                "res://assets/mapa_joyas.png",
                "Mapa de joyas reconstruido en habitacion biblioteca (Habitacion 2)."
            ));
        }
    }

    // Habitacion 3 - pasillos oscuros (estrictamente filtrada por culpable)
    if (hastaHabitacionExclusiva > 3) {
        if (culpableId == "damian") {
            pistas.append(PistaVisual(
                "reloj",
                "res://assets/reloj.png",
                "Reloj detenido hallado en los pasillos de la Habitacion 3."
            ));
            pistas.append(PistaVisual(
                "perfume",
                "res://assets/perfume.png",
                "Frasco de perfume hallado en los pasillos de la Habitacion 3."
            ));
            pistas.append(PistaVisual(
                "huellas",
                "res://assets/huellas.png",
                "Huellas ocultas reveladas tras vencer el minijuego de memoria en la Habitacion 3."
            ));
        } else if (culpableId == "alice") {
            pistas.append(PistaVisual(
                "cinta de cabello",
                "res://assets/cinta.png",
                "Cinta de cabello hallada en los pasillos de la Habitacion 3."
            ));
            pistas.append(PistaVisual(
                "Guante",
                "res://assets/Guante.png",
                "Guante hallado oculto en los pasillos de la Habitacion 3."
            ));
            pistas.append(PistaVisual(
                "instantanea",
                "res://assets/instantanea.png",
                "pista encontrada foto Damian y Alice de pequenios"
            ));
        } else if (culpableId == "kael") {
            pistas.append(PistaVisual(
                "cinta de cabello",
                "res://assets/cinta.png",
                "Cinta de cabello hallada en los pasillos de la Habitacion 3."
            ));
            pistas.append(PistaVisual(
                "huellas",
                "res://assets/huellas.png",
                "Huellas ocultas reveladas en los pasillos de la Habitacion 3."
            ));
        }
    }

    // Habitacion 4 - dormitorio (estrictamente filtrada por culpable)
    if (hastaHabitacionExclusiva > 4) {
        if (culpableId == "damian") {
            pistas.append(PistaVisual(
                "vestido de novia",
                "res://assets/vestido.png",
                "encontraste la pista: vestido de novia"
            ));
            pistas.append(PistaVisual(
                "cinta de cabello",
                "res://assets/cinta.png",
                "Cinta de cabello encontrada oculta en la Habitacion 4."
            ));
            pistas.append(PistaVisual(
                "diario",
                "res://assets/diario_damian.png",
                "Diario descubierto tras replicar la secuencia del espejo del tocador."
            ));
        } else if (culpableId == "alice") {
            pistas.append(PistaVisual(
                "amenazas",
                "res://assets/amenazas.png",
                "Notas de amenazas halladas ocultas en la Habitacion 4."
            ));
            pistas.append(PistaVisual(
                "retrato",
                "res://assets/retrato.png",
                "Retrato oculto en la pared de la Habitacion 4, restaurado con enfoque, color y sintonia."
            ));
        } else if (culpableId == "kael") {
            pistas.append(PistaVisual(
                "diario",
                "res://assets/diario_kael.png",
                "Diario oculto encontrado en la Habitacion 4."
            ));
            pistas.append(PistaVisual(
                "cofre_llave",
                "res://assets/cofre_llave.png",
                "Indicio sobre el cofre cerrado con llave en la Habitacion 4."
            ));
            pistas.append(PistaVisual(
                "joya",
                "res://assets/joya_kael.png",
                "Joya hallada dentro del cofre tras abrir el candado."
            ));
        }
    }

    return pistas;
}

// ============================================================================
// Reconstruccion de inventario previo filtrado por culpable (DeSiGNAR)
// ============================================================================

Designar::DynArray<SnapshotItemInventario> ReconstructorProgresoPrevio::generarInventarioPrevio(
    int hastaHabitacionExclusiva,
    const std::string& culpableId) {
    Designar::DynArray<SnapshotItemInventario> items;

    // Habitacion 1: poder oportunidad
    if (hastaHabitacionExclusiva > 1) {
        items.append(SnapshotItemInventario(
            "oportunidad",
            "Oportunidad",
            "Poder especial hallado en la Habitacion 1. Guardado para habitacion3.",
            false
        ));
    }

    // Habitacion 2 (habitacion biblioteca): linterna y segunda oportunidad
    if (hastaHabitacionExclusiva > 2) {
        items.append(SnapshotItemInventario(
            "linterna",
            "Linterna",
            "Linterna encontrada en habitacion biblioteca. Permite iluminar zonas oscuras.",
            false
        ));
        items.append(SnapshotItemInventario(
            "oportunidad_hab2",
            "Oportunidad",
            "Poder especial hallado en habitacion biblioteca. Guardado para habitacion3.",
            false
        ));
    }

    // Habitacion 3: aviso general y llave exclusiva de Kael
    if (hastaHabitacionExclusiva > 3) {
        items.append(SnapshotItemInventario(
            "aviso",
            "aviso",
            "Si la pista quieres hallar, la oscuridad debes alumbrar.",
            false
        ));
        if (culpableId == "kael") {
            items.append(SnapshotItemInventario(
                "llave",
                "llave",
                "Llave recuperada del minijuego de memoria. Usala en el cofre de la Habitacion 4.",
                false
            ));
        }
    }

    return items;
}
