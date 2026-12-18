#include "structures/EstadoHabitacion1.hpp"

// ============================================================================
// Implementacion de ObjetoEstadoHab1 y AccionHab1
// ============================================================================

ObjetoEstadoHab1::ObjetoEstadoHab1() {
    this->id = "";
    this->clics = 0;
    this->recolectado = false;
    this->ultimoMensaje = "";
}

ObjetoEstadoHab1::ObjetoEstadoHab1(const std::string& idObjeto, const std::string& mensajeInicial) {
    this->id = idObjeto;
    this->clics = 0;
    this->recolectado = false;
    this->ultimoMensaje = mensajeInicial;
}

bool ObjetoEstadoHab1::operator==(const ObjetoEstadoHab1& otro) const {
    return this->id == otro.id;
}

AccionHab1::AccionHab1() {
    this->objetoId = "";
    this->detalle = "";
}

AccionHab1::AccionHab1(const std::string& idObjeto, const std::string& descripcionAccion) {
    this->objetoId = idObjeto;
    this->detalle = descripcionAccion;
}

// ============================================================================
// Implementacion de EstadoHabitacion1 (Hash Table + DynStack de DeSiGNAR)
// ============================================================================

Designar::nat_t EstadoHabitacion1::hashObjetoEstado(const ObjetoEstadoHab1& obj) {
    // Algoritmo hash FNV-1a sobre la cadena `id` para distribuir claves en la Tabla Hash
    Designar::nat_t h = 2166136261u;
    for (std::size_t i = 0; i < obj.id.size(); ++i) {
        h ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(obj.id[i]));
        h *= 16777619u;
    }
    return h;
}

// Nota: SeparateChainingHashTable de DeSiGNAR exige el tamaño de cubetas, el funtor
// y la funcion hash en su constructor; el resto de atributos se asigna explicitamente
// en el cuerpo del constructor.
EstadoHabitacion1::EstadoHabitacion1()
    : estadosObjetos(11, CmpObjetoEstadoHab1(), &EstadoHabitacion1::hashObjetoEstado) {
    this->culpableActivoId = "damian";
    this->faseCofre = FaseCofreHab1::OCULTO;
    this->pista1Recolectada = false;
    this->picaporteRecolectado = false;
    this->jarronRecolectado = false;
    this->dagaObtenida = false;
    this->pistasRecolectadasAVL.clear();
    this->historialAcciones.clear();

    reiniciar();
}

ObjetoEstadoHab1* EstadoHabitacion1::buscarObjeto(const std::string& id) {
    ObjetoEstadoHab1 clave(id, "");
    return this->estadosObjetos.search(clave);
}

const ObjetoEstadoHab1* EstadoHabitacion1::buscarObjeto(const std::string& id) const {
    ObjetoEstadoHab1 clave(id, "");
    Designar::SeparateChainingHashTable<ObjetoEstadoHab1, CmpObjetoEstadoHab1>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<ObjetoEstadoHab1, CmpObjetoEstadoHab1>&>(
            this->estadosObjetos);
    return tablaMutable.search(clave);
}

void EstadoHabitacion1::reiniciar() {
    this->estadosObjetos.clear();
    this->pistasRecolectadasAVL.clear();
    this->historialAcciones.clear();
    this->faseCofre = FaseCofreHab1::OCULTO;
    this->pista1Recolectada = false;
    this->picaporteRecolectado = false;
    this->jarronRecolectado = false;
    this->dagaObtenida = false;

    // Registramos en la Tabla Hash de DeSiGNAR todos los objetos posibles de habitacion1
    this->estadosObjetos.insert(ObjetoEstadoHab1(
        "pista1",
        "Una copa tirada con liquido morado y un anillo brillante junto al podio."
    ));
    this->estadosObjetos.insert(ObjetoEstadoHab1(
        "picaporte",
        "Un picaporte metalico oculto en las sombras de habitacion1."
    ));
    this->estadosObjetos.insert(ObjetoEstadoHab1(
        "jarron",
        "Un jarron oculto encontrado en habitacion1."
    ));
    this->estadosObjetos.insert(ObjetoEstadoHab1(
        "cofre",
        "Un cofre antiguo semiescondido en las sombras de la mazmorra."
    ));
    this->estadosObjetos.insert(ObjetoEstadoHab1(
        "daga",
        "Daga oculta tras el sello de la pared."
    ));

    this->historialAcciones.push(AccionHab1("habitacion1", "Inicio de investigacion en la Sala del Podio."));
}

void EstadoHabitacion1::configurarParaCulpable(const std::string& culpableId) {
    std::string normalizado = culpableId.empty() ? "damian" : culpableId;
    if (this->culpableActivoId != normalizado) {
        this->culpableActivoId = normalizado;
        reiniciar();
    }
}

