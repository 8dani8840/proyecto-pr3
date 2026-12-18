#include "structures/GestorSospechosos.hpp"

// ============================================================================
// GestorSospechosos.cpp - Implementacion 100% respaldada por DeSiGNAR
// Combina:
//   1) DynArray<Sospechoso> para acceso directo por indice (0..2)
//   2) SeparateChainingHashTable<IndiceSospechoso> para busqueda O(1) por id
//   3) DLList<Sospechoso> para recorrido ordenado de fichas
// ============================================================================

GestorSospechosos::GestorSospechosos()
    : indicePorId(11, CmpIndiceSospechoso(), &GestorSospechosos::hashIndiceSospechoso) {
    // Inicializacion explicita de las colecciones DeSiGNAR
    this->catalogoOrdenado.clear();
    this->listaPerfiles.clear();
}

void GestorSospechosos::registrar(const Sospechoso& sospechoso) {
    // 1. Verificar si ya existe en la Tabla Hash O(1)
    Sospechoso* existente = buscar(sospechoso.id);
    if (existente != nullptr) {
        existente->nombre = sospechoso.nombre;
        existente->rolVinculo = sospechoso.rolVinculo;
        existente->declaracion = sospechoso.declaracion;
        existente->datoClave = sospechoso.datoClave;

        // Sincronizar tambien la entrada correspondiente en la DLList de DeSiGNAR
        for (Designar::DLList<Sospechoso>::Iterator it(this->listaPerfiles);
             it.has_current(); it.next()) {
            Sospechoso& item = it.get_current();
            if (item.id == sospechoso.id) {
                item.nombre = sospechoso.nombre;
                item.rolVinculo = sospechoso.rolVinculo;
                item.declaracion = sospechoso.declaracion;
                item.datoClave = sospechoso.datoClave;
                break;
            }
        }
        return;
    }

    // 2. Insertar en el DynArray y registrar su posicion en la Tabla Hash
    Designar::nat_t pos = this->catalogoOrdenado.size();
    this->catalogoOrdenado.append(sospechoso);
    this->indicePorId.insert(IndiceSospechoso(sospechoso.id, pos));

    // 3. Añadir al final de la DLList para conservar el orden narrativo
    this->listaPerfiles.append(sospechoso);
}

Sospechoso* GestorSospechosos::buscar(const std::string& id) {
    IndiceSospechoso clave(id, 0);
    IndiceSospechoso* encontrado = this->indicePorId.search(clave);
    if (encontrado == nullptr) {
        return nullptr;
    }
    if (encontrado->indiceArray >= this->catalogoOrdenado.size()) {
        return nullptr;
    }
    return &this->catalogoOrdenado[encontrado->indiceArray];
}

const Sospechoso* GestorSospechosos::buscar(const std::string& id) const {
    IndiceSospechoso clave(id, 0);
    IndiceSospechoso* encontrado =
        const_cast<Designar::SeparateChainingHashTable<IndiceSospechoso, CmpIndiceSospechoso>&>(
            this->indicePorId)
            .search(clave);
    if (encontrado == nullptr) {
        return nullptr;
    }
    if (encontrado->indiceArray >= this->catalogoOrdenado.size()) {
        return nullptr;
    }
    return &this->catalogoOrdenado[encontrado->indiceArray];
}

const Sospechoso* GestorSospechosos::obtenerPorIndice(int indice) const {
    if (indice < 0 || static_cast<Designar::nat_t>(indice) >= this->catalogoOrdenado.size()) {
        return nullptr;
    }
    return &this->catalogoOrdenado[static_cast<Designar::nat_t>(indice)];
}

const Designar::DynArray<Sospechoso>& GestorSospechosos::obtenerTodos() const {
    return this->catalogoOrdenado;
}

std::string GestorSospechosos::obtenerTextoPerfiles() const {
    std::string texto = "";
    bool primero = true;

    // Recorremos la lista doblemente enlazada de DeSiGNAR (DLList)
    for (Designar::DLList<Sospechoso>::Iterator it(this->listaPerfiles);
         it.has_current(); it.next()) {
        const Sospechoso& s = it.get_current();
        if (!primero) {
            texto += "\n\n";
        }
        texto += s.formatearFicha();
        primero = false;
    }
    return texto;
}

int GestorSospechosos::contar() const {
    return static_cast<int>(this->catalogoOrdenado.size());
}

void GestorSospechosos::limpiar() {
    this->catalogoOrdenado.clear();
    this->indicePorId.clear();
    this->listaPerfiles.clear();
}
