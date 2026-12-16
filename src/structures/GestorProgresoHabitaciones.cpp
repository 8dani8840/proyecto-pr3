#include "structures/GestorProgresoHabitaciones.hpp"

// ============================================================================
// Implementación de EstadoHabitacion
// ============================================================================

EstadoHabitacion::EstadoHabitacion() {
    this->id = 0;
    this->nombre = "";
    this->rutaEscena = "";
    this->estado = EstadoAccesoHabitacion::BLOQUEADA;
    this->pistasRequeridas.clear();
    this->pistasRecolectadas.clear();
}

EstadoHabitacion::EstadoHabitacion(int idHabitacion, const std::string& nombreHabitacion,
                                   const std::string& rutaEscenaGodot,
                                   EstadoAccesoHabitacion estadoInicial) {
    this->id = idHabitacion;
    this->nombre = nombreHabitacion;
    this->rutaEscena = rutaEscenaGodot;
    this->estado = estadoInicial;
    this->pistasRequeridas.clear();
    this->pistasRecolectadas.clear();
}

bool EstadoHabitacion::operator==(const EstadoHabitacion& otra) const {
    return this->id == otra.id;
}

bool EstadoHabitacion::contienePistaRequerida(const std::string& pistaId) const {
    // Recorremos la lista doblemente enlazada de DeSiGNAR (DLList)
    for (Designar::DLList<std::string>::Iterator it(this->pistasRequeridas);
         it.has_current(); it.next()) {
        if (it.get_current() == pistaId) {
            return true;
        }
    }
    return false;
}

bool EstadoHabitacion::contienePistaRecolectada(const std::string& pistaId) const {
    // Recorremos la lista doblemente enlazada de pistas ya halladas
    for (Designar::DLList<std::string>::Iterator it(this->pistasRecolectadas);
         it.has_current(); it.next()) {
        if (it.get_current() == pistaId) {
            return true;
        }
    }
    return false;
}

int EstadoHabitacion::contarPistasRequeridas() const {
    return static_cast<int>(this->pistasRequeridas.size());
}

int EstadoHabitacion::contarPistasRecolectadas() const {
    return static_cast<int>(this->pistasRecolectadas.size());
}

// ============================================================================
// Implementación de IndiceHabitacion y ResultadoAccesoHabitacion
// ============================================================================

IndiceHabitacion::IndiceHabitacion() {
    this->idHabitacion = 0;
    this->indiceArray = 0;
}

IndiceHabitacion::IndiceHabitacion(int id, Designar::nat_t indice) {
    this->idHabitacion = id;
    this->indiceArray = indice;
}

bool IndiceHabitacion::operator==(const IndiceHabitacion& otro) const {
    return this->idHabitacion == otro.idHabitacion;
}

ResultadoAccesoHabitacion::ResultadoAccesoHabitacion() {
    this->permitido = false;
    this->idHabitacion = 0;
    this->rutaEscena = "";
    this->mensaje = "";
}

// ============================================================================
// Implementación de GestorProgresoHabitaciones (100% DeSiGNAR)
// ============================================================================

GestorProgresoHabitaciones::GestorProgresoHabitaciones()
    : indicePorId(11, CmpIndiceHabitacion(), &GestorProgresoHabitaciones::hashIndiceHabitacion) {
    // Inicialización explícita del estado interno
    this->habitacionActual = 0;
    this->habitaciones.clear();
    this->historialNavegacion.clear();
    this->colaMensajesMapa.clear();

    // Poblar las 5 habitaciones del mapa con la regla de partida nueva:
    // solo la habitación 1 inicia desbloqueada.
    reiniciar();
}

void GestorProgresoHabitaciones::registrarHabitacionInterna(const EstadoHabitacion& habitacion) {
    // 1. Insertamos al final del DynArray de DeSiGNAR
    Designar::nat_t posicion = this->habitaciones.size();
    this->habitaciones.append(habitacion);

    // 2. Registramos la asociación id -> índice en la SeparateChainingHashTable
    IndiceHabitacion entrada(habitacion.id, posicion);
    this->indicePorId.insert(entrada);
}

