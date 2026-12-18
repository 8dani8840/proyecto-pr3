#ifndef PISTA_HPP
#define PISTA_HPP

#include <string>

// ============================================================
// Categorias de pista para el expediente de la investigadora.
// ============================================================
enum class CategoriaPista {
    FISICA,     // Evidencia fisica: manchas, huellas, armas
    DOCUMENTAL, // Documentos: cartas, contratos, registros
    TESTIMONIAL,// Testimonios: grabaciones, declaraciones
    DIGITAL,    // Evidencia digital: correos, archivos
    DESCONOCIDA
};

// Convierte enum a string legible
inline std::string categoriaAString(CategoriaPista cat) {
    switch (cat) {
        case CategoriaPista::FISICA:      return "Fisica";
        case CategoriaPista::DOCUMENTAL:  return "Documental";
        case CategoriaPista::TESTIMONIAL: return "Testimonial";
        case CategoriaPista::DIGITAL:     return "Digital";
        default:                          return "Desconocida";
    }
}

// Convierte string a enum CategoriaPista
inline CategoriaPista stringACategoria(const std::string& s) {
    if (s == "Fisica" || s == "FISICA" || s == "fisica" || s == "Fisica") return CategoriaPista::FISICA;
    if (s == "Documental" || s == "DOCUMENTAL" || s == "documental")       return CategoriaPista::DOCUMENTAL;
    if (s == "Testimonial" || s == "TESTIMONIAL" || s == "testimonial")    return CategoriaPista::TESTIMONIAL;
    if (s == "Digital" || s == "DIGITAL" || s == "digital")                return CategoriaPista::DIGITAL;
    return CategoriaPista::DESCONOCIDA;
}

// ============================================================
// Pista: unidad de evidencia que se almacena en el Arbol AVL.
// La clave de comparacion es el ID numerico unico.
// ============================================================
struct Pista {
    int id;                    // Clave para el AVL
    std::string titulo;        // Nombre corto de la pista
    std::string descripcion;   // Descripcion narrativa completa
    CategoriaPista categoria;
    bool analizada;            // ¿Ya fue analizada por la investigadora?

    // Constructor por defecto
    Pista() : id(0), titulo(""), descripcion(""), categoria(CategoriaPista::DESCONOCIDA), analizada(false) {}

    Pista(int id, const std::string& titulo, const std::string& descripcion,
          CategoriaPista categoria = CategoriaPista::DESCONOCIDA)
        : id(id), titulo(titulo), descripcion(descripcion),
          categoria(categoria), analizada(false) {}

    bool operator<(const Pista& otro) const { return id < otro.id; }
    bool operator>(const Pista& otro) const { return id > otro.id; }
    bool operator==(const Pista& otro) const { return id == otro.id; }
};

#endif // PISTA_HPP
