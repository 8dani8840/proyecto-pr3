#include "structures/ColaAlertas.hpp"
#include <iostream>

// ============================================================
// ColaAlertas - Implementacion con DeSiGNAR::DynQueue
// ============================================================

void ColaAlertas::enqueue(const Evento& evento) {
    if (static_cast<int>(cola.size()) >= CAPACIDAD_MAX) {
        // Descartar la mas antigua (frente)
        cola.get();
    }
    cola.put(evento);
}

Evento ColaAlertas::dequeue() {
    if (estaVacia()) {
        throw std::underflow_error("ColaAlertas: intento de dequeue() en cola vacia.");
    }
    return cola.get();
}

const Evento& ColaAlertas::frente() const {
    if (estaVacia()) {
        throw std::underflow_error("ColaAlertas: intento de frente() en cola vacia.");
    }
    return cola.front();
}

Designar::DynArray<Evento> ColaAlertas::obtenerPendientes() const {
    Designar::DynQueue<Evento> copia = cola;
    Designar::DynArray<Evento> resultado;
    while (!copia.is_empty()) {
        resultado.append(copia.get());
    }
    return resultado;
}

void ColaAlertas::mostrarAlertas() const {
    std::cout << "\n=== ALERTAS PENDIENTES (Cola FIFO - DeSiGNAR) ===\n";
    if (estaVacia()) {
        std::cout << "  (Sin alertas pendientes)\n";
        return;
    }
    Designar::DynArray<Evento> pendientes = obtenerPendientes();
    for (Designar::nat_t i = 0; i < pendientes.size(); ++i) {
        const Evento& e = pendientes[i];
        std::cout << "  [" << tipoEventoAString(e.tipo) << "] "
                  << e.descripcion << "\n";
    }
}
