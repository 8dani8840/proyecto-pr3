#include "structures/SerializadorProgreso.hpp"

// ============================================================================
// Constructores con asignaciones explicitas en el cuerpo
// ============================================================================

SnapshotHabitacion::SnapshotHabitacion() {
    this->id = 0;
    this->estado = EstadoAccesoHabitacion::BLOQUEADA;
    this->pistasRecolectadas.clear();
}

SnapshotHabitacion::SnapshotHabitacion(int idHabitacion, EstadoAccesoHabitacion estadoAcceso) {
    this->id = idHabitacion;
    this->estado = estadoAcceso;
    this->pistasRecolectadas.clear();
}

SnapshotItemInventario::SnapshotItemInventario() {
    this->clave = "";
    this->nombre = "";
    this->descripcion = "";
    this->usado = false;
}

SnapshotItemInventario::SnapshotItemInventario(const std::string& p_clave,
                                               const std::string& p_nombre,
                                               const std::string& p_descripcion,
                                               bool p_usado) {
    this->clave = p_clave;
    this->nombre = p_nombre;
    this->descripcion = p_descripcion;
    this->usado = p_usado;
}

SnapshotProgreso::SnapshotProgreso() {
    this->versionFormato = SerializadorProgreso::VERSION_ACTUAL;
    this->habitacionActual = 0;
    this->maximaHabitacionDesbloqueada = 1;
    this->culpableActualId = "";
    this->habitaciones.clear();
    this->historialNavegacion.clear();
    this->pistasVisuales.clear();
    this->inventario.clear();
}

// ============================================================================
// SerializadorProgreso - Conversion bidireccional con DeSiGNAR
// ============================================================================

std::string SerializadorProgreso::estadoACodigo(EstadoAccesoHabitacion estado) {
    switch (estado) {
        case EstadoAccesoHabitacion::BLOQUEADA:
            return "BLOQUEADA";
        case EstadoAccesoHabitacion::DESBLOQUEADA:
            return "DESBLOQUEADA";
        case EstadoAccesoHabitacion::RESUELTA:
            return "RESUELTA";
    }
    return "BLOQUEADA";
}

EstadoAccesoHabitacion SerializadorProgreso::codigoAEstado(const std::string& codigo) {
    if (codigo == "RESUELTA") {
        return EstadoAccesoHabitacion::RESUELTA;
    }
    if (codigo == "DESBLOQUEADA") {
        return EstadoAccesoHabitacion::DESBLOQUEADA;
    }
    return EstadoAccesoHabitacion::BLOQUEADA;
}

SnapshotProgreso SerializadorProgreso::extraerSnapshot(const GestorProgresoHabitaciones& gestor) {
    SnapshotProgreso snap;
    snap.versionFormato = VERSION_ACTUAL;
    snap.habitacionActual = gestor.getHabitacionActual();
    snap.maximaHabitacionDesbloqueada = 1;

    // Recorremos el DynArray de habitaciones 1..5 almacenado en DeSiGNAR
    const Designar::DynArray<EstadoHabitacion>& todas = gestor.obtenerTodas();
    for (Designar::nat_t i = 0; i < todas.size(); ++i) {
        const EstadoHabitacion& hab = todas[i];

        SnapshotHabitacion item(hab.id, hab.estado);

        // Copiamos la DLList de pistas recolectadas de esta habitacion
        for (Designar::DLList<std::string>::Iterator it(hab.pistasRecolectadas);
             it.has_current(); it.next()) {
            item.pistasRecolectadas.append(it.get_current());
        }

        if (hab.estado == EstadoAccesoHabitacion::DESBLOQUEADA ||
            hab.estado == EstadoAccesoHabitacion::RESUELTA) {
            if (hab.id > snap.maximaHabitacionDesbloqueada) {
                snap.maximaHabitacionDesbloqueada = hab.id;
            }
        }

        snap.habitaciones.append(item);
    }

    // Copiamos el historial reciente del DynStack (hasta 20 entradas) en un DynArray
    snap.historialNavegacion = gestor.obtenerHistorialNavegacion(20);
    return snap;
}

bool SerializadorProgreso::aplicarSnapshot(GestorProgresoHabitaciones& gestor,
                                           const SnapshotProgreso& snapshot) {
    // Partimos siempre de una configuracion limpia (habitacion 1 desbloqueada, 2..5 bloqueadas)
    gestor.reiniciar();

    if (snapshot.habitaciones.is_empty()) {
        return false;
    }

    // 1. Restaurar estado y pistas recolectadas de cada habitacion presente en el snapshot
    for (Designar::nat_t i = 0; i < snapshot.habitaciones.size(); ++i) {
        const SnapshotHabitacion& item = snapshot.habitaciones[i];
        if (!gestor.existeHabitacion(item.id)) {
            continue;
        }

        // Aplicamos estado y lista DLList de pistas mediante el metodo dedicado del gestor
        gestor.restaurarEstadoHabitacion(item.id, item.estado, item.pistasRecolectadas);
    }

    // 2. Garantizar consistencia secuencial (1 siempre desbloqueada; si N resuelta -> N+1 desbloqueada)
    gestor.asegurarConsistenciaSecuencial();

    // 3. Restaurar historial LIFO (DynStack) preservando el orden cronologico
    gestor.restaurarHistorialNavegacion(snapshot.historialNavegacion);

    // 4. Restaurar la habitacion actual solo si existe y esta desbloqueada; si no, volver al mapa (0)
    if (snapshot.habitacionActual > 0 && gestor.estaDesbloqueada(snapshot.habitacionActual)) {
        gestor.setHabitacionActual(snapshot.habitacionActual);
    } else {
        gestor.setHabitacionActual(0);
    }

    return true;
}
