#include "structures/RestauradorRetrato.hpp"
#include <cmath>

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas en cuerpo
// ============================================================================

ControlRestauracion::ControlRestauracion() {
    this->id = "";
    this->etiqueta = "";
    this->valorInicial = 0.0f;
    this->valorActual = 0.0f;
    this->valorObjetivo = 50.0f;
    this->tolerancia = 9.0f;
    this->enRangoObjetivo = false;
    this->errorNormalizado = 1.0f;
    this->desfaseNormalizado = 0.0f;
}

ControlRestauracion::ControlRestauracion(const std::string& p_id,
                                         const std::string& p_etiqueta,
                                         float p_inicial,
                                         float p_objetivo,
                                         float p_tolerancia) {
    this->id = p_id;
    this->etiqueta = p_etiqueta;
    this->valorInicial = p_inicial;
    this->valorActual = p_inicial;
    this->valorObjetivo = p_objetivo;
    this->tolerancia = p_tolerancia;
    this->enRangoObjetivo = false;
    this->errorNormalizado = 1.0f;
    this->desfaseNormalizado = 0.0f;
}

IndiceControlRetrato::IndiceControlRetrato() {
    this->id = "";
    this->indice = 0;
}

IndiceControlRetrato::IndiceControlRetrato(const std::string& p_id, Designar::nat_t p_indice) {
    this->id = p_id;
    this->indice = p_indice;
}

bool IndiceControlRetrato::operator==(const IndiceControlRetrato& otro) const {
    return this->id == otro.id;
}

RegistroEncajeRetrato::RegistroEncajeRetrato() {
    this->id = "";
    this->valorAlEncajar = 0.0f;
}

RegistroEncajeRetrato::RegistroEncajeRetrato(const std::string& p_id, float p_valor) {
    this->id = p_id;
    this->valorAlEncajar = p_valor;
}

EventoRestauracion::EventoRestauracion() {
    this->idControl = "";
    this->valor = 0.0f;
    this->encajo = false;
}

EventoRestauracion::EventoRestauracion(const std::string& p_id, float p_valor, bool p_encajo) {
    this->idControl = p_id;
    this->valor = p_valor;
    this->encajo = p_encajo;
}

ResultadoAjusteRetrato::ResultadoAjusteRetrato() {
    this->valido = false;
    this->recienEncajado = false;
    this->recienDesencajado = false;
    this->estaEnRango = false;
    this->restauracionCompleta = false;
    this->controlesEncajados = 0;
    this->totalControles = 0;
}

// ============================================================================
// Implementacion de RestauradorRetrato (DynArray + HashTable + AVL + DynStack)
// ============================================================================

Designar::nat_t RestauradorRetrato::hashIndiceControl(const IndiceControlRetrato& entrada) {
    Designar::nat_t h = 2166136261u;
    for (std::size_t i = 0; i < entrada.id.size(); ++i) {
        h ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(entrada.id[i]));
        h *= 16777619u;
    }
    return h;
}

RestauradorRetrato::RestauradorRetrato()
    : indicePorId(11, CmpIndiceControlRetrato(), &RestauradorRetrato::hashIndiceControl) {
    this->controles.clear();
    this->controlesEncajadosAVL.clear();
    this->historialAjustes.clear();
    this->restaurado = false;

    reiniciar();
}

void RestauradorRetrato::recalcularControl(ControlRestauracion& ctrl) {
    // Limitamos el valor al rango valido [0.0, 100.0]
    if (ctrl.valorActual < 0.0f) {
        ctrl.valorActual = 0.0f;
    }
    if (ctrl.valorActual > 100.0f) {
        ctrl.valorActual = 100.0f;
    }

    float delta = ctrl.valorActual - ctrl.valorObjetivo;
    float absDelta = std::fabs(delta);

    if (absDelta <= ctrl.tolerancia) {
        ctrl.enRangoObjetivo = true;
        ctrl.errorNormalizado = 0.0f;
        ctrl.desfaseNormalizado = 0.0f;
        return;
    }

    ctrl.enRangoObjetivo = false;
    float distanciaFuera = absDelta - ctrl.tolerancia;
    float margenIzq = ctrl.valorObjetivo - ctrl.tolerancia;
    float margenDer = 100.0f - (ctrl.valorObjetivo + ctrl.tolerancia);
    float maxDistancia = (margenIzq > margenDer) ? margenIzq : margenDer;
    if (maxDistancia < 1.0f) {
        maxDistancia = 1.0f;
    }

    float error = distanciaFuera / maxDistancia;
    if (error < 0.08f) {
        error = 0.08f;
    }
    if (error > 1.0f) {
        error = 1.0f;
    }

    ctrl.errorNormalizado = error;
    ctrl.desfaseNormalizado = (delta >= 0.0f) ? error : -error;
}

void RestauradorRetrato::sincronizarEncajeEnAVL(const ControlRestauracion& ctrl) {
    RegistroEncajeRetrato clave(ctrl.id, ctrl.valorActual);
    RegistroEncajeRetrato* existente = this->controlesEncajadosAVL.search(clave);

    if (ctrl.enRangoObjetivo) {
        if (existente != nullptr) {
            existente->valorAlEncajar = ctrl.valorActual;
        } else {
            this->controlesEncajadosAVL.insert(clave);
        }
    } else {
        if (existente != nullptr) {
            this->controlesEncajadosAVL.remove(clave);
        }
    }
}

