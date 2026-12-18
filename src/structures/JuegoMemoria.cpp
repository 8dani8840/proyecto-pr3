#include "structures/JuegoMemoria.hpp"

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas
// ============================================================================

CartaMemoria::CartaMemoria() {
    this->idCarta = 0;
    this->tipoSimbolo = 0;
    this->esLupa = false;
    this->srcFila = 0;
    this->srcCol = 0;
    this->bocaArriba = false;
    this->eliminada = false;
}

CartaMemoria::CartaMemoria(int p_id, int p_tipo, bool p_esLupa, int p_srcFila, int p_srcCol) {
    this->idCarta = p_id;
    this->tipoSimbolo = p_tipo;
    this->esLupa = p_esLupa;
    this->srcFila = p_srcFila;
    this->srcCol = p_srcCol;
    this->bocaArriba = false;
    this->eliminada = false;
}

RecuerdoCartaIA::RecuerdoCartaIA() {
    this->idCarta = -1;
    this->tipoSimbolo = -1;
    this->esLupa = false;
}

RecuerdoCartaIA::RecuerdoCartaIA(int p_idCarta, int p_tipoSimbolo, bool p_esLupa) {
    this->idCarta = p_idCarta;
    this->tipoSimbolo = p_tipoSimbolo;
    this->esLupa = p_esLupa;
}

bool RecuerdoCartaIA::operator==(const RecuerdoCartaIA& otro) const {
    return this->idCarta == otro.idCarta;
}

MovimientoMemoria::MovimientoMemoria() {
    this->quien = TurnoMemoria::JUGADOR;
    this->cartaA = -1;
    this->cartaB = -1;
    this->formoPar = false;
    this->fueLupa = false;
}

MovimientoMemoria::MovimientoMemoria(TurnoMemoria p_quien, int p_a, int p_b, bool p_par, bool p_lupa) {
    this->quien = p_quien;
    this->cartaA = p_a;
    this->cartaB = p_b;
    this->formoPar = p_par;
    this->fueLupa = p_lupa;
}

// ============================================================================
// Implementacion de JuegoMemoria (100% DeSiGNAR)
// ============================================================================

Designar::nat_t JuegoMemoria::hashRecuerdoIA(const RecuerdoCartaIA& rec) {
    return static_cast<Designar::nat_t>((rec.idCarta + 1) * 2654435761u);
}

JuegoMemoria::JuegoMemoria()
    : memoriaIA(31, CmpRecuerdoCartaIA(), &JuegoMemoria::hashRecuerdoIA) {
    this->cartas.clear();
    this->colaTurnos.clear();
    this->simbolosEliminadosAVL.clear();
    this->historialTurnos.clear();
    this->turnoActual = TurnoMemoria::JUGADOR;
    this->primeraCartaSeleccionada = -1;
    this->segundaCartaSeleccionada = -1;
    this->esperandoCierreNoCoincide = false;
    this->esperandoResolucionParJugador = false;
    this->parJugadorPendienteEsLupa = false;
    this->esperandoResolucionParIA = false;
    this->parIAPendienteEsLupa = false;
    this->victoriaJugador = false;
    this->paresLupasJugador = 0;
    this->paresLupasIA = 0;
    this->paresTotalesEliminados = 0;
    this->totalTurnosJugados = 0;
    this->estadoRng = 987654321u;
}

int JuegoMemoria::siguienteAleatorio(int limite) {
    if (limite <= 1) {
        return 0;
    }
    this->estadoRng = this->estadoRng * 1664525u + 1013904223u;
    return static_cast<int>((this->estadoRng >> 8) % static_cast<unsigned int>(limite));
}

void JuegoMemoria::registrarCartaEnMemoriaIA(int idCarta) {
    if (idCarta < 0 || idCarta >= static_cast<int>(this->cartas.size())) {
        return;
    }
    const CartaMemoria& c = this->cartas[static_cast<Designar::nat_t>(idCarta)];
    RecuerdoCartaIA clave(c.idCarta, c.tipoSimbolo, c.esLupa);
    if (this->memoriaIA.search(clave) == nullptr) {
        this->memoriaIA.insert(clave);
    }
}

