#include "structures/GestorMusicaAmbiente.hpp"

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas en cuerpo
// ============================================================================

PistaAudioAmbiente::PistaAudioAmbiente() {
    this->clave = "";
    this->rutaRecurso = "";
    this->volumenDefectoDb = GestorMusicaAmbiente::VOLUMEN_DEFECTO_DB;
    this->bucle = true;
}

PistaAudioAmbiente::PistaAudioAmbiente(const std::string& p_clave,
                                       const std::string& p_rutaRecurso,
                                       float p_volumenDb,
                                       bool p_bucle) {
    this->clave = p_clave;
    this->rutaRecurso = p_rutaRecurso;
    this->volumenDefectoDb = p_volumenDb;
    this->bucle = p_bucle;
}

ComandoAudioAmbiente::ComandoAudioAmbiente() {
    this->tipo = TipoComandoAudio::NINGUNO;
    this->clavePista = "";
    this->valorDb = GestorMusicaAmbiente::VOLUMEN_DEFECTO_DB;
}

ComandoAudioAmbiente::ComandoAudioAmbiente(TipoComandoAudio p_tipo,
                                           const std::string& p_clave,
                                           float p_valorDb) {
    this->tipo = p_tipo;
    this->clavePista = p_clave;
    this->valorDb = p_valorDb;
}

// ============================================================================
// Implementacion de GestorMusicaAmbiente (AVLTree + DynArray + DynQueue)
// ============================================================================

float GestorMusicaAmbiente::limitarVolumenDb(float db) {
    if (db < VOLUMEN_MIN_DB) {
        return VOLUMEN_MIN_DB;
    }
    if (db > VOLUMEN_MAX_DB) {
        return VOLUMEN_MAX_DB;
    }
    return db;
}

std::string GestorMusicaAmbiente::normalizarNombreEscena(const std::string& nombreCrudo) {
    // Extraemos el nombre base sin ruta ni extension y lo convertimos a minusculas
    // para comparar de forma segura "MapaNivel", "mapa_nivel" o "res://scenes/MapaNivel.tscn".
    std::string base = nombreCrudo;
    std::size_t slash = base.find_last_of("/\\");
    if (slash != std::string::npos) {
        base = base.substr(slash + 1);
    }
    std::size_t punto = base.find_last_of('.');
    if (punto != std::string::npos) {
        base = base.substr(0, punto);
    }
    std::string resultado;
    for (std::size_t i = 0; i < base.size(); ++i) {
        char c = base[i];
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
        if (c != '_' && c != '-' && c != ' ') {
            resultado.push_back(c);
        }
    }
    return resultado;
}

GestorMusicaAmbiente::GestorMusicaAmbiente() {
    this->catalogoPistas.clear();
    this->escenasInicioHabilitado.clear();
    this->colaComandos.clear();
    this->clavePistaActiva = "misterio_fondo";
    this->volumenActualDb = VOLUMEN_DEFECTO_DB;
    this->reproduccionActiva = false;
    this->bucleActivo = true;

    registrarPistasPorDefecto();
    registrarEscenasInicioPorDefecto();
}

void GestorMusicaAmbiente::registrarPistasPorDefecto() {
    // Ruta portable de Godot (res://) valida en Windows, macOS y GNU/Linux
    registrarPista(
        "misterio_fondo",
        "res://assets/audio/misterio_fondo.ogg",
        VOLUMEN_DEFECTO_DB,
        true
    );
}

void GestorMusicaAmbiente::registrarEscenasInicioPorDefecto() {
    // Solo la escena de mapa_nivel (MapaNivel.tscn) inicia la musica de misterio
    registrarEscenaInicio("mapa_nivel");
    registrarEscenaInicio("MapaNivel");
}

bool GestorMusicaAmbiente::registrarEscenaInicio(const std::string& nombreEscena) {
    std::string normalizada = normalizarNombreEscena(nombreEscena);
    if (normalizada.empty()) {
        return false;
    }
    if (this->escenasInicioHabilitado.search(normalizada) != nullptr) {
        return false;
    }
    this->escenasInicioHabilitado.insert(normalizada);
    return true;
}

bool GestorMusicaAmbiente::esEscenaInicioHabilitada(const std::string& nombreEscena) const {
    std::string normalizada = normalizarNombreEscena(nombreEscena);
    if (normalizada.empty()) {
        return false;
    }
    Designar::AVLTree<std::string>& arbolMutable =
        const_cast<Designar::AVLTree<std::string>&>(this->escenasInicioHabilitado);
    return arbolMutable.search(normalizada) != nullptr;
}

bool GestorMusicaAmbiente::registrarPista(const std::string& clave,
                                          const std::string& rutaRecurso,
                                          float volumenDb,
                                          bool bucle) {
    if (clave.empty() || rutaRecurso.empty()) {
        return false;
    }

    float volSeguro = limitarVolumenDb(volumenDb);
    PistaAudioAmbiente busqueda(clave, "", 0.0f, true);
    PistaAudioAmbiente* existente = this->catalogoPistas.search(busqueda);
    if (existente != nullptr) {
        existente->rutaRecurso = rutaRecurso;
        existente->volumenDefectoDb = volSeguro;
        existente->bucle = bucle;
        return false;
    }

    this->catalogoPistas.insert(PistaAudioAmbiente(clave, rutaRecurso, volSeguro, bucle));
    return true;
}

