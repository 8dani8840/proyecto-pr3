#include "structures/GestorCasoRotativo.hpp"

// ============================================================================
// Implementación de PistaCaso con asignaciones explícitas en el cuerpo
// ============================================================================

PistaCaso::PistaCaso() {
    this->claveUnica = "";
    this->habitacionId = 1;
    this->alcance = AlcancePistaCaso::GENERAL;
    this->culpableId = "";
    this->nombre = "";
    this->descripcion = "";
    this->rutaImagen = "";
}

PistaCaso::PistaCaso(const std::string& clave,
                     int idHabitacion,
                     AlcancePistaCaso tipoAlcance,
                     const std::string& idCulpable,
                     const std::string& nombrePista,
                     const std::string& descPista,
                     const std::string& imagen) {
    this->claveUnica = clave;
    this->habitacionId = idHabitacion;
    this->alcance = tipoAlcance;
    this->culpableId = idCulpable;
    this->nombre = nombrePista;
    this->descripcion = descPista;
    this->rutaImagen = imagen;
}

// ============================================================================
// Implementación de GestorCasoRotativo (DynQueue + AVLTree + DynArray DeSiGNAR)
// ============================================================================

GestorCasoRotativo::GestorCasoRotativo() {
    this->colaRotacionCulpables.clear();
    this->arbolPistasCaso.clear();
    this->culpableActualId = "kael";
    inicializar();
}

void GestorCasoRotativo::inicializar() {
    this->colaRotacionCulpables.clear();
    this->arbolPistasCaso.clear();

    // Cargamos la cola circular FIFO con los 3 únicos sospechosos del caso.
    // Iniciamos la rotación con "damian" para que en la primera partida sus pistas
    // exclusivas en habitacion2 (sobre/foto y pergamino/carta) estén activas de inmediato,
    // rotando luego a "kael" -> "alice" -> "damian" en partidas sucesivas.
    this->colaRotacionCulpables.put("damian");
    this->colaRotacionCulpables.put("kael");
    this->colaRotacionCulpables.put("alice");

    // Seleccionamos el primer culpable rotando una posición
    rotarCulpable();

    // Poblamos las pistas generales de habitacion1 y la estructura modular para hab 2..5
    inicializarPistasBase();
}

void GestorCasoRotativo::inicializarPistasBase() {
    // ------------------------------------------------------------------------
    // Habitación 1: ÚNICAMENTE pistas GENERALES (base común de la investigación)
    // ------------------------------------------------------------------------
    registrarPistaGeneral(
        "hab1_copa_anillo",
        1,
        "Copa y anillo brillante",
        "Eleanor bebió de esta copa antes de caer. Dejaron un anillo junto a ella.",
        "res://assets/pista1.png"
    );

    registrarPistaGeneral(
        "hab1_daga",
        1,
        "Daga",
        "Encontraste una daga ensangrentada.",
        "res://assets/daga.png"
    );

    // ------------------------------------------------------------------------
    // Habitación 2 (ejemplo modular listo para ampliar por habitación/culpable):
    //   - Pista general de la sala
    //   - Pistas específicas que solo aparecen según quién sea el culpable activo
    // ------------------------------------------------------------------------
    registrarPistaGeneral(
        "hab2_registro_chimenea",
        2,
        "Cenizas en la chimenea",
        "Restos de papel quemado recientemente en el salón de la chimenea.",
        ""
    );

    registrarPistaPorCulpable(
        "hab2_kael_ganzua",
        2,
        "kael",
        "Marcas de ganzúa en la cerradura",
        "Solo alguien que conoce cada mecanismo y cerradura de la casa pudo manipularla sin ruido.",
        ""
    );

    registrarPistaPorCulpable(
        "hab2_alice_marcapaginas",
        2,
        "alice",
        "Marcapáginas de la biblioteca",
        "Un marcapáginas olvidado cerca de la puerta contradice que no saliera de la biblioteca.",
        ""
    );

    registrarPistaPorCulpable(
        "hab2_damian_reloj",
        2,
        "damian",
        "Nota tensa sobre el compromiso",
        "Una carta sin enviar dirigida a Eleanor revela una fuerte discusión horas antes del crimen.",
        ""
    );
}

std::string GestorCasoRotativo::rotarCulpable() {
    if (this->colaRotacionCulpables.is_empty()) {
        this->culpableActualId = "damian";
        return this->culpableActualId;
    }

    // Sacamos el frente de la cola FIFO de DeSiGNAR y lo reinsertamos al final
    std::string siguiente = this->colaRotacionCulpables.get();
    this->colaRotacionCulpables.put(siguiente);
    this->culpableActualId = siguiente;
    return this->culpableActualId;
}

