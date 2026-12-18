#include "structures/GestorPistasVisuales.hpp"

// ============================================================================
// Implementacion de PistaVisual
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
// Implementacion de GestorPistasVisuales (DeSiGNAR::AVLTree + DynArray)
// ============================================================================

GestorPistasVisuales::GestorPistasVisuales() {
    // Inicializacion explicita del estado interno
    this->arbolPistas.clear();
    this->contadorOrden = 0;
}

std::string GestorPistasVisuales::limpiarNombreVisible(const std::string& nombreCrudo) {
    if (nombreCrudo.empty()) {
        return "";
    }

    // Mapeo explicito de nombres internos / archivos con sospechoso -> nombre limpio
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
    if (nombreCrudo == "cofre_llave") {
        return "cofre_llave";
    }

    // Limpieza generica usando Designar::DynArray (cero arreglos crudos):
    // retiramos sufijos de sospechosos (_damian, _kael, _alice) y reemplazamos guiones bajos.
    std::string limpio = nombreCrudo;
    Designar::DynArray<std::string> sufijos;
    sufijos.append("_damian");
    sufijos.append("_kael");
    sufijos.append("_alice");
    for (Designar::nat_t i = 0; i < sufijos.size(); ++i) {
        const std::string& suf = sufijos[i];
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
    // No aceptamos nombres vacios como clave del arbol AVL
    if (nombreLimpio.empty()) {
        return false;
    }

    // Creamos un registro temporal con la clave `nombreLimpio` para consultar en O(log n)
    PistaVisual claveBusqueda(nombreLimpio, "", "", 0);
    PistaVisual* existente = this->arbolPistas.search(claveBusqueda);
    if (existente != nullptr) {
        // Si ya existia, actualizamos su ruta de imagen/texto en caso de ser mas especifica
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

    // AVLTree::search no es const en esta version de DeSiGNAR, por lo que
    // hacemos un const_cast controlado para realizar la busqueda de solo lectura.
    PistaVisual claveBusqueda(nombreLimpio, "", "", 0);
    Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>& arbolMutable =
        const_cast<Designar::AVLTree<PistaVisual, CmpPistaVisualPorNombre>&>(this->arbolPistas);

    return arbolMutable.search(claveBusqueda);
}

Designar::DynArray<PistaVisual> GestorPistasVisuales::obtenerPistasOrdenadas() const {
    Designar::DynArray<PistaVisual> resultado;

    // Recorrido in-order del AVLTree de DeSiGNAR: visita los nodos en orden
    // alfabetico ascendente segun CmpPistaVisualPorNombre.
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

bool GestorPistasVisuales::eliminarPista(const std::string& nombre) {
    std::string nombreLimpio = limpiarNombreVisible(nombre);
    if (nombreLimpio.empty()) {
        return false;
    }

    PistaVisual claveBusqueda(nombreLimpio, "", "", 0);
    if (this->arbolPistas.search(claveBusqueda) == nullptr) {
        return false;
    }

    return this->arbolPistas.remove(claveBusqueda);
}

int GestorPistasVisuales::eliminarPistasPorLista(const Designar::DynArray<std::string>& nombres) {
    int eliminadas = 0;
    for (Designar::nat_t i = 0; i < nombres.size(); ++i) {
        if (eliminarPista(nombres[i])) {
            eliminadas = eliminadas + 1;
        }
    }
    return eliminadas;
}

void GestorPistasVisuales::limpiar() {
    this->arbolPistas.clear();
    this->contadorOrden = 0;
}
