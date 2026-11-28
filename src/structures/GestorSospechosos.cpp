#include "structures/GestorSospechosos.hpp"

// ============================================================
// GestorSospechosos — Implementación con DeSiGNAR
// Combina DLList (orden narrativo) y SeparateChainingHashTable
// (acceso directo por identificador).
// ============================================================

GestorSospechosos::GestorSospechosos()
    : tablaPorId(17, CmpSospechoso(), &GestorSospechosos::hashSospechoso) {
    // La lista doblemente enlazada de DeSiGNAR inicia vacía por defecto
    this->listaOrdenada.clear();
}

void GestorSospechosos::registrar(const Sospechoso& sospechoso) {
    Sospechoso* existente = buscar(sospechoso.id);
    if (existente != nullptr) {
        existente->nombre = sospechoso.nombre;
        existente->descripcion = sospechoso.descripcion;

        // Sincronizar también la entrada en la lista ordenada de DeSiGNAR
        for (Designar::DLList<Sospechoso>::Iterator it(this->listaOrdenada);
             it.has_current(); it.next()) {
            Sospechoso& item = it.get_current();
            if (item.id == sospechoso.id) {
                item.nombre = sospechoso.nombre;
                item.descripcion = sospechoso.descripcion;
                break;
            }
        }
        return;
    }

    this->tablaPorId.insert(sospechoso);
    this->listaOrdenada.append(sospechoso);
}

Sospechoso* GestorSospechosos::buscar(const std::string& id) {
    Sospechoso clave;
    clave.id = id;
    return this->tablaPorId.search(clave);
}

const Sospechoso* GestorSospechosos::buscar(const std::string& id) const {
    Sospechoso clave;
    clave.id = id;
    return const_cast<Designar::SeparateChainingHashTable<Sospechoso, CmpSospechoso>&>(
               this->tablaPorId)
        .search(clave);
}

std::vector<Sospechoso> GestorSospechosos::obtenerTodos() const {
    std::vector<Sospechoso> resultado;
    resultado.reserve(this->listaOrdenada.size());

    // Recorremos la DLList de DeSiGNAR para preservar el orden de aparición
    for (Designar::DLList<Sospechoso>::Iterator it(this->listaOrdenada);
         it.has_current(); it.next()) {
        resultado.push_back(it.get_current());
    }
    return resultado;
}

std::string GestorSospechosos::obtenerTextoPerfiles() const {
    std::string texto = "";
    bool primero = true;

    for (Designar::DLList<Sospechoso>::Iterator it(this->listaOrdenada);
         it.has_current(); it.next()) {
        const Sospechoso& s = it.get_current();
        if (!primero) {
            texto += "\n";
        }
        texto += s.nombre + ": " + s.descripcion;
        primero = false;
    }
    return texto;
}

int GestorSospechosos::contar() const {
    return static_cast<int>(this->listaOrdenada.size());
}

void GestorSospechosos::limpiar() {
    this->listaOrdenada.clear();
    this->tablaPorId.clear();
}
