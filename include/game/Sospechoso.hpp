#ifndef SOSPECHOSO_HPP
#define SOSPECHOSO_HPP

// ============================================================================
// Sospechoso.hpp
// Modelo de dominio para cada sospechoso del juego de misterio en 2D.
// Contiene únicamente los campos oficiales de la ficha de investigación:
//   - id          : identificador único en minúsculas ("kael", "alice", "damian")
//   - nombre      : nombre visible ("Kael", "Alice", "Damián")
//   - rolVinculo  : rol o vínculo con la víctima / mansión
//   - declaracion : testimonio literal ("Dice")
//   - datoClave   : información relevante para la investigación
// ============================================================================

#include <string>

struct Sospechoso {
    std::string id;
    std::string nombre;
    std::string rolVinculo;
    std::string declaracion;
    std::string datoClave;

    Sospechoso() {
        this->id = "";
        this->nombre = "";
        this->rolVinculo = "";
        this->declaracion = "";
        this->datoClave = "";
    }

    Sospechoso(const std::string& p_id,
               const std::string& p_nombre,
               const std::string& p_rolVinculo,
               const std::string& p_declaracion,
               const std::string& p_datoClave) {
        this->id = p_id;
        this->nombre = p_nombre;
        this->rolVinculo = p_rolVinculo;
        this->declaracion = p_declaracion;
        this->datoClave = p_datoClave;
    }

    bool operator==(const Sospechoso& otro) const {
        return this->id == otro.id;
    }

    // Genera la ficha textual completa del sospechoso para vistas resumidas (HUD / consola)
    std::string formatearFicha() const {
        std::string ficha = "";
        ficha += this->nombre + " (" + this->rolVinculo + ")\n";
        ficha += "  Dice: \"" + this->declaracion + "\"\n";
        ficha += "  Dato clave: " + this->datoClave;
        return ficha;
    }
};

#endif // SOSPECHOSO_HPP