void GestorProgresoHabitaciones::agregarMensajeMapa(const std::string& mensaje) {
    // Evitar crecimiento indefinido de la cola FIFO de DeSiGNAR
    if (this->colaMensajesMapa.size() >= 25) {
        this->colaMensajesMapa.get();
    }
    this->colaMensajesMapa.put(mensaje);
}

void GestorProgresoHabitaciones::reiniciar() {
    this->habitaciones.clear();
    this->indicePorId.clear();
    this->historialNavegacion.clear();
    this->colaMensajesMapa.clear();
    this->habitacionActual = 0;

    // ------------------------------------------------------------------------
    // Habitaciones 1 a 5 del mapa:
    // - Solo la Habitación 1 inicia DESBLOQUEADA.
    // - Las Habitaciones 2..5 inician BLOQUEADAS.
    // - pistasRequeridas inicia vacía (DLList vacía) para que agregues tus
    //   propias pistas/puzzles de avance con registrarPistaRequerida() o
    //   resuelvas cada sala con marcarHabitacionResuelta().
    // ------------------------------------------------------------------------
    EstadoHabitacion hab1(
        1,
        "Habitación 1 — Sala del Podio",
        "res://scenes/Habitacion1.tscn",
        EstadoAccesoHabitacion::DESBLOQUEADA
    );
    registrarHabitacionInterna(hab1);

    EstadoHabitacion hab2(
        2,
        "Habitación 2 — Salón de la Chimenea",
        "res://scenes/Habitacion2.tscn",
        EstadoAccesoHabitacion::BLOQUEADA
    );
    registrarHabitacionInterna(hab2);

    EstadoHabitacion hab3(
        3,
        "Habitación 3 — Galería Central",
        "res://scenes/Habitacion3.tscn",
        EstadoAccesoHabitacion::BLOQUEADA
    );
    registrarHabitacionInterna(hab3);

    EstadoHabitacion hab4(
        4,
        "Habitación 4 — Pasillo Superior",
        "res://scenes/Habitacion4.tscn",
        EstadoAccesoHabitacion::BLOQUEADA
    );
    registrarHabitacionInterna(hab4);

    EstadoHabitacion hab5(
        5,
        "Habitación 5 — Ático del Secreto",
        "res://scenes/Habitacion5.tscn",
        EstadoAccesoHabitacion::BLOQUEADA
    );
    registrarHabitacionInterna(hab5);

    agregarMensajeMapa(
        "Mapa de la Mansión: selecciona una habitación disponible para explorar."
    );
}

EstadoHabitacion* GestorProgresoHabitaciones::buscarHabitacion(int idHabitacion) {
    // Búsqueda O(1) en la Tabla Hash de DeSiGNAR
    IndiceHabitacion clave(idHabitacion, 0);
    IndiceHabitacion* encontrado = this->indicePorId.search(clave);
    if (encontrado == nullptr) {
        return nullptr;
    }

    Designar::nat_t pos = encontrado->indiceArray;
    if (pos >= this->habitaciones.size()) {
        return nullptr;
    }
    return &this->habitaciones[pos];
}

const EstadoHabitacion* GestorProgresoHabitaciones::buscarHabitacion(int idHabitacion) const {
    IndiceHabitacion clave(idHabitacion, 0);
    IndiceHabitacion* encontrado =
        const_cast<Designar::SeparateChainingHashTable<IndiceHabitacion, CmpIndiceHabitacion>&>(
            this->indicePorId)
            .search(clave);

    if (encontrado == nullptr) {
        return nullptr;
    }

    Designar::nat_t pos = encontrado->indiceArray;
    if (pos >= this->habitaciones.size()) {
        return nullptr;
    }
    return &this->habitaciones[pos];
}

bool GestorProgresoHabitaciones::existeHabitacion(int idHabitacion) const {
    return buscarHabitacion(idHabitacion) != nullptr;
}

