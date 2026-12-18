#ifndef MAPA_HABITACION4_HPP
#define MAPA_HABITACION4_HPP

// ============================================================================
// MapaHabitacion4.hpp
// Modelo geometrico y de dominio 100% C++17 + DeSiGNAR para habitacion4
// (Dormitorio Gotico - `res://assets/habitacion4.png` en viewport 1280x720).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DynArray<ObstaculoHab4>:
//        Almacena UNICAMENTE las colisiones esenciales de habitacion4:
//        los 4 limites exteriores de la sala y los 2 muebles principales
//        estrictamente necesarios (tocador izquierdo y cama con dosel central)
//        con holgura suficiente para que Elara se mueva con comodidad.
//   2) Designar::AVLTree<ZonaInteresHab4, CmpZonaInteresHab4>:
//        Arbol AVL autobalanceado con busqueda O(log n) para las coordenadas
//        clave de habitacion4 (spawn del jugador y puntos de interes para
//        camara con zoom e inspeccion).
//   3) Designar::SeparateChainingHashTable<EstadoZonaHab4, CmpEstadoZonaHab4>:
//        Tabla Hash O(1) que registra que zonas/muebles han sido inspeccionados.
//   4) Designar::DynStack<std::string>:
//        Bitacora LIFO de eventos ocurridos dentro de habitacion4.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <stack.hpp>
#include <string>

struct ObstaculoHab4 {
    std::string id;
    float x;
    float y;
    float ancho;
    float alto;

    ObstaculoHab4();
    ObstaculoHab4(const std::string& p_id, float p_x, float p_y, float p_ancho, float p_alto);

    float centroX() const;
    float centroY() const;
};

struct ZonaInteresHab4 {
    std::string clave;
    float x;
    float y;
    std::string descripcion;

    ZonaInteresHab4();
    ZonaInteresHab4(const std::string& p_clave, float p_x, float p_y, const std::string& p_desc);
};

struct CmpZonaInteresHab4 {
    bool operator()(const ZonaInteresHab4& a, const ZonaInteresHab4& b) const {
        return a.clave < b.clave;
    }
};

struct EstadoZonaHab4 {
    std::string clave;
    bool visitada;

    EstadoZonaHab4();
    EstadoZonaHab4(const std::string& p_clave, bool p_visitada);

    bool operator==(const EstadoZonaHab4& otro) const;
};

struct CmpEstadoZonaHab4 {
    bool operator()(const EstadoZonaHab4& a, const EstadoZonaHab4& b) const {
        return a.clave == b.clave;
    }
};

class MapaHabitacion4 {
private:
    Designar::DynArray<ObstaculoHab4> obstaculos;
    Designar::AVLTree<ZonaInteresHab4, CmpZonaInteresHab4> zonasInteres;
    Designar::SeparateChainingHashTable<EstadoZonaHab4, CmpEstadoZonaHab4> estadosZonas;
    Designar::DynStack<std::string> historialHab4;

    static Designar::nat_t hashEstadoZona(const EstadoZonaHab4& est);
    void inicializarObstaculos();
    void inicializarZonasInteres();

public:
    MapaHabitacion4();
    ~MapaHabitacion4() = default;

    void reiniciar();

    // Aplica ajustes especificos de colision segun el culpable activo sobre el
    // Designar::DynArray<ObstaculoHab4> (para Alice baja la colision a la altura
    // de la cama/mesa sin alterar los casos de Damian ni Kael).
    void aplicarAjusteCulpable(const std::string& culpableId);

    // Retorna el DynArray de muros y muebles para construir StaticBody2D en Godot 4.7
    const Designar::DynArray<ObstaculoHab4>& obtenerObstaculos() const;

    // Consulta O(log n) en el AVLTree de zonas clave de habitacion4
    const ZonaInteresHab4* buscarZonaInteres(const std::string& clave) const;

    // Marca una zona como visitada en la Tabla Hash O(1) y la registra en el DynStack
    bool marcarZonaVisitada(const std::string& clave);
    bool estaZonaVisitada(const std::string& clave) const;
};

#endif // MAPA_HABITACION4_HPP
