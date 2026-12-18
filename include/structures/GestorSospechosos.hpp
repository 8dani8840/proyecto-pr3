#ifndef GESTOR_SOSPECHOSOS_HPP
#define GESTOR_SOSPECHOSOS_HPP

// ============================================================================
// GestorSospechosos.hpp
// Repositorio de sospechosos respaldado 100% por estructuras de DeSiGNAR
// (sin std::vector, std::map, std::set ni arreglos crudos):
//   - Designar::DynArray<Sospechoso>               : acceso indexado O(1) para navegar (0..2)
//   - Designar::SeparateChainingHashTable<...>     : busqueda directa O(1) por id ("kael", "alice", "damian")
//   - Designar::DLList<Sospechoso>                 : recorrido secuencial de fichas ordenadas
// ============================================================================

#include "game/Sospechoso.hpp"
#include <array.hpp>
#include <chainedhash.hpp>
#include <hash.hpp>
#include <list.hpp>
#include <string>

// Entrada liviana para la Tabla Hash de DeSiGNAR que mapea id -> posicion en DynArray
struct IndiceSospechoso {
    std::string id;
    Designar::nat_t indiceArray;

    IndiceSospechoso() {
        this->id = "";
        this->indiceArray = 0;
    }

    IndiceSospechoso(const std::string& p_id, Designar::nat_t p_indice) {
        this->id = p_id;
        this->indiceArray = p_indice;
    }

    bool operator==(const IndiceSospechoso& otro) const {
        return this->id == otro.id;
    }
};

class GestorSospechosos {
public:
    struct CmpIndiceSospechoso {
        bool operator()(const IndiceSospechoso& a, const IndiceSospechoso& b) const {
            return a.id == b.id;
        }
    };

private:
    static Designar::nat_t hashIndiceSospechoso(const IndiceSospechoso& entry) {
        return Designar::super_fast_hash(entry.id);
    }

    // Catalogo indexado O(1) para navegacion Anterior / Siguiente en la UI
    Designar::DynArray<Sospechoso> catalogoOrdenado;

    // Indice Hash O(1) de id -> posicion dentro de `catalogoOrdenado`
    Designar::SeparateChainingHashTable<IndiceSospechoso, CmpIndiceSospechoso> indicePorId;

    // Lista doblemente enlazada para recorrido secuencial de fichas
    Designar::DLList<Sospechoso> listaPerfiles;

public:
    GestorSospechosos();
    ~GestorSospechosos() = default;

    GestorSospechosos(const GestorSospechosos&) = default;
    GestorSospechosos& operator=(const GestorSospechosos&) = default;

    // Registra o actualiza un sospechoso manteniendo sincronizadas las 3 estructuras DeSiGNAR
    void registrar(const Sospechoso& sospechoso);

    // Busqueda O(1) por identificador ("kael", "alice", "damian")
    Sospechoso* buscar(const std::string& id);
    const Sospechoso* buscar(const std::string& id) const;

    // Acceso directo O(1) por indice (0..contar()-1) usando DynArray
    const Sospechoso* obtenerPorIndice(int indice) const;

    // Retorna el DynArray completo de DeSiGNAR (sin std::vector)
    const Designar::DynArray<Sospechoso>& obtenerTodos() const;

    // Genera el texto formateado recorriendo la DLList de DeSiGNAR
    std::string obtenerTextoPerfiles() const;

    int contar() const;
    void limpiar();
};

#endif // GESTOR_SOSPECHOSOS_HPP