void JuegoMemoria::avanzarTurnoEnCola() {
    // Cola circular FIFO de DeSiGNAR: extrae el turno actual y lo reencola al final
    if (!this->colaTurnos.is_empty()) {
        TurnoMemoria saliente = this->colaTurnos.get();
        this->colaTurnos.put(saliente);
        this->turnoActual = this->colaTurnos.front();
    } else {
        this->turnoActual = (this->turnoActual == TurnoMemoria::JUGADOR)
                                ? TurnoMemoria::IA
                                : TurnoMemoria::JUGADOR;
    }
}

int JuegoMemoria::contarLupasActivasEnTablero() const {
    int activas = 0;
    for (Designar::nat_t i = 0; i < this->cartas.size(); ++i) {
        const CartaMemoria& c = this->cartas[i];
        if (c.esLupa && !c.eliminada) {
            activas = activas + 1;
        }
    }
    return activas;
}

bool JuegoMemoria::puedeIAEmparejarLupa() const {
    // REGLA ESTRICTA DE PROTECCION DE LUPAS:
    // Existen 2 pares de lupas (4 cartas) al iniciar. La IA JAMAS puede encontrar
    // ambos pares ni dejar a Elara con menos de 1 par de lupas disponible.
    int paresDisponibles = contarLupasActivasEnTablero() / 2;
    return (this->paresLupasIA == 0) && (paresDisponibles >= 2);
}

void JuegoMemoria::inicializar(unsigned int semilla) {
    this->cartas.clear();
    this->colaTurnos.clear();
    this->memoriaIA.clear();
    this->simbolosEliminadosAVL.clear();
    this->historialTurnos.clear();

    this->estadoRng = (semilla == 0u) ? 424242u : semilla;
    this->turnoActual = TurnoMemoria::JUGADOR;
    this->primeraCartaSeleccionada = -1;
    this->segundaCartaSeleccionada = -1;
    this->esperandoCierreNoCoincide = false;
    this->esperandoResolucionParJugador = false;
    this->parJugadorPendienteEsLupa = false;
    this->esperandoResolucionParIA = false;
    this->parIAPendienteEsLupa = false;
    this->victoriaJugador = false;
    this->paresLupasJugador = 0;
    this->paresLupasIA = 0;
    this->paresTotalesEliminados = 0;
    this->totalTurnosJugados = 0;

    // Cola FIFO de turnos: primero juega Elara (JUGADOR), luego la IA
    this->colaTurnos.put(TurnoMemoria::JUGADOR);
    this->colaTurnos.put(TurnoMemoria::IA);
    this->turnoActual = this->colaTurnos.front();

    // Definicion exacta de los 12 pares presentes en `res://assets/memory.png` (4 filas x 6 cols):
    //   - 2 pares de LUPA (simbolo = 0, esLupa = true) -> celdas (0,0), (1,2), (2,1), (3,4)
    //   - 10 pares de otros simbolos (simbolo = 1..10, esLupa = false)
    Designar::DynArray<CartaMemoria> mazo;

    // Par 1 y Par 2: LUPAS (4 cartas)
    mazo.append(CartaMemoria(0, SIMBOLO_LUPA, true, 0, 0));
    mazo.append(CartaMemoria(1, SIMBOLO_LUPA, true, 1, 2));
    mazo.append(CartaMemoria(2, SIMBOLO_LUPA, true, 2, 1));
    mazo.append(CartaMemoria(3, SIMBOLO_LUPA, true, 3, 4));

    // Par 3: Ojo
    mazo.append(CartaMemoria(4, 1, false, 0, 1));
    mazo.append(CartaMemoria(5, 1, false, 2, 0));
    // Par 4: Araña
    mazo.append(CartaMemoria(6, 2, false, 0, 2));
    mazo.append(CartaMemoria(7, 2, false, 2, 4));
    // Par 5: Calavera
    mazo.append(CartaMemoria(8, 3, false, 0, 3));
    mazo.append(CartaMemoria(9, 3, false, 1, 1));
    // Par 6: Cuervo
    mazo.append(CartaMemoria(10, 4, false, 0, 4));
    mazo.append(CartaMemoria(11, 4, false, 0, 5));
    // Par 7: Pocion veneno
    mazo.append(CartaMemoria(12, 5, false, 1, 0));
    mazo.append(CartaMemoria(13, 5, false, 1, 5));
    // Par 8: Llave antigua
    mazo.append(CartaMemoria(14, 6, false, 1, 3));
    mazo.append(CartaMemoria(15, 6, false, 3, 3));
    // Par 9: Reloj de arena
    mazo.append(CartaMemoria(16, 7, false, 1, 4));
    mazo.append(CartaMemoria(17, 7, false, 2, 2));
    // Par 10: Murcielago
    mazo.append(CartaMemoria(18, 8, false, 2, 3));
    mazo.append(CartaMemoria(19, 8, false, 3, 2));
    // Par 11: Vela
    mazo.append(CartaMemoria(20, 9, false, 2, 5));
    mazo.append(CartaMemoria(21, 9, false, 3, 0));
    // Par 12: Telaraña
    mazo.append(CartaMemoria(22, 10, false, 3, 1));
    mazo.append(CartaMemoria(23, 10, false, 3, 5));

    // Barajado Fisher-Yates directamente sobre el Designar::DynArray
    for (int i = static_cast<int>(mazo.size()) - 1; i > 0; --i) {
        int j = siguienteAleatorio(i + 1);
        CartaMemoria tmp = mazo[static_cast<Designar::nat_t>(i)];
        mazo[static_cast<Designar::nat_t>(i)] = mazo[static_cast<Designar::nat_t>(j)];
        mazo[static_cast<Designar::nat_t>(j)] = tmp;
    }

    // Asignamos el idCarta definitivo segun su posicion final en el tablero (0..23)
    for (Designar::nat_t i = 0; i < mazo.size(); ++i) {
        CartaMemoria c = mazo[i];
        c.idCarta = static_cast<int>(i);
        c.bocaArriba = false;
        c.eliminada = false;
        this->cartas.append(c);
    }
}

