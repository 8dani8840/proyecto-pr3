#include "structures/EstadoHabitacion3.hpp"

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas
// ============================================================================

ObjetoEstadoHab3::ObjetoEstadoHab3() {
    this->id = "";
    this->activo = false;
    this->completado = false;
    this->detalle = "";
}

ObjetoEstadoHab3::ObjetoEstadoHab3(const std::string& idObjeto, const std::string& textoDetalle) {
    this->id = idObjeto;
    this->activo = false;
    this->completado = false;
    this->detalle = textoDetalle;
}

bool ObjetoEstadoHab3::operator==(const ObjetoEstadoHab3& otro) const {
    return this->id == otro.id;
}

PistaLinternaHab3::PistaLinternaHab3() {
    this->id = "";
    this->culpableId = "";
    this->nombrePista = "";
    this->rutaAsset = "";
    this->zonaClave = "";
    this->descripcion = "";
    this->esPistaCulpable = false;
    this->tipoMinijuego = TipoMinijuegoHab3::NINGUNO;
    this->encontrada = false;
}

PistaLinternaHab3::PistaLinternaHab3(const std::string& p_id,
                                     const std::string& p_culpable,
                                     const std::string& p_nombre,
                                     const std::string& p_rutaAsset,
                                     const std::string& p_zonaClave,
                                     const std::string& p_descripcion,
                                     bool p_esPistaCulpable,
                                     TipoMinijuegoHab3 p_tipoMinijuego) {
    this->id = p_id;
    this->culpableId = p_culpable;
    this->nombrePista = p_nombre;
    this->rutaAsset = p_rutaAsset;
    this->zonaClave = p_zonaClave;
    this->descripcion = p_descripcion;
    this->esPistaCulpable = p_esPistaCulpable;
    this->tipoMinijuego = p_tipoMinijuego;
    this->encontrada = false;
}

EstrellaOportunidad::EstrellaOportunidad() {
    this->numero = 0;
    this->etiqueta = "";
}

EstrellaOportunidad::EstrellaOportunidad(int num, const std::string& texto) {
    this->numero = num;
    this->etiqueta = texto;
}

AccionHab3::AccionHab3() {
    this->evento = "";
    this->detalle = "";
}

AccionHab3::AccionHab3(const std::string& ev, const std::string& desc) {
    this->evento = ev;
    this->detalle = desc;
}

// ============================================================================
// Implementacion de EstadoHabitacion3 (Hash + DLList + AVLTree + DynStack + DynArray)
// ============================================================================

Designar::nat_t EstadoHabitacion3::hashObjetoEstado(const ObjetoEstadoHab3& obj) {
    // Algoritmo FNV-1a para indexar claves de habitacion3 en O(1)
    Designar::nat_t h = 2166136261u;
    for (std::size_t i = 0; i < obj.id.size(); ++i) {
        h ^= static_cast<Designar::nat_t>(static_cast<unsigned char>(obj.id[i]));
        h *= 16777619u;
    }
    return h;
}

EstadoHabitacion3::EstadoHabitacion3()
    : estadosObjetos(11, CmpObjetoEstadoHab3(), &EstadoHabitacion3::hashObjetoEstado) {
    this->culpableActivoId = "";
    this->avisoRecogido = false;
    this->linternaActivada = false;
    this->mounstruoAparecio = false;
    this->pistaCulpableObtenida = false;
    this->cintaRecogida = false;
    this->pistasReveladasPorLinterna.clear();
    this->pistasEncontradasAVL.clear();
    this->pilaEstrellas.clear();
    this->historialAcciones.clear();
    reiniciar();
}

ObjetoEstadoHab3* EstadoHabitacion3::buscarObjeto(const std::string& id) {
    ObjetoEstadoHab3 clave(id, "");
    return this->estadosObjetos.search(clave);
}

void EstadoHabitacion3::agregarPistaReveladaSiNoExiste(const PistaLinternaHab3& pista) {
    // Verificamos en la Designar::DLList si el id ya fue incorporado
    bool yaExiste = false;
    this->pistasReveladasPorLinterna.for_each([&](const PistaLinternaHab3& actual) {
        if (actual.id == pista.id) {
            yaExiste = true;
        }
    });
    if (!yaExiste) {
        // Incorporamos la pista revelada al final de la DLList de DeSiGNAR
        this->pistasReveladasPorLinterna.append(pista);
    }
}

