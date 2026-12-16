#include "structures/SecuenciaEspejoTocador.hpp"

// ============================================================================
// Implementación de structs auxiliares con asignaciones explícitas
// ============================================================================

ConteoImplemento::ConteoImplemento() {
    this->idImplemento = 0;
    this->cantidad = 0;
}

ConteoImplemento::ConteoImplemento(int p_id, int p_cant) {
    this->idImplemento = p_id;
    this->cantidad = p_cant;
}

bool ConteoImplemento::operator==(const ConteoImplemento& otro) const {
    return this->idImplemento == otro.idImplemento;
}

// ============================================================================
// Implementación de SecuenciaEspejoTocador (DynQueue + DynArray + HashTable)
// ============================================================================

Designar::nat_t SecuenciaEspejoTocador::hashConteo(const ConteoImplemento& c) {
    return static_cast<Designar::nat_t>((c.idImplemento + 1) * 2654435761u);
}

SecuenciaEspejoTocador::SecuenciaEspejoTocador()
    : conteoEsperado(11, CmpConteoImplemento(), &SecuenciaEspejoTocador::hashConteo) {
    this->colaDemostracion.clear();
    this->secuenciaEsperada.clear();
    this->respuestaJugador.clear();
    this->demostracionActiva = false;
    this->completado = false;
    this->fallado = false;
    this->estadoRng = 777123u;
}

int SecuenciaEspejoTocador::siguienteAleatorio(int limite) {
    if (limite <= 1) {
        return 0;
    }
    this->estadoRng = this->estadoRng * 1664525u + 1013904223u;
    return static_cast<int>((this->estadoRng >> 8) % static_cast<unsigned int>(limite));
}

void SecuenciaEspejoTocador::incrementarConteo(ImplementoTocador impl) {
    int id = static_cast<int>(impl);
    ConteoImplemento clave(id, 0);
    if (ConteoImplemento* existente = this->conteoEsperado.search(clave)) {
        existente->cantidad = existente->cantidad + 1;
    } else {
        this->conteoEsperado.insert(ConteoImplemento(id, 1));
    }
}

void SecuenciaEspejoTocador::inicializar(unsigned int semilla, int longitud) {
    this->colaDemostracion.clear();
    this->secuenciaEsperada.clear();
    this->respuestaJugador.clear();
    this->conteoEsperado.clear();

    this->estadoRng = (semilla == 0u) ? 909091u : semilla;
    this->demostracionActiva = true;
    this->completado = false;
    this->fallado = false;

    int total = (longitud < 4) ? 4 : longitud;

    // Generamos la secuencia aleatoria permitiendo repeticiones (orden y cantidad importan)
    for (int i = 0; i < total; ++i) {
        int r = siguienteAleatorio(4);
        ImplementoTocador impl = static_cast<ImplementoTocador>(r);
        this->colaDemostracion.put(impl);
        this->secuenciaEsperada.append(impl);
        incrementarConteo(impl);
    }
}

bool SecuenciaEspejoTocador::haySiguienteEnEspejo() const {
    return !this->colaDemostracion.is_empty();
}

ImplementoTocador SecuenciaEspejoTocador::extraerSiguienteDeEspejo() {
    if (this->colaDemostracion.is_empty()) {
        return ImplementoTocador::PERFUME;
    }
    return this->colaDemostracion.get();
}

void SecuenciaEspejoTocador::finalizarDemostracionEspejo() {
    this->demostracionActiva = false;
}

ResultadoPasoTocador SecuenciaEspejoTocador::registrarSeleccionJugador(ImplementoTocador impl) {
    if (this->demostracionActiva || this->completado || this->fallado) {
        return ResultadoPasoTocador::IGNORADO;
    }

    Designar::nat_t idx = this->respuestaJugador.size();
    if (idx >= this->secuenciaEsperada.size()) {
        this->fallado = true;
        return ResultadoPasoTocador::FALLO;
    }

    // Validamos orden exacto paso por paso contra el Designar::DynArray esperado
    if (this->secuenciaEsperada[idx] != impl) {
        this->fallado = true;
        return ResultadoPasoTocador::FALLO;
    }

    this->respuestaJugador.append(impl);

    if (this->respuestaJugador.size() == this->secuenciaEsperada.size()) {
        this->completado = true;
        return ResultadoPasoTocador::SECUENCIA_COMPLETADA;
    }

    return ResultadoPasoTocador::CORRECTO_CONTINUA;
}

bool SecuenciaEspejoTocador::estaEnDemostracion() const { return this->demostracionActiva; }
bool SecuenciaEspejoTocador::estaCompletado() const { return this->completado; }
bool SecuenciaEspejoTocador::estaFallado() const { return this->fallado; }
int SecuenciaEspejoTocador::getLongitudSecuencia() const { return static_cast<int>(this->secuenciaEsperada.size()); }
int SecuenciaEspejoTocador::getAciertosActuales() const { return static_cast<int>(this->respuestaJugador.size()); }

int SecuenciaEspejoTocador::getCantidadEsperadaDe(ImplementoTocador impl) const {
    ConteoImplemento clave(static_cast<int>(impl), 0);
    Designar::SeparateChainingHashTable<ConteoImplemento, CmpConteoImplemento>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<ConteoImplemento, CmpConteoImplemento>&>(this->conteoEsperado);
    ConteoImplemento* reg = tablaMutable.search(clave);
    return (reg != nullptr) ? reg->cantidad : 0;
}

std::string SecuenciaEspejoTocador::nombreImplemento(ImplementoTocador impl) {
    switch (impl) {
        case ImplementoTocador::PERFUME:     return "Perfume";
        case ImplementoTocador::ARANA:       return "Araña";
        case ImplementoTocador::PINTALABIOS: return "Pintalabios";
        case ImplementoTocador::CALAVERA:    return "Calavera";
    }
    return "Implemento";
}
