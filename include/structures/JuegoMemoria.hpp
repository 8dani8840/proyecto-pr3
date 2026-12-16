#ifndef JUEGO_MEMORIA_HPP
#define JUEGO_MEMORIA_HPP

// ============================================================================
// JuegoMemoria.hpp
// Motor lógico 100% C++17 + DeSiGNAR para el minijuego de memoria (`memory`)
// de la pista `llave` en habitacion3 (exclusivo cuando Kael es el culpable).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DynArray<CartaMemoria>:
//        Tablero de 24 cartas (4 filas x 6 columnas) con acceso O(1) por índice.
//        Contiene exactamente 2 pares de lupas (4 cartas) y 10 pares de otros
//        símbolos extraídos de `res://assets/memory.png`.
//   2) Designar::DynQueue<TurnoMemoria>:
//        Cola FIFO que alterna estrictamente los turnos: JUGADOR -> IA -> JUGADOR.
//   3) Designar::SeparateChainingHashTable<RecuerdoCartaIA, CmpRecuerdoCartaIA>:
//        Memoria O(1) de la IA que registra las cartas ya volteadas para elegir
//        pares válidos sin violar nunca la restricción de protección de lupas.
//   4) Designar::AVLTree<int>:
//        Árbol AVL autobalanceado con los IDs de símbolos ya emparejados y
//        retirados del tablero en O(log n).
//   5) Designar::DynStack<MovimientoMemoria>:
//        Pila LIFO con el historial de jugadas realizadas por Elara y la IA.
//
// Regla de victoria y restricción de la IA:
//   - Los pares de otros símbolos se retiran del tablero, pero NO terminan el juego.
//   - Elara gana inmediatamente al encontrar al menos 1 par de lupas.
//   - La IA tiene ESTRICTAMENTE PROHIBIDO encontrar los 2 pares de lupas:
//     nunca puede dejar a Elara con 0 pares de lupas disponibles en el tablero.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <queue.hpp>
#include <stack.hpp>
#include <string>

enum class TurnoMemoria {
    JUGADOR = 0,
    IA = 1
};

enum class ResultadoVolteoMemoria {
    INVALIDO = 0,
    PRIMERA_CARTA = 1,
    PAR_OTRO_SIMBOLO = 2,
    PAR_LUPA_VICTORIA_JUGADOR = 3,
    PAR_LUPA_IA = 4,
    NO_COINCIDE = 5
};

// Modelo de cada carta del tablero 4x6 (24 cartas)
struct CartaMemoria {
    int idCarta;       // Posición en el tablero (0..23)
    int tipoSimbolo;   // 0 = LUPA, 1..10 = otros símbolos
    bool esLupa;       // true para las 4 cartas de lupa (2 pares)
    int srcFila;       // Fila de origen (0..3) dentro de memory.png
    int srcCol;        // Columna de origen (0..5) dentro de memory.png
    bool bocaArriba;   // true mientras está volteada en el turno actual
    bool eliminada;    // true cuando su par fue encontrado y retirado del tablero

    CartaMemoria();
    CartaMemoria(int p_id, int p_tipo, bool p_esLupa, int p_srcFila, int p_srcCol);
};

// Entrada en la Tabla Hash de memoria de la IA (clave = idCarta)
struct RecuerdoCartaIA {
    int idCarta;
    int tipoSimbolo;
    bool esLupa;

    RecuerdoCartaIA();
    RecuerdoCartaIA(int p_idCarta, int p_tipoSimbolo, bool p_esLupa);

    bool operator==(const RecuerdoCartaIA& otro) const;
};

struct CmpRecuerdoCartaIA {
    bool operator()(const RecuerdoCartaIA& a, const RecuerdoCartaIA& b) const {
        return a.idCarta == b.idCarta;
    }
};

// Registro de jugada en el historial LIFO (Designar::DynStack)
struct MovimientoMemoria {
    TurnoMemoria quien;
    int cartaA;
    int cartaB;
    bool formoPar;
    bool fueLupa;

    MovimientoMemoria();
    MovimientoMemoria(TurnoMemoria p_quien, int p_a, int p_b, bool p_par, bool p_lupa);
};

class JuegoMemoria {
public:
    static constexpr int FILAS = 4;
    static constexpr int COLUMNAS = 6;
    static constexpr int TOTAL_CARTAS = 24;
    static constexpr int SIMBOLO_LUPA = 0;

private:
    Designar::DynArray<CartaMemoria> cartas;
    Designar::DynQueue<TurnoMemoria> colaTurnos;
    Designar::SeparateChainingHashTable<RecuerdoCartaIA, CmpRecuerdoCartaIA> memoriaIA;
    Designar::AVLTree<int> simbolosEliminadosAVL;
    Designar::DynStack<MovimientoMemoria> historialTurnos;

    TurnoMemoria turnoActual;
    int primeraCartaSeleccionada;
    int segundaCartaSeleccionada;
    bool esperandoCierreNoCoincide;
    bool victoriaJugador;
    int paresLupasJugador;
    int paresLupasIA;
    int paresTotalesEliminados;
    int totalTurnosJugados;
    unsigned int estadoRng;

    static Designar::nat_t hashRecuerdoIA(const RecuerdoCartaIA& rec);
    int siguienteAleatorio(int limite);
    void registrarCartaEnMemoriaIA(int idCarta);
    void avanzarTurnoEnCola();
    int contarLupasActivasEnTablero() const;
    bool puedeIAEmparejarLupa() const;

public:
    JuegoMemoria();
    ~JuegoMemoria() = default;

    // Inicializa las 24 cartas (2 pares de lupas + 10 pares de otros símbolos) y baraja
    void inicializar(unsigned int semilla);

    // Acciones del jugador (Elara)
    ResultadoVolteoMemoria voltearCartaJugador(int indiceCarta);

    // Selección de jugada de la IA respetando la prohibición de tomar los 2 pares de lupas
    bool elegirJugadaIA(int& outCartaA, int& outCartaB);
    ResultadoVolteoMemoria ejecutarJugadaIA(int cartaA, int cartaB);

    // Voltea boca abajo las 2 cartas cuando no coincidieron y cede el turno
    void cerrarCartasNoCoincidentes();

    // Consultas de estado
    const CartaMemoria* getCarta(int indice) const;
    int getTotalCartas() const;
    TurnoMemoria getTurnoActual() const;
    bool estaEsperandoCierre() const;
    bool ganoJugador() const;
    int getParesLupasJugador() const;
    int getParesLupasIA() const;
    int getParesLupasDisponibles() const;
    int getParesTotalesEliminados() const;
    int getTotalTurnosJugados() const;
    int getPrimeraSeleccion() const;
    int getSegundaSeleccion() const;
};

#endif // JUEGO_MEMORIA_HPP