void EstadoHabitacion3::reiniciar() {
    this->estadosObjetos.clear();
    this->pistasReveladasPorLinterna.clear();
    this->pistasEncontradasAVL.clear();
    this->pilaEstrellas.clear();
    this->historialAcciones.clear();

    this->culpableActivoId = "";
    this->avisoRecogido = false;
    this->linternaActivada = false;
    this->mounstruoAparecio = false;
    this->pistaCulpableObtenida = false;
    this->cintaRecogida = false;

    // Registramos los hitos clave en la SeparateChainingHashTable de DeSiGNAR
    this->estadosObjetos.insert(ObjetoEstadoHab3("aviso", "Aviso oculto en los pasillos."));
    this->estadosObjetos.insert(ObjetoEstadoHab3("linterna_led", "Linterna LED desactivada."));
    this->estadosObjetos.insert(ObjetoEstadoHab3("mounstruo", "Aun no ha aparecido detras del jugador."));
    this->estadosObjetos.insert(ObjetoEstadoHab3("pista_culpable", "Pista oculta hasta usar la linterna."));
    this->estadosObjetos.insert(ObjetoEstadoHab3("cinta", "Cinta de cabello oculta hasta activar detective_con_linterna."));

    // Cargamos exactamente 2 estrellas de poder "oportunidad" en la DynStack de DeSiGNAR
    this->pilaEstrellas.push(EstrellaOportunidad(1, "Oportunidad #1"));
    this->pilaEstrellas.push(EstrellaOportunidad(2, "Oportunidad #2"));

    this->historialAcciones.push(AccionHab3("inicio", "Habitacion 3 iniciada con 2 estrellas de oportunidad."));
}

bool EstadoHabitacion3::marcarAvisoRecogido() {
    if (this->avisoRecogido) {
        return false;
    }
    this->avisoRecogido = true;
    if (ObjetoEstadoHab3* obj = buscarObjeto("aviso")) {
        obj->activo = true;
        obj->completado = true;
        obj->detalle = "Aviso guardado en Inventario.";
    }
    this->historialAcciones.push(AccionHab3("aviso", "Aviso recogido y guardado en Inventario."));
    return true;
}

bool EstadoHabitacion3::activarLinternaLED() {
    if (this->linternaActivada) {
        return false;
    }
    this->linternaActivada = true;
    if (ObjetoEstadoHab3* obj = buscarObjeto("linterna_led")) {
        obj->activo = true;
        obj->completado = true;
        obj->detalle = "Modo detective_con_linterna (luz LED rosa/morado claro) activo.";
    }
    this->historialAcciones.push(AccionHab3("linterna", "Linterna LED activada; pista oculta revelada."));
    return true;
}