bool GestorProgresoHabitaciones::estaDesbloqueada(int idHabitacion) const {
    const EstadoHabitacion* hab = buscarHabitacion(idHabitacion);
    if (hab == nullptr) {
        return false;
    }
    return hab->estado == EstadoAccesoHabitacion::DESBLOQUEADA ||
           hab->estado == EstadoAccesoHabitacion::RESUELTA;
}

bool GestorProgresoHabitaciones::estaResuelta(int idHabitacion) const {
    const EstadoHabitacion* hab = buscarHabitacion(idHabitacion);
    if (hab == nullptr) {
        return false;
    }
    return hab->estado == EstadoAccesoHabitacion::RESUELTA;
}

const EstadoHabitacion* GestorProgresoHabitaciones::obtenerHabitacion(int idHabitacion) const {
    return buscarHabitacion(idHabitacion);
}

const Designar::DynArray<EstadoHabitacion>& GestorProgresoHabitaciones::obtenerTodas() const {
    return this->habitaciones;
}

int GestorProgresoHabitaciones::getHabitacionActual() const {
    return this->habitacionActual;
}

void GestorProgresoHabitaciones::setHabitacionActual(int idHabitacion) {
    this->habitacionActual = idHabitacion;
}

ResultadoAccesoHabitacion GestorProgresoHabitaciones::intentarEntrar(int idHabitacion) {
    ResultadoAccesoHabitacion resultado;
    resultado.idHabitacion = idHabitacion;

    EstadoHabitacion* hab = buscarHabitacion(idHabitacion);
    if (hab == nullptr) {
        resultado.permitido = false;
        resultado.mensaje = "La habitación seleccionada no existe en el plano.";
        agregarMensajeMapa(resultado.mensaje);
        return resultado;
    }

    // Si la habitación está bloqueada, impedimos el acceso e informamos cuál debe resolverse
    if (hab->estado == EstadoAccesoHabitacion::BLOQUEADA) {
        int anterior = idHabitacion - 1;
        resultado.permitido = false;
        resultado.rutaEscena = "";
        resultado.mensaje =
            "Habitación " + std::to_string(idHabitacion) +
            " bloqueada. Debes resolver primero la Habitación " +
            std::to_string(anterior) + ".";
        agregarMensajeMapa(resultado.mensaje);
        return resultado;
    }

    // Acceso permitido: actualizamos habitación activa y apilamos en DynStack (LIFO)
    this->habitacionActual = hab->id;
    this->historialNavegacion.push(hab->id);

    resultado.permitido = true;
    resultado.rutaEscena = hab->rutaEscena;
    resultado.mensaje = "Entrando a " + hab->nombre + "...";
    agregarMensajeMapa(resultado.mensaje);
    return resultado;
}

bool GestorProgresoHabitaciones::registrarPistaRequerida(int idHabitacion, const std::string& pistaId) {
    if (pistaId.empty()) {
        return false;
    }
    EstadoHabitacion* hab = buscarHabitacion(idHabitacion);
    if (hab == nullptr) {
        return false;
    }
    if (hab->contienePistaRequerida(pistaId)) {
        return false;
    }
    hab->pistasRequeridas.append(pistaId);
    return true;
}

bool GestorProgresoHabitaciones::registrarPistaRecolectada(const std::string& pistaId,
                                                           int* outHabitacionResuelta,
                                                           int* outHabitacionDesbloqueada) {
    if (outHabitacionResuelta != nullptr) {
        *outHabitacionResuelta = 0;
    }
    if (outHabitacionDesbloqueada != nullptr) {
        *outHabitacionDesbloqueada = 0;
    }

    if (pistaId.empty()) {
        return false;
    }

    // Recorremos el DynArray de habitaciones para ubicar a cuál pertenece esta pista
    for (Designar::nat_t i = 0; i < this->habitaciones.size(); ++i) {
        EstadoHabitacion& hab = this->habitaciones[i];
        if (!hab.contienePistaRequerida(pistaId)) {
            continue;
        }

        // Si ya estaba recolectada, no duplicamos en la DLList
        if (hab.contienePistaRecolectada(pistaId)) {
            return false;
        }

        hab.pistasRecolectadas.append(pistaId);

        int recolectadas = hab.contarPistasRecolectadas();
        int requeridas = hab.contarPistasRequeridas();

        // Verificar si se completaron todas las evidencias de esta habitación
        if (requeridas > 0 && recolectadas >= requeridas &&
            hab.estado != EstadoAccesoHabitacion::RESUELTA) {
            int desbloqueada = 0;
            marcarHabitacionResuelta(hab.id, &desbloqueada);

            if (outHabitacionResuelta != nullptr) {
                *outHabitacionResuelta = hab.id;
            }
            if (outHabitacionDesbloqueada != nullptr) {
                *outHabitacionDesbloqueada = desbloqueada;
            }
        }
        return true;
    }

    return false;
}

