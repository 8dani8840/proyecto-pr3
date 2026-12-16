#include "structures/GestorPistasVisuales.hpp"

// ============================================================================
// Implementación de PistaVisual
// ============================================================================

PistaVisual::PistaVisual() {
    this->nombre = "";
    this->rutaImagen = "";
    this->textoCorto = "";
    this->ordenDescubrimiento = 0;
}

PistaVisual::PistaVisual(const std::string& nombrePista,
                         const std::string& rutaRecurso,
                         const std::string& descripcionCorta,
                         int orden) {
    this->nombre = nombrePista;
    this->rutaImagen = rutaRecurso;
    this->textoCorto = descripcionCorta;
    this->ordenDescubrimiento = orden;
}

// ============================================================================
// Implementación de GestorPistasVisuales (DeSiGNAR::AVLTree + DynArray)
// ============================================================================

GestorPistasVisuales::GestorPistasVisuales() {
    // Inicialización explícita del estado interno
    this->arbolPistas.clear();
    this->contadorOrden = 0;
}

std::string GestorPistasVisuales::limpiarNombreVisible(const std::string& nombreCrudo) {
    if (nombreCrudo.empty()) {
        return "";
    }

    // Mapeo explícito de nombres internos / archivos con sospechoso -> nombre limpio
    if (nombreCrudo == "diario_damian" || nombreCrudo == "diario_kael" || nombreCrudo == "diario_alice") {
        return "diario";
    }
    if (nombreCrudo == "joya_kael" || nombreCrudo == "joya_damian" || nombreCrudo == "joya_alice") {
        return "joya";
    }
    if (nombreCrudo == "mapa_joyas") {
        return "mapa de joyas";
    }
    if (nombreCrudo == "amenzas" || nombreCrudo == "amenazas") {
        return "amenazas";
    }

    // Limpieza genérica: retiramos sufijos de sospechosos (_damian, _kael, _alice)
    // y reemplazamos guiones bajos por espacios para no exponer nombres de archivo.
    std::string limpio = nombreCrudo;
    const char* sufijos[3] = { "_damian", "_kael", "_alice" };
    for (int i = 0; i < 3; ++i) {
        std::string suf(sufijos[i]);
        if (limpio.size() > suf.size() &&
            limpio.compare(limpio.size() - suf.size(), suf.size(), suf) == 0) {
            limpio = limpio.substr(0, limpio.size() - suf.size());
        }
    }
    for (std::size_t i = 0; i < limpio.size(); ++i) {
        if (limpio[i] == '_') {
            limpio[i] = ' ';
        }
    }
    return limpio;
}

bool GestorPistasVisuales::insertarPista(const std::string& nombre,
                                         const std::string& rutaImagen,
                                         const std::string& textoCorto) {
    std::string nombreLimpio = limpiarNombreVisible(nombre);
    // No aceptamos nombres vacíos como clave del árbol AVL
    if (nombreLimpio.empty()) {
        return false;
    }

    // Creamos un registro temporal con la clave `nombreLimpio` para consultar en O(log n)
    PistaVisual claveBusqueda(nombreLimpio, "", "", 0);
    PistaVisual* existente = this->arbolPistas.search(claveBusqueda);
    if (existente != nullptr) {
        // Si ya existía, actualizamos su ruta de imagen/texto en caso de ser más específica
        if (!rutaImagen.empty()) {
            existente->rutaImagen = rutaImagen;
        }
        if (!textoCorto.empty()) {
            existente->textoCorto = textoCorto;
        }
        return false;
    }

    // Incrementamos el contador de orden e insertamos la nueva pista en el AVLTree
    this->contadorOrden = this->contadorOrden + 1;
    PistaVisual nuevaPista(nombreLimpio, rutaImagen, textoCorto, this->contadorOrden);
    this->arbolPistas.insert(nuevaPista);
    return true;
}

bool GestorPistasVisuales::contienePista(const std::string& nombre) const {
    return buscarPorNombre(limpiarNombreVisible(nombre)) != nullptr;
}

const PistaVisual* GestorPistasVisuales::buscarPorNombre(const std::string& nombre) const {
    std::string nombreLimpio = limpiarNombreVisible(nombre);
    if (nombreLimpio.empty()) {
        return nullptr;
    }

    // AVLTree::search no es const en esta versión de DeSiGNAR, por lo que
    // hacemos un const_cast controlado para realizar la búsqueda de solo lectura.
    PistaVisual claveBusqueda(nombreLimpio, "", "", 0);
    Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>& arbolMutable =
        const_cast<Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>&>(this->arbolPistas);

    return arbolMutable.search(claveBusqueda);
}

Designar::DynArray<PistaVisual> GestorPistasVisuales::obtenerPistasOrdenadas() const {
    Designar::DynArray<PistaVisual> resultado;

    // Recorrido in-order del AVLTree de DeSiGNAR: visita los nodos en orden
    // alfabético ascendente según CmpPistaVisualPorNombre.
    for (Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>::InorderIterator it(this->arbolPistas);
         it.has_current();
         it.next()) {
        resultado.append(it.get_current());
    }

    return resultado;
}

int GestorPistasVisuales::getTotalPistas() const {
    return static_cast<int>(this->arbolPistas.size());
}

bool GestorPistasVisuales::estaVacio() const {
    return this->arbolPistas.is_empty();
}

void GestorPistasVisuales::limpiar() {
    this->arbolPistas.clear();
    this->contadorOrden = 0;
}
