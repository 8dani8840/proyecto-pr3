#include "structures/ValidadorUsoLinterna.hpp"

// ============================================================================
// Implementacion de ResultadoValidacionLinterna (asignaciones explicitas)
// ============================================================================

ResultadoValidacionLinterna::ResultadoValidacionLinterna() {
    this->permitido = false;
    this->mensaje = "";
}

ResultadoValidacionLinterna::ResultadoValidacionLinterna(bool p_permitido, const std::string& p_mensaje) {
    this->permitido = p_permitido;
    this->mensaje = p_mensaje;
}

// ============================================================================
// Implementacion de ValidadorUsoLinterna (DeSiGNAR AVLTree + DynQueue)
// ============================================================================

ValidadorUsoLinterna::ValidadorUsoLinterna() {
    this->habitacionesPermitidasAVL.clear();
    this->colaAvisosBloqueo.clear();
    this->mensajeBloqueo =
        "La linterna permanece bloqueada en esta estancia. Solo podras usarla en la habitacion donde la necesites.";
    this->mensajeAvisoFaltante =
        "Aun no puedes encender la linterna; primero necesitas hallar el aviso en esta habitacion.";

    reiniciarPorDefecto();
}

void ValidadorUsoLinterna::reiniciarPorDefecto() {
    this->habitacionesPermitidasAVL.clear();
    this->colaAvisosBloqueo.clear();

    // Unicamente habitacion3 (pasillos oscuros) requiere el modo `detective_con_linterna`
    registrarHabitacionPermitida(3);
}

void ValidadorUsoLinterna::registrarHabitacionPermitida(int roomId) {
    if (this->habitacionesPermitidasAVL.search(roomId) == nullptr) {
        this->habitacionesPermitidasAVL.insert(roomId);
    }
}

bool ValidadorUsoLinterna::esHabitacionPermitida(int roomId) const {
    Designar::AVLTree<int>& arbolMutable =
        const_cast<Designar::AVLTree<int>&>(this->habitacionesPermitidasAVL);
    return arbolMutable.search(roomId) != nullptr;
}

ResultadoValidacionLinterna ValidadorUsoLinterna::validarUsoEnHabitacion(int roomId,
                                                                         bool avisoEncontradoHab3) {
    if (!esHabitacionPermitida(roomId)) {
        this->colaAvisosBloqueo.put(this->mensajeBloqueo);
        return ResultadoValidacionLinterna(false, this->mensajeBloqueo);
    }

    if (roomId == 3 && !avisoEncontradoHab3) {
        this->colaAvisosBloqueo.put(this->mensajeAvisoFaltante);
        return ResultadoValidacionLinterna(false, this->mensajeAvisoFaltante);
    }

    return ResultadoValidacionLinterna(true, "");
}

bool ValidadorUsoLinterna::hayAvisoPendiente() const {
    return !this->colaAvisosBloqueo.is_empty();
}

std::string ValidadorUsoLinterna::extraerSiguienteAviso() {
    if (this->colaAvisosBloqueo.is_empty()) {
        return "";
    }
    return this->colaAvisosBloqueo.get();
}

std::string ValidadorUsoLinterna::getMensajeBloqueo() const {
    return this->mensajeBloqueo;
}
