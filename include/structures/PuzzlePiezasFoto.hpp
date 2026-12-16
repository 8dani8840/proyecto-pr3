#ifndef PUZZLE_PIEZAS_FOTO_HPP
#define PUZZLE_PIEZAS_FOTO_HPP

// ============================================================================
// PuzzlePiezasFoto.hpp
// Motor lógico 100% C++17 + DeSiGNAR del puzzle de piezas de "foto" en
// habitacion2 (pista exclusiva cuando Damián es el culpable).
//
// Idea: la imagen foto.png llega ARMADA. El tablero la divide en
// filas x columnas piezas (cada pieza tiene un id = su posición correcta).
// Luego se barajan las piezas en las "ranuras" y el jugador intercambia
// dos ranuras a la vez hasta que cada ranura contenga su pieza correcta.
//
// Estructuras de DeSiGNAR utilizadas:
//   - Designar::DynArray<int>:
//       ranuras[i] = id de la pieza que está actualmente en la ranura i.
//       Acceso O(1) para dibujar e intercambiar.
//   - Designar::DynStack<MovimientoPuzzle>:
//       Historial LIFO de intercambios realizados por el jugador.
// ============================================================================

#include <array.hpp>
#include <stack.hpp>

// Registro de un intercambio entre dos ranuras del puzzle
struct MovimientoPuzzle {
    int ranuraA;
    int ranuraB;

    MovimientoPuzzle();
    MovimientoPuzzle(int a, int b);
};

class PuzzlePiezasFoto {
private:
    int filas;
    int columnas;
    unsigned int estadoRng;

    // ranuras[i] -> id de pieza ubicada en la ranura i (DeSiGNAR DynArray)
    Designar::DynArray<int> ranuras;

    // Historial LIFO de intercambios (DeSiGNAR DynStack)
    Designar::DynStack<MovimientoPuzzle> historial;

    // Generador pseudoaleatorio LCG ligero para barajar
    int siguienteAleatorio(int limite);

public:
    PuzzlePiezasFoto();
    ~PuzzlePiezasFoto() = default;

    // Divide la imagen en f x c piezas y las baraja (garantiza que no quede resuelto)
    void inicializar(int numFilas, int numColumnas, unsigned int semilla);

    // Intercambia las piezas de dos ranuras. Devuelve true si el intercambio fue válido.
    bool intercambiar(int ranuraA, int ranuraB);

    // Devuelve el id de la pieza en la ranura indicada (o -1 si es inválida)
    int getPiezaEnRanura(int ranura) const;

    // true cuando cada ranura i contiene la pieza i (foto armada)
    bool estaResuelto() const;

    int getFilas() const;
    int getColumnas() const;
    int getTotalRanuras() const;
    int getTotalMovimientos() const;
};

#endif // PUZZLE_PIEZAS_FOTO_HPP
