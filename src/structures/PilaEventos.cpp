#include "structures/PilaEventos.hpp"
#include <iostream>

// ============================================================
// PilaEventos — Implementación con DeSiGNAR::DynStack
// ============================================================

void PilaEventos::push(const Evento& evento) {
    if (static_cast<int>(pila.size()) >= CAPACIDAD_MAX) {
        // En caso de alcanzar CAPACIDAD_MAX, descartamos el más antiguo (fondo)
        // Para preservar los elementos más recientes en orden LIFO:
        Designar::DynArray<Evento> temp;
        while (!pila.is_empty()) {
            temp.append(pila.pop());
        }
        // temp[0] es el tope más reciente, temp[size - 1] es el fondo (más antiguo)
        for (int i = static_cast<int>(temp.size()) - 2; i >= 0; --i) {
            pila.push(temp[static_cast<Designar::nat_t>(i)]);
        }
    }
    pila.push(evento);
}

Evento PilaEventos::pop() {
    if (estaVacia()) {
        throw std::underflow_error("PilaEventos: intento de pop() en pila vacia.");
    }
    return pila.pop();
}

const Evento& PilaEventos::peek() const {
    if (estaVacia()) {
        throw std::underflow_error("PilaEventos: intento de peek() en pila vacia.");
    }
    return pila.top();
}

Designar::DynArray<Evento> PilaEventos::obtenerUltimos(int n) const {
    Designar::DynArray<Evento> todos = obtenerTodos();
    if (n <= 0) {
        return Designar::DynArray<Evento>();
    }
    if (n >= static_cast<int>(todos.size())) {
        return todos;
    }
    Designar::DynArray<Evento> resultado;
    for (int i = 0; i < n; ++i) {
        resultado.append(todos[static_cast<Designar::nat_t>(i)]);
    }
    return resultado;
}

Designar::DynArray<Evento> PilaEventos::obtenerTodos() const {
    // Para no vaciar la pila original, hacemos una copia temporal
    Designar::DynStack<Evento> copia = pila;
    Designar::DynArray<Evento> resultado;
    while (!copia.is_empty()) {
        resultado.append(copia.pop());
    }
    return resultado;
}

void PilaEventos::mostrarHistorial() const {
    std::cout << "\n=== HISTORIAL DE ACCIONES (Pila LIFO — DeSiGNAR) ===\n";
    if (estaVacia()) {
        std::cout << "  (Sin acciones registradas)\n";
        return;
    }
    Designar::DynArray<Evento> todos = obtenerTodos();
    for (Designar::nat_t i = 0; i < todos.size(); ++i) {
        const Evento& ev = todos[i];
        std::cout << "  [" << tipoEventoAString(ev.tipo) << "] "
                  << ev.descripcion << "\n";
    }
}