ResultadoVolteoMemoria JuegoMemoria::voltearCartaJugador(int indiceCarta) {
    if (this->victoriaJugador || this->esperandoCierreNoCoincide ||
        this->esperandoResolucionParJugador || this->esperandoResolucionParIA) {
        return ResultadoVolteoMemoria::INVALIDO;
    }
    if (this->turnoActual != TurnoMemoria::JUGADOR) {
        return ResultadoVolteoMemoria::INVALIDO;
    }
    if (indiceCarta < 0 || indiceCarta >= static_cast<int>(this->cartas.size())) {
        return ResultadoVolteoMemoria::INVALIDO;
    }

    CartaMemoria& carta = this->cartas[static_cast<Designar::nat_t>(indiceCarta)];
    if (carta.eliminada || carta.bocaArriba) {
        return ResultadoVolteoMemoria::INVALIDO;
    }

    carta.bocaArriba = true;
    registrarCartaEnMemoriaIA(indiceCarta);

    // Primera carta del turno de Elara
    if (this->primeraCartaSeleccionada < 0) {
        this->primeraCartaSeleccionada = indiceCarta;
        return ResultadoVolteoMemoria::PRIMERA_CARTA;
    }

    // Segunda carta del turno de Elara
    this->segundaCartaSeleccionada = indiceCarta;
    CartaMemoria& primera = this->cartas[static_cast<Designar::nat_t>(this->primeraCartaSeleccionada)];
    this->totalTurnosJugados = this->totalTurnosJugados + 1;

    if (primera.tipoSimbolo == carta.tipoSimbolo) {
        // Mantenemos ambas cartas boca arriba (eliminada = false) durante una breve
        // pausa visible para que el jugador vea claramente el par antes de retirarlo
        // mediante resolverParJugadorPendiente().
        this->esperandoResolucionParJugador = true;
        this->parJugadorPendienteEsLupa = carta.esLupa;
        return this->parJugadorPendienteEsLupa
                   ? ResultadoVolteoMemoria::PAR_LUPA_VICTORIA_JUGADOR
                   : ResultadoVolteoMemoria::PAR_OTRO_SIMBOLO;
    }

    // No coinciden: quedan visibles brevemente hasta llamar a cerrarCartasNoCoincidentes()
    this->esperandoCierreNoCoincide = true;
    this->historialTurnos.push(MovimientoMemoria(
        TurnoMemoria::JUGADOR,
        this->primeraCartaSeleccionada,
        this->segundaCartaSeleccionada,
        false,
        false
    ));
    return ResultadoVolteoMemoria::NO_COINCIDE;
}

