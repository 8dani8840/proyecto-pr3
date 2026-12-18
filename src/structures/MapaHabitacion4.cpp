#include "structures/MapaHabitacion4.hpp"

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas
// ============================================================================

ObstaculoHab4::ObstaculoHab4() {
    this->id = "";
    this->x = 0.0f;
    this->y = 0.0f;
    this->ancho = 0.0f;
    this->alto = 0.0f;
}

ObstaculoHab4::ObstaculoHab4(const std::string& p_id, float p_x, float p_y, float p_ancho, float p_alto) {
    this->id = p_id;
    this->x = p_x;
    this->y = p_y;
    this->ancho = p_ancho;
    this->alto = p_alto;
}

float ObstaculoHab4::centroX() const {
    return this->x + (this->ancho * 0.5f);
}

float ObstaculoHab4::centroY() const {
    return this->y + (this->alto * 0.5f);
}

ZonaInteresHab4::ZonaInteresHab4() {
    this->clave = "";
    this->x = 0.0f;
    this->y = 0.0f;
    this->descripcion = "";
}

ZonaInteresHab4::ZonaInteresHab4(const std::string& p_clave, float p_x, float p_y, const std::string& p_desc) {
    this->clave = p_clave;
    this->x = p_x;
    this->y = p_y;
    this->descripcion = p_desc;
}

EstadoZonaHab4::EstadoZonaHab4() {
    this->clave = "";
    this->visitada = false;
}

EstadoZonaHab4::EstadoZonaHab4(const std::string& p_clave, bool p_visitada) {
    this->clave = p_clave;
    this->visitada = p_visitada;
}

bool EstadoZonaHab4::operator==(const EstadoZonaHab4& otro) const {
    return this->clave == otro.clave;
}

// ============================================================================
// Implementacion de MapaHabitacion4 (DynArray + AVLTree + HashTable + DynStack)
// ============================================================================

Designar::nat_t MapaHabitacion4::hashEstadoZona(const EstadoZonaHab4& est) {
    Designar::nat_t h = 2166136261u;
    for (std::size_t i = 0; i < est.clave.size(); ++i) {
        h ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(est.clave[i]));
        h *= 16777619u;
    }
    return h;
}

MapaHabitacion4::MapaHabitacion4()
    : estadosZonas(13, CmpEstadoZonaHab4(), &MapaHabitacion4::hashEstadoZona) {
    this->obstaculos.clear();
    this->zonasInteres.clear();
    this->historialHab4.clear();
    reiniciar();
}

void MapaHabitacion4::reiniciar() {
    this->obstaculos.clear();
    this->zonasInteres.clear();
    this->estadosZonas.clear();
    this->historialHab4.clear();

    inicializarObstaculos();
    inicializarZonasInteres();
    this->historialHab4.push("Habitacion 4 inicializada con colisiones de muebles y limites DeSiGNAR.");
}

void MapaHabitacion4::inicializarObstaculos() {
    // ------------------------------------------------------------------------
    // 1. Limites exteriores esenciales de habitacion4 (viewport 1280 x 720)
    //    Se reduce la pared trasera (470 -> 430 px) y los bordes laterales
    //    (28 -> 24 px) para ampliar la zona transitable del suelo.
    // ------------------------------------------------------------------------
    this->obstaculos.append(ObstaculoHab4("pared_trasera",    0.0f,   0.0f, 1280.0f, 430.0f));
    this->obstaculos.append(ObstaculoHab4("borde_inferior",   0.0f, 698.0f, 1280.0f,  22.0f));
    this->obstaculos.append(ObstaculoHab4("borde_izquierdo",  0.0f,   0.0f,   24.0f, 720.0f));
    this->obstaculos.append(ObstaculoHab4("borde_derecho", 1256.0f,   0.0f,   24.0f, 720.0f));

    // ------------------------------------------------------------------------
    // 2. Colisiones internas reducidas (de 9 muebles a solo los 2 esenciales):
    //    Se eliminaron maletas, armario, chimenea/sillon, escritorio/silla,
    //    cajas de madera, cofre grande y librero/baul derecho porque cerraban
    //    demasiado el paso. Solo permanecen el tocador y la cama con dosel,
    //    con margenes generosos alrededor para caminar con total holgura.
    // ------------------------------------------------------------------------
    // Tocador izquierdo (compactado: termina en y = 560, dejando 138 px libres abajo)
    this->obstaculos.append(ObstaculoHab4("tocador_izq",     70.0f, 455.0f, 130.0f, 105.0f));
    // Cama con dosel central (compactada: termina en y = 540, amplio espacio a los lados)
    this->obstaculos.append(ObstaculoHab4("cama_dosel",     565.0f, 445.0f, 150.0f,  95.0f));
}

