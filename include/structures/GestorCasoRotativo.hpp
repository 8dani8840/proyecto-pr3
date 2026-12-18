#ifndef GESTOR_CASO_ROTATIVO_HPP
#define GESTOR_CASO_ROTATIVO_HPP

// ============================================================================
// GestorCasoRotativo.hpp
// Modulo de dominio 100% C++17 + DeSiGNAR que administra:
//   1) La rotacion del culpable del caso entre los 3 sospechosos oficiales
//      ("kael", "alice", "damian") mediante una cola circular FIFO.
//   2) El catalogo de pistas generales (base en habitacion1 y siguientes) y
//      pistas especificas segun el culpable activo (habitaciones 2..5) dentro
//      de un Arbol AVL de DeSiGNAR.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - Designar::DynQueue<std::string>:
//       Cola FIFO de culpable sorpresa alimentada con barajado pseudoaleatorio
//       sin orden fijo y sin repetir al mismo culpable en partidas consecutivas.
//   - Designar::AVLTree<PistaCaso, CmpPistaCaso>:
//       Arbol autobalanceado que almacena las pistas del caso ordenadas por
//       su clave unica sin duplicados, con busqueda O(log n).
//   - Designar::DynArray<PistaCaso> y Designar::DynArray<std::string>:
//       Arreglos dinamicos para barajar sospechosos y devolver pistas activas.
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

// Registro de pista en el catalogo del caso (habitaciones 1..5).
struct PistaCaso {
    std::string claveUnica;   // Clave unica en el AVLTree (ej. "hab1_copa_anillo", "hab2_kael_llave")
    int habitacionId;         // Habitacion donde aparece (1..5)
    AlcancePistaCaso alcance; // GENERAL o POR_CULPABLE
    std::string culpableId;   // "" si es GENERAL; "kael", "alice" o "damian" si es POR_CULPABLE
    std::string nombre;       // Nombre visible en el expediente
    std::string descripcion;  // Descripcion narrativa de la pista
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

// Funtor de comparacion estricta por claveUnica para Designar::AVLTree.
struct CmpPistaCaso {
    bool operator()(const PistaCaso& a, const PistaCaso& b) const {
        return a.claveUnica < b.claveUnica;
    }
};

class GestorCasoRotativo {
private:
    // Cola FIFO de DeSiGNAR con el lote barajado de culpables sorpresa pendientes
    Designar::DynQueue<std::string> colaRotacionCulpables;

    // Arreglo dinamico de DeSiGNAR con los 3 sospechosos oficiales ("damian", "alice", "kael")
    Designar::DynArray<std::string> sospechososOficiales;

    // Arbol AVL de DeSiGNAR con todas las pistas generales y especificas por culpable
    Designar::AVLTree<PistaCaso, CmpPistaCaso> arbolPistasCaso;

    // Identificador del culpable activo y del ultimo asignado (evita repeticion consecutiva)
    std::string culpableActualId;
    std::string ultimoCulpableId;
    unsigned int estadoRng;

    // Helpers internos de entropia y recarga barajada en Designar::DynQueue
    unsigned int siguienteNumeroAleatorio(unsigned int semillaExtra);
    void recargarColaBarajada(unsigned int semillaExtra);

    // Carga las pistas base (habitacion1 generales + plantilla modular para hab 2..5)
    void inicializarPistasBase();

public:
    GestorCasoRotativo();
    ~GestorCasoRotativo() = default;

    // Reinicia la cola de rotacion y las pistas base (coloca al primer culpable activo)
    void inicializar();

    // Rota al siguiente culpable en la cola FIFO (Damian -> Kael -> Alice -> Damian)
    std::string rotarCulpable();

    // Selecciona/rota el culpable de forma sorpresiva en modo automatico usando la cola FIFO
    std::string seleccionarCulpableAleatorio(unsigned int semilla);

    // Establece explicitamente un culpable valido ("kael", "alice", "damian")
    bool establecerCulpable(const std::string& idCulpable);

    // Retorna el id del culpable de la partida actual
    std::string getCulpableActualId() const;

    // Registra una pista GENERAL (disponible sin importar quien sea el culpable)
    bool registrarPistaGeneral(const std::string& claveUnica,
                               int habitacionId,
                               const std::string& nombre,
                               const std::string& descripcion,
                               const std::string& rutaImagen);

    // Registra una pista ESPECIFICA para un culpable concreto en una habitacion (2..5)
    bool registrarPistaPorCulpable(const std::string& claveUnica,
                                   int habitacionId,
                                   const std::string& culpableId,
                                   const std::string& nombre,
                                   const std::string& descripcion,
                                   const std::string& rutaImagen);

    // Devuelve en DynArray las pistas activas para `habitacionId` segun la regla:
    //   - habitacionId == 1: SOLO pistas GENERALES.
    //   - habitacionId >= 2: pistas GENERALES + pistas de `culpableActualId`.
    Designar::DynArray<PistaCaso> obtenerPistasActivasParaHabitacion(int habitacionId) const;

    // Busca una pista especifica del catalogo por su clave unica en O(log n)
    const PistaCaso* buscarPistaPorClave(const std::string& claveUnica) const;

    int getTotalPistasCatalogo() const;
};

#endif // GESTOR_CASO_ROTATIVO_HPP
