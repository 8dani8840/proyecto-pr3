#include "structures/GestorCasoRotativo.hpp"
#include <chrono>
#include <random>

// ============================================================================
// Implementacion de PistaCaso con asignaciones explicitas en el cuerpo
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
// Implementacion de GestorCasoRotativo (DynQueue + AVLTree + DynArray DeSiGNAR)
// ============================================================================

GestorCasoRotativo::GestorCasoRotativo() {
    this->colaRotacionCulpables.clear();
    this->sospechososOficiales.clear();
    this->arbolPistasCaso.clear();
    this->culpableActualId = "";
    this->ultimoCulpableId = "";
    this->estadoRng = 0u;
    inicializar();
}

unsigned int GestorCasoRotativo::siguienteNumeroAleatorio(unsigned int semillaExtra) {
    // Combinamos entropia del sistema (reloj de alta resolucion + random_device) con LCG
    unsigned int reloj = static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count() & 0xFFFFFFFFu
    );
    unsigned int entropia = 0u;
    try {
        std::random_device rd;
        entropia = rd();
    } catch (...) {
        entropia = reloj ^ 0x9E3779B9u;
    }

    this->estadoRng = (1664525u * (this->estadoRng ^ reloj ^ entropia ^ semillaExtra)) + 1013904223u;
    return this->estadoRng;
}

void GestorCasoRotativo::recargarColaBarajada(unsigned int semillaExtra) {
    this->colaRotacionCulpables.clear();

    // Copiamos los 3 sospechosos oficiales a un DynArray temporal para barajar con Fisher-Yates
    Designar::DynArray<std::string> baraja;
    for (Designar::nat_t i = 0; i < this->sospechososOficiales.size(); ++i) {
        baraja.append(this->sospechososOficiales[i]);
    }

    if (baraja.size() > 1) {
        for (Designar::nat_t i = baraja.size() - 1; i > 0; --i) {
            unsigned int r = siguienteNumeroAleatorio(semillaExtra + static_cast<unsigned int>(i));
            Designar::nat_t j = static_cast<Designar::nat_t>(r % (i + 1));
            if (j != i) {
                std::string tmp = baraja[i];
                baraja[i] = baraja[j];
                baraja[j] = tmp;
            }
        }

        // Evitamos repetir al mismo culpable en partidas consecutivas si el frente coincide
        if (!this->ultimoCulpableId.empty() && baraja[0] == this->ultimoCulpableId) {
            unsigned int r = siguienteNumeroAleatorio(semillaExtra + 73u);
            Designar::nat_t idxCambio = 1 + static_cast<Designar::nat_t>(r % (baraja.size() - 1));
            std::string tmp = baraja[0];
            baraja[0] = baraja[idxCambio];
            baraja[idxCambio] = tmp;
        }
    }

    // Encolamos el nuevo orden sorpresa en Designar::DynQueue
    for (Designar::nat_t i = 0; i < baraja.size(); ++i) {
        this->colaRotacionCulpables.put(baraja[i]);
    }
}

void GestorCasoRotativo::inicializar() {
    this->colaRotacionCulpables.clear();
    this->sospechososOficiales.clear();
    this->arbolPistasCaso.clear();

    // Registramos los 3 sospechosos oficiales en Designar::DynArray
    this->sospechososOficiales.append("damian");
    this->sospechososOficiales.append("alice");
    this->sospechososOficiales.append("kael");

    // Generamos un lote inicial barajado sin orden fijo y seleccionamos el culpable sorpresa
    recargarColaBarajada(17u);
    rotarCulpable();

    // Poblamos las pistas generales de habitacion1 y la estructura modular para hab 2..5
    inicializarPistasBase();
}

void GestorCasoRotativo::inicializarPistasBase() {
    // ------------------------------------------------------------------------
    // Habitacion 1: UNICAMENTE pistas GENERALES (base comun de la investigacion)
    // ------------------------------------------------------------------------
    registrarPistaGeneral(
        "hab1_copa_anillo",
        1,
        "Copa y anillo brillante",
        "Eleanor bebio de esta copa antes de caer. Dejaron un anillo junto a ella.",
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
    // Habitacion 2 (ejemplo modular listo para ampliar por habitacion/culpable):
    //   - Pista general de la sala
    //   - Pistas especificas que solo aparecen segun quien sea el culpable activo
    // ------------------------------------------------------------------------
    registrarPistaGeneral(
        "hab2_registro_biblioteca",
        2,
        "Cenizas en la biblioteca",
        "Restos de papel quemado recientemente en habitacion biblioteca.",
        ""
    );

    registrarPistaPorCulpable(
        "hab2_kael_ganzua",
        2,
        "kael",
        "Marcas de ganzua en la cerradura",
        "Solo alguien que conoce cada mecanismo y cerradura de la casa pudo manipularla sin ruido.",
        ""
    );

    registrarPistaPorCulpable(
        "hab2_alice_marcapaginas",
        2,
        "alice",
        "Marcapaginas de la biblioteca",
        "Un marcapaginas olvidado cerca de la puerta contradice que no saliera de la biblioteca.",
        ""
    );

    registrarPistaPorCulpable(
        "hab2_damian_reloj",
        2,
        "damian",
        "Nota tensa sobre el compromiso",
        "Una carta sin enviar dirigida a Eleanor revela una fuerte discusion horas antes del crimen.",
        ""
    );
}

std::string GestorCasoRotativo::rotarCulpable() {
    return seleccionarCulpableAleatorio(0u);
}

std::string GestorCasoRotativo::seleccionarCulpableAleatorio(unsigned int semilla) {
    // Cuando la cola sorpresa se vacia, generamos un nuevo lote barajado en DynQueue
    // evitando que el primer elemento repita al ultimo culpable jugado.
    if (this->colaRotacionCulpables.is_empty()) {
        recargarColaBarajada(semilla);
    }

    if (this->colaRotacionCulpables.is_empty()) {
        this->culpableActualId = "damian";
        this->ultimoCulpableId = this->culpableActualId;
        return this->culpableActualId;
    }

    std::string elegido = this->colaRotacionCulpables.get();
    if (!this->ultimoCulpableId.empty() && elegido == this->ultimoCulpableId &&
        !this->colaRotacionCulpables.is_empty()) {
        // Si por algun ajuste previo coincidia, intercambiamos con el siguiente en cola
        std::string alternativo = this->colaRotacionCulpables.get();
        this->colaRotacionCulpables.put(elegido);
        elegido = alternativo;
    }

    this->culpableActualId = elegido;
    this->ultimoCulpableId = elegido;
    return this->culpableActualId;
}

bool GestorCasoRotativo::establecerCulpable(const std::string& idCulpable) {
    if (idCulpable != "kael" && idCulpable != "alice" && idCulpable != "damian") {
        return false;
    }
    this->culpableActualId = idCulpable;
    this->ultimoCulpableId = idCulpable;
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
    // En habitacion1 solo se admiten pistas generales segun las reglas del diseño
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

    // Recorrido in-order del AVLTree de DeSiGNAR filtrando por habitacion y culpable activo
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
