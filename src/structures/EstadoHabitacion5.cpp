#include "structures/EstadoHabitacion5.hpp"

// ============================================================================
// Constructores con asignaciones explicitas en el cuerpo
// ============================================================================

AsientoSospechosoHab5::AsientoSospechosoHab5() {
    this->idSospechoso = "";
    this->nombreVisible = "";
    this->posicionSillon = "";
}

AsientoSospechosoHab5::AsientoSospechosoHab5(const std::string& p_id,
                                             const std::string& p_nombre,
                                             const std::string& p_posicion) {
    this->idSospechoso = p_id;
    this->nombreVisible = p_nombre;
    this->posicionSillon = p_posicion;
}

FinalCasoHab5::FinalCasoHab5() {
    this->clave = "";
    this->titulo = "";
    this->rutaImagen = "";
    this->frasePrincipal = "";
    this->miniHistoria = "";
    this->esVictoria = false;
}

FinalCasoHab5::FinalCasoHab5(const std::string& p_clave,
                             const std::string& p_titulo,
                             const std::string& p_rutaImagen,
                             const std::string& p_frasePrincipal,
                             const std::string& p_miniHistoria,
                             bool p_esVictoria) {
    this->clave = p_clave;
    this->titulo = p_titulo;
    this->rutaImagen = p_rutaImagen;
    this->frasePrincipal = p_frasePrincipal;
    this->miniHistoria = p_miniHistoria;
    this->esVictoria = p_esVictoria;
}

// ============================================================================
// Implementacion de EstadoHabitacion5 (AVLTree + DynArray + DynStack DeSiGNAR)
// ============================================================================

EstadoHabitacion5::EstadoHabitacion5() {
    this->finalesCaso.clear();
    this->asientos.clear();
    this->historialHab5.clear();
    this->resolucionAlcanzada = false;
    this->acertoCulpable = false;
    this->claveFinalActivo = "";
    this->sospechosoInspeccionado = "";

    reiniciar();
}

void EstadoHabitacion5::reiniciar() {
    this->finalesCaso.clear();
    this->asientos.clear();
    this->historialHab5.clear();
    this->resolucionAlcanzada = false;
    this->acertoCulpable = false;
    this->claveFinalActivo = "";
    this->sospechosoInspeccionado = "";

    inicializarAsientos();
    inicializarFinales();
    this->historialHab5.push("Habitacion 5 iniciada: sala de acusacion final.");
}

void EstadoHabitacion5::inicializarAsientos() {
    // Posicion exacta de los sospechosos sentados en los sillones de habitacion5.png:
    // izquierda = Damian, centro = Alice, derecha = Kael
    this->asientos.append(AsientoSospechosoHab5("damian", "Damian", "izquierda"));
    this->asientos.append(AsientoSospechosoHab5("alice", "Alice", "centro"));
    this->asientos.append(AsientoSospechosoHab5("kael", "Kael", "derecha"));
}

void EstadoHabitacion5::inicializarFinales() {
    // 1. Pantalla de derrota (gameover.png)
    this->finalesCaso.insert(FinalCasoHab5(
        "gameover",
        "GAME OVER",
        "res://assets/gameover.png",
        "Te confundiste en tu deduccion. Tu teoria sonaba convincente, pero las piezas no encajan... el culpable sigue moviendo los hilos. Game Over.",
        "",
        false
    ));

    // 2. Pantalla de victoria - Damian (damian.png)
    this->finalesCaso.insert(FinalCasoHab5(
        "damian",
        "CASO RESUELTO - DAMIAN",
        "res://assets/damian.png",
        "Diste en el clavo: Damian era el culpable, y detras de su frialdad ardia una traicion que no pudo soportar.",
        "Como prometido de Eleanor, esperaba un futuro a su lado, pero descubrir su romance secreto con Kael (el joven encargado de la limpieza y las llaves) hizo que su orgullo se rompiera. Cegado por la furia y el despecho, perdio el control y acabo con la vida de quien creia suya.",
        true
    ));

    // 3. Pantalla de victoria - Alice (alice.png)
    this->finalesCaso.insert(FinalCasoHab5(
        "alice",
        "CASO RESUELTO - ALICE",
        "res://assets/alice.png",
        "Acertaste de lleno: Alice era la culpable, movida por anios de rencor que nadie supo ver a tiempo.",
        "Fueron amigos desde la infancia y ella guardo en silencio un amor por Damian que el tiempo volvio amargo cuando el se comprometio con su prima Eleanor. Sumado a que Eleanor recibio toda la herencia, el resentimiento y la envidia fueron creciendo en silencio hasta volverse un veneno que la llevo a acabar con ella.",
        true
    ));

    // 4. Pantalla de victoria - Kael (kael.png)
    this->finalesCaso.insert(FinalCasoHab5(
        "kael",
        "CASO RESUELTO - KAEL",
        "res://assets/kael.png",
        "Lo descubriste: Kael era el culpable, y detras de su aparente servicio se escondia una ambicion silenciosa.",
        "Como encargado de la limpieza y las llaves, conocia cada rincon de la casa y aprovecho esa confianza para ir robando poco a poco las joyas de la familia. Todo iba segun su plan hasta que Eleanor lo descubrio con las manos en la masa, y para no perderlo todo ni ser delatado, decidio silenciarla.",
        true
    ));
}

const Designar::DynArray<AsientoSospechosoHab5>& EstadoHabitacion5::obtenerAsientos() const {
    return this->asientos;
}

void EstadoHabitacion5::registrarInspeccionSospechoso(const std::string& idSospechoso) {
    this->sospechosoInspeccionado = idSospechoso;
    this->historialHab5.push("Sospechoso inspeccionado en sillon: " + idSospechoso);
}

const FinalCasoHab5* EstadoHabitacion5::buscarFinal(const std::string& clave) const {
    FinalCasoHab5 dummy;
    dummy.clave = clave;
    Designar::AVLTree<FinalCasoHab5, CmpFinalCasoHab5>& arbolMutable =
        const_cast<Designar::AVLTree<FinalCasoHab5, CmpFinalCasoHab5>&>(this->finalesCaso);
    return arbolMutable.search(dummy);
}

const FinalCasoHab5* EstadoHabitacion5::evaluarAcusacion(const std::string& sospechosoElegido,
                                                         const std::string& culpableReal) {
    this->resolucionAlcanzada = true;
    this->acertoCulpable = (!sospechosoElegido.empty() && sospechosoElegido == culpableReal);
    this->claveFinalActivo = this->acertoCulpable ? culpableReal : "gameover";

    this->historialHab5.push(
        "Acusacion emitida contra " + sospechosoElegido + " -> resultado: " + this->claveFinalActivo
    );

    const FinalCasoHab5* finalEncontrado = buscarFinal(this->claveFinalActivo);
    if (finalEncontrado == nullptr) {
        return buscarFinal("gameover");
    }
    return finalEncontrado;
}

bool EstadoHabitacion5::estaResuelta() const {
    return this->resolucionAlcanzada;
}

bool EstadoHabitacion5::fueAcierto() const {
    return this->acertoCulpable;
}

bool EstadoHabitacion5::debeBorrarProgresoAlSalir() const {
    // Unicamente se borra todo el progreso si el jugador ya paso por gameover
    // o acerto al culpable real.
    return this->resolucionAlcanzada;
}

std::string EstadoHabitacion5::obtenerClaveFinalActivo() const {
    return this->claveFinalActivo;
}