std::string EstadoHabitacion1::getCulpableActivoId() const {
    return this->culpableActivoId;
}

bool EstadoHabitacion1::registrarInspeccionPista1() {
    ObjetoEstadoHab1* obj = buscarObjeto("pista1");
    if (obj != nullptr) {
        obj->clics = obj->clics + 1;
        obj->ultimoMensaje = "Eleanor bebio de esta copa antes de caer. Dejaron un anillo junto a ella.";
    }

    if (this->pista1Recolectada) {
        this->historialAcciones.push(AccionHab1("pista1", "Reinspeccion de la copa y el anillo brillante."));
        return false;
    }

    this->pista1Recolectada = true;
    if (obj != nullptr) {
        obj->recolectado = true;
    }
    if (this->pistasRecolectadasAVL.search(std::string("pista1")) == nullptr) {
        this->pistasRecolectadasAVL.insert(std::string("pista1"));
    }

    this->historialAcciones.push(AccionHab1("pista1", "Pista recolectada: Copa y anillo brillante."));
    return true;
}

bool EstadoHabitacion1::registrarInspeccionPicaporte() {
    ObjetoEstadoHab1* obj = buscarObjeto("picaporte");
    if (obj != nullptr) {
        obj->clics = obj->clics + 1;
        obj->ultimoMensaje = "Picaporte oculto hallado en habitacion1.";
    }

    if (this->picaporteRecolectado) {
        this->historialAcciones.push(AccionHab1("picaporte", "Reinspeccion del picaporte oculto."));
        return false;
    }

    this->picaporteRecolectado = true;
    if (obj != nullptr) {
        obj->recolectado = true;
    }
    if (this->pistasRecolectadasAVL.search(std::string("picaporte")) == nullptr) {
        this->pistasRecolectadasAVL.insert(std::string("picaporte"));
    }

    this->historialAcciones.push(AccionHab1("picaporte", "Pista recolectada: picaporte (caso Kael)."));
    return true;
}

bool EstadoHabitacion1::registrarInspeccionJarron() {
    ObjetoEstadoHab1* obj = buscarObjeto("jarron");
    if (obj != nullptr) {
        obj->clics = obj->clics + 1;
        obj->ultimoMensaje = "Jarron oculto hallado en habitacion1.";
    }

    if (this->jarronRecolectado) {
        this->historialAcciones.push(AccionHab1("jarron", "Reinspeccion del jarron oculto."));
        return false;
    }

    this->jarronRecolectado = true;
    if (obj != nullptr) {
        obj->recolectado = true;
    }
    if (this->pistasRecolectadasAVL.search(std::string("jarron")) == nullptr) {
        this->pistasRecolectadasAVL.insert(std::string("jarron"));
    }

    this->historialAcciones.push(AccionHab1("jarron", "Pista recolectada: jarron (caso Alice)."));
    return true;
}

FaseCofreHab1 EstadoHabitacion1::registrarClicCofre() {
    ObjetoEstadoHab1* obj = buscarObjeto("cofre");
    if (obj != nullptr) {
        obj->clics = obj->clics + 1;
    }

    // Si ya se obtuvo la daga, mantenemos la fase completada
    if (this->faseCofre == FaseCofreHab1::COMPLETADO_DAGA) {
        this->historialAcciones.push(AccionHab1("cofre", "El sello ya fue roto y la daga fue recuperada."));
        return this->faseCofre;
    }

    // Primer clic: mostrar imagen grande del cofre con "Pista encontrada"
    if (this->faseCofre == FaseCofreHab1::OCULTO) {
        this->faseCofre = FaseCofreHab1::INSPECCIONADO_GRANDE;
        if (obj != nullptr) {
            obj->ultimoMensaje = "Pista encontrada: cofre escondido en la mazmorra.";
        }
        this->historialAcciones.push(AccionHab1("cofre", "Primer clic en el cofre: inspeccion en grande."));
        return this->faseCofre;
    }

    // Segundo clic (o clic posterior tras cerrar el modal): abrir el minijuego 3 en raya
    this->faseCofre = FaseCofreHab1::MINIJUEGO_ACTIVO;
    if (obj != nullptr) {
        obj->ultimoMensaje = "Sello activado: combina 3 o mas fichas iguales para romperlo.";
    }
    this->historialAcciones.push(AccionHab1("cofre", "Segundo clic en el cofre: apertura del minijuego 3 en raya."));
    return this->faseCofre;
}

