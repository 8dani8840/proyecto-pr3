#ifndef GESTOR_PODERES_HPP
#define GESTOR_PODERES_HPP

// ============================================================================
// GestorPoderes.hpp
// Inventario de poderes especiales del jugador (como el poder oculto
// "oportunidad" hallado en habitacion1 para usarse en otra habitacion).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>:
//       Consulta, registro y consumo de poderes en tiempo O(1) por id.
//   - Designar::DLList<std::string>:
//       Lista ordenada de los identificadores de poderes obtenidos para la UI.
//   - Designar::DynStack<std::string>:
//       Historial LIFO de poderes obtenidos y utilizados durante la partida.
//   - Designar::DynArray<PoderJugador>:
//       Arreglo dinamico para exportar los poderes disponibles hacia Godot.
// ============================================================================

#include <array.hpp>
#include <chainedhash.hpp>
#include <list.hpp>
#include <stack.hpp>
#include <string>

struct PoderJugador {
    std::string id;              // Clave unica (ej. "oportunidad")
    std::string nombre;          // Nombre legible (ej. "Oportunidad")
    std::string descripcion;     // Efecto del poder en otra habitacion
    std::string rutaImagen;      // Recurso visual (ej. "res://assets/oportunidad.png")
    int usosDisponibles;         // Cargas disponibles para gastar en otra habitacion
    int habitacionOrigen;        // Habitacion donde se descubrio (ej. 1)

    PoderJugador();
    PoderJugador(const std::string& idPoder,
                 const std::string& nombrePoder,
                 const std::string& descPoder,
                 const std::string& imagen,
                 int usos,
                 int origen);

    bool operator==(const PoderJugador& otro) const;
};

struct CmpPoderJugador {
    bool operator()(const PoderJugador& a, const PoderJugador& b) const {
        return a.id == b.id;
    }
};

class GestorPoderes {
private:
    Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador> tablaPoderes;
    Designar::DLList<std::string> ordenPoderes;
    Designar::DynStack<std::string> historialPoderes;

    static Designar::nat_t hashPoder(const PoderJugador& poder);

public:
    GestorPoderes();
    ~GestorPoderes() = default;

    // Agrega un poder al inventario de poderes. Devuelve true si se registro nuevo
    // o incremento cargas; false si ya estaba obtenido con la misma clave unica.
    bool obtenerPoder(const std::string& id,
                      const std::string& nombre,
                      const std::string& descripcion,
                      const std::string& rutaImagen,
                      int habitacionOrigen);

    // Consulta O(1) si el jugador posee el poder y tiene al menos 1 uso disponible
    bool tienePoderDisponible(const std::string& id) const;

    // Consulta O(1) si el jugador ya recogio este poder (aunque ya lo haya gastado)
    bool fuePoderRecogido(const std::string& id) const;

    // Consume 1 carga del poder al usarlo en otra habitacion
    bool usarPoder(const std::string& id, int habitacionUso);

    // Devuelve todos los poderes registrados en un DynArray de DeSiGNAR
    Designar::DynArray<PoderJugador> obtenerTodosLosPoderes() const;

    int getTotalPoderes() const;
    void limpiar();
};

#endif // GESTOR_PODERES_HPP
