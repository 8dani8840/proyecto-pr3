#ifndef GESTOR_PISTAS_VISUALES_HPP
#define GESTOR_PISTAS_VISUALES_HPP

// ============================================================================
// GestorPistasVisuales.hpp
// Modulo 100% C++17 + DeSiGNAR para almacenar las pistas visuales recolectadas
// en habitacion1 (y el resto del caso) dentro de un Arbol AVL autobalanceado.
//
// Estructuras de DeSiGNAR utilizadas:
//   - Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>:
//       Mantiene las pistas ordenadas alfabeticamente por su nombre sin
//       duplicados, con insercion y busqueda en O(log n).
//   - Designar::DynArray<PistaVisual>:
//       Arreglo dinamico de DeSiGNAR para exportar el recorrido in-order
//       hacia la interfaz de Godot sin usar std::vector ni arreglos crudos.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <string>

// Registro individual de una pista guardada en el Arbol AVL.
// La clave logica es `nombre` (por ejemplo: "Copa y anillo brillante", "Daga").
struct PistaVisual {
    std::string nombre;           // Clave unica en el AVLTree y texto visible en el panel
    std::string rutaImagen;       // Recurso en Godot (ej. "res://assets/pista1.png")
    std::string textoCorto;       // Texto narrativo breve al inspeccionar/recolectar
    int ordenDescubrimiento;      // Orden cronologico en el que se hallo la pista

    // Constructor por defecto con asignaciones explicitas en el cuerpo
    PistaVisual();

    // Constructor parametrizado con asignaciones explicitas en el cuerpo
    PistaVisual(const std::string& nombrePista,
                const std::string& rutaRecurso,
                const std::string& descripcionCorta,
                int orden = 0);
};

// Funtor de comparacion estricta (strict weak ordering) para Designar::AVLTree.
// Ordena por `nombre` (lexicograficamente) y permite que el AVL detecte
// duplicados automaticamente: si !(a < b) && !(b < a), ambos tienen el mismo nombre.
struct CmpPistaVisualPorNombre {
    bool operator()(const PistaVisual& a, const PistaVisual& b) const {
        return a.nombre < b.nombre;
    }
};

// Gestor principal de pistas visuales respaldado por Designar::AVLTree.
class GestorPistasVisuales {
private:
    // Arbol AVL de DeSiGNAR: garantiza altura O(log n) mediante rotaciones automaticas
    Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre> arbolPistas;

    // Contador incremental para registrar el orden en que el jugador hallo cada pista
    int contadorOrden;

public:
    GestorPistasVisuales();
    ~GestorPistasVisuales() = default;

    // Normaliza cualquier nombre interno/archivo (ej. "diario_damian", "diario_kael",
    // "joya_kael", "mapa_joyas") al nombre limpio visible para el jugador ("diario",
    // "joya", "mapa de joyas") sin revelar sospechosos ni guiones bajos.
    static std::string limpiarNombreVisible(const std::string& nombreCrudo);

    // Inserta una pista en el AVLTree si su nombre limpio aun no existe.
    // Devuelve true si se inserto como nueva, false si ya existia (evita duplicados).
    bool insertarPista(const std::string& nombre,
                       const std::string& rutaImagen,
                       const std::string& textoCorto);

    // Verifica en O(log n) si una pista con ese nombre ya esta guardada en el AVL.
    bool contienePista(const std::string& nombre) const;

    // Busca una pista por su nombre exacto en O(log n) y retorna puntero constante (o nullptr).
    const PistaVisual* buscarPorNombre(const std::string& nombre) const;

    // Recorre el AVLTree en in-order y retorna un DynArray de DeSiGNAR con las pistas ordenadas.
    Designar::DynArray<PistaVisual> obtenerPistasOrdenadas() const;

    // Retorna la cantidad total de pistas guardadas en el AVLTree.
    int getTotalPistas() const;

    // Indica si el arbol de pistas esta vacio.
    bool estaVacio() const;

    // Elimina una pista especifica del AVLTree en O(log n) por su nombre.
    // Devuelve true si existia y fue eliminada.
    bool eliminarPista(const std::string& nombre);

    // Elimina del AVLTree unicamente las pistas indicadas en un Designar::DynArray,
    // conservando intactas todas las demas pistas de otras habitaciones.
    int eliminarPistasPorLista(const Designar::DynArray<std::string>& nombres);

    // Vacia completamente el arbol AVL y reinicia el contador de descubrimiento.
    void limpiar();
};

#endif // GESTOR_PISTAS_VISUALES_HPP