bool EstadoHabitacion3::activarLinternaYRevelarPistas(const std::string& culpableId) {
    bool recienActivada = activarLinternaLED();
    this->culpableActivoId = culpableId;

    // Limpiamos y reconstruimos la Designar::DLList de pistas reveladas por la linterna
    // para garantizar que UNICAMENTE existan las pistas del culpable activo (cero cruces):
    //   - Kael   -> `cinta` + `llave` (minijuego memory -> inventario) + `huellas` (pista directa -> AVL)
    //   - Alice  -> `cinta` + `guante` + `instantanea` (minijuego puzzle de piezas)
    //   - Damian -> `reloj` + `perfume` + `huellas` (minijuego memory lupas -> AVL)
    this->pistasReveladasPorLinterna.clear();

    if (culpableId == "kael") {
        PistaLinternaHab3 pistaCinta(
            "cinta",
            "kael_alice",
            "cinta de cabello",
            "res://assets/cinta.png",
            "pista_cinta",
            "Cinta de cabello hallada en los pasillos con la linterna LED.",
            true,
            TipoMinijuegoHab3::NINGUNO
        );
        pistaCinta.encontrada = this->cintaRecogida || fuePistaEncontradaEnAVL("cinta");
        agregarPistaReveladaSiNoExiste(pistaCinta);

        PistaLinternaHab3 pistaLlave(
            "llave",
            "kael",
            "llave",
            "res://assets/llave.png",
            "pista_kael_llave",
            "Llave recuperada tras vencer el minijuego de memoria en los pasillos.",
            true,
            TipoMinijuegoHab3::MEMORY
        );
        pistaLlave.encontrada = fuePistaEncontradaEnAVL("llave");
        agregarPistaReveladaSiNoExiste(pistaLlave);

        // Pista oculta `huellas`: en Kael se recolecta directo al pasar por encima tras `detective_con_linterna`
        PistaLinternaHab3 pistaHuellas(
            "huellas",
            "kael",
            "huellas",
            "res://assets/huellas.png",
            "pista_huellas",
            "Huellas ocultas reveladas en los pasillos al usar la linterna.",
            true,
            TipoMinijuegoHab3::NINGUNO
        );
        pistaHuellas.encontrada = fuePistaEncontradaEnAVL("huellas");
        agregarPistaReveladaSiNoExiste(pistaHuellas);
    } else if (culpableId == "alice") {
        PistaLinternaHab3 pistaCinta(
            "cinta",
            "kael_alice",
            "cinta de cabello",
            "res://assets/cinta.png",
            "pista_cinta",
            "Cinta de cabello hallada en los pasillos con la linterna LED.",
            true,
            TipoMinijuegoHab3::NINGUNO
        );
        pistaCinta.encontrada = this->cintaRecogida || fuePistaEncontradaEnAVL("cinta");
        agregarPistaReveladaSiNoExiste(pistaCinta);

        // Guante aparece oculto UNICAMENTE cuando Alice es la culpable tras activar detective_con_linterna
        PistaLinternaHab3 pistaGuante(
            "guante",
            "alice",
            "Guante",
            "res://assets/Guante.png",
            "pista_alice_guante",
            "Guante hallado oculto en los pasillos al iluminar con la linterna LED.",
            true,
            TipoMinijuegoHab3::NINGUNO
        );
        pistaGuante.encontrada = fuePistaEncontradaEnAVL("guante");
        agregarPistaReveladaSiNoExiste(pistaGuante);

        PistaLinternaHab3 pistaInstantanea(
            "instantanea",
            "alice",
            "instantanea",
            "res://assets/instantanea.png",
            "pista_alice_instantanea",
            "pista encontrada foto Damian y Alice de pequenios",
            true,
            TipoMinijuegoHab3::PUZZLE_FOTO
        );
        pistaInstantanea.encontrada = fuePistaEncontradaEnAVL("instantanea");
        agregarPistaReveladaSiNoExiste(pistaInstantanea);
    } else if (culpableId == "damian") {
        // Damian: `reloj` + `perfume` + `huellas` (SIN `cinta`, exclusivo de Damian)
        PistaLinternaHab3 pistaReloj(
            "reloj",
            "damian",
            "reloj",
            "res://assets/reloj.png",
            "pista_damian_reloj",
            "Reloj detenido hallado en los pasillos con la linterna LED.",
            true,
            TipoMinijuegoHab3::NINGUNO
        );
        pistaReloj.encontrada = fuePistaEncontradaEnAVL("reloj");
        agregarPistaReveladaSiNoExiste(pistaReloj);

        PistaLinternaHab3 pistaPerfume(
            "perfume",
            "damian",
            "perfume",
            "res://assets/perfume.png",
            "pista_damian_perfume",
            "Frasco de perfume hallado en los pasillos oscuros con la linterna LED.",
            true,
            TipoMinijuegoHab3::NINGUNO
        );
        pistaPerfume.encontrada = fuePistaEncontradaEnAVL("perfume");
        agregarPistaReveladaSiNoExiste(pistaPerfume);

        // Pista oculta `huellas`: en Damian se revela tras `detective_con_linterna` y
        // lanza directamente el minijuego de memory (par de lupas -> imagen grande + AVL)
        PistaLinternaHab3 pistaHuellas(
            "huellas",
            "damian",
            "huellas",
            "res://assets/huellas.png",
            "pista_huellas",
            "Huellas ocultas reveladas en el suelo de los pasillos tras vencer el minijuego de memoria.",
            true,
            TipoMinijuegoHab3::MEMORY
        );
        pistaHuellas.encontrada = fuePistaEncontradaEnAVL("huellas");
        agregarPistaReveladaSiNoExiste(pistaHuellas);
    }

    this->historialAcciones.push(AccionHab3(
        "linterna_pistas",
        "Pistas incorporadas en DLList tras activar detective_con_linterna (culpable: " + culpableId + ")."
    ));

    return recienActivada;
}

