#include "structures/GestorPoderes.hpp"

// ============================================================================
// Implementacion de PoderJugador con asignaciones explicitas
// ============================================================================

PoderJugador::PoderJugador() {
    this->id = "";
    this->nombre = "";
    this->descripcion = "";
    this->rutaImagen = "";
    this->usosDisponibles = 0;
    this->habitacionOrigen = 0;
}

PoderJugador::PoderJugador(const std::string& idPoder,
                           const std::string& nombrePoder,
                           const std::string& descPoder,
                           const std::string& imagen,
                           int usos,
                           int origen) {
    this->id = idPoder;
    this->nombre = nombrePoder;
    this->descripcion = descPoder;
    this->rutaImagen = imagen;
    this->usosDisponibles = usos;
    this->habitacionOrigen = origen;
}

bool PoderJugador::operator==(const PoderJugador& otro) const {
    return this->id == otro.id;
}

// ============================================================================
// Implementacion de GestorPoderes (100% DeSiGNAR)
// ============================================================================

Designar::nat_t GestorPoderes::hashPoder(const PoderJugador& poder) {
    Designar::nat_t h = 2166136261u;
    for (std::size_t i = 0; i < poder.id.size(); ++i) {
        h ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(poder.id[i]));
        h *= 16777619u;
    }
    return h;
}

GestorPoderes::GestorPoderes()
    : tablaPoderes(11, CmpPoderJugador(), &GestorPoderes::hashPoder) {
    this->ordenPoderes.clear();
    this->historialPoderes.clear();
}

bool GestorPoderes::obtenerPoder(const std::string& id,
                                 const std::string& nombre,
                                 const std::string& descripcion,
                                 const std::string& rutaImagen,
                                 int habitacionOrigen) {
    if (id.empty()) {
        return false;
    }

    PoderJugador clave(id, "", "", "", 0, 0);
    if (this->tablaPoderes.search(clave) != nullptr) {
        // Evitamos recoger dos veces el mismo poder oculto
        return false;
    }

    PoderJugador nuevo(id, nombre, descripcion, rutaImagen, 1, habitacionOrigen);
    this->tablaPoderes.insert(nuevo);
    this->ordenPoderes.append(id);
    this->historialPoderes.push("Obtenido poder: " + nombre + " (Hab. " + std::to_string(habitacionOrigen) + ")");
    return true;
}

bool GestorPoderes::tienePoderDisponible(const std::string& id) const {
    if (id.empty()) {
        return false;
    }
    PoderJugador clave(id, "", "", "", 0, 0);
    Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>&>(this->tablaPoderes);
    PoderJugador* encontrado = tablaMutable.search(clave);
    return (encontrado != nullptr && encontrado->usosDisponibles > 0);
}

bool GestorPoderes::fuePoderRecogido(const std::string& id) const {
    if (id.empty()) {
        return false;
    }
    PoderJugador clave(id, "", "", "", 0, 0);
    Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>&>(this->tablaPoderes);
    return tablaMutable.search(clave) != nullptr;
}

bool GestorPoderes::usarPoder(const std::string& id, int habitacionUso) {
    if (id.empty()) {
        return false;
    }
    PoderJugador clave(id, "", "", "", 0, 0);
    PoderJugador* encontrado = this->tablaPoderes.search(clave);
    if (encontrado == nullptr || encontrado->usosDisponibles <= 0) {
        return false;
    }

    encontrado->usosDisponibles = encontrado->usosDisponibles - 1;
    this->historialPoderes.push("Usado poder: " + encontrado->nombre + " (Hab. " + std::to_string(habitacionUso) + ")");
    return true;
}

Designar::DynArray<PoderJugador> GestorPoderes::obtenerTodosLosPoderes() const {
    Designar::DynArray<PoderJugador> resultado;
    Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<PoderJugador, CmpPoderJugador>&>(this->tablaPoderes);

    for (Designar::DLList<std::string>::Iterator it(this->ordenPoderes);
         it.has_current();
         it.next()) {
        PoderJugador clave(it.get_current(), "", "", "", 0, 0);
        PoderJugador* encontrado = tablaMutable.search(clave);
        if (encontrado != nullptr) {
            resultado.append(*encontrado);
        }
    }

    return resultado;
}

int GestorPoderes::getTotalPoderes() const {
    return static_cast<int>(this->ordenPoderes.size());
}

void GestorPoderes::limpiar() {
    this->tablaPoderes.clear();
    this->ordenPoderes.clear();
    this->historialPoderes.clear();
}