bool GestorProgresoHabitaciones::marcarHabitacionResuelta(int idHabitacion,
                                                          int* outHabitacionDesbloqueada) {
    if (outHabitacionDesbloqueada != nullptr) {
        *outHabitacionDesbloqueada = 0;
    }

    EstadoHabitacion* hab = buscarHabitacion(idHabitacion);
    if (hab == nullptr) {
        return false;
    }

    // No permitir resolver una habitación que ni siquiera está desbloqueada
    if (hab->estado == EstadoAccesoHabitacion::BLOQUEADA) {
        return false;
    }

    if (hab->estado == EstadoAccesoHabitacion::RESUELTA) {
        return true;
    }

    hab->estado = EstadoAccesoHabitacion::RESUELTA;

    // Desbloqueo secuencial: resolver N desbloquea N + 1 (hasta 5)
    int siguienteId = idHabitacion + 1;
    EstadoHabitacion* siguiente = buscarHabitacion(siguienteId);
    if (siguiente != nullptr && siguiente->estado == EstadoAccesoHabitacion::BLOQUEADA) {
        siguiente->estado = EstadoAccesoHabitacion::DESBLOQUEADA;
        if (outHabitacionDesbloqueada != nullptr) {
            *outHabitacionDesbloqueada = siguienteId;
        }
        agregarMensajeMapa(
            "Habitación " + std::to_string(idHabitacion) +
            " completada. Selecciona una habitación en el mapa."
        );
    } else {
        agregarMensajeMapa(
            "¡Habitación " + std::to_string(idHabitacion) +
            " resuelta! Has completado todas las salas del mapa."
        );
    }

    return true;
}

bool GestorProgresoHabitaciones::hayMensajesMapa() const {
    return !this->colaMensajesMapa.is_empty();
}

std::string GestorProgresoHabitaciones::extraerMensajeMapa() {
    if (this->colaMensajesMapa.is_empty()) {
        return "";
    }
    return this->colaMensajesMapa.get();
}

Designar::DynArray<int> GestorProgresoHabitaciones::obtenerHistorialNavegacion(int maxElementos) const {
    Designar::DynArray<int> resultado;
    if (maxElementos <= 0 || this->historialNavegacion.is_empty()) {
        return resultado;
    }

    // Hacemos una copia temporal de la pila LIFO de DeSiGNAR para no alterar la original
    Designar::DynStack<int> copia = this->historialNavegacion;
    int tomados = 0;
    while (!copia.is_empty() && tomados < maxElementos) {
        resultado.append(copia.pop());
        ++tomados;
    }
    return resultado;
}

bool GestorProgresoHabitaciones::restaurarEstadoHabitacion(
    int idHabitacion, EstadoAccesoHabitacion estado,
    const Designar::DLList<std::string>& pistasGuardadas) {
    EstadoHabitacion* hab = buscarHabitacion(idHabitacion);
    if (hab == nullptr) {
        return false;
    }

    hab->estado = estado;
    hab->pistasRecolectadas.clear();

    // Copiamos únicamente pistas válidas y sin duplicados en la DLList de DeSiGNAR
    for (Designar::DLList<std::string>::Iterator it(pistasGuardadas);
         it.has_current(); it.next()) {
        const std::string& pista = it.get_current();
        if (hab->contienePistaRequerida(pista) && !hab->contienePistaRecolectada(pista)) {
            hab->pistasRecolectadas.append(pista);
        }
    }

    // Si todas las pistas requeridas ya fueron recolectadas, marcar como RESUELTA
    if (hab->contarPistasRequeridas() > 0 &&
        hab->contarPistasRecolectadas() >= hab->contarPistasRequeridas()) {
        hab->estado = EstadoAccesoHabitacion::RESUELTA;
    }

    return true;
}