bool EstadoHabitacion3::marcarMounstruoAparecido() {
    if (this->mounstruoAparecio) {
        return false;
    }
    this->mounstruoAparecio = true;
    if (ObjetoEstadoHab3* obj = buscarObjeto("mounstruo")) {
        obj->activo = true;
        obj->detalle = "Persecucion activa en los pasillos.";
    }
    this->historialAcciones.push(AccionHab3("mounstruo", "mounstruo aparecio detras del jugador."));
    return true;
}

bool EstadoHabitacion3::marcarPistaCulpableObtenida(const std::string& nombrePista) {
    if (this->pistaCulpableObtenida) {
        return false;
    }
    this->pistaCulpableObtenida = true;
    if (ObjetoEstadoHab3* obj = buscarObjeto("pista_culpable")) {
        obj->activo = true;
        obj->completado = true;
        obj->detalle = "Pista obtenida: " + nombrePista;
    }
    this->historialAcciones.push(AccionHab3("pista", "Pista de habitacion3 guardada en AVLTree: " + nombrePista));
    return true;
}

bool EstadoHabitacion3::marcarCintaRecogida() {
    if (this->cintaRecogida) {
        return false;
    }
    this->cintaRecogida = true;
    if (ObjetoEstadoHab3* obj = buscarObjeto("cinta")) {
        obj->activo = true;
        obj->completado = true;
        obj->detalle = "Cinta de cabello encontrada. guardada en pistas...";
    }
    this->historialAcciones.push(AccionHab3("cinta", "Pista cinta de cabello guardada en AVLTree."));
    return true;
}

bool EstadoHabitacion3::registrarPistaEncontrada(const std::string& idPista) {
    if (idPista.empty()) {
        return false;
    }

    // Buscamos la pista en la Designar::DLList de pistas reveladas por la linterna
    bool localizada = false;
    PistaLinternaHab3 registroEncontrado;
    for (Designar::DLList<PistaLinternaHab3>::Iterator it(this->pistasReveladasPorLinterna);
         it.has_current(); it.next()) {
        PistaLinternaHab3& item = it.get_current();
        if (item.id == idPista) {
            if (item.encontrada) {
                return false;
            }
            item.encontrada = true;
            registroEncontrado = item;
            localizada = true;
            break;
        }
    }

    if (!localizada) {
        return false;
    }

    // Insertamos en Designar::AVLTree en O(log n) evitando duplicados
    if (!fuePistaEncontradaEnAVL(registroEncontrado.id)) {
        this->pistasEncontradasAVL.insert(registroEncontrado);
    }

    // Sincronizamos los hitos de la Tabla Hash de DeSiGNAR
    if (registroEncontrado.id == "cinta") {
        marcarCintaRecogida();
    }
    if (estaHabitacion3Completa()) {
        marcarPistaCulpableObtenida(registroEncontrado.nombrePista);
    } else {
        this->historialAcciones.push(AccionHab3(
            "pista",
            "Pista de habitacion3 guardada en AVLTree: " + registroEncontrado.nombrePista
        ));
    }

    return true;
}

Designar::DynArray<PistaLinternaHab3> EstadoHabitacion3::obtenerPistasReveladas() const {
    // Exportamos la Designar::DLList a un Designar::DynArray para acceso O(1) en Godot
    Designar::DynArray<PistaLinternaHab3> resultado;
    for (Designar::DLList<PistaLinternaHab3>::Iterator it(this->pistasReveladasPorLinterna);
         it.has_current(); it.next()) {
        resultado.append(it.get_current());
    }
    return resultado;
}

Designar::DynArray<PistaLinternaHab3> EstadoHabitacion3::obtenerPistasEncontradasOrdenadas() const {
    // Recorrido in-order del Designar::AVLTree -> exportado en Designar::DynArray
    Designar::DynArray<PistaLinternaHab3> resultado;
    for (Designar::AVLTree<PistaLinternaHab3, CmpPistaLinternaHab3>::InorderIterator it(this->pistasEncontradasAVL);
         it.has_current(); it.next()) {
        resultado.append(it.get_current());
    }
    return resultado;
}

