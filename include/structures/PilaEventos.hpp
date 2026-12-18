#ifndef PILA_EVENTOS_HPP
#define PILA_EVENTOS_HPP

#include "game/Evento.hpp"
#include <array.hpp>
#include <stdexcept>
#include <stack.hpp>

// ============================================================
// PilaEventos: Pila LIFO (Last-In, First-Out).
// Respaldada internamente por DeSiGNAR::DynStack<Evento>.
// ============================================================
class PilaEventos {
private:
    static const int CAPACIDAD_MAX = 100; // Limite de historial visible
    Designar::DynStack<Evento> pila;

public:
    PilaEventos() = default;
    ~PilaEventos() = default;

    PilaEventos(const PilaEventos&) = default;
    PilaEventos& operator=(const PilaEventos&) = default;

    // Agrega un evento al tope de la pila
    void push(const Evento& evento);

    // Elimina y retorna el evento del tope
    Evento pop();

    // Consulta el evento del tope sin eliminarlo
    const Evento& peek() const;

    bool estaVacia() const { return pila.is_empty(); }
    int tamano() const { return static_cast<int>(pila.size()); }

    // Retorna los ultimos N eventos (para mostrar historial en la UI)
    Designar::DynArray<Evento> obtenerUltimos(int n) const;

    // Retorna todos los eventos en orden LIFO
    Designar::DynArray<Evento> obtenerTodos() const;

    void limpiar() { pila.clear(); }
    void mostrarHistorial() const;
};

#endif // PILA_EVENTOS_HPP
