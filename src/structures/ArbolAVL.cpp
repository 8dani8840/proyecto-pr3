#include "structures/ArbolAVL.hpp"
#include <iostream>

// ============================================================
// ArbolAVL - Implementacion con DeSiGNAR::AVLTree
// ============================================================

void ArbolAVL::insertar(const Pista& pista) {
    Pista* exist = buscar(pista.id);
    if (exist != nullptr) {
        *exist = pista;
        return;
    }
    arbol.insert(pista);
}

bool ArbolAVL::eliminar(int id) {
    Pista dummy(id, "", "");
    return arbol.remove(dummy);
}

Pista* ArbolAVL::buscar(int id) {
    Pista dummy(id, "", "");
    return arbol.search(dummy);
}

Designar::DynArray<Pista> ArbolAVL::obtenerOrdenado() const {
    Designar::DynArray<Pista> resultado;
    for (typename Designar::AVLTree<Pista, CmpPista>::InorderIterator it(arbol);
         it.has_current(); it.next()) {
        resultado.append(it.get_current());
    }
    return resultado;
}

Designar::DynArray<Pista> ArbolAVL::filtrarPorCategoria(const std::string& categoria) const {
    Designar::DynArray<Pista> resultado;
    for (typename Designar::AVLTree<Pista, CmpPista>::InorderIterator it(arbol);
         it.has_current(); it.next()) {
        const auto& p = it.get_current();
        if (categoriaAString(p.categoria) == categoria) {
            resultado.append(p);
        }
    }
    return resultado;
}

void ArbolAVL::mostrarExpediente() const {
    std::cout << "\n=== EXPEDIENTE DE PISTAS (AVL - DeSiGNAR) ===\n";
    if (arbol.is_empty()) {
        std::cout << "  (El expediente esta vacio)\n";
        return;
    }
    for (typename Designar::AVLTree<Pista, CmpPista>::InorderIterator it(arbol);
         it.has_current(); it.next()) {
        const auto& p = it.get_current();
        std::cout << "  [ID:" << p.id << "] [" << categoriaAString(p.categoria) << "] "
                  << p.titulo
                  << (p.analizada ? " (ANALIZADA)" : " (PENDIENTE)")
                  << "\n    " << p.descripcion << "\n";
    }
}
