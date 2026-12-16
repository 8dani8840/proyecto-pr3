#ifndef GESTOR_PISTAS_VISUALES_HPP
#define GESTOR_PISTAS_VISUALES_HPP

// ============================================================================
// GestorPistasVisuales.hpp
// Módulo 100% C++17 + DeSiGNAR para almacenar las pistas visuales recolectadas
// en habitacion1 (y el resto del caso) dentro de un Árbol AVL autobalanceado.
//
// Estructuras de DeSiGNAR utilizadas:
//   - Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>:
//       Mantiene las pistas ordenadas alfabéticamente por su nombre sin
//       duplicados, con inserción y búsqueda en O(log n).
//   - Designar::DynArray<PistaVisual>:
//       Arreglo dinámico de DeSiGNAR para exportar el recorrido in-order
//       hacia la interfaz de Godot sin usar std::vector ni arreglos crudos.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <string>

// Registro individual de una pista guardada en el Árbol AVL.
// La clave lógica es `nombre` (por ejemplo: "Copa y anillo brillante", "Daga").
struct PistaVisual {
    std::string nombre;           // Clave única en el AVLTree y texto visible en el panel
    std::string rutaImagen;       // Recurso en Godot (ej. "res://assets/pista1.png")
    std::string textoCorto;       // Texto narrativo breve al inspeccionar/recolectar
    int ordenDescubrimiento;      // Orden cronológico en el que se halló la pista

    // Constructor por defecto con asignaciones explícitas en el cuerpo
    PistaVisual();

    // Constructor parametrizado con asignaciones explícitas en el cuerpo
    PistaVisual(const std::string& nombrePista,
                const std::string& rutaRecurso,
                const std::string& descripcionCorta,
                int orden = 0);
};

// Funtor de comparación estricta (strict weak ordering) para Designar::AVLTree.
// Ordena por `nombre` (lexicográficamente) y permite que el AVL detecte
// duplicados automáticamente: si !(a < b) && !(b < a), ambos tienen el mismo nombre.
struct CmpPistaVisualPorNombre {
    bool operator()(const PistaVisual& a, const PistaVisual& b) const {
        return a.nombre < b.nombre;
    }
};

// Gestor principal de pistas visuales respaldado por Designar::AVLTree.
class GestorPistasVisuales {
private:
    // Árbol AVL de DeSiGNAR: garantiza altura O(log n) mediante rotaciones automáticas
    Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre> arbolPistas;

    // Contador incremental para registrar el orden en que el jugador halló cada pista
    int contadorOrden;

public:
    GestorPistasVisuales();
    ~GestorPistasVisuales() = default;

    // Normaliza cualquier nombre interno/archivo (ej. "diario_damian", "diario_kael",
    // "joya_kael", "mapa_joyas") al nombre limpio visible para el jugador ("diario",
    // "joya", "mapa de joyas") sin revelar sospechosos ni guiones bajos.
    static std::string limpiarNombreVisible(const std::string& nombreCrudo);

    // Inserta una pista en el AVLTree si su nombre limpio aún no existe.
    // Devuelve true si se insertó como nueva, false si ya existía (evita duplicados).
    bool insertarPista(const std::string& nombre,
                       const std::string& rutaImagen,
                       const std::string& textoCorto);

    // Verifica en O(log n) si una pista con ese nombre ya está guardada en el AVL.
    bool contienePista(const std::string& nombre) const;

    // Busca una pista por su nombre exacto en O(log n) y retorna puntero constante (o nullptr).
    const PistaVisual* buscarPorNombre(const std::string& nombre) const;

    // Recorre el AVLTree en in-order y retorna un DynArray de DeSiGNAR con las pistas ordenadas.
    Designar::DynArray<PistaVisual> obtenerPistasOrdenadas() const;

    // Retorna la cantidad total de pistas guardadas en el AVLTree.
    int getTotalPistas() const;

    // Indica si el árbol de pistas está vacío.
    bool estaVacio() const;

    // Vacía completamente el árbol AVL y reinicia el contador de descubrimiento.
    void limpiar();
};

#endif // GESTOR_PISTAS_VISUALES_HPP