Designar::DynArray<std::string> EstadoHabitacion3::obtenerNombresPistasHabitacion3ParaEliminar(
    const std::string& culpableId) const {
    // Reune en un Designar::DynArray<std::string> unicamente los nombres de pistas
    // pertenecientes a habitacion3 (sin incluir jamas pistas de habitacion1,
    // habitacion2 o habitacion4).
    Designar::DynArray<std::string> nombres;

    auto agregarSinDuplicar = [&](const std::string& nombre) {
        if (nombre.empty()) {
            return;
        }
        for (Designar::nat_t i = 0; i < nombres.size(); ++i) {
            if (nombres[i] == nombre) {
                return;
            }
        }
        nombres.append(nombre);
    };

    // 1. Todas las pistas registradas en el Designar::AVLTree local de habitacion3
    for (Designar::AVLTree<PistaLinternaHab3, CmpPistaLinternaHab3>::InorderIterator it(this->pistasEncontradasAVL);
         it.has_current(); it.next()) {
        agregarSinDuplicar(it.get_current().nombrePista);
    }

    // 2. Pistas propias de habitacion3 segun el culpable activo (cubre tambien
    //    pistas de habitacion3 cargadas previamente desde partida guardada).
    if (culpableId == "kael") {
        agregarSinDuplicar("cinta de cabello");
        agregarSinDuplicar("huellas");
    } else if (culpableId == "alice") {
        agregarSinDuplicar("cinta de cabello");
        agregarSinDuplicar("Guante");
        agregarSinDuplicar("instantanea");
    } else if (culpableId == "damian") {
        agregarSinDuplicar("reloj");
        agregarSinDuplicar("perfume");
        agregarSinDuplicar("huellas");
    }

    return nombres;
}

bool EstadoHabitacion3::fuePistaEncontradaEnAVL(const std::string& idPista) const {
    PistaLinternaHab3 clave;
    clave.id = idPista;
    Designar::AVLTree<PistaLinternaHab3, CmpPistaLinternaHab3>& arbolMutable =
        const_cast<Designar::AVLTree<PistaLinternaHab3, CmpPistaLinternaHab3>&>(this->pistasEncontradasAVL);
    return arbolMutable.search(clave) != nullptr;
}

int EstadoHabitacion3::obtenerEstrellasRestantes() const {
    return static_cast<int>(this->pilaEstrellas.size());
}

bool EstadoHabitacion3::consumirUnaEstrella() {
    if (this->pilaEstrellas.is_empty()) {
        return false;
    }
    EstrellaOportunidad lanzada = this->pilaEstrellas.pop();
    this->historialAcciones.push(AccionHab3("oportunidad", "Estrella lanzada: " + lanzada.etiqueta));
    return true;
}

std::string EstadoHabitacion3::getCulpableActivoId() const { return this->culpableActivoId; }
bool EstadoHabitacion3::estaAvisoRecogido() const { return this->avisoRecogido; }
bool EstadoHabitacion3::estaLinternaActivada() const { return this->linternaActivada; }
bool EstadoHabitacion3::haAparecidoMounstruo() const { return this->mounstruoAparecio; }
bool EstadoHabitacion3::estaPistaCulpableObtenida() const { return this->pistaCulpableObtenida; }
bool EstadoHabitacion3::estaCintaRecogida() const { return this->cintaRecogida; }

int EstadoHabitacion3::contarPistasPendientes() const {
    if (!this->linternaActivada || this->pistasReveladasPorLinterna.is_empty()) {
        return 1;
    }
    int pendientes = 0;
    for (Designar::DLList<PistaLinternaHab3>::Iterator it(this->pistasReveladasPorLinterna);
         it.has_current(); it.next()) {
        if (!it.get_current().encontrada) {
            pendientes = pendientes + 1;
        }
    }
    return pendientes;
}

bool EstadoHabitacion3::estaHabitacion3Completa() const {
    // Validacion estricta en DeSiGNAR (DLList + AVLTree):
    // 1) Debe haberse activado la linterna y cargado al menos una pista del culpable.
    // 2) TODAS las pistas de la DLList deben estar marcadas como encontradas Y
    //    registradas en el AVLTree de pistas encontradas.
    if (!this->linternaActivada || this->pistasReveladasPorLinterna.is_empty()) {
        return false;
    }

    int totalRequeridas = 0;
    for (Designar::DLList<PistaLinternaHab3>::Iterator it(this->pistasReveladasPorLinterna);
         it.has_current(); it.next()) {
        const PistaLinternaHab3& pista = it.get_current();
        totalRequeridas = totalRequeridas + 1;
        if (!pista.encontrada || !fuePistaEncontradaEnAVL(pista.id)) {
            return false;
        }
    }

    return (totalRequeridas > 0);
}
