#ifndef GESTOR_INTERACTUABLES_HPP
#define GESTOR_INTERACTUABLES_HPP

#include "game/Pista.hpp"
#include <string>
#include <array.hpp>
#include <chainedhash.hpp>
#include <hash.hpp>

// ============================================================
// ObjetoInteractuable: elemento del mapa 2D con el que la
// detective puede interactuar (muebles, diarios, cajas, puertas).
// ============================================================
struct ObjetoInteractuable {
    std::string id;                   // Clave única (enlazada desde InteractableZone en Godot)
    std::string nombre;               // Nombre visible en el prompt: "Diario de Eleanor"
    std::string descripcion;          // Texto mostrado al interactuar
    std::string objetoRequerido;      // Clave de inventario requerida (vacío = sin requisito)
    std::string mensajeBloqueado;     // Feedback cuando falta objetoRequerido
    std::string otorgaObjetoClave;    // Clave de objeto añadido a InventarioHash (opcional)
    std::string otorgaObjetoNombre;   // Nombre del objeto otorgado
    std::string otorgaObjetoDesc;     // Descripción del objeto otorgado
    std::string otorgaPistaTitulo;    // Título de pista añadida a ArbolAVL (opcional)
    std::string otorgaPistaDesc;      // Descripción de la pista otorgada
    CategoriaPista otorgaPistaCat;    // Categoría de la pista
    int escenaDestino;                // ID de escena destino si es puerta/transición (-1 si no)
    bool unSoloUso;                   // true si solo se recolecta/dispara una vez
    bool interactuado;                // Estado actual de interacción

    ObjetoInteractuable()
        : id(""), nombre(""), descripcion(""),
          objetoRequerido(""), mensajeBloqueado(""),
          otorgaObjetoClave(""), otorgaObjetoNombre(""), otorgaObjetoDesc(""),
          otorgaPistaTitulo(""), otorgaPistaDesc(""),
          otorgaPistaCat(CategoriaPista::DESCONOCIDA),
          escenaDestino(-1), unSoloUso(true), interactuado(false) {}

    bool operator==(const ObjetoInteractuable& otro) const {
        return id == otro.id;
    }
};

// ============================================================
// ResultadoInteraccion: respuesta estructurada al interactuar
// con un objeto del escenario 2D.
// ============================================================
struct ResultadoInteraccion {
    bool exito = false;
    bool requiereObjeto = false;
    std::string mensaje = "";
    bool agregoObjeto = false;
    bool agregoPista = false;
    bool cambioEscena = false;
};

// ============================================================
// GestorInteractuables: Tabla Hash de objetos interactivos del
// mapa 2D respaldada por Designar::SeparateChainingHashTable.
// ============================================================
class GestorInteractuables {
public:
    struct CmpInteractuable {
        bool operator()(const ObjetoInteractuable& a, const ObjetoInteractuable& b) const {
            return a.id == b.id;
        }
    };

private:
    static Designar::nat_t hashInteractuable(const ObjetoInteractuable& obj) {
        return Designar::super_fast_hash(obj.id);
    }

    Designar::SeparateChainingHashTable<ObjetoInteractuable, CmpInteractuable> tabla;

public:
    GestorInteractuables();
    ~GestorInteractuables() = default;

    GestorInteractuables(const GestorInteractuables&) = default;
    GestorInteractuables& operator=(const GestorInteractuables&) = default;

    void registrar(const ObjetoInteractuable& obj);
    ObjetoInteractuable* buscar(const std::string& id);
    const ObjetoInteractuable* buscar(const std::string& id) const;
    bool eliminar(const std::string& id);
    bool marcarInteractuado(const std::string& id);
    int contar() const;
    Designar::DynArray<ObjetoInteractuable> obtenerTodos() const;
    void limpiar() { tabla.clear(); }
};

#endif // GESTOR_INTERACTUABLES_HPP