void RestauradorRetrato::reiniciar() {
    this->controles.clear();
    this->indicePorId.clear();
    this->controlesEncajadosAVL.clear();
    this->historialAjustes.clear();
    this->restaurado = false;

    // Tres controles independientes con rangos objetivos claramente distintos
    // y margen comodo (+-9%) para que no se adivine igualandolos ni sea frustrante:
    //   1) Enfoque / nitidez: objetivo 76% (rango valido 67%..85%), inicia en 12%
    //   2) Color / contraste: objetivo 32% (rango valido 23%..41%), inicia en 88%
    //   3) Sintonia / ruido : objetivo 58% (rango valido 49%..67%), inicia en 16%
    this->controles.append(ControlRestauracion(
        "enfoque",
        "Enfoque / Nitidez",
        12.0f,
        76.0f,
        9.0f
    ));
    this->controles.append(ControlRestauracion(
        "color",
        "Color / Contraste",
        88.0f,
        32.0f,
        9.0f
    ));
    this->controles.append(ControlRestauracion(
        "sintonia",
        "Sintonia / Ruido",
        16.0f,
        58.0f,
        9.0f
    ));

    for (Designar::nat_t i = 0; i < this->controles.size(); ++i) {
        recalcularControl(this->controles[i]);
        this->indicePorId.insert(IndiceControlRetrato(this->controles[i].id, i));
        sincronizarEncajeEnAVL(this->controles[i]);
    }
}

ResultadoAjusteRetrato RestauradorRetrato::actualizarControlPorIndice(int indice, float nuevoValor) {
    ResultadoAjusteRetrato res;
    res.totalControles = static_cast<int>(this->controles.size());

    if (indice < 0 || static_cast<Designar::nat_t>(indice) >= this->controles.size()) {
        return res;
    }

    ControlRestauracion& ctrl = this->controles[static_cast<Designar::nat_t>(indice)];
    bool estabaAntes = ctrl.enRangoObjetivo;

    if (!this->restaurado) {
        ctrl.valorActual = nuevoValor;
        recalcularControl(ctrl);
        sincronizarEncajeEnAVL(ctrl);

        if (ctrl.enRangoObjetivo && !estabaAntes) {
            res.recienEncajado = true;
        } else if (!ctrl.enRangoObjetivo && estabaAntes) {
            res.recienDesencajado = true;
        }

        this->historialAjustes.push(EventoRestauracion(ctrl.id, ctrl.valorActual, ctrl.enRangoObjetivo));

        if (static_cast<int>(this->controlesEncajadosAVL.size()) == res.totalControles &&
            res.totalControles > 0) {
            this->restaurado = true;
            // Al completar la restauracion, dejamos todos los errores exactamente en 0
            for (Designar::nat_t i = 0; i < this->controles.size(); ++i) {
                this->controles[i].errorNormalizado = 0.0f;
                this->controles[i].desfaseNormalizado = 0.0f;
                this->controles[i].enRangoObjetivo = true;
            }
        }
    }

    res.valido = true;
    res.estaEnRango = ctrl.enRangoObjetivo;
    res.restauracionCompleta = this->restaurado;
    res.controlesEncajados = static_cast<int>(this->controlesEncajadosAVL.size());
    return res;
}

ResultadoAjusteRetrato RestauradorRetrato::actualizarControlPorId(const std::string& id, float nuevoValor) {
    IndiceControlRetrato clave(id, 0);
    IndiceControlRetrato* encontrado = this->indicePorId.search(clave);
    if (encontrado == nullptr) {
        return ResultadoAjusteRetrato();
    }
    return actualizarControlPorIndice(static_cast<int>(encontrado->indice), nuevoValor);
}

int RestauradorRetrato::getTotalControles() const {
    return static_cast<int>(this->controles.size());
}

int RestauradorRetrato::contarControlesEncajados() const {
    return static_cast<int>(this->controlesEncajadosAVL.size());
}

bool RestauradorRetrato::estaRestaurado() const {
    return this->restaurado;
}

const ControlRestauracion* RestauradorRetrato::obtenerControl(int indice) const {
    if (indice < 0 || static_cast<Designar::nat_t>(indice) >= this->controles.size()) {
        return nullptr;
    }
    return &this->controles[static_cast<Designar::nat_t>(indice)];
}

const ControlRestauracion* RestauradorRetrato::buscarControlPorId(const std::string& id) const {
    IndiceControlRetrato clave(id, 0);
    Designar::SeparateChainingHashTable<IndiceControlRetrato, CmpIndiceControlRetrato>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<IndiceControlRetrato, CmpIndiceControlRetrato>&>(
            this->indicePorId);
    IndiceControlRetrato* encontrado = tablaMutable.search(clave);
    if (encontrado == nullptr) {
        return nullptr;
    }
    return obtenerControl(static_cast<int>(encontrado->indice));
}

float RestauradorRetrato::getErrorNormalizado(const std::string& id) const {
    const ControlRestauracion* ctrl = buscarControlPorId(id);
    if (ctrl == nullptr) {
        return 0.0f;
    }
    return ctrl->errorNormalizado;
}

float RestauradorRetrato::getDesfaseNormalizado(const std::string& id) const {
    const ControlRestauracion* ctrl = buscarControlPorId(id);
    if (ctrl == nullptr) {
        return 0.0f;
    }
    return ctrl->desfaseNormalizado;
}

bool RestauradorRetrato::estaControlEnRango(const std::string& id) const {
    const ControlRestauracion* ctrl = buscarControlPorId(id);
    if (ctrl == nullptr) {
        return false;
    }
    return ctrl->enRangoObjetivo;
}

int RestauradorRetrato::getCantidadAjustesHistorial() const {
    return static_cast<int>(this->historialAjustes.size());
}
