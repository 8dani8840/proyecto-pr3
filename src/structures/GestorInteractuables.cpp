#include "structures/GestorInteractuables.hpp"

// ============================================================
// GestorInteractuables — Implementación con DeSiGNAR
// ============================================================

GestorInteractuables::GestorInteractuables()
    : tabla(31, CmpInteractuable(), &GestorInteractuables::hashInteractuable) {}

void GestorInteractuables::registrar(const ObjetoInteractuable& obj) {
    ObjetoInteractuable* existente = buscar(obj.id);
    if (existente != nullptr) {
        *existente = obj;
        return;
    }
    tabla.insert(obj);
}

ObjetoInteractuable* GestorInteractuables::buscar(const std::string& id) {
    ObjetoInteractuable clave;
    clave.id = id;
    return tabla.search(clave);
}

const ObjetoInteractuable* GestorInteractuables::buscar(const std::string& id) const {
    ObjetoInteractuable clave;
    clave.id = id;
    return const_cast<Designar::SeparateChainingHashTable<ObjetoInteractuable, CmpInteractuable>&>(tabla).search(clave);
}

bool GestorInteractuables::eliminar(const std::string& id) {
    ObjetoInteractuable clave;
    clave.id = id;
    return tabla.remove(clave);
}

bool GestorInteractuables::marcarInteractuado(const std::string& id) {
    ObjetoInteractuable* obj = buscar(id);
    if (obj != nullptr) {
        obj->interactuado = true;
        return true;
    }
    return false;
}

int GestorInteractuables::contar() const {
    return static_cast<int>(tabla.size());
}

std::vector<ObjetoInteractuable> GestorInteractuables::obtenerTodos() const {
    std::vector<ObjetoInteractuable> resultado;
    resultado.reserve(tabla.size());
    for (typename Designar::SeparateChainingHashTable<ObjetoInteractuable, CmpInteractuable>::Iterator it(tabla);
         it.has_current(); it.next()) {
        resultado.push_back(it.get_current());
    }
    return resultado;
}