bool JuegoMemoria::elegirJugadaIA(int& outCartaA, int& outCartaB) {
    outCartaA = -1;
    outCartaB = -1;

    if (this->victoriaJugador || this->esperandoResolucionParJugador ||
        this->esperandoResolucionParIA || this->turnoActual != TurnoMemoria::IA) {
        return false;
    }

    // Recolectamos todas las cartas disponibles (no eliminadas) en un Designar::DynArray
    Designar::DynArray<int> disponibles;
    for (Designar::nat_t i = 0; i < this->cartas.size(); ++i) {
        if (!this->cartas[i].eliminada) {
            disponibles.append(static_cast<int>(i));
        }
    }

    if (disponibles.size() < 2) {
        return false;
    }

    bool iaPuedeLupa = puedeIAEmparejarLupa();

    // 1. Revisamos si la IA recuerda en su Tabla Hash un par de OTROS simbolos (prioridad segura)
    for (Designar::nat_t i = 0; i < disponibles.size(); ++i) {
        int idA = disponibles[i];
        RecuerdoCartaIA claveA(idA, 0, false);
        RecuerdoCartaIA* recA = this->memoriaIA.search(claveA);
        if (recA == nullptr || recA->esLupa) {
            continue;
        }
        for (Designar::nat_t j = i + 1; j < disponibles.size(); ++j) {
            int idB = disponibles[j];
            RecuerdoCartaIA claveB(idB, 0, false);
            RecuerdoCartaIA* recB = this->memoriaIA.search(claveB);
            if (recB != nullptr && recB->tipoSimbolo == recA->tipoSimbolo) {
                outCartaA = idA;
                outCartaB = idB;
                return true;
            }
        }
    }

    // 2. Si no conoce un par de otros simbolos, elige dos cartas disponibles al azar
    //    garantizando ESTRICTAMENTE que si !iaPuedeLupa, jamas elija 2 lupas.
    Designar::DynArray<int> candidatasA;
    for (Designar::nat_t i = 0; i < disponibles.size(); ++i) {
        int id = disponibles[i];
        // Si ya no puede emparejar lupas, preferimos evitar lupas como primera carta si hay otras
        if (!iaPuedeLupa && this->cartas[static_cast<Designar::nat_t>(id)].esLupa) {
            continue;
        }
        candidatasA.append(id);
    }

    if (candidatasA.is_empty()) {
        // Caso extremo: solo quedan cartas de lupa -> la IA no puede tomarlas
        return false;
    }

    int cartaA = candidatasA[static_cast<Designar::nat_t>(siguienteAleatorio(static_cast<int>(candidatasA.size())))];
    const CartaMemoria& infoA = this->cartas[static_cast<Designar::nat_t>(cartaA)];

    Designar::DynArray<int> candidatasB;
    for (Designar::nat_t i = 0; i < disponibles.size(); ++i) {
        int id = disponibles[i];
        if (id == cartaA) {
            continue;
        }
        const CartaMemoria& infoB = this->cartas[static_cast<Designar::nat_t>(id)];
        // Proteccion absoluta: si iaPuedeLupa es false, JAMAS permitir par de lupas
        if (!iaPuedeLupa && infoA.esLupa && infoB.esLupa) {
            continue;
        }
        // Adicionalmente, aunque iaPuedeLupa sea true, nunca dejar menos de 1 par de lupas
        if (infoA.esLupa && infoB.esLupa && (contarLupasActivasEnTablero() <= 2)) {
            continue;
        }
        candidatasB.append(id);
    }

    if (candidatasB.is_empty()) {
        return false;
    }

    int cartaB = candidatasB[static_cast<Designar::nat_t>(siguienteAleatorio(static_cast<int>(candidatasB.size())))];
    outCartaA = cartaA;
    outCartaB = cartaB;
    return true;
}

bool JuegoMemoria::revelarPrimeraCartaIA(int cartaA) {
    if (this->victoriaJugador || this->esperandoCierreNoCoincide ||
        this->esperandoResolucionParIA || this->turnoActual != TurnoMemoria::IA) {
        return false;
    }
    if (cartaA < 0 || cartaA >= static_cast<int>(this->cartas.size())) {
        return false;
    }
    CartaMemoria& cA = this->cartas[static_cast<Designar::nat_t>(cartaA)];
    if (cA.eliminada) {
        return false;
    }
    cA.bocaArriba = true;
    this->primeraCartaSeleccionada = cartaA;
    registrarCartaEnMemoriaIA(cartaA);
    return true;
}