void EstadoHabitacion1::cancelarMinijuegoSiNoCompletado() {
    if (this->faseCofre == FaseCofreHab1::MINIJUEGO_ACTIVO && !this->dagaObtenida) {
        // Volvemos a INSPECCIONADO_GRANDE para que el siguiente clic reabra el minijuego
        this->faseCofre = FaseCofreHab1::INSPECCIONADO_GRANDE;
        this->historialAcciones.push(AccionHab1("cofre", "Minijuego cerrado antes de romper el sello."));
    }
}

bool EstadoHabitacion1::activarMinijuegoDesdeModal() {
    if (this->dagaObtenida || this->faseCofre == FaseCofreHab1::COMPLETADO_DAGA) {
        return false;
    }

    this->faseCofre = FaseCofreHab1::MINIJUEGO_ACTIVO;
    ObjetoEstadoHab1* obj = buscarObjeto("cofre");
    if (obj != nullptr) {
        obj->clics = obj->clics + 1;
        obj->ultimoMensaje = "Sello activado desde la vista en grande del cofre.";
    }
    this->historialAcciones.push(AccionHab1("cofre", "Clic directo sobre cofre en grande: inicio de minijuego."));
    return true;
}

void EstadoHabitacion1::reiniciarFaseCofrePorFallo() {
    if (this->dagaObtenida) {
        return;
    }

    this->faseCofre = FaseCofreHab1::OCULTO;
    ObjetoEstadoHab1* obj = buscarObjeto("cofre");
    if (obj != nullptr) {
        obj->ultimoMensaje = "El sello se cerro sin mover fichas. Toca el cofre para reintentar.";
    }
    this->historialAcciones.push(AccionHab1("cofre", "Minijuego fallido sin movimientos validos; fase reiniciada."));
}

bool EstadoHabitacion1::marcarMinijuegoCompletado() {
    if (this->dagaObtenida) {
        return false;
    }

    this->dagaObtenida = true;
    this->faseCofre = FaseCofreHab1::COMPLETADO_DAGA;

    ObjetoEstadoHab1* objCofre = buscarObjeto("cofre");
    if (objCofre != nullptr) {
        objCofre->recolectado = true;
        objCofre->ultimoMensaje = "Sello roto: encontraste una daga ensangrentada.";
    }

    ObjetoEstadoHab1* objDaga = buscarObjeto("daga");
    if (objDaga != nullptr) {
        objDaga->clics = objDaga->clics + 1;
        objDaga->recolectado = true;
        objDaga->ultimoMensaje = "Pista encontrada: Daga.";
    }

    if (this->pistasRecolectadasAVL.search(std::string("daga")) == nullptr) {
        this->pistasRecolectadasAVL.insert(std::string("daga"));
    }
    this->historialAcciones.push(AccionHab1("daga", "Minijuego completado: Daga guardada en el Arbol AVL."));
    return true;
}

bool EstadoHabitacion1::estaPista1Recolectada() const {
    return this->pista1Recolectada;
}

bool EstadoHabitacion1::estaPicaporteRecolectado() const {
    return this->picaporteRecolectado;
}

bool EstadoHabitacion1::estaJarronRecolectado() const {
    return this->jarronRecolectado;
}

bool EstadoHabitacion1::estaPistaPrincipalCulpableRecolectada() const {
    if (this->culpableActivoId == "kael") {
        return this->picaporteRecolectado;
    }
    if (this->culpableActivoId == "alice") {
        return this->jarronRecolectado;
    }
    return this->pista1Recolectada;
}

bool EstadoHabitacion1::estaDagaObtenida() const {
    return this->dagaObtenida;
}

FaseCofreHab1 EstadoHabitacion1::getFaseCofre() const {
    return this->faseCofre;
}

int EstadoHabitacion1::getClicsObjeto(const std::string& id) const {
    const ObjetoEstadoHab1* obj = buscarObjeto(id);
    if (obj == nullptr) {
        return 0;
    }
    return obj->clics;
}

std::string EstadoHabitacion1::getUltimoMensajeObjeto(const std::string& id) const {
    const ObjetoEstadoHab1* obj = buscarObjeto(id);
    if (obj == nullptr) {
        return "";
    }
    return obj->ultimoMensaje;
}

Designar::DynArray<AccionHab1> EstadoHabitacion1::obtenerHistorialReciente(int maxElementos) const {
    Designar::DynArray<AccionHab1> resultado;
    if (maxElementos <= 0 || this->historialAcciones.is_empty()) {
        return resultado;
    }

    // Copiamos la pila LIFO de DeSiGNAR para leer los elementos sin mutar la original
    Designar::DynStack<AccionHab1> copia = this->historialAcciones;
    int tomados = 0;
    while (!copia.is_empty() && tomados < maxElementos) {
        resultado.append(copia.pop());
        tomados = tomados + 1;
    }
    return resultado;
}
