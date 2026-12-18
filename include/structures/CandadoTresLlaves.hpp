#ifndef CANDADO_TRES_LLAVES_HPP
#define CANDADO_TRES_LLAVES_HPP

// ============================================================================
// CandadoTresLlaves.hpp
// Motor logico 100% C++17 + DeSiGNAR para el minijuego del candado giratorio
// del cofre de Kael en habitacion4 (inspirado en `res://assets/candado.png`).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DynArray<DiscoCandado>:
//        Almacena los 3 discos/ruedas giratorias independientes con acceso O(1).
//        Cada disco contiene su propio Designar::DynArray<SimboloCandado>.
//   2) Designar::DynStack<MovimientoDiscoCandado>:
//        Pila LIFO que registra el historial de giros realizados por el jugador.
//
// Regla de victoria:
//   - El jugador gira cada uno de los 3 discos (arriba/abajo) hasta alinear
//     el simbolo LLAVE en la linea central de las 3 ruedas simultaneamente.
// ============================================================================

#include <array.hpp>
#include <stack.hpp>
#include <string>

// Simbolos de cada rueda del candado (sin joya/colgante):
// LLAVE (objetivo a alinear) + secuencia visual ARANA, PERFUME, CALABERA, PERGAMINO.
enum class SimboloCandado {
    LLAVE = 0,
    ARANA = 1,
    PERFUME = 2,
    CALABERA = 3,
    PERGAMINO = 4
};

struct DiscoCandado {
    int indiceDisco;
    int posicionActual; // Indice actual en `simbolos` (0..4)
    Designar::DynArray<SimboloCandado> simbolos;

    DiscoCandado();
    explicit DiscoCandado(int p_indice);

    SimboloCandado getSimboloEnOffset(int offset) const;
};

struct MovimientoDiscoCandado {
    int indiceDisco;
    int delta;
    SimboloCandado simboloResultante;

    MovimientoDiscoCandado();
    MovimientoDiscoCandado(int p_disco, int p_delta, SimboloCandado p_simbolo);
};

class CandadoTresLlaves {
public:
    static constexpr int TOTAL_DISCOS = 3;
    static constexpr int SIMBOLOS_POR_DISCO = 5;

private:
    Designar::DynArray<DiscoCandado> discos;
    Designar::DynStack<MovimientoDiscoCandado> historialGiros;
    bool resuelto;
    unsigned int estadoRng;

    int siguienteAleatorio(int limite);

public:
    CandadoTresLlaves();
    ~CandadoTresLlaves() = default;

    // Inicializa los 3 discos garantizando que nunca comiencen con las 3 llaves alineadas
    void inicializar(unsigned int semilla);

    // Gira el disco `indiceDisco` (0..2) en `delta` (+1 abajo / -1 arriba)
    bool girarDisco(int indiceDisco, int delta);

    // Consultas de estado
    SimboloCandado getSimboloCentro(int indiceDisco) const;
    SimboloCandado getSimboloOffset(int indiceDisco, int offset) const;
    bool estaAlineadoTresLlaves() const;
    bool estaResuelto() const;
    int getTotalGiros() const;

    static std::string nombreSimbolo(SimboloCandado simbolo);
};

#endif // CANDADO_TRES_LLAVES_HPP
