#include "structures/MapaHabitacion4.hpp"

// ============================================================================
// Implementación de structs auxiliares con asignaciones explícitas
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
// Implementación de MapaHabitacion4 (DynArray + AVLTree + HashTable + DynStack)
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
    this->historialHab4.push("Habitación 4 inicializada con colisiones de muebles y límites DeSiGNAR.");
}

void MapaHabitacion4::inicializarObstaculos() {
    // ------------------------------------------------------------------------
    // 1. Límites exteriores de habitacion4 (viewport 1280 x 720)
    //    Evitan que Elara salga por los bordes o suba por las paredes traseras.
    // ------------------------------------------------------------------------
    this->obstaculos.append(ObstaculoHab4("pared_trasera",    0.0f,   0.0f, 1280.0f, 470.0f));
    this->obstaculos.append(ObstaculoHab4("borde_inferior",   0.0f, 696.0f, 1280.0f,  24.0f));
    this->obstaculos.append(ObstaculoHab4("borde_izquierdo",  0.0f,   0.0f,   28.0f, 720.0f));
    this->obstaculos.append(ObstaculoHab4("borde_derecho", 1252.0f,   0.0f,   28.0f, 720.0f));

    // ------------------------------------------------------------------------
    // 2. Colisiones reales sobre cada mueble visible en `habitacion4.png`
    //    (alineadas al fondo escalado a 1280x720 para que Elara rodee todo):
    // ------------------------------------------------------------------------
    // Maletas esquina inferior izquierda
    this->obstaculos.append(ObstaculoHab4("maletas_izq",        24.0f, 520.0f,  72.0f, 145.0f));
    // Tocador con espejo y taburete (izquierda)
    this->obstaculos.append(ObstaculoHab4("tocador_izq",        58.0f, 455.0f, 178.0f, 170.0f));
    // Armario de madera junto al tocador
    this->obstaculos.append(ObstaculoHab4("armario_izq",       224.0f, 455.0f, 102.0f, 110.0f));
    // Chimenea, mesita de té, reloj de pie y sillón rojo
    this->obstaculos.append(ObstaculoHab4("chimenea_sillon",   330.0f, 455.0f, 205.0f,  86.0f));
    // Cama con dosel central (el mueble protagonista de habitacion4)
    this->obstaculos.append(ObstaculoHab4("cama_dosel",        542.0f, 450.0f, 198.0f, 118.0f));
    // Escritorio con lámpara, silla y biombo (derecha del centro)
    this->obstaculos.append(ObstaculoHab4("escritorio_silla",  770.0f, 460.0f, 184.0f, 112.0f));
    // Cajas de madera apiladas
    this->obstaculos.append(ObstaculoHab4("cajas_madera",      970.0f, 468.0f,  66.0f,  92.0f));
    // Cofre grande con cerradura de combinación (derecha)
    this->obstaculos.append(ObstaculoHab4("cofre_grande",     1026.0f, 496.0f, 140.0f, 145.0f));
    // Librero, globo terráqueo y baúl derecho
    this->obstaculos.append(ObstaculoHab4("librero_baul_der", 1164.0f, 460.0f, 116.0f, 205.0f));
}

void MapaHabitacion4::inicializarZonasInteres() {
    // Todas las coordenadas clave se indexan en Designar::AVLTree para consulta O(log n)
    this->zonasInteres.insert(ZonaInteresHab4(
        "spawn_jugador", 640.0f, 635.0f, "Zona transitable central frente a la cama."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_tocador", 160.0f, 640.0f, "Tocador con espejo y frascos en la pared izquierda."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_chimenea", 420.0f, 565.0f, "Chimenea encendida junto al sillón antiguo."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_cama", 640.0f, 588.0f, "Cama con dosel de Eleanor Blackwood."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_escritorio", 860.0f, 595.0f, "Escritorio con lámpara encendida y libros."));
    this->zonasInteres.insert(ZonaInteresHab4(
        "poi_cofre", 1090.0f, 655.0f, "Cofre reforzado con cerradura de combinación."));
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