const PistaAudioAmbiente* GestorMusicaAmbiente::buscarPista(const std::string& clave) const {
    if (clave.empty()) {
        return nullptr;
    }
    PistaAudioAmbiente busqueda(clave, "", 0.0f, true);
    Designar::AVLTree<PistaAudioAmbiente, CmpPistaAudioAmbiente>& arbolMutable =
        const_cast<Designar::AVLTree<PistaAudioAmbiente, CmpPistaAudioAmbiente>&>(this->catalogoPistas);
    return arbolMutable.search(busqueda);
}

Designar::DynArray<std::string> GestorMusicaAmbiente::obtenerClavesPistasOrdenadas() const {
    Designar::DynArray<std::string> resultado;
    for (Designar::AVLTree<PistaAudioAmbiente, CmpPistaAudioAmbiente>::InorderIterator it(this->catalogoPistas);
         it.has_current(); it.next()) {
        resultado.append(it.get_current().clave);
    }
    return resultado;
}

void GestorMusicaAmbiente::solicitarIniciar(const std::string& clave) {
    std::string objetivo = clave.empty() ? this->clavePistaActiva : clave;
    if (buscarPista(objetivo) == nullptr) {
        objetivo = "misterio_fondo";
    }
    this->clavePistaActiva = objetivo;
    this->reproduccionActiva = true;
    this->colaComandos.put(ComandoAudioAmbiente(
        TipoComandoAudio::INICIAR, this->clavePistaActiva, this->volumenActualDb
    ));
}

void GestorMusicaAmbiente::solicitarIniciarSiNoSuena(const std::string& nombreEscena,
                                                     bool yaSonandoActualmente) {
    // Solo inicia la musica cuando la escena pertenece al AVLTree de mapa_nivel
    // y evita reiniciarla si el reproductor ya esta sonando.
    if (!esEscenaInicioHabilitada(nombreEscena)) {
        return;
    }
    if (yaSonandoActualmente) {
        this->reproduccionActiva = true;
        return;
    }
    solicitarIniciar("misterio_fondo");
}

void GestorMusicaAmbiente::solicitarDetener() {
    this->reproduccionActiva = false;
    this->colaComandos.put(ComandoAudioAmbiente(
        TipoComandoAudio::DETENER, this->clavePistaActiva, this->volumenActualDb
    ));
}

void GestorMusicaAmbiente::solicitarAjustarVolumen(float nuevoVolumenDb) {
    this->volumenActualDb = limitarVolumenDb(nuevoVolumenDb);
    this->colaComandos.put(ComandoAudioAmbiente(
        TipoComandoAudio::AJUSTAR_VOLUMEN, this->clavePistaActiva, this->volumenActualDb
    ));
}

void GestorMusicaAmbiente::solicitarCambiarPista(const std::string& clave) {
    if (buscarPista(clave) == nullptr) {
        return;
    }
    this->clavePistaActiva = clave;
    this->colaComandos.put(ComandoAudioAmbiente(
        TipoComandoAudio::CAMBIAR_PISTA, this->clavePistaActiva, this->volumenActualDb
    ));
}

bool GestorMusicaAmbiente::tieneComandosPendientes() const {
    return !this->colaComandos.is_empty();
}

bool GestorMusicaAmbiente::extraerSiguienteComando(ComandoAudioAmbiente& outComando) {
    if (this->colaComandos.is_empty()) {
        outComando = ComandoAudioAmbiente();
        return false;
    }
    outComando = this->colaComandos.get();
    return true;
}

void GestorMusicaAmbiente::limpiarColaComandos() {
    this->colaComandos.clear();
}

std::string GestorMusicaAmbiente::getClavePistaActiva() const {
    return this->clavePistaActiva;
}

std::string GestorMusicaAmbiente::getRutaPistaActiva() const {
    const PistaAudioAmbiente* pista = buscarPista(this->clavePistaActiva);
    if (pista != nullptr) {
        return pista->rutaRecurso;
    }
    return "res://assets/audio/misterio_fondo.ogg";
}

float GestorMusicaAmbiente::getVolumenActualDb() const {
    return this->volumenActualDb;
}

bool GestorMusicaAmbiente::estaReproduciendo() const {
    return this->reproduccionActiva;
}

bool GestorMusicaAmbiente::estaBucleActivo() const {
    return this->bucleActivo;
}

void GestorMusicaAmbiente::establecerBucleActivo(bool activo) {
    this->bucleActivo = activo;
}

int GestorMusicaAmbiente::getTotalPistas() const {
    return static_cast<int>(this->catalogoPistas.size());
}