ResultadoVolteoMemoria JuegoMemoria::ejecutarJugadaIA(int cartaA, int cartaB) {
    if (this->victoriaJugador || this->esperandoCierreNoCoincide ||
        this->esperandoResolucionParIA || this->turnoActual != TurnoMemoria::IA) {
        return ResultadoVolteoMemoria::INVALIDO;
    }
    if (cartaA < 0 || cartaB < 0 || cartaA == cartaB ||
        cartaA >= static_cast<int>(this->cartas.size()) ||
        cartaB >= static_cast<int>(this->cartas.size())) {
        avanzarTurnoEnCola();
        return ResultadoVolteoMemoria::INVALIDO;
    }

    CartaMemoria& cA = this->cartas[static_cast<Designar::nat_t>(cartaA)];
    CartaMemoria& cB = this->cartas[static_cast<Designar::nat_t>(cartaB)];
    if (cA.eliminada || cB.eliminada) {
        avanzarTurnoEnCola();
        return ResultadoVolteoMemoria::INVALIDO;
    }

    // Doble barrera de seguridad: la IA nunca puede emparejar lupas si no esta permitido
    if (cA.esLupa && cB.esLupa && !puedeIAEmparejarLupa()) {
        avanzarTurnoEnCola();
        return ResultadoVolteoMemoria::INVALIDO;
    }

    cA.bocaArriba = true;
    cB.bocaArriba = true;
    this->primeraCartaSeleccionada = cartaA;
    this->segundaCartaSeleccionada = cartaB;
    registrarCartaEnMemoriaIA(cartaA);
    registrarCartaEnMemoriaIA(cartaB);
    this->totalTurnosJugados = this->totalTurnosJugados + 1;

    if (cA.tipoSimbolo == cB.tipoSimbolo) {
        // Mantenemos ambas cartas boca arriba (eliminada = false) durante una breve
        // pausa visible para que el jugador vea el par descubierto por la IA antes
        // de retirarlo mediante resolverParIAPendiente().
        this->esperandoResolucionParIA = true;
        this->parIAPendienteEsLupa = cA.esLupa;
        return this->parIAPendienteEsLupa ? ResultadoVolteoMemoria::PAR_LUPA_IA
                                          : ResultadoVolteoMemoria::PAR_OTRO_SIMBOLO;
    }

    this->esperandoCierreNoCoincide = true;
    this->historialTurnos.push(MovimientoMemoria(
        TurnoMemoria::IA, cartaA, cartaB, false, false
    ));
    return ResultadoVolteoMemoria::NO_COINCIDE;
}

void JuegoMemoria::cerrarCartasNoCoincidentes() {
    if (!this->esperandoCierreNoCoincide) {
        return;
    }
    if (this->primeraCartaSeleccionada >= 0 &&
        this->primeraCartaSeleccionada < static_cast<int>(this->cartas.size())) {
        CartaMemoria& cA = this->cartas[static_cast<Designar::nat_t>(this->primeraCartaSeleccionada)];
        if (!cA.eliminada) {
            cA.bocaArriba = false;
        }
    }
    if (this->segundaCartaSeleccionada >= 0 &&
        this->segundaCartaSeleccionada < static_cast<int>(this->cartas.size())) {
        CartaMemoria& cB = this->cartas[static_cast<Designar::nat_t>(this->segundaCartaSeleccionada)];
        if (!cB.eliminada) {
            cB.bocaArriba = false;
        }
    }
    this->primeraCartaSeleccionada = -1;
    this->segundaCartaSeleccionada = -1;
    this->esperandoCierreNoCoincide = false;
    avanzarTurnoEnCola();
}

