#include "structures/RompecabezasPalabras.hpp"

// ============================================================================
// RompecabezasPalabras (DynArray + DLList de DeSiGNAR)
// ============================================================================

RompecabezasPalabras::RompecabezasPalabras() {
    this->palabrasOriginales.clear();
    this->banco.clear();
    this->respuesta.clear();
    this->estadoRng = 4242u;
}

int RompecabezasPalabras::siguienteAleatorio(int limite) {
    if (limite <= 1) {
        return 0;
    }
    this->estadoRng = (1664525u * this->estadoRng) + 1013904223u;
    unsigned int valor = (this->estadoRng >> 16) & 0x7FFFu;
    return static_cast<int>(valor % static_cast<unsigned int>(limite));
}

void RompecabezasPalabras::cargarFrase(const std::string& frase, unsigned int semilla) {
    this->palabrasOriginales.clear();
    this->banco.clear();
    this->respuesta.clear();
    this->estadoRng = (semilla != 0u) ? semilla : 99u;

    // 1. Separamos la frase en palabras usando los espacios como delimitador
    std::string actual = "";
    for (std::size_t i = 0; i < frase.size(); ++i) {
        char c = frase[i];
        if (c == ' ') {
            if (!actual.empty()) {
                this->palabrasOriginales.append(actual);
                actual = "";
            }
        } else {
            actual += c;
        }
    }
    if (!actual.empty()) {
        this->palabrasOriginales.append(actual);
    }

    // 2. Creamos un DynArray de indices 0..n-1 y lo barajamos (Fisher-Yates)
    int total = getTotalPalabras();
    Designar::DynArray<int> indices;
    for (int i = 0; i < total; ++i) {
        indices.append(i);
    }
    for (int i = total - 1; i > 0; --i) {
        int j = siguienteAleatorio(i + 1);
        int tmp = indices[static_cast<Designar::nat_t>(i)];
        indices[static_cast<Designar::nat_t>(i)] = indices[static_cast<Designar::nat_t>(j)];
        indices[static_cast<Designar::nat_t>(j)] = tmp;
    }

    // 3. Si quedo en el orden original, rotamos una posicion para garantizar desorden
    bool mismoOrden = true;
    for (int i = 0; i < total; ++i) {
        if (indices[static_cast<Designar::nat_t>(i)] != i) {
            mismoOrden = false;
            break;
        }
    }
    if (mismoOrden && total >= 2) {
        int tmp = indices[0];
        indices[0] = indices[1];
        indices[1] = tmp;
    }

    // 4. Cargamos el banco desordenado en la DLList de DeSiGNAR
    for (int i = 0; i < total; ++i) {
        this->banco.append(indices[static_cast<Designar::nat_t>(i)]);
    }
}

Designar::DynArray<int> RompecabezasPalabras::obtenerBanco() const {
    Designar::DynArray<int> copia;
    for (Designar::DLList<int>::Iterator it(this->banco); it.has_current(); it.next()) {
        copia.append(it.get_current());
    }
    return copia;
}

const Designar::DynArray<int>& RompecabezasPalabras::getRespuesta() const {
    return this->respuesta;
}

std::string RompecabezasPalabras::getPalabra(int indice) const {
    if (indice < 0 || indice >= getTotalPalabras()) {
        return "";
    }
    return this->palabrasOriginales[static_cast<Designar::nat_t>(indice)];
}

bool RompecabezasPalabras::seleccionarDelBanco(int indicePalabra) {
    // Reconstruimos la DLList sin la palabra elegida (eliminacion por valor)
    bool encontrada = false;
    Designar::DLList<int> nuevoBanco;
    for (Designar::DLList<int>::Iterator it(this->banco); it.has_current(); it.next()) {
        int valor = it.get_current();
        if (!encontrada && valor == indicePalabra) {
            encontrada = true;
            continue;
        }
        nuevoBanco.append(valor);
    }

    if (!encontrada) {
        return false;
    }

    this->banco = nuevoBanco;
    this->respuesta.append(indicePalabra);
    return true;
}

bool RompecabezasPalabras::devolverAlBanco(int posicion) {
    if (posicion < 0 || static_cast<Designar::nat_t>(posicion) >= this->respuesta.size()) {
        return false;
    }

    // Reconstruimos la respuesta sin la posicion indicada
    int palabraDevuelta = this->respuesta[static_cast<Designar::nat_t>(posicion)];
    Designar::DynArray<int> nuevaRespuesta;
    for (Designar::nat_t i = 0; i < this->respuesta.size(); ++i) {
        if (static_cast<int>(i) != posicion) {
            nuevaRespuesta.append(this->respuesta[i]);
        }
    }
    this->respuesta = nuevaRespuesta;

    // La palabra vuelve al final del banco
    this->banco.append(palabraDevuelta);
    return true;
}

void RompecabezasPalabras::reiniciarRespuesta() {
    for (Designar::nat_t i = 0; i < this->respuesta.size(); ++i) {
        this->banco.append(this->respuesta[i]);
    }
    this->respuesta.clear();
}

bool RompecabezasPalabras::estaCompleta() const {
    return getTotalPalabras() > 0 &&
           static_cast<int>(this->respuesta.size()) == getTotalPalabras();
}

bool RompecabezasPalabras::esCorrecta() const {
    if (!estaCompleta()) {
        return false;
    }
    // Comparamos por TEXTO (no por indice) por si la frase tuviera palabras repetidas
    for (Designar::nat_t i = 0; i < this->respuesta.size(); ++i) {
        const std::string& elegida = this->palabrasOriginales[static_cast<Designar::nat_t>(this->respuesta[i])];
        const std::string& correcta = this->palabrasOriginales[i];
        if (elegida != correcta) {
            return false;
        }
    }
    return true;
}

int RompecabezasPalabras::getTotalPalabras() const {
    return static_cast<int>(this->palabrasOriginales.size());
}

std::string RompecabezasPalabras::getFraseOriginal() const {
    std::string frase = "";
    for (Designar::nat_t i = 0; i < this->palabrasOriginales.size(); ++i) {
        if (i > 0) {
            frase += " ";
        }
        frase += this->palabrasOriginales[i];
    }
    return frase;
}