std::string GestorCasoRotativo::seleccionarCulpableAleatorio(unsigned int semilla) {
    // Rotamos la cola FIFO de DeSiGNAR entre 1 y 3 pasos según la semilla del reloj
    // para asignar un culpable sorpresivo en modo automático.
    unsigned int pasos = 1u + (semilla % 3u);
    std::string elegido = this->culpableActualId;
    for (unsigned int i = 0; i < pasos; ++i) {
        elegido = rotarCulpable();
    }
    return elegido;
}

bool GestorCasoRotativo::establecerCulpable(const std::string& idCulpable) {
    if (idCulpable != "kael" && idCulpable != "alice" && idCulpable != "damian") {
        return false;
    }
    this->culpableActualId = idCulpable;
    return true;
}

std::string GestorCasoRotativo::getCulpableActualId() const {
    return this->culpableActualId;
}

bool GestorCasoRotativo::registrarPistaGeneral(const std::string& claveUnica,
                                               int habitacionId,
                                               const std::string& nombre,
                                               const std::string& descripcion,
                                               const std::string& rutaImagen) {
    if (claveUnica.empty()) {
        return false;
    }

    PistaCaso claveBusqueda(claveUnica, habitacionId, AlcancePistaCaso::GENERAL, "", "", "", "");
    if (this->arbolPistasCaso.search(claveBusqueda) != nullptr) {
        return false;
    }

    PistaCaso nueva(claveUnica, habitacionId, AlcancePistaCaso::GENERAL, "", nombre, descripcion, rutaImagen);
    this->arbolPistasCaso.insert(nueva);
    return true;
}

bool GestorCasoRotativo::registrarPistaPorCulpable(const std::string& claveUnica,
                                                   int habitacionId,
                                                   const std::string& culpableId,
                                                   const std::string& nombre,
                                                   const std::string& descripcion,
                                                   const std::string& rutaImagen) {
    // En habitacion1 solo se admiten pistas generales según las reglas del diseño
    if (claveUnica.empty() || habitacionId <= 1 || culpableId.empty()) {
        return false;
    }

    PistaCaso claveBusqueda(claveUnica, habitacionId, AlcancePistaCaso::POR_CULPABLE, culpableId, "", "", "");
    if (this->arbolPistasCaso.search(claveBusqueda) != nullptr) {
        return false;
    }

    PistaCaso nueva(claveUnica, habitacionId, AlcancePistaCaso::POR_CULPABLE, culpableId, nombre, descripcion, rutaImagen);
    this->arbolPistasCaso.insert(nueva);
    return true;
}

Designar::DynArray<PistaCaso> GestorCasoRotativo::obtenerPistasActivasParaHabitacion(int habitacionId) const {
    Designar::DynArray<PistaCaso> activas;

    // Recorrido in-order del AVLTree de DeSiGNAR filtrando por habitación y culpable activo
    for (Designar::AVLTree<PistaCaso, CmpPistaCaso>::InorderIterator it(this->arbolPistasCaso);
         it.has_current();
         it.next()) {
        const PistaCaso& pista = it.get_current();
        if (pista.habitacionId != habitacionId) {
            continue;
        }

        // En habitacion1 solo se incluyen pistas generales
        if (habitacionId == 1) {
            if (pista.alcance == AlcancePistaCaso::GENERAL) {
                activas.append(pista);
            }
            continue;
        }

        // En habitaciones 2..5 se incluyen generales + las del culpable rotativo actual
        if (pista.alcance == AlcancePistaCaso::GENERAL ||
            pista.culpableId == this->culpableActualId) {
            activas.append(pista);
        }
    }

    return activas;
}

const PistaCaso* GestorCasoRotativo::buscarPistaPorClave(const std::string& claveUnica) const {
    if (claveUnica.empty()) {
        return nullptr;
    }
    PistaCaso claveBusqueda(claveUnica, 0, AlcancePistaCaso::GENERAL, "", "", "", "");
    Designar::AVLTree<PistaCaso, CmpPistaCaso>& arbolMutable =
        const_cast<Designar::AVLTree<PistaCaso, CmpPistaCaso>&>(this->arbolPistasCaso);
    return arbolMutable.search(claveBusqueda);
}

int GestorCasoRotativo::getTotalPistasCatalogo() const {
    return static_cast<int>(this->arbolPistasCaso.size());
}
