#include "structures/EstadoHabitacion2.hpp"

// ============================================================================
// Implementación de structs auxiliares con asignaciones explícitas
// ============================================================================

ObjetoEstadoHab2::ObjetoEstadoHab2() {
    this->id = "";
    this->descubierto = false;
    this->completado = false;
    this->ultimoMensaje = "";
}

ObjetoEstadoHab2::ObjetoEstadoHab2(const std::string& idObjeto, const std::string& mensajeInicial) {
    this->id = idObjeto;
    this->descubierto = false;
    this->completado = false;
    this->ultimoMensaje = mensajeInicial;
}

bool ObjetoEstadoHab2::operator==(const ObjetoEstadoHab2& otro) const {
    return this->id == otro.id;
}

AccionHab2::AccionHab2() {
    this->objetoId = "";
    this->detalle = "";
}

AccionHab2::AccionHab2(const std::string& idObjeto, const std::string& descripcionAccion) {
    this->objetoId = idObjeto;
    this->detalle = descripcionAccion;
}

// ============================================================================
// Implementación de EstadoHabitacion2 (Hash Table + DynStack de DeSiGNAR)
// ============================================================================

Designar::nat_t EstadoHabitacion2::hashObjetoEstado(const ObjetoEstadoHab2& obj) {
    // Algoritmo FNV-1a para distribuir las claves de habitacion2 en la Tabla Hash
    Designar::nat_t h = 2166136261u;
    for (std::size_t i = 0; i < obj.id.size(); ++i) {
        h ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(obj.id[i]));
        h *= 16777619u;
    }
    return h;
}

EstadoHabitacion2::EstadoHabitacion2()
    : estadosObjetos(11, CmpObjetoEstadoHab2(), &EstadoHabitacion2::hashObjetoEstado) {
    this->focoRecogido = false;
    this->oportunidadRecogida = false;
    this->fotoCompletada = false;
    this->cartaCompletada = false;
    this->fraseCompletada = false;
    this->herenciaCompletada = false;
    this->notitaCompletada = false;
    this->mapaJoyasCompletado = false;
    this->historialAcciones.clear();
    reiniciar();
}

ObjetoEstadoHab2* EstadoHabitacion2::buscarObjeto(const std::string& id) {
    ObjetoEstadoHab2 clave(id, "");
    return this->estadosObjetos.search(clave);
}

const ObjetoEstadoHab2* EstadoHabitacion2::buscarObjeto(const std::string& id) const {
    ObjetoEstadoHab2 clave(id, "");
    Designar::SeparateChainingHashTable<ObjetoEstadoHab2, CmpObjetoEstadoHab2>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<ObjetoEstadoHab2, CmpObjetoEstadoHab2>&>(
            this->estadosObjetos);
    return tablaMutable.search(clave);
}

void EstadoHabitacion2::reiniciar() {
    this->estadosObjetos.clear();
    this->historialAcciones.clear();
    this->focoRecogido = false;
    this->oportunidadRecogida = false;
    this->fotoCompletada = false;
    this->cartaCompletada = false;
    this->fraseCompletada = false;
    this->herenciaCompletada = false;
    this->notitaCompletada = false;
    this->mapaJoyasCompletado = false;

    this->estadosObjetos.insert(ObjetoEstadoHab2("foco", "Linterna escondida en habitacion2."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("oportunidad_hab2", "Poder oculto en habitacion2."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("sobre", "Sobre sellado oculto en habitacion2."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("pergamino", "Pergamino antiguo oculto en habitacion2."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("envoltorio", "Envoltorio oculto de Alice en biblioteca."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("herencia", "Documento de herencia de Alice en biblioteca."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("notita", "Nota oculta para ordenar en la biblioteca."));
    this->estadosObjetos.insert(ObjetoEstadoHab2("mapa_joyas", "Mapa de joyas oculto de Kael en biblioteca."));

    this->historialAcciones.push(AccionHab2("habitacion2", "Inicio de exploración en Habitación 2."));
}

bool EstadoHabitacion2::marcarFocoRecogido() {
    if (this->focoRecogido) {
        return false;
    }
    this->focoRecogido = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("foco")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Has recogido la linterna.";
    }
    this->historialAcciones.push(AccionHab2("foco", "Linterna recogida y guardada en Inventario."));
    return true;
}

bool EstadoHabitacion2::marcarOportunidadRecogida() {
    if (this->oportunidadRecogida) {
        return false;
    }
    this->oportunidadRecogida = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("oportunidad_hab2")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "poder obtenido";
    }
    this->historialAcciones.push(AccionHab2("oportunidad_hab2", "Poder Oportunidad recogido en Habitación 2."));
    return true;
}

void EstadoHabitacion2::marcarSobreDescubierto() {
    if (ObjetoEstadoHab2* obj = buscarObjeto("sobre")) {
        obj->descubierto = true;
        obj->ultimoMensaje = "Haz doble clic sobre el sobre para abrir el puzzle de la foto.";
    }
    this->historialAcciones.push(AccionHab2("sobre", "Sobre inspeccionado en grande."));
}

bool EstadoHabitacion2::marcarFotoCompletada() {
    if (this->fotoCompletada) {
        return false;
    }
    this->fotoCompletada = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("sobre")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Foto armada y guardada en Pistas.";
    }
    this->historialAcciones.push(AccionHab2("foto", "Puzzle de foto completado y guardado en AVL."));
    return true;
}

void EstadoHabitacion2::marcarPergaminoDescubierto() {
    if (ObjetoEstadoHab2* obj = buscarObjeto("pergamino")) {
        obj->descubierto = true;
        obj->ultimoMensaje = "Haz doble clic sobre el pergamino para armar la carta.";
    }
    this->historialAcciones.push(AccionHab2("pergamino", "Pergamino inspeccionado en grande."));
}

bool EstadoHabitacion2::marcarCartaCompletada() {
    if (this->cartaCompletada) {
        return false;
    }
    this->cartaCompletada = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("pergamino")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Oración de carta armada y guardada en Pistas.";
    }
    this->historialAcciones.push(AccionHab2("carta", "Rompecabezas de carta completado y guardado en AVL."));
    return true;
}

void EstadoHabitacion2::marcarEnvoltorioDescubierto() {
    if (ObjetoEstadoHab2* obj = buscarObjeto("envoltorio")) {
        obj->descubierto = true;
        obj->ultimoMensaje = "Haz doble clic sobre el envoltorio para armar la Frase de Alice.";
    }
    this->historialAcciones.push(AccionHab2("envoltorio", "Envoltorio de Alice descubierto en biblioteca."));
}

bool EstadoHabitacion2::marcarFraseCompletada() {
    if (this->fraseCompletada) {
        return false;
    }
    this->fraseCompletada = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("envoltorio")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Frase de Alice resuelta y guardada en Pistas (AVLTree).";
    }
    this->historialAcciones.push(AccionHab2("Frase", "Rompecabezas de Frase (Alice) completado y guardado en AVL."));
    return true;
}

bool EstadoHabitacion2::marcarHerenciaCompletada() {
    if (this->herenciaCompletada) {
        return false;
    }
    this->herenciaCompletada = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("herencia")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Herencia de Alice reconstruida y guardada en Pistas (AVLTree).";
    }
    this->historialAcciones.push(AccionHab2("herencia", "Puzzle de herencia (Alice) completado y guardado en AVL."));
    return true;
}

