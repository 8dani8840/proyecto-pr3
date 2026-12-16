#include "structures/EstadoHabitacion4.hpp"

// ============================================================================
// Implementación de structs auxiliares con asignaciones explícitas
// ============================================================================

PistaHab4::PistaHab4() {
    this->id = "";
    this->culpableId = "";
    this->nombrePista = "";
    this->rutaAsset = "";
    this->descripcion = "";
    this->guardaEnPistasAVL = true;
    this->requeridaParaAvanzar = true;
    this->completada = false;
}

PistaHab4::PistaHab4(const std::string& p_id,
                     const std::string& p_culpable,
                     const std::string& p_nombre,
                     const std::string& p_ruta,
                     const std::string& p_desc,
                     bool p_guardaAVL,
                     bool p_requerida) {
    this->id = p_id;
    this->culpableId = p_culpable;
    this->nombrePista = p_nombre;
    this->rutaAsset = p_ruta;
    this->descripcion = p_desc;
    this->guardaEnPistasAVL = p_guardaAVL;
    this->requeridaParaAvanzar = p_requerida;
    this->completada = false;
}

HitoHab4::HitoHab4() {
    this->id = "";
    this->activo = false;
}

HitoHab4::HitoHab4(const std::string& p_id, bool p_activo) {
    this->id = p_id;
    this->activo = p_activo;
}

bool HitoHab4::operator==(const HitoHab4& otro) const {
    return this->id == otro.id;
}

// ============================================================================
// Implementación de EstadoHabitacion4 (DLList + AVLTree + HashTable + DynArray)
// ============================================================================

Designar::nat_t EstadoHabitacion4::hashHito(const HitoHab4& h) {
    Designar::nat_t hash = 2166136261u;
    for (std::size_t i = 0; i < h.id.size(); ++i) {
        hash ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(h.id[i]));
        hash *= 16777619u;
    }
    return hash;
}

EstadoHabitacion4::EstadoHabitacion4()
    : hitos(13, CmpHitoHab4(), &EstadoHabitacion4::hashHito) {
    this->pistasActivasCulpable.clear();
    this->pistasEncontradasAVL.clear();
    this->culpableActivoId = "";
}

void EstadoHabitacion4::inicializarParaCulpable(const std::string& culpableId) {
    this->pistasActivasCulpable.clear();
    this->pistasEncontradasAVL.clear();
    this->hitos.clear();
    this->culpableActivoId = culpableId;

    if (culpableId == "kael") {
        // Kael: diario_kael (AVL), cofre_llave (modal informativo), joya_kael (cofre + llave + candado -> AVL)
        this->pistasActivasCulpable.append(PistaHab4(
            "diario_kael",
            "kael",
            "diario",
            "res://assets/diario_kael.png",
            "Diario oculto encontrado en la Habitación 4.",
            true,
            true
        ));
        this->pistasActivasCulpable.append(PistaHab4(
            "cofre_llave",
            "kael",
            "cofre con llave",
            "res://assets/cofre_llave.png",
            "Indicio sobre el cofre cerrado con llave en esta habitación.",
            false,
            false
        ));
        this->pistasActivasCulpable.append(PistaHab4(
            "joya_kael",
            "kael",
            "joya",
            "res://assets/joya_kael.png",
            "Joya hallada dentro del cofre tras alinear las tres llaves del candado.",
            true,
            true
        ));
    } else if (culpableId == "damian") {
        // Damián: vestido (AVL), cinta (AVL), diario_damian (minijuego tocador -> AVL)
        this->pistasActivasCulpable.append(PistaHab4(
            "vestido",
            "damian",
            "vestido",
            "res://assets/vestido.png",
            "Vestido oculto hallado en el dormitorio de Elara.",
            true,
            true
        ));
        this->pistasActivasCulpable.append(PistaHab4(
            "cinta",
            "damian",
            "cinta de cabello",
            "res://assets/cinta.png",
            "Cinta de cabello encontrada oculta en la Habitación 4.",
            true,
            true
        ));
        this->pistasActivasCulpable.append(PistaHab4(
            "diario_damian",
            "damian",
            "diario",
            "res://assets/diario_damian.png",
            "Diario descubierto tras replicar la secuencia exacta del espejo del tocador.",
            true,
            true
        ));
    } else {
        // Alice: amenazas / amenzas (AVL)
        this->pistasActivasCulpable.append(PistaHab4(
            "amenazas",
            "alice",
            "amenazas",
            "res://assets/amenazas.png",
            "Notas de amenazas halladas ocultas en la Habitación 4.",
            true,
            true
        ));
    }
}

bool EstadoHabitacion4::registrarPistaCompletada(const std::string& idPista) {
    bool encontradaEnLista = false;
    PistaHab4 copia;

    for (Designar::DLList<PistaHab4>::Iterator it(this->pistasActivasCulpable);
         it.has_current(); it.next()) {
        PistaHab4& actual = it.get_current();
        if (actual.id == idPista) {
            if (actual.completada) {
                return false;
            }
            actual.completada = true;
            copia = actual;
            encontradaEnLista = true;
            break;
        }
    }

    if (!encontradaEnLista) {
        return false;
    }

    if (copia.guardaEnPistasAVL) {
        PistaHab4 clave;
        clave.id = copia.id;
        if (this->pistasEncontradasAVL.search(clave) == nullptr) {
            this->pistasEncontradasAVL.insert(copia);
        }
    }
    return true;
}

bool EstadoHabitacion4::estaPistaCompletada(const std::string& idPista) const {
    for (Designar::DLList<PistaHab4>::Iterator it(this->pistasActivasCulpable);
         it.has_current(); it.next()) {
        const PistaHab4& actual = it.get_current();
        if (actual.id == idPista) {
            return actual.completada;
        }
    }
    return false;
}

void EstadoHabitacion4::marcarHito(const std::string& idHito, bool valor) {
    HitoHab4 clave(idHito, valor);
    if (HitoHab4* existente = this->hitos.search(clave)) {
        existente->activo = valor;
    } else {
        this->hitos.insert(clave);
    }
}

bool EstadoHabitacion4::consultarHito(const std::string& idHito) const {
    HitoHab4 clave(idHito, false);
    Designar::SeparateChainingHashTable<HitoHab4, CmpHitoHab4>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<HitoHab4, CmpHitoHab4>&>(this->hitos);
    HitoHab4* existente = tablaMutable.search(clave);
    return (existente != nullptr) && existente->activo;
}

Designar::DynArray<PistaHab4> EstadoHabitacion4::obtenerPistasActivas() const {
    Designar::DynArray<PistaHab4> resultado;
    for (Designar::DLList<PistaHab4>::Iterator it(this->pistasActivasCulpable);
         it.has_current(); it.next()) {
        resultado.append(it.get_current());
    }
    return resultado;
}

int EstadoHabitacion4::contarPistasRequeridasPendientes() const {
    int pendientes = 0;
    for (Designar::DLList<PistaHab4>::Iterator it(this->pistasActivasCulpable);
         it.has_current(); it.next()) {
        const PistaHab4& p = it.get_current();
        if (p.requeridaParaAvanzar && !p.completada) {
            pendientes = pendientes + 1;
        }
    }
    return pendientes;
}

bool EstadoHabitacion4::estaHabitacion4Completa() const {
    if (this->pistasActivasCulpable.is_empty()) {
        return false;
    }
    return contarPistasRequeridasPendientes() == 0;
}

std::string EstadoHabitacion4::getCulpableActivoId() const {
    return this->culpableActivoId;
}