void JuegoMemoria::resolverParJugadorPendiente() {
    if (!this->esperandoResolucionParJugador) {
        return;
    }

    int cartaA = this->primeraCartaSeleccionada;
    int cartaB = this->segundaCartaSeleccionada;
    bool fueLupa = this->parJugadorPendienteEsLupa;

    if (cartaA >= 0 && cartaA < static_cast<int>(this->cartas.size()) &&
        cartaB >= 0 && cartaB < static_cast<int>(this->cartas.size())) {
        CartaMemoria& cA = this->cartas[static_cast<Designar::nat_t>(cartaA)];
        CartaMemoria& cB = this->cartas[static_cast<Designar::nat_t>(cartaB)];
        cA.eliminada = true;
        cB.eliminada = true;
        this->paresTotalesEliminados = this->paresTotalesEliminados + 1;
        this->simbolosEliminadosAVL.insert(cA.tipoSimbolo);

        fueLupa = cA.esLupa;
        this->historialTurnos.push(MovimientoMemoria(
            TurnoMemoria::JUGADOR, cartaA, cartaB, true, fueLupa
        ));
    }

    this->primeraCartaSeleccionada = -1;
    this->segundaCartaSeleccionada = -1;
    this->esperandoResolucionParJugador = false;
    this->parJugadorPendienteEsLupa = false;

    if (fueLupa) {
        this->paresLupasJugador = this->paresLupasJugador + 1;
        this->victoriaJugador = true;
        return;
    }

    // Par de otro simbolo: se retira del tablero y cede el turno a la IA en DynQueue
    avanzarTurnoEnCola();
}

void JuegoMemoria::resolverParIAPendiente() {
    if (!this->esperandoResolucionParIA) {
        return;
    }

    int cartaA = this->primeraCartaSeleccionada;
    int cartaB = this->segundaCartaSeleccionada;
    if (cartaA >= 0 && cartaA < static_cast<int>(this->cartas.size()) &&
        cartaB >= 0 && cartaB < static_cast<int>(this->cartas.size())) {
        CartaMemoria& cA = this->cartas[static_cast<Designar::nat_t>(cartaA)];
        CartaMemoria& cB = this->cartas[static_cast<Designar::nat_t>(cartaB)];
        cA.eliminada = true;
        cB.eliminada = true;
        this->paresTotalesEliminados = this->paresTotalesEliminados + 1;
        this->simbolosEliminadosAVL.insert(cA.tipoSimbolo);

        bool fueLupa = cA.esLupa;
        if (fueLupa) {
            this->paresLupasIA = this->paresLupasIA + 1;
        }

        this->historialTurnos.push(MovimientoMemoria(
            TurnoMemoria::IA, cartaA, cartaB, true, fueLupa
        ));
    }

    this->primeraCartaSeleccionada = -1;
    this->segundaCartaSeleccionada = -1;
    this->esperandoResolucionParIA = false;
    this->parIAPendienteEsLupa = false;
    avanzarTurnoEnCola();
}

const CartaMemoria* JuegoMemoria::getCarta(int indice) const {
    if (indice < 0 || indice >= static_cast<int>(this->cartas.size())) {
        return nullptr;
    }
    return &this->cartas[static_cast<Designar::nat_t>(indice)];
}

int JuegoMemoria::getTotalCartas() const { return static_cast<int>(this->cartas.size()); }
TurnoMemoria JuegoMemoria::getTurnoActual() const { return this->turnoActual; }
bool JuegoMemoria::estaEsperandoCierre() const { return this->esperandoCierreNoCoincide; }
bool JuegoMemoria::estaEsperandoResolucionParJugador() const { return this->esperandoResolucionParJugador; }
bool JuegoMemoria::esParJugadorPendienteLupa() const { return this->parJugadorPendienteEsLupa; }
bool JuegoMemoria::estaEsperandoResolucionParIA() const { return this->esperandoResolucionParIA; }
bool JuegoMemoria::esParIAPendienteLupa() const { return this->parIAPendienteEsLupa; }
bool JuegoMemoria::ganoJugador() const { return this->victoriaJugador; }
int JuegoMemoria::getParesLupasJugador() const { return this->paresLupasJugador; }
int JuegoMemoria::getParesLupasIA() const { return this->paresLupasIA; }
int JuegoMemoria::getParesLupasDisponibles() const { return contarLupasActivasEnTablero() / 2; }
int JuegoMemoria::getParesTotalesEliminados() const { return this->paresTotalesEliminados; }
int JuegoMemoria::getTotalTurnosJugados() const { return this->totalTurnosJugados; }
int JuegoMemoria::getPrimeraSeleccion() const { return this->primeraCartaSeleccionada; }
int JuegoMemoria::getSegundaSeleccion() const { return this->segundaCartaSeleccionada; }