void MapaHabitacion4::inicializarZonasInteres() {
    // Todas las coordenadas clave se indexan en Designar::AVLTree para consulta O(log n)
    this->zonasInteres.insert(ZonaInteresHab4(
        "spawn_jugador", 640.0f, 635.0f, "Zona transitable central frente a la cama."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_tocador", 160.0f, 640.0f, "Tocador con espejo y frascos en la pared izquierda."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_chimenea", 420.0f, 565.0f, "Chimenea encendida junto al sillon antiguo."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_cama", 640.0f, 588.0f, "Cama con dosel de Eleanor Blackwood."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_escritorio", 860.0f, 595.0f, "Escritorio con lampara encendida y libros."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "pista_alice_amenazas", 755.0f, 576.0f,
        "Esquina discreta junto a la cama y el escritorio donde se ocultan las amenazas (Alice)."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "pista_alice_retrato", 335.0f, 448.0f,
        "Tramo de la pared trasera donde se oculta el retrato danado (solo Alice)."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "pista_kael_diario", 218.0f, 522.0f,
        "Sombra discreta junto al tocador donde se oculta el diario (solo Kael)."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "pista_kael_cofre_llave", 736.0f, 528.0f,
        "Esquina discreta junto a la cama donde se oculta cofre_llave (solo Kael)."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_cofre", 1090.0f, 655.0f, "Cofre reforzado con cerradura de combinacion."));
}

void MapaHabitacion4::aplicarAjusteCulpable(const std::string& culpableId) {
    // Restauramos primero los obstaculos base para no acumular ajustes previos
    this->obstaculos.clear();
    inicializarObstaculos();

    // Ajuste exclusivo cuando Alice es la culpable (no afecta a Damian ni Kael):
    // bajamos ligeramente la colision a la altura de la cama (y = 540 -> 567) y
    // cubrimos el frente del escritorio para evitar que el personaje camine casi
    // encima de la mesa, conservando paso amplio en el suelo (y = 567..698).
    if (culpableId == "alice") {
        for (Designar::nat_t i = 0; i < this->obstaculos.size(); ++i) {
            if (this->obstaculos[i].id == "cama_dosel") {
                this->obstaculos[i].alto = 122.0f;
            }
        }
        this->obstaculos.append(ObstaculoHab4("escritorio_alice", 770.0f, 445.0f, 160.0f, 120.0f));
        this->historialHab4.push("Colision de cama/mesa ajustada exclusivamente para el caso de Alice.");
    }
}

const Designar::DynArray<ObstaculoHab4>& MapaHabitacion4::obtenerObstaculos() const {
    return this->obstaculos;
}

const ZonaInteresHab4* MapaHabitacion4::buscarZonaInteres(const std::string& clave) const {
    ZonaInteresHab4 dummy(clave, 0.0f, 0.0f, "");
    Designar::AVLTree<ZonaInteresHab4, CmpZonaInteresHab4>& arbolMutable =
        const_cast<Designar::AVLTree<ZonaInteresHab4, CmpZonaInteresHab4>&>(this->zonasInteres);
    return arbolMutable.search(dummy);
}

bool MapaHabitacion4::marcarZonaVisitada(const std::string& clave) {
    EstadoZonaHab4 dummy(clave, false);
    if (EstadoZonaHab4* existente = this->estadosZonas.search(dummy)) {
        if (existente->visitada) {
            return false;
        }
        existente->visitada = true;
    } else {
        this->estadosZonas.insert(EstadoZonaHab4(clave, true));
    }
    this->historialHab4.push("Zona inspeccionada en habitacion4: " + clave);
    return true;
}

bool MapaHabitacion4::estaZonaVisitada(const std::string& clave) const {
    EstadoZonaHab4 dummy(clave, false);
    Designar::SeparateChainingHashTable<EstadoZonaHab4, CmpEstadoZonaHab4>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<EstadoZonaHab4, CmpEstadoZonaHab4>&>(this->estadosZonas);
    EstadoZonaHab4* existente = tablaMutable.search(dummy);
    return (existente != nullptr) && existente->visitada;
}