void GestorProgresoHabitaciones::asegurarConsistenciaSecuencial() {
    // Regla 1: La habitación 1 nunca puede estar bloqueada
    EstadoHabitacion* hab1 = buscarHabitacion(1);
    if (hab1 != nullptr && hab1->estado == EstadoAccesoHabitacion::BLOQUEADA) {
        hab1->estado = EstadoAccesoHabitacion::DESBLOQUEADA;
    }

    // Regla 2: Si la habitación N está RESUELTA, N+1 debe estar al menos DESBLOQUEADA.
    // Si la habitación N NO está resuelta, N+1..5 no deberían estar desbloqueadas.
    for (int id = 1; id < TOTAL_HABITACIONES; ++id) {
        EstadoHabitacion* actual = buscarHabitacion(id);
        EstadoHabitacion* siguiente = buscarHabitacion(id + 1);
        if (actual == nullptr || siguiente == nullptr) {
            continue;
        }

        if (actual->estado == EstadoAccesoHabitacion::RESUELTA) {
            if (siguiente->estado == EstadoAccesoHabitacion::BLOQUEADA) {
                siguiente->estado = EstadoAccesoHabitacion::DESBLOQUEADA;
            }
        } else {
            siguiente->estado = EstadoAccesoHabitacion::BLOQUEADA;
            siguiente->pistasRecolectadas.clear();
        }
    }

    int maxDesbloqueada = obtenerMaximaHabitacionDesbloqueada();
    this->colaMensajesMapa.clear();
    if (maxDesbloqueada > 1) {
        agregarMensajeMapa(
            "Progreso cargado. Selecciona una habitación disponible para continuar."
        );
    } else {
        agregarMensajeMapa(
            "Mapa de la Mansión: selecciona una habitación disponible para explorar."
        );
    }
}

void GestorProgresoHabitaciones::restaurarHistorialNavegacion(
    const Designar::DynArray<int>& historialRecientePrimero) {
    this->historialNavegacion.clear();

    // Como obtenerHistorialNavegacion() devuelve primero el tope (más reciente),
    // apilamos en orden inverso para que el más reciente vuelva a quedar en el tope del DynStack.
    if (historialRecientePrimero.is_empty()) {
        return;
    }

    for (Designar::nat_t i = historialRecientePrimero.size(); i > 0; --i) {
        int id = historialRecientePrimero[i - 1];
        if (existeHabitacion(id)) {
            this->historialNavegacion.push(id);
        }
    }
}

int GestorProgresoHabitaciones::obtenerMaximaHabitacionDesbloqueada() const {
    int maxima = 1;
    for (Designar::nat_t i = 0; i < this->habitaciones.size(); ++i) {
        const EstadoHabitacion& hab = this->habitaciones[i];
        if (hab.estado == EstadoAccesoHabitacion::DESBLOQUEADA ||
            hab.estado == EstadoAccesoHabitacion::RESUELTA) {
            if (hab.id > maxima) {
                maxima = hab.id;
            }
        }
    }
    return maxima;
}

std::string GestorProgresoHabitaciones::estadoAString(EstadoAccesoHabitacion estado) {
    switch (estado) {
        case EstadoAccesoHabitacion::BLOQUEADA:
            return "Bloqueada";
        case EstadoAccesoHabitacion::DESBLOQUEADA:
            return "Disponible";
        case EstadoAccesoHabitacion::RESUELTA:
            return "Resuelta";
    }
    return "Desconocido";
}
