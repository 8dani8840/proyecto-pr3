#include "structures/CandadoTresLlaves.hpp"

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas
// ============================================================================

DiscoCandado::DiscoCandado() {
    this->indiceDisco = 0;
    this->posicionActual = 0;
    this->simbolos.clear();
}

DiscoCandado::DiscoCandado(int p_indice) {
    this->indiceDisco = p_indice;
    this->posicionActual = 1;
    this->simbolos.clear();
    // Secuencia fija en Designar::DynArray: llave + arana, perfume, calabera, pergamino (sin joya)
    this->simbolos.append(SimboloCandado::LLAVE);
    this->simbolos.append(SimboloCandado::ARANA);
    this->simbolos.append(SimboloCandado::PERFUME);
    this->simbolos.append(SimboloCandado::CALABERA);
    this->simbolos.append(SimboloCandado::PERGAMINO);
}

SimboloCandado DiscoCandado::getSimboloEnOffset(int offset) const {
    if (this->simbolos.is_empty()) {
        return SimboloCandado::LLAVE;
    }
    int n = static_cast<int>(this->simbolos.size());
    int idx = (this->posicionActual + offset) % n;
    if (idx < 0) {
        idx = idx + n;
    }
    return this->simbolos[static_cast<Designar::nat_t>(idx)];
}

MovimientoDiscoCandado::MovimientoDiscoCandado() {
    this->indiceDisco = 0;
    this->delta = 0;
    this->simboloResultante = SimboloCandado::LLAVE;
}

MovimientoDiscoCandado::MovimientoDiscoCandado(int p_disco, int p_delta, SimboloCandado p_simbolo) {
    this->indiceDisco = p_disco;
    this->delta = p_delta;
    this->simboloResultante = p_simbolo;
}

// ============================================================================
// Implementacion de CandadoTresLlaves (DynArray + DynStack de DeSiGNAR)
// ============================================================================

CandadoTresLlaves::CandadoTresLlaves() {
    this->discos.clear();
    this->historialGiros.clear();
    this->resuelto = false;
    this->estadoRng = 1234567u;
}

int CandadoTresLlaves::siguienteAleatorio(int limite) {
    if (limite <= 1) {
        return 0;
    }
    this->estadoRng = this->estadoRng * 1664525u + 1013904223u;
    return static_cast<int>((this->estadoRng >> 8) % static_cast<unsigned int>(limite));
}

void CandadoTresLlaves::inicializar(unsigned int semilla) {
    this->discos.clear();
    this->historialGiros.clear();
    this->resuelto = false;
    this->estadoRng = (semilla == 0u) ? 551133u : semilla;

    for (int i = 0; i < TOTAL_DISCOS; ++i) {
        DiscoCandado d(i);
        // Posicion inicial distinta a 0 (LLAVE) para que el jugador deba girar los discos
        d.posicionActual = 1 + siguienteAleatorio(SIMBOLOS_POR_DISCO - 1);
        this->discos.append(d);
    }

    if (estaAlineadoTresLlaves()) {
        this->discos[0].posicionActual = 2;
    }
}

bool CandadoTresLlaves::girarDisco(int indiceDisco, int delta) {
    if (this->resuelto) {
        return false;
    }
    if (indiceDisco < 0 || indiceDisco >= static_cast<int>(this->discos.size())) {
        return false;
    }

    DiscoCandado& disco = this->discos[static_cast<Designar::nat_t>(indiceDisco)];
    int n = static_cast<int>(disco.simbolos.size());
    if (n <= 0) {
        return false;
    }

    int nuevaPos = (disco.posicionActual + delta) % n;
    if (nuevaPos < 0) {
        nuevaPos = nuevaPos + n;
    }
    disco.posicionActual = nuevaPos;

    SimboloCandado actual = disco.getSimboloEnOffset(0);
    this->historialGiros.push(MovimientoDiscoCandado(indiceDisco, delta, actual));

    if (estaAlineadoTresLlaves()) {
        this->resuelto = true;
    }
    return true;
}

SimboloCandado CandadoTresLlaves::getSimboloCentro(int indiceDisco) const {
    return getSimboloOffset(indiceDisco, 0);
}

SimboloCandado CandadoTresLlaves::getSimboloOffset(int indiceDisco, int offset) const {
    if (indiceDisco < 0 || indiceDisco >= static_cast<int>(this->discos.size())) {
        return SimboloCandado::LLAVE;
    }
    return this->discos[static_cast<Designar::nat_t>(indiceDisco)].getSimboloEnOffset(offset);
}

bool CandadoTresLlaves::estaAlineadoTresLlaves() const {
    if (static_cast<int>(this->discos.size()) < TOTAL_DISCOS) {
        return false;
    }
    for (int i = 0; i < TOTAL_DISCOS; ++i) {
        if (this->discos[static_cast<Designar::nat_t>(i)].getSimboloEnOffset(0) != SimboloCandado::LLAVE) {
            return false;
        }
    }
    return true;
}

bool CandadoTresLlaves::estaResuelto() const {
    return this->resuelto;
}

int CandadoTresLlaves::getTotalGiros() const {
    return static_cast<int>(this->historialGiros.size());
}

std::string CandadoTresLlaves::nombreSimbolo(SimboloCandado simbolo) {
    switch (simbolo) {
        case SimboloCandado::LLAVE:     return "Llave";
        case SimboloCandado::ARANA:     return "Arana";
        case SimboloCandado::PERFUME:   return "Perfume";
        case SimboloCandado::CALABERA:  return "Calabera";
        case SimboloCandado::PERGAMINO: return "Pergamino";
    }
    return "Desconocido";
}
