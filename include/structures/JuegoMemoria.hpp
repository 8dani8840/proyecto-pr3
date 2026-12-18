#ifndef JUEGO_MEMORIA_HPP
#define JUEGO_MEMORIA_HPP

// ============================================================================
// JuegoMemoria.hpp
// Motor logico 100% C++17 + DeSiGNAR para el minijuego de memoria (`memory`)
// de la pista `llave` en habitacion3 (exclusivo cuando Kael es el culpable).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DynArray<CartaMemoria>:
//        Tablero de 24 cartas (4 filas x 6 columnas) con acceso O(1) por indice.
//        Contiene exactamente 2 pares de lupas (4 cartas) y 10 pares de otros
//        simbolos extraidos de `res://assets/memory.png`.
//   2) Designar::DynQueue<TurnoMemoria>:
//        Cola FIFO que alterna estrictamente los turnos: JUGADOR -> IA -> JUGADOR.
//   3) Designar::SeparateChainingHashTable<RecuerdoCartaIA, CmpRecuerdoCartaIA>:
//        Memoria O(1) de la IA que registra las cartas ya volteadas para elegir
//        pares validos sin violar nunca la restriccion de proteccion de lupas.
//   4) Designar::AVLTree<int>:
//        Arbol AVL autobalanceado con los IDs de simbolos ya emparejados y
//        retirados del tablero en O(log n).
//   5) Designar::DynStack<MovimientoMemoria>:
//        Pila LIFO con el historial de jugadas realizadas por Elara y la IA.
//
// Regla de victoria y restriccion de la IA:
//   - Los pares de otros simbolos se retiran del tablero, pero NO terminan el juego.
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
    int idCarta;       // Posicion en el tablero (0..23)
    int tipoSimbolo;   // 0 = LUPA, 1..10 = otros simbolos
    bool esLupa;       // true para las 4 cartas de lupa (2 pares)
    int srcFila;       // Fila de origen (0..3) dentro de memory.png
    int srcCol;        // Columna de origen (0..5) dentro de memory.png
    bool bocaArriba;   // true mientras esta volteada en el turno actual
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
    bool esperandoResolucionParJugador;
    bool parJugadorPendienteEsLupa;
    bool esperandoResolucionParIA;
    bool parIAPendienteEsLupa;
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

    // Inicializa las 24 cartas (2 pares de lupas + 10 pares de otros simbolos) y baraja
    void inicializar(unsigned int semilla);

    // Acciones del jugador (Elara)
    ResultadoVolteoMemoria voltearCartaJugador(int indiceCarta);

    // Seleccion de jugada de la IA respetando la prohibicion de tomar los 2 pares de lupas
    bool elegirJugadaIA(int& outCartaA, int& outCartaB);
    // Voltea visiblemente la primera carta elegida por la IA antes de descubrir la segunda
    bool revelarPrimeraCartaIA(int cartaA);
    ResultadoVolteoMemoria ejecutarJugadaIA(int cartaA, int cartaB);

    // Voltea boca abajo las 2 cartas cuando no coincidieron y cede el turno
    void cerrarCartasNoCoincidentes();

    // Resuelve y retira del tablero el par descubierto por el jugador tras mostrarlo visiblemente
    void resolverParJugadorPendiente();

    // Resuelve y retira del tablero el par descubierto por la IA tras mostrarlo visiblemente
    void resolverParIAPendiente();

    // Consultas de estado
    const CartaMemoria* getCarta(int indice) const;
    int getTotalCartas() const;
    TurnoMemoria getTurnoActual() const;
    bool estaEsperandoCierre() const;
    bool estaEsperandoResolucionParJugador() const;
    bool esParJugadorPendienteLupa() const;
    bool estaEsperandoResolucionParIA() const;
    bool esParIAPendienteLupa() const;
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