void EstadoHabitacion2::marcarNotitaDescubierta() {
    if (ObjetoEstadoHab2* obj = buscarObjeto("notita")) {
        obj->descubierto = true;
        obj->ultimoMensaje = "Ordena la frase de la notita para revelar la pista.";
    }
    this->historialAcciones.push(AccionHab2("notita", "Notita encontrada en biblioteca."));
}

bool EstadoHabitacion2::marcarNotitaCompletada() {
    if (this->notitaCompletada) {
        return false;
    }
    this->notitaCompletada = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("notita")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Notita ordenada y guardada en Pistas (AVLTree).";
    }
    this->historialAcciones.push(AccionHab2("notita", "Rompecabezas de notita resuelto y guardado en AVL."));
    return true;
}

void EstadoHabitacion2::marcarMapaJoyasDescubierto() {
    // Buscamos el registro en la Tabla Hash de DeSiGNAR en O(1) promedio
    if (ObjetoEstadoHab2* obj = buscarObjeto("mapa_joyas")) {
        obj->descubierto = true;
        obj->ultimoMensaje = "Haz doble clic sobre el mapa de joyas para armarlo.";
    }
    // Apilamos la acción en la pila LIFO de DeSiGNAR (DynStack)
    this->historialAcciones.push(AccionHab2("mapa_joyas", "Mapa de joyas de Kael encontrado en biblioteca."));
}

bool EstadoHabitacion2::marcarMapaJoyasCompletado() {
    if (this->mapaJoyasCompletado) {
        return false;
    }
    this->mapaJoyasCompletado = true;
    if (ObjetoEstadoHab2* obj = buscarObjeto("mapa_joyas")) {
        obj->descubierto = true;
        obj->completado = true;
        obj->ultimoMensaje = "Mapa de joyas reconstruido y guardado en Pistas (AVLTree).";
    }
    this->historialAcciones.push(AccionHab2("mapa_joyas", "Puzzle de mapa_joyas (Kael) completado y guardado en AVL."));
    return true;
}

bool EstadoHabitacion2::estaFocoRecogido() const { return this->focoRecogido; }
bool EstadoHabitacion2::estaOportunidadRecogida() const { return this->oportunidadRecogida; }
bool EstadoHabitacion2::estaFotoCompletada() const { return this->fotoCompletada; }
bool EstadoHabitacion2::estaCartaCompletada() const { return this->cartaCompletada; }
bool EstadoHabitacion2::estaFraseCompletada() const { return this->fraseCompletada; }
bool EstadoHabitacion2::estaHerenciaCompletada() const { return this->herenciaCompletada; }
bool EstadoHabitacion2::estaNotitaCompletada() const { return this->notitaCompletada; }
bool EstadoHabitacion2::estaMapaJoyasCompletado() const { return this->mapaJoyasCompletado; }

bool EstadoHabitacion2::estaCompletaParaCulpable(const std::string& culpableId) const {
    // Objetos generales obligatorios en biblioteca: foco (linterna) y poder oportunidad
    if (!this->focoRecogido || !this->oportunidadRecogida) {
        return false;
    }
    if (culpableId == "damian") {
        return this->fotoCompletada && this->cartaCompletada;
    }
    if (culpableId == "alice") {
        return this->fraseCompletada && this->herenciaCompletada;
    }
    // Kael requiere resolver la notita ordenada y el puzzle de mapa_joyas
    return this->notitaCompletada && this->mapaJoyasCompletado;
}

Designar::DynArray<AccionHab2> EstadoHabitacion2::obtenerHistorialReciente(int maxElementos) const {
    Designar::DynArray<AccionHab2> resultado;
    if (maxElementos <= 0 || this->historialAcciones.is_empty()) {
        return resultado;
    }
    Designar::DynStack<AccionHab2> copia = this->historialAcciones;
    int tomados = 0;
    while (!copia.is_empty() && tomados < maxElementos) {
        resultado.append(copia.pop());
        tomados = tomados + 1;
    }
    return resultado;
}
