#ifndef ESTADO_HABITACION5_HPP
#define ESTADO_HABITACION5_HPP

// ============================================================================
// EstadoHabitacion5.hpp
// Modelo de dominio 100% C++17 + DeSiGNAR para el cierre final en habitacion5.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::AVLTree<FinalCasoHab5, CmpFinalCasoHab5>:
//        Arbol AVL autobalanceado con busqueda O(log n) que almacena las 4
//        pantallas finales ("gameover", "damian", "alice", "kael") con su
//        imagen en assets, frase principal y mini historia exacta.
//   2) Designar::DynArray<AsientoSospechosoHab5>:
//        Arreglo dinamico con los tres sillones interactivos de habitacion5
//        (izquierda = Kael, centro = Alice, derecha = Damian).
//   3) Designar::DynStack<std::string>:
//        Bitacora LIFO de consultas y acusacion realizadas en la sala final.
//
// Regla de progreso:
//   - El progreso del caso unicamente debe borrarse cuando el jugador haya
//     llegado a una resolucion final (gameover o acierto del culpable).
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <stack.hpp>
#include <string>

struct AsientoSospechosoHab5 {
    std::string idSospechoso;
    std::string nombreVisible;
    std::string posicionSillon;

    AsientoSospechosoHab5();
    AsientoSospechosoHab5(const std::string& p_id,
                          const std::string& p_nombre,
                          const std::string& p_posicion);
};

struct FinalCasoHab5 {
    std::string clave;        // "gameover", "damian", "alice" o "kael"
    std::string titulo;
    std::string rutaImagen;
    std::string frasePrincipal;
    std::string miniHistoria;
    bool esVictoria;

    FinalCasoHab5();
    FinalCasoHab5(const std::string& p_clave,
                  const std::string& p_titulo,
                  const std::string& p_rutaImagen,
                  const std::string& p_frasePrincipal,
                  const std::string& p_miniHistoria,
                  bool p_esVictoria);
};

struct CmpFinalCasoHab5 {
    bool operator()(const FinalCasoHab5& a, const FinalCasoHab5& b) const {
        return a.clave < b.clave;
    }
};

class EstadoHabitacion5 {
private:
    Designar::AVLTree<FinalCasoHab5, CmpFinalCasoHab5> finalesCaso;
    Designar::DynArray<AsientoSospechosoHab5> asientos;
    Designar::DynStack<std::string> historialHab5;

    bool resolucionAlcanzada;
    bool acertoCulpable;
    std::string claveFinalActivo;
    std::string sospechosoInspeccionado;

    void inicializarAsientos();
    void inicializarFinales();

public:
    EstadoHabitacion5();
    ~EstadoHabitacion5() = default;

    void reiniciar();

    // Retorna los 3 sillones en Designar::DynArray (Kael, Alice, Damian)
    const Designar::DynArray<AsientoSospechosoHab5>& obtenerAsientos() const;

    // Registra la inspeccion de un sospechoso en su sillon
    void registrarInspeccionSospechoso(const std::string& idSospechoso);

    // Evalua la acusacion contra el culpable real y devuelve el registro del AVLTree
    const FinalCasoHab5* evaluarAcusacion(const std::string& sospechosoElegido,
                                          const std::string& culpableReal);

    // Consulta O(log n) en el Designar::AVLTree de finales
    const FinalCasoHab5* buscarFinal(const std::string& clave) const;

    bool estaResuelta() const;
    bool fueAcierto() const;
    bool debeBorrarProgresoAlSalir() const;
    std::string obtenerClaveFinalActivo() const;
};

#endif // ESTADO_HABITACION5_HPP
