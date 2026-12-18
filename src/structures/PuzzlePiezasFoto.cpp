#include "structures/PuzzlePiezasFoto.hpp"

// ============================================================================
// MovimientoPuzzle
// ============================================================================

MovimientoPuzzle::MovimientoPuzzle() {
    this->ranuraA = 0;
    this->ranuraB = 0;
}

MovimientoPuzzle::MovimientoPuzzle(int a, int b) {
    this->ranuraA = a;
    this->ranuraB = b;
}

// ============================================================================
// PuzzlePiezasFoto (DynArray + DynStack de DeSiGNAR)
// ============================================================================

PuzzlePiezasFoto::PuzzlePiezasFoto() {
    this->filas = 3;
    this->columnas = 3;
    this->estadoRng = 12345u;
    this->ranuras.clear();
    this->historial.clear();
}

int PuzzlePiezasFoto::siguienteAleatorio(int limite) {
    if (limite <= 1) {
        return 0;
    }
    // LCG clasico: rapido, portable y suficiente para barajar piezas
    this->estadoRng = (1664525u * this->estadoRng) + 1013904223u;
    unsigned int valor = (this->estadoRng >> 16) & 0x7FFFu;
    return static_cast<int>(valor % static_cast<unsigned int>(limite));
}

void PuzzlePiezasFoto::inicializar(int numFilas, int numColumnas, unsigned int semilla) {
    this->filas = (numFilas >= 2) ? numFilas : 3;
    this->columnas = (numColumnas >= 2) ? numColumnas : 3;
    this->estadoRng = (semilla != 0u) ? semilla : 777u;
    this->ranuras.clear();
    this->historial.clear();

    // 1. Estado "armado": la ranura i contiene la pieza i
    int total = this->filas * this->columnas;
    for (int i = 0; i < total; ++i) {
        this->ranuras.append(i);
    }

    // 2. Barajado Fisher-Yates directamente sobre el DynArray de DeSiGNAR
    for (int i = total - 1; i > 0; --i) {
        int j = siguienteAleatorio(i + 1);
        int tmp = this->ranuras[static_cast<Designar::nat_t>(i)];
        this->ranuras[static_cast<Designar::nat_t>(i)] = this->ranuras[static_cast<Designar::nat_t>(j)];
        this->ranuras[static_cast<Designar::nat_t>(j)] = tmp;
    }

    // 3. Si por azar quedo armada, intercambiamos las dos primeras ranuras
    if (estaResuelto() && total >= 2) {
        int tmp = this->ranuras[0];
        this->ranuras[0] = this->ranuras[1];
        this->ranuras[1] = tmp;
    }
}

bool PuzzlePiezasFoto::intercambiar(int ranuraA, int ranuraB) {
    int total = getTotalRanuras();
    if (ranuraA < 0 || ranuraB < 0 || ranuraA >= total || ranuraB >= total || ranuraA == ranuraB) {
        return false;
    }

    // Intercambio O(1) en el DynArray
    Designar::nat_t a = static_cast<Designar::nat_t>(ranuraA);
    Designar::nat_t b = static_cast<Designar::nat_t>(ranuraB);
    int tmp = this->ranuras[a];
    this->ranuras[a] = this->ranuras[b];
    this->ranuras[b] = tmp;

    // Registramos el movimiento en la pila LIFO
    this->historial.push(MovimientoPuzzle(ranuraA, ranuraB));
    return true;
}

int PuzzlePiezasFoto::getPiezaEnRanura(int ranura) const {
    if (ranura < 0 || ranura >= getTotalRanuras()) {
        return -1;
    }
    return this->ranuras[static_cast<Designar::nat_t>(ranura)];
}

bool PuzzlePiezasFoto::estaResuelto() const {
    // Recorremos el DynArray: cada ranura debe contener su propio id
    for (Designar::nat_t i = 0; i < this->ranuras.size(); ++i) {
        if (this->ranuras[i] != static_cast<int>(i)) {
            return false;
        }
    }
    return !this->ranuras.is_empty();
}

int PuzzlePiezasFoto::getFilas() const {
    return this->filas;
}

int PuzzlePiezasFoto::getColumnas() const {
    return this->columnas;
}

int PuzzlePiezasFoto::getTotalRanuras() const {
    return static_cast<int>(this->ranuras.size());
}

int PuzzlePiezasFoto::getTotalMovimientos() const {
    return static_cast<int>(this->historial.size());
}
