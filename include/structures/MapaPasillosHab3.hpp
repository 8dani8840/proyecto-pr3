#ifndef MAPA_PASILLOS_HAB3_HPP
#define MAPA_PASILLOS_HAB3_HPP

// ============================================================================
// MapaPasillosHab3.hpp
// Modelo geométrico y de navegación 100% C++17 + DeSiGNAR para los pasillos
// de habitacion3 (res://assets/habitacion3.png escalada a 1280x720).
//
// Estructuras de DeSiGNAR utilizadas:
//   - Designar::DynArray<RectParedHab3>:
//       Almacena cada muro exterior e interior de los pasillos de habitacion3
//       para construir colisiones StaticBody2D y validar transitabilidad.
//   - Designar::AVLTree<ZonaPasilloHab3, CmpZonaPasilloHab3>:
//       Índice balanceado O(log n) de puntos de interés dentro de los pasillos
//       (spawn del jugador, spawn del monstruo, aviso oculto, pista oculta).
//   - Designar::DynQueue<CeldaGridHab3>:
//       Cola FIFO para búsqueda en anchura (BFS) sobre la rejilla de pasillos,
//       permitiendo que la IA de `mounstruo` rodee muros sin cruzarlos nunca.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <queue.hpp>
#include <string>

struct RectParedHab3 {
    std::string id;
    float x;       // Esquina superior izquierda X (mundo 1280x720)
    float y;       // Esquina superior izquierda Y (mundo 1280x720)
    float ancho;   // Ancho del muro en píxeles
    float alto;    // Alto del muro en píxeles

    RectParedHab3();
    RectParedHab3(const std::string& idPared, float posX, float posY, float w, float h);

    // Centro geométrico para colocar el CollisionShape2D en Godot
    float centroX() const;
    float centroY() const;

    // Comprueba si un punto (con margen de radio) colisiona con este muro
    bool contienePuntoConMargen(float px, float py, float margen) const;
};

struct ZonaPasilloHab3 {
    std::string clave;
    float x;
    float y;
    std::string descripcion;

    ZonaPasilloHab3();
    ZonaPasilloHab3(const std::string& idZona, float posX, float posY, const std::string& desc);
};

// Funtor de comparación estricta para Designar::AVLTree<ZonaPasilloHab3>
struct CmpZonaPasilloHab3 {
    bool operator()(const ZonaPasilloHab3& a, const ZonaPasilloHab3& b) const {
        return a.clave < b.clave;
    }
};

struct CeldaGridHab3 {
    int col;
    int fila;

    CeldaGridHab3();
    CeldaGridHab3(int c, int f);
};

struct Punto2DHab3 {
    float x;
    float y;

    Punto2DHab3();
    Punto2DHab3(float px, float py);
};

class MapaPasillosHab3 {
private:
    static constexpr float ANCHO_MUNDO = 1280.0f;
    static constexpr float ALTO_MUNDO = 720.0f;
    static constexpr int TAM_CELDA = 20;
    static constexpr int COLUMNAS = 64; // 1280 / 20
    static constexpr int FILAS = 36;    // 720 / 20

    // Lista de muros que delimitan estrictamente los pasillos
    Designar::DynArray<RectParedHab3> paredes;

    // Árbol AVL con las coordenadas clave dentro de los pasillos transitables
    Designar::AVLTree<ZonaPasilloHab3, CmpZonaPasilloHab3> zonasClave;

    // Rejilla binaria precalculada en DynArray<int> (1 = pasillo libre, 0 = pared)
    Designar::DynArray<int> rejillaTransitable;

    void inicializarParedes();
    void inicializarZonasClave();
    void construirRejillaTransitable();

    int indiceCelda(int col, int fila) const;
    bool esCeldaValida(int col, int fila) const;
    CeldaGridHab3 mundoACelda(float x, float y) const;
    Punto2DHab3 celdaAMundo(int col, int fila) const;
    CeldaGridHab3 buscarCeldaLibreCercana(CeldaGridHab3 origen) const;

public:
    MapaPasillosHab3();
    ~MapaPasillosHab3() = default;

    // Retorna todas las paredes para generar los StaticBody2D/CollisionShape2D en Godot
    const Designar::DynArray<RectParedHab3>& obtenerParedes() const;

    // Consulta O(log n) en el AVLTree de zonas clave ("spawn_jugador", "spawn_mounstruo", etc.)
    const ZonaPasilloHab3* buscarZonaClave(const std::string& clave) const;

    // Valida si una coordenada (x, y) con un radio de colisión está libre de paredes
    bool esPosicionTransitable(float x, float y, float margen) const;

    // IA BFS (Designar::DynQueue): calcula el siguiente punto objetivo por los pasillos
    // para ir desde (origenX, origenY) hasta (destinoX, destinoY) rodeando paredes.
    Punto2DHab3 calcularSiguientePasoBFS(float origenX, float origenY,
                                         float destinoX, float destinoY) const;
};

#endif // MAPA_PASILLOS_HAB3_HPP
