#ifndef GESTOR_CASO_ROTATIVO_HPP
#define GESTOR_CASO_ROTATIVO_HPP

// ============================================================================
// GestorCasoRotativo.hpp
// Módulo de dominio 100% C++17 + DeSiGNAR que administra:
//   1) La rotación del culpable del caso entre los 3 sospechosos oficiales
//      ("kael", "alice", "damian") mediante una cola circular FIFO.
//   2) El catálogo de pistas generales (base en habitacion1 y siguientes) y
//      pistas específicas según el culpable activo (habitaciones 2..5) dentro
//      de un Árbol AVL de DeSiGNAR.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - Designar::DynQueue<std::string>:
//       Cola FIFO circular para rotar de forma justa y determinista al culpable
//       entre partidas (Kael -> Alice -> Damián -> Kael...).
//   - Designar::AVLTree<PistaCaso, CmpPistaCaso>:
//       Árbol autobalanceado que almacena las pistas del caso ordenadas por
//       su clave única sin duplicados, con búsqueda O(log n).
//   - Designar::DynArray<PistaCaso>:
//       Arreglo dinámico para devolver las pistas activas de una habitación.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <queue.hpp>
#include <string>

// Define si una pista aplica siempre (GENERAL) o solo cuando cierto sospechoso es culpable.
enum class AlcancePistaCaso {
    GENERAL = 0,
    POR_CULPABLE = 1
};

// Registro de pista en el catálogo del caso (habitaciones 1..5).
struct PistaCaso {
    std::string claveUnica;   // Clave única en el AVLTree (ej. "hab1_copa_anillo", "hab2_kael_llave")
    int habitacionId;         // Habitación donde aparece (1..5)
    AlcancePistaCaso alcance; // GENERAL o POR_CULPABLE
    std::string culpableId;   // "" si es GENERAL; "kael", "alice" o "damian" si es POR_CULPABLE
    std::string nombre;       // Nombre visible en el expediente
    std::string descripcion;  // Descripción narrativa de la pista
    std::string rutaImagen;   // Recurso visual asociado (ej. "res://assets/pista1.png")

    PistaCaso();
    PistaCaso(const std::string& clave,
              int idHabitacion,
              AlcancePistaCaso tipoAlcance,
              const std::string& idCulpable,
              const std::string& nombrePista,
              const std::string& descPista,
              const std::string& imagen);
};

// Funtor de comparación estricta por claveUnica para Designar::AVLTree.
struct CmpPistaCaso {
    bool operator()(const PistaCaso& a, const PistaCaso& b) const {
        return a.claveUnica < b.claveUnica;
    }
};

class GestorCasoRotativo {
private:
    // Cola circular de DeSiGNAR que rota el culpable entre "kael", "alice" y "damian"
    Designar::DynQueue<std::string> colaRotacionCulpables;

    // Árbol AVL de DeSiGNAR con todas las pistas generales y específicas por culpable
    Designar::AVLTree<PistaCaso, CmpPistaCaso> arbolPistasCaso;

    // Identificador del culpable activo en la partida actual
    std::string culpableActualId;

    // Carga las pistas base (habitacion1 generales + plantilla modular para hab 2..5)
    void inicializarPistasBase();

public:
    GestorCasoRotativo();
    ~GestorCasoRotativo() = default;

    // Reinicia la cola de rotación y las pistas base (coloca al primer culpable activo)
    void inicializar();

    // Rota al siguiente culpable en la cola FIFO (Damián -> Kael -> Alice -> Damián)
    std::string rotarCulpable();

    // Selecciona/rota el culpable de forma sorpresiva en modo automático usando la cola FIFO
    std::string seleccionarCulpableAleatorio(unsigned int semilla);

    // Establece explícitamente un culpable válido ("kael", "alice", "damian")
    bool establecerCulpable(const std::string& idCulpable);

    // Retorna el id del culpable de la partida actual
    std::string getCulpableActualId() const;

    // Registra una pista GENERAL (disponible sin importar quién sea el culpable)
    bool registrarPistaGeneral(const std::string& claveUnica,
                               int habitacionId,
                               const std::string& nombre,
                               const std::string& descripcion,
                               const std::string& rutaImagen);

    // Registra una pista ESPECÍFICA para un culpable concreto en una habitación (2..5)
    bool registrarPistaPorCulpable(const std::string& claveUnica,
                                   int habitacionId,
                                   const std::string& culpableId,
                                   const std::string& nombre,
                                   const std::string& descripcion,
                                   const std::string& rutaImagen);

    // Devuelve en DynArray las pistas activas para `habitacionId` según la regla:
    //   - habitacionId == 1: SOLO pistas GENERALES.
    //   - habitacionId >= 2: pistas GENERALES + pistas de `culpableActualId`.
    Designar::DynArray<PistaCaso> obtenerPistasActivasParaHabitacion(int habitacionId) const;

    // Busca una pista específica del catálogo por su clave única en O(log n)
    const PistaCaso* buscarPistaPorClave(const std::string& claveUnica) const;

    int getTotalPistasCatalogo() const;
};

#endif // GESTOR_CASO_ROTATIVO_HPP
