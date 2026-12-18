#include "structures/ControladorParpadeoLinterna.hpp"

// ============================================================================
// Implementacion de SegmentoParpadeo con asignaciones explicitas en el cuerpo
// ============================================================================

SegmentoParpadeo::SegmentoParpadeo() {
    this->duracionSegundos = 0.2;
    this->luzApagada = false;
}

SegmentoParpadeo::SegmentoParpadeo(double p_duracion, bool p_luzApagada) {
    this->duracionSegundos = p_duracion;
    this->luzApagada = p_luzApagada;
}

// ============================================================================
// Implementacion de ControladorParpadeoLinterna (100% DeSiGNAR)
// ============================================================================

ControladorParpadeoLinterna::ControladorParpadeoLinterna() {
    this->secuenciaParpadeo.clear();
    this->linternaActiva = false;
    this->tiempoAcumuladoEncendida = 0.0;
    this->faseParpadeoIniciada = false;
    this->avisoFallaEmitido = false;
    this->indiceSegmentoActual = 0;
    this->tiempoEnSegmentoActual = 0.0;
    this->apagadaPorParpadeo = false;

    inicializarSecuenciaDeSiGNAR();
}

void ControladorParpadeoLinterna::inicializarSecuenciaDeSiGNAR() {
    this->secuenciaParpadeo.clear();

    // Patron constante y repetitivo de fallas (true = sin aro de luz / a oscuras,
    // false = luz encendida) en Designar::DynArray a partir de los 10 segundos.
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.24, true));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.16, false));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.36, true));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.55, false));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.28, true));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.14, false));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.42, true));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.60, false));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.22, true));
    this->secuenciaParpadeo.append(SegmentoParpadeo(0.45, false));
}

void ControladorParpadeoLinterna::reiniciar() {
    this->linternaActiva = false;
    this->tiempoAcumuladoEncendida = 0.0;
    this->faseParpadeoIniciada = false;
    this->avisoFallaEmitido = false;
    this->indiceSegmentoActual = 0;
    this->tiempoEnSegmentoActual = 0.0;
    this->apagadaPorParpadeo = false;
}

void ControladorParpadeoLinterna::establecerLinternaActiva(bool activa) {
    if (!activa) {
        reiniciar();
        return;
    }
    if (!this->linternaActiva) {
        this->linternaActiva = true;
        this->tiempoAcumuladoEncendida = 0.0;
        this->faseParpadeoIniciada = false;
        this->avisoFallaEmitido = false;
        this->indiceSegmentoActual = 0;
        this->tiempoEnSegmentoActual = 0.0;
        this->apagadaPorParpadeo = false;
    }
}

bool ControladorParpadeoLinterna::actualizar(double delta) {
    if (!this->linternaActiva || delta <= 0.0 || this->secuenciaParpadeo.is_empty()) {
        this->apagadaPorParpadeo = false;
        return false;
    }

    this->tiempoAcumuladoEncendida = this->tiempoAcumuladoEncendida + delta;

    // Antes de los 10 segundos exactos, la linterna funciona de forma estable
    if (this->tiempoAcumuladoEncendida < UMBRAL_INICIO_PARPADEO_SEG) {
        this->apagadaPorParpadeo = false;
        return false;
    }

    bool recienIniciado = false;
    if (!this->faseParpadeoIniciada) {
        this->faseParpadeoIniciada = true;
        this->indiceSegmentoActual = 0;
        this->tiempoEnSegmentoActual = 0.0;
        this->apagadaPorParpadeo = this->secuenciaParpadeo[0].luzApagada;
        if (!this->avisoFallaEmitido) {
            this->avisoFallaEmitido = true;
            recienIniciado = true;
        }
        return recienIniciado;
    }

    // Avanzamos dentro de la secuencia circular de Designar::DynArray
    this->tiempoEnSegmentoActual = this->tiempoEnSegmentoActual + delta;
    while (this->tiempoEnSegmentoActual >= this->secuenciaParpadeo[this->indiceSegmentoActual].duracionSegundos) {
        this->tiempoEnSegmentoActual =
            this->tiempoEnSegmentoActual - this->secuenciaParpadeo[this->indiceSegmentoActual].duracionSegundos;
        this->indiceSegmentoActual = this->indiceSegmentoActual + 1;
        if (this->indiceSegmentoActual >= this->secuenciaParpadeo.size()) {
            this->indiceSegmentoActual = 0;
        }
    }

    this->apagadaPorParpadeo = this->secuenciaParpadeo[this->indiceSegmentoActual].luzApagada;
    return false;
}

bool ControladorParpadeoLinterna::estaApagadaPorParpadeo() const {
    return this->linternaActiva && this->faseParpadeoIniciada && this->apagadaPorParpadeo;
}

bool ControladorParpadeoLinterna::estaEnFaseParpadeo() const {
    return this->faseParpadeoIniciada;
}

double ControladorParpadeoLinterna::obtenerTiempoEncendida() const {
    return this->tiempoAcumuladoEncendida;
}
