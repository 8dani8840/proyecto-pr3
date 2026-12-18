#ifndef ESTADO_HABITACION4_HPP
#define ESTADO_HABITACION4_HPP

// ============================================================================
// EstadoHabitacion4.hpp
// Modelo de dominio 100% C++17 + DeSiGNAR para las pistas y eventos por
// culpable en habitacion4 (Dormitorio de Eleanor):
//   - Kael:   `diario_kael` (Pistas AVL), `cofre_llave` (modal informativo),
//             `cofre` (pide `Usar llave` -> minijuego `candado` -> `joya_kael` AVL).
//   - Damian: `vestido` (Pistas AVL), `cinta` (Pistas AVL),
//             zona tocador/cama (minijuego `tocador` -> `diario_damian` AVL).
//   - Alice:  `amenazas` / `amenzas` (Pistas AVL).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DLList<PistaHab4>:
//        Lista de pistas/objetivos activos exclusivamente para el culpable actual.
//   2) Designar::AVLTree<PistaHab4, CmpPistaHab4>:
//        Arbol AVL autobalanceado con las pistas encontradas en habitacion4 en O(log n).
//   3) Designar::SeparateChainingHashTable<HitoHab4, CmpHitoHab4>:
//        Tabla Hash O(1) para banderas rapidas de hitos (ej. cofre inspeccionado).
//   4) Designar::DynArray<PistaHab4>:
//        Exportacion indexada O(1) hacia Habitacion4Controller sin std::vector.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <list.hpp>
#include <string>

struct PistaHab4 {
    std::string id;            // "diario_kael", "cofre_llave", "joya_kael", "vestido", "cinta", "diario_damian", "amenazas"
    std::string culpableId;    // "kael", "damian", "alice"
    std::string nombrePista;   // Nombre visible en el panel de Pistas (AVLTree)
    std::string rutaAsset;     // Recurso en res://assets/...
    std::string descripcion;   // Texto narrativo al encontrarla
    bool guardaEnPistasAVL;    // true si se agrega al panel de Pistas; false para modales informativos (`cofre_llave`)
    bool requeridaParaAvanzar; // true si debe completarse para habilitar "Siguiente habitacion"
    bool completada;

    PistaHab4();
    PistaHab4(const std::string& p_id,
              const std::string& p_culpable,
              const std::string& p_nombre,
              const std::string& p_ruta,
              const std::string& p_desc,
              bool p_guardaAVL,
              bool p_requerida);
};

struct CmpPistaHab4 {
    bool operator()(const PistaHab4& a, const PistaHab4& b) const {
        return a.id < b.id;
    }
};

struct HitoHab4 {
    std::string id;
    bool activo;

    HitoHab4();
    HitoHab4(const std::string& p_id, bool p_activo);

    bool operator==(const HitoHab4& otro) const;
};

struct CmpHitoHab4 {
    bool operator()(const HitoHab4& a, const HitoHab4& b) const {
        return a.id == b.id;
    }
};

class EstadoHabitacion4 {
private:
    Designar::DLList<PistaHab4> pistasActivasCulpable;
    Designar::AVLTree<PistaHab4, CmpPistaHab4> pistasEncontradasAVL;
    Designar::SeparateChainingHashTable<HitoHab4, CmpHitoHab4> hitos;
    std::string culpableActivoId;

    static Designar::nat_t hashHito(const HitoHab4& h);

public:
    EstadoHabitacion4();
    ~EstadoHabitacion4() = default;

    // Carga unicamente las pistas del culpable activo en la Designar::DLList
    void inicializarParaCulpable(const std::string& culpableId);

    // Marca una pista como completada y la inserta en pistasEncontradasAVL (O(log n))
    bool registrarPistaCompletada(const std::string& idPista);
    bool estaPistaCompletada(const std::string& idPista) const;

    // Hitos auxiliares en Tabla Hash O(1) (ej. "cofre_inspeccionado", "cofre_esperando_llave")
    void marcarHito(const std::string& idHito, bool valor);
    bool consultarHito(const std::string& idHito) const;

    // Consultas de progreso
    Designar::DynArray<PistaHab4> obtenerPistasActivas() const;
    int contarPistasRequeridasPendientes() const;
    bool estaHabitacion4Completa() const;
    std::string getCulpableActivoId() const;
};

#endif // ESTADO_HABITACION4_HPP
