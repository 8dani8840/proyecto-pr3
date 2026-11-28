#ifndef GESTOR_SOSPECHOSOS_HPP
#define GESTOR_SOSPECHOSOS_HPP

#include <string>
#include <vector>
#include <chainedhash.hpp>
#include <hash.hpp>
#include <list.hpp>

// ============================================================
// Sospechoso: perfil narrativo de un sospechoso del caso.
// ============================================================
struct Sospechoso {
    std::string id;
    std::string nombre;
    std::string descripcion;

    Sospechoso() {
        this->id = "";
        this->nombre = "";
        this->descripcion = "";
    }

    Sospechoso(const std::string& id, const std::string& nombre, const std::string& descripcion) {
        this->id = id;
        this->nombre = nombre;
        this->descripcion = descripcion;
    }

    bool operator==(const Sospechoso& otro) const {
        return this->id == otro.id;
    }
};

// ============================================================
// GestorSospechosos: administra los perfiles de sospechosos
// usando estructuras de datos de DeSiGNAR:
// - Designar::DLList para conservar el orden de presentación.
// - Designar::SeparateChainingHashTable para búsqueda O(1) por id.
// ============================================================
class GestorSospechosos {
public:
    struct CmpSospechoso {
        bool operator()(const Sospechoso& a, const Sospechoso& b) const {
            return a.id == b.id;
        }
    };

private:
    static Designar::nat_t hashSospechoso(const Sospechoso& s) {
        return Designar::super_fast_hash(s.id);
    }

    Designar::DLList<Sospechoso> listaOrdenada;
    Designar::SeparateChainingHashTable<Sospechoso, CmpSospechoso> tablaPorId;

public:
    GestorSospechosos();
    ~GestorSospechosos() = default;

    GestorSospechosos(const GestorSospechosos&) = default;
    GestorSospechosos& operator=(const GestorSospechosos&) = default;

    void registrar(const Sospechoso& sospechoso);
    Sospechoso* buscar(const std::string& id);
    const Sospechoso* buscar(const std::string& id) const;
    std::vector<Sospechoso> obtenerTodos() const;
    std::string obtenerTextoPerfiles() const;
    int contar() const;
    void limpiar();
};

#endif // GESTOR_SOSPECHOSOS_HPP
