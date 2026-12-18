#include "game/GameEngine.hpp"
#include "structures/ReconstructorProgresoPrevio.hpp"
#include <iostream>

// ============================================================
// GameEngine - Implementacion
// Orquesta todas las estructuras de datos DeSiGNAR del juego.
// ============================================================

GameEngine::GameEngine() {
    this->proximoIdPista = 1;
    this->nombreJugadora = "Elara";
    this->textoIntroduccion =
        "Muchas muertes se han registrado aqui y nunca me importaron, pero hoy descubrire la verdad detras de la muerte de Eleanor.\n"
        "Debi investigar este lugar antes... mucho antes de que la oscuridad viniera por los mios.";
    this->juegoTerminado = false;

    inicializarNarrativa();
    inicializarInventarioInicial();
    inicializarInteractuables();
    inicializarSospechosos();
}

void GameEngine::reiniciar() {
    inventario.limpiar();
    expediente.limpiar();
    historial.limpiar();
    alertas.limpiar();
    narrativa.limpiar();
    interactuables.limpiar();
    sospechosos.limpiar();
    progresoHabitaciones.reiniciar();
    gestorPoderes.limpiar();
    // En cada reinicio de partida rotamos automaticamente al siguiente culpable
    casoRotativo.rotarCulpable();
    this->proximoIdPista = 1;
    this->juegoTerminado = false;

    inicializarNarrativa();
    inicializarInventarioInicial();
    inicializarInteractuables();
    inicializarSospechosos();
}

// ---- Inicializacion del Mundo ----

void GameEngine::inicializarNarrativa() {
    // =========================================================
    // NARRATIVA: "ByteLock - La Mansion Blackwood"
    // La investigadora Elara reabre un caso de hace 20
    // años: la desaparicion de Eleanor Blackwood.
    // =========================================================

    // --- Nodos (Escenas / Habitaciones) ---
    narrativa.agregarNodo({0, "Entrada de la Mansion",
        "Te paras frente a la imponente mansion Blackwood. Las rejas oxidadas "
        "crujen. Tu expediente dice que Eleanor desaparecio aqui en 2004. "
        "Una nota cae a tus pies.",
        true, false, ""});

    narrativa.agregarNodo({1, "Vestibulo Principal",
        "El polvo cubre cada superficie. Un retrato de Eleanor te observa desde "
        "lo alto de la escalinata. Ves tres puertas: la biblioteca, el estudio "
        "y el sotano.",
        false, false, ""});

    narrativa.agregarNodo({2, "Biblioteca",
        "Estantes repletos de libros oscuros. Un diario con paginas arrancadas "
        "descansa sobre la mesa. Entre las paginas, una llave oxidada con el "
        "sello 'B'.",
        false, false, ""});

    narrativa.agregarNodo({3, "Estudio del Sr. Blackwood",
        "Papeles financieros dispersos. Un cajon cerrado. Los registros muestran "
        "transferencias millonarias el dia de la desaparicion.",
        false, false, "llave_b"});

    narrativa.agregarNodo({4, "Sotano",
        "El frio es insoportable. Una grabadora antigua reposa en un estante. "
        "Al reproducirla, escuchas la voz de Eleanor: 'No pueden saberlo...'",
        false, false, ""});

    narrativa.agregarNodo({5, "Confrontacion - La Verdad",
        "Con todas las evidencias sobre la mesa, confrontas al heredero Blackwood. "
        "El caso esta resuelto. Eleanor no desaparecio: fue encubierta por la familia.",
        false, true, "grabacion_eleanor"});

    narrativa.agregarNodo({6, "Final Alternativo - Expediente Sellado",
        "Sin la grabacion, el caso queda sin resolver. El expediente vuelve a "
        "archivarse. La verdad permanece oculta otros 20 años.",
        false, true, ""});

    // --- Aristas (Decisiones / Transiciones) ---
    narrativa.agregarArista(0, {1, "Entrar a la mansion"});

    narrativa.agregarArista(1, {2, "Ir a la biblioteca"});
    narrativa.agregarArista(1, {4, "Bajar al sotano"});
    narrativa.agregarArista(1, {3, "Intentar abrir el estudio", "llave_b"});

    narrativa.agregarArista(2, {1, "Volver al vestibulo"});
    narrativa.agregarArista(2, {3, "Usar la llave en el estudio", "llave_b"});

    narrativa.agregarArista(3, {5, "Presentar todas las evidencias", "grabacion_eleanor"});
    narrativa.agregarArista(3, {6, "Cerrar el caso sin prueba definitiva"});

    narrativa.agregarArista(4, {1, "Volver al vestibulo"});
    narrativa.agregarArista(4, {5, "Ir al estudio con la grabacion", "grabacion_eleanor"});

    registrarAccion(TipoEvento::SISTEMA, "Motor de juego inicializado.");
    registrarAccion(TipoEvento::ALERTA,
        "Elara abre el expediente N° 2004-078. La mansion Blackwood "
        "guarda secretos que nadie quiso revelar.");
}

void GameEngine::inicializarInventarioInicial() {
    // Eliminamos la linterna por defecto: ahora "foco" (linterna) se encuentra
    // escondida en habitacion2 y se añade al inventario al pasar sobre ella.
    inventario.insertar("expediente_2004", "Expediente #2004-078",
                        "El caso original. Contiene fotos y declaraciones contradictorias.");
}

void GameEngine::inicializarInteractuables() {
    // 1. Nota en la entrada
    {
        ObjetoInteractuable obj;
        obj.id = "nota_entrada";
        obj.nombre = "Nota en el suelo";
        obj.descripcion = "Lees la nota arrugada: 'Busca en la biblioteca lo que nadie quiso quemar'.";
        obj.otorgaPistaTitulo = "Nota anonima en la entrada";
        obj.otorgaPistaDesc = "Alguien dejo un aviso señalando la biblioteca de la mansion.";
        obj.otorgaPistaCat = CategoriaPista::DOCUMENTAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }

    // 2. Retrato de Eleanor en el vestibulo
    {
        ObjetoInteractuable obj;
        obj.id = "retrato_eleanor";
        obj.nombre = "Retrato de Eleanor Blackwood";
        obj.descripcion = "Detras del marco hay una fecha rayada: 14 de noviembre de 2004.";
        obj.otorgaPistaTitulo = "Fecha grabada tras el retrato";
        obj.otorgaPistaDesc = "Coincide con la noche exacta de la desaparicion de Eleanor.";
        obj.otorgaPistaCat = CategoriaPista::FISICA;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }

    // 3. Diario en la biblioteca (otorga la llave_b y una pista documental)
    {
        ObjetoInteractuable obj;
        obj.id = "diario_biblioteca";
        obj.nombre = "Diario de Eleanor";
        obj.descripcion = "Entre las paginas arrancadas encuentras una llave oxidada con el sello 'B'.";
        obj.otorgaObjetoClave = "llave_b";
        obj.otorgaObjetoNombre = "Llave con sello 'B'";
        obj.otorgaObjetoDesc = "Encontrada entre las paginas del diario. Abre el estudio del Sr. Blackwood.";
        obj.otorgaPistaTitulo = "Diario con paginas arrancadas";
        obj.otorgaPistaDesc = "Las fechas borradas coinciden con la desaparicion de Eleanor.";
        obj.otorgaPistaCat = CategoriaPista::DOCUMENTAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }

    // 4. Cajon cerrado en el estudio (requiere llave_b)
    {
        ObjetoInteractuable obj;
        obj.id = "cajon_estudio";
        obj.nombre = "Cajon del escritorio";
        obj.descripcion = "Abres el cajon con la llave 'B' y hallas transferencias bancarias por $2.4M el dia de la desaparicion.";
        obj.objetoRequerido = "llave_b";
        obj.mensajeBloqueado = "El cajon esta cerrado con llave. Tiene un grabado con la letra 'B'.";
        obj.otorgaPistaTitulo = "Registros financieros del estudio";
        obj.otorgaPistaDesc = "Transferencias millonarias realizadas el mismo dia que desaparecio Eleanor.";
        obj.otorgaPistaCat = CategoriaPista::DOCUMENTAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }

    // 5. Grabadora antigua en el sotano (requiere linterna para explorar el sotano)
    {
        ObjetoInteractuable obj;
        obj.id = "grabadora_sotano";
        obj.nombre = "Grabadora antigua";
        obj.descripcion = "Alumbrando con la linterna reproduces la cinta: 'No pueden saberlo... el acuerdo...'.";
        obj.objetoRequerido = "linterna";
        obj.mensajeBloqueado = "Esta demasiado oscuro para manipular la grabadora.";
        obj.otorgaObjetoClave = "grabacion_eleanor";
        obj.otorgaObjetoNombre = "Grabacion de Eleanor";
        obj.otorgaObjetoDesc = "Cinta con la voz de Eleanor hablando sobre un acuerdo secreto familiar.";
        obj.otorgaPistaTitulo = "Grabacion de voz de Eleanor";
        obj.otorgaPistaDesc = "Testimonio en cinta que contradice la version oficial de la familia Blackwood.";
        obj.otorgaPistaCat = CategoriaPista::TESTIMONIAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }

    // 6. Puertas / transiciones de habitaciones opcionales
    {
        ObjetoInteractuable obj;
        obj.id = "puerta_vestibulo";
        obj.nombre = "Puerta al Vestibulo";
        obj.descripcion = "Cruzas hacia el Vestibulo Principal.";
        obj.escenaDestino = 1;
        obj.unSoloUso = false;
        interactuables.registrar(obj);
    }
    {
        ObjetoInteractuable obj;
        obj.id = "puerta_biblioteca";
        obj.nombre = "Puerta a la Biblioteca";
        obj.descripcion = "Entras a la Biblioteca de la mansion.";
        obj.escenaDestino = 2;
        obj.unSoloUso = false;
        interactuables.registrar(obj);
    }
    {
        ObjetoInteractuable obj;
        obj.id = "puerta_estudio";
        obj.nombre = "Puerta al Estudio";
        obj.descripcion = "Usas la llave 'B' y entras al Estudio del Sr. Blackwood.";
        obj.objetoRequerido = "llave_b";
        obj.mensajeBloqueado = "La puerta del estudio esta cerrada con llave.";
        obj.escenaDestino = 3;
        obj.unSoloUso = false;
        interactuables.registrar(obj);
    }
    {
        ObjetoInteractuable obj;
        obj.id = "puerta_sotano";
        obj.nombre = "Acceso al Sotano";
        obj.descripcion = "Desciendes las escaleras hacia el sotano.";
        obj.escenaDestino = 4;
        obj.unSoloUso = false;
        interactuables.registrar(obj);
    }

    // 7. Interactuables de habitacion1 (Escena principal de investigacion)
    {
        ObjetoInteractuable obj;
        obj.id = "escena_muerte";
        obj.nombre = "Escena de la muerte de Eleanor";
        obj.descripcion = "Examinas el cuerpo de Eleanor junto al podio. Hay marcas recientes en sus brazos y restos de tela oscura bajo sus uñas. Esto no fue un accidente.";
        obj.otorgaObjetoClave = "fragmento_tela";
        obj.otorgaObjetoNombre = "Fragmento de tela oscura";
        obj.otorgaObjetoDesc = "Hallado junto al cuerpo de Eleanor cerca del podio. Pertenece a una prenda elegante.";
        obj.otorgaPistaTitulo = "Cuerpo de Eleanor junto al podio";
        obj.otorgaPistaDesc = "Eleanor fue hallada sin vida cerca del podio. Presenta signos de forcejeo y conserva tela oscura.";
        obj.otorgaPistaCat = CategoriaPista::FISICA;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }
    {
        ObjetoInteractuable obj;
        obj.id = "podio_ritual";
        obj.nombre = "Podio con libro y daga";
        obj.descripcion = "Sobre el podio descansa un libro abierto con paginas marcadas y una daga ceremonial con manchas secas.";
        obj.otorgaObjetoClave = "daga_ceremonial";
        obj.otorgaObjetoNombre = "Daga ceremonial";
        obj.otorgaObjetoDesc = "Recuperada del podio central de la habitacion. Tiene un simbolo grabado en la empuñadura.";
        obj.otorgaPistaTitulo = "Libro y daga en el podio";
        obj.otorgaPistaDesc = "El libro abierto sobre el podio y la daga sugieren que el crimen ocurrio justo aqui.";
        obj.otorgaPistaCat = CategoriaPista::DOCUMENTAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }
    {
        ObjetoInteractuable obj;
        obj.id = "gargola_muro";
        obj.nombre = "Gargola de piedra";
        obj.descripcion = "Bajo la base de la gargola encuentras una nota doblada con las iniciales K, A y D junto a la hora exacta del crimen.";
        obj.otorgaPistaTitulo = "Nota oculta bajo la gargola";
        obj.otorgaPistaDesc = "Contiene las iniciales de los tres sospechosos: Kael, Alice y Damian.";
        obj.otorgaPistaCat = CategoriaPista::DOCUMENTAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }
    {
        ObjetoInteractuable obj;
        obj.id = "libros_suelo";
        obj.nombre = "Libros antiguos del suelo";
        obj.descripcion = "Entre los tomos polvorientos hallas un registro que confirma la presencia de Kael, Alice y Damian en la mansion esa noche.";
        obj.otorgaPistaTitulo = "Registro de visitantes";
        obj.otorgaPistaDesc = "Confirma que los tres sospechosos estuvieron en la mansion la noche de la muerte de Eleanor.";
        obj.otorgaPistaCat = CategoriaPista::TESTIMONIAL;
        obj.unSoloUso = true;
        interactuables.registrar(obj);
    }
}

void GameEngine::inicializarSospechosos() {
    // 1. Kael (Limpieza / Cerraduras)
    sospechosos.registrar(Sospechoso(
        "kael",
        "Kael",
        "Limpieza / Cerraduras",
        "Limpiaba y revisaba una cerradura dañada. En esta casa pasan cosas extrañas, quiza paranormales.",
        "Conoce cada rincon y mecanismo; menciona sucesos extraños."
    ));

    // 2. Alice (Prima)
    sospechosos.registrar(Sospechoso(
        "alice",
        "Alice",
        "Prima",
        "Estuve en la biblioteca leyendo. No vi nada.",
        "Prima con quien vivia; atenta a lo que ocurre en la casa."
    ));

    // 3. Damian (Invitado / Prometido)
    sospechosos.registrar(Sospechoso(
        "damian",
        "Damian",
        "Invitado / Prometido",
        "Ya me habia acostado a dormir. No supe nada ni hice nada.",
        "Invitado y prometido de Eleanor; orgulloso y tenso con su compromiso."
    ));
}

// ---- Helpers ----

void GameEngine::registrarAccion(TipoEvento tipo, const std::string& descripcion) {
    Evento e(tipo, descripcion);
    historial.push(e);

    if (tipo == TipoEvento::ALERTA || tipo == TipoEvento::DESCUBRIMIENTO) {
        alertas.enqueue(e);
    }
}

Designar::DynArray<std::string> GameEngine::obtenerClavesInventario() const {
    Designar::DynArray<std::string> claves;
    Designar::DynArray<ObjetoInventario> objetos = inventario.obtenerTodos();
    for (Designar::nat_t i = 0; i < objetos.size(); ++i) {
        claves.append(objetos[i].clave);
    }
    return claves;
}

// ---- Gestion de Inventario ----

bool GameEngine::recogerObjeto(const std::string& clave, const std::string& nombre,
                                const std::string& desc) {
    if (inventario.buscar(clave) != nullptr) {
        return false;
    }
    inventario.insertar(clave, nombre, desc);
    registrarAccion(TipoEvento::ACCION, "Recogido: " + nombre);
    registrarAccion(TipoEvento::ALERTA, "Nuevo objeto en tu mochila: " + nombre + ". " + desc);
    return true;
}

bool GameEngine::usarObjeto(const std::string& clave) {
    ObjetoInventario* obj = inventario.buscar(clave);
    if (obj == nullptr) return false;
    inventario.marcarUsado(clave);
    registrarAccion(TipoEvento::ACCION, "Usado: " + obj->nombre);
    return true;
}

bool GameEngine::tieneObjeto(const std::string& clave) const {
    return const_cast<InventarioHash&>(inventario).buscar(clave) != nullptr;
}

ObjetoInventario* GameEngine::consultarObjeto(const std::string& clave) {
    return inventario.buscar(clave);
}

Designar::DynArray<ObjetoInventario> GameEngine::obtenerInventario() const {
    return inventario.obtenerTodos();
}

void GameEngine::limpiarInventario() {
    this->inventario.limpiar();
}

// ---- Gestion de Pistas (Arbol AVL) ----

bool GameEngine::agregarPista(const std::string& titulo, const std::string& desc,
                               CategoriaPista cat) {
    Pista nueva(proximoIdPista++, titulo, desc, cat);
    expediente.insertar(nueva);
    registrarAccion(TipoEvento::DESCUBRIMIENTO,
                    "Nueva pista añadida al expediente: [" + titulo + "]");
    return true;
}

bool GameEngine::marcarPistaAnalizada(int id) {
    Pista* p = expediente.buscar(id);
    if (p == nullptr) return false;
    if (!p->analizada) {
        p->analizada = true;
        registrarAccion(TipoEvento::ACCION, "Pista analizada: [" + p->titulo + "]");
    }
    return true;
}

Pista* GameEngine::buscarPista(int id) {
    return expediente.buscar(id);
}

Designar::DynArray<Pista> GameEngine::obtenerExpediente() const {
    return expediente.obtenerOrdenado();
}

Designar::DynArray<Pista> GameEngine::filtrarPistasPorCategoria(const std::string& categoria) const {
    return expediente.filtrarPorCategoria(categoria);
}

// ---- Narrativa y Decisiones ----

NodoNarrativo* GameEngine::getEscenaActual() {
    return narrativa.getNodo(narrativa.getNodoActual());
}

Designar::DynArray<AristaDecision> GameEngine::getDecisionesDisponibles() const {
    return narrativa.getDecisiones(narrativa.getNodoActual(), obtenerClavesInventario());
}

bool GameEngine::tomarDecision(int idDecision) {
    bool ok = narrativa.moverA(idDecision, obtenerClavesInventario());
    if (ok) {
        NodoNarrativo* nodo = narrativa.getNodo(idDecision);
        if (nodo) {
            registrarAccion(TipoEvento::DECISION, "Avanzando a: " + nodo->titulo);
            if (nodo->esFinale) {
                juegoTerminado = true;
                registrarAccion(TipoEvento::ALERTA, "FIN: " + nodo->titulo);
            }
        }
    }
    return ok;
}

// ---- Objetos Interactivos del Mapa 2D ----

void GameEngine::registrarInteractuable(const ObjetoInteractuable& obj) {
    interactuables.registrar(obj);
}

ObjetoInteractuable* GameEngine::consultarInteractuable(const std::string& id) {
    return interactuables.buscar(id);
}

const ObjetoInteractuable* GameEngine::consultarInteractuable(const std::string& id) const {
    return interactuables.buscar(id);
}

bool GameEngine::puedeInteractuar(const std::string& id) const {
    const ObjetoInteractuable* obj = interactuables.buscar(id);
    if (obj == nullptr) return false;
    if (obj->unSoloUso && obj->interactuado) return false;
    return true;
}

ResultadoInteraccion GameEngine::interactuarCon(const std::string& id) {
    ResultadoInteraccion res;
    ObjetoInteractuable* obj = interactuables.buscar(id);
    if (obj == nullptr) {
        res.exito = false;
        res.mensaje = "No hay nada interesante aqui.";
        return res;
    }

    if (obj->unSoloUso && obj->interactuado) {
        res.exito = false;
        res.mensaje = "Ya examinaste " + obj->nombre + ".";
        return res;
    }

    if (!obj->objetoRequerido.empty() && !tieneObjeto(obj->objetoRequerido)) {
        res.exito = false;
        res.requiereObjeto = true;
        res.mensaje = obj->mensajeBloqueado.empty()
            ? ("Necesitas un objeto para interactuar con " + obj->nombre + ".")
            : obj->mensajeBloqueado;
        registrarAccion(TipoEvento::ALERTA, res.mensaje);
        return res;
    }

    if (!obj->objetoRequerido.empty()) {
        usarObjeto(obj->objetoRequerido);
    }

    if (!obj->otorgaObjetoClave.empty()) {
        res.agregoObjeto = recogerObjeto(obj->otorgaObjetoClave,
                                         obj->otorgaObjetoNombre,
                                         obj->otorgaObjetoDesc);
    }

    if (!obj->otorgaPistaTitulo.empty()) {
        res.agregoPista = agregarPista(obj->otorgaPistaTitulo,
                                       obj->otorgaPistaDesc,
                                       obj->otorgaPistaCat);
    }

    if (obj->escenaDestino >= 0) {
        // Permite transicion directa si el nodo destino cumple condicion (util en exploracion 2D)
        if (tomarDecision(obj->escenaDestino)) {
            res.cambioEscena = true;
        } else {
            NodoNarrativo* destino = narrativa.getNodo(obj->escenaDestino);
            if (destino != nullptr &&
                (destino->condicion.empty() || tieneObjeto(destino->condicion))) {
                narrativa.desbloquearNodo(obj->escenaDestino);
                narrativa.setNodoActual(obj->escenaDestino);
                registrarAccion(TipoEvento::DECISION, "Avanzando a: " + destino->titulo);
                if (destino->esFinale) {
                    juegoTerminado = true;
                    registrarAccion(TipoEvento::ALERTA, "FIN: " + destino->titulo);
                }
                res.cambioEscena = true;
            }
        }
    }

    obj->interactuado = true;
    res.exito = true;
    res.mensaje = obj->descripcion;
    registrarAccion(TipoEvento::ACCION, "Examinado: " + obj->nombre);
    registrarAccion(TipoEvento::ALERTA, obj->descripcion);

    // Actualizar progreso de la habitacion correspondiente en DeSiGNAR
    int habResuelta = 0;
    int habDesbloqueada = 0;
    if (progresoHabitaciones.registrarPistaRecolectada(id, &habResuelta, &habDesbloqueada)) {
        if (habResuelta > 0) {
            std::string aviso = "¡Has resuelto la Habitacion " + std::to_string(habResuelta) + "!";
            if (habDesbloqueada > 0) {
                aviso += " Se ha desbloqueado la Habitacion " + std::to_string(habDesbloqueada) + " en el mapa.";
            }
            registrarAccion(TipoEvento::DESCUBRIMIENTO, aviso);
        }
    }

    return res;
}

// ---- Sospechosos (DynArray + DLList + Tabla Hash DeSiGNAR) ----

const Designar::DynArray<Sospechoso>& GameEngine::obtenerSospechosos() const {
    return sospechosos.obtenerTodos();
}

const Sospechoso* GameEngine::consultarSospechoso(const std::string& id) const {
    return sospechosos.buscar(id);
}

const Sospechoso* GameEngine::consultarSospechosoPorIndice(int indice) const {
    return sospechosos.obtenerPorIndice(indice);
}

std::string GameEngine::obtenerTextoSospechosos() const {
    return sospechosos.obtenerTextoPerfiles();
}

int GameEngine::getTotalSospechosos() const {
    return sospechosos.contar();
}

std::string GameEngine::getTextoIntroduccion() const {
    return textoIntroduccion;
}

// ---- Progreso de Habitaciones 1..5 (DeSiGNAR) ----

bool GameEngine::estaHabitacionDesbloqueada(int idHabitacion) const {
    return progresoHabitaciones.estaDesbloqueada(idHabitacion);
}

bool GameEngine::estaHabitacionResuelta(int idHabitacion) const {
    return progresoHabitaciones.estaResuelta(idHabitacion);
}

const EstadoHabitacion* GameEngine::obtenerEstadoHabitacion(int idHabitacion) const {
    return progresoHabitaciones.obtenerHabitacion(idHabitacion);
}

const Designar::DynArray<EstadoHabitacion>& GameEngine::obtenerTodasLasHabitaciones() const {
    return progresoHabitaciones.obtenerTodas();
}

int GameEngine::getHabitacionActualId() const {
    return progresoHabitaciones.getHabitacionActual();
}

void GameEngine::setHabitacionActualId(int idHabitacion) {
    progresoHabitaciones.setHabitacionActual(idHabitacion);
}

ResultadoAccesoHabitacion GameEngine::intentarEntrarHabitacion(int idHabitacion) {
    ResultadoAccesoHabitacion res = progresoHabitaciones.intentarEntrar(idHabitacion);
    if (res.permitido) {
        registrarAccion(TipoEvento::DECISION, res.mensaje);
    } else {
        registrarAccion(TipoEvento::ALERTA, res.mensaje);
    }
    return res;
}

bool GameEngine::registrarPistaRequeridaHabitacion(int idHabitacion, const std::string& pistaId) {
    return progresoHabitaciones.registrarPistaRequerida(idHabitacion, pistaId);
}

bool GameEngine::registrarPistaHabitacion(const std::string& pistaId, int* outHabitacionResuelta,
                                          int* outHabitacionDesbloqueada) {
    int resuelta = 0;
    int desbloqueada = 0;
    bool ok = progresoHabitaciones.registrarPistaRecolectada(pistaId, &resuelta, &desbloqueada);
    if (outHabitacionResuelta != nullptr) {
        *outHabitacionResuelta = resuelta;
    }
    if (outHabitacionDesbloqueada != nullptr) {
        *outHabitacionDesbloqueada = desbloqueada;
    }
    if (ok && resuelta > 0) {
        std::string aviso = "¡Habitacion " + std::to_string(resuelta) + " resuelta!";
        if (desbloqueada > 0) {
            aviso += " Habitacion " + std::to_string(desbloqueada) + " desbloqueada en el mapa.";
        }
        registrarAccion(TipoEvento::DESCUBRIMIENTO, aviso);
    }
    return ok;
}

bool GameEngine::marcarHabitacionResuelta(int idHabitacion, int* outHabitacionDesbloqueada) {
    int desbloqueada = 0;
    bool ok = progresoHabitaciones.marcarHabitacionResuelta(idHabitacion, &desbloqueada);
    if (outHabitacionDesbloqueada != nullptr) {
        *outHabitacionDesbloqueada = desbloqueada;
    }
    if (ok) {
        std::string aviso = "¡Habitacion " + std::to_string(idHabitacion) + " marcada como resuelta!";
        if (desbloqueada > 0) {
            aviso += " Ahora puedes acceder a la Habitacion " + std::to_string(desbloqueada) + ".";
        }
        registrarAccion(TipoEvento::DESCUBRIMIENTO, aviso);
    }
    return ok;
}

bool GameEngine::hayMensajesMapa() const {
    return progresoHabitaciones.hayMensajesMapa();
}

std::string GameEngine::extraerMensajeMapa() {
    return progresoHabitaciones.extraerMensajeMapa();
}

Designar::DynArray<int> GameEngine::obtenerHistorialHabitaciones(int maxElementos) const {
    return progresoHabitaciones.obtenerHistorialNavegacion(maxElementos);
}

int GameEngine::getMaximaHabitacionDesbloqueada() const {
    return progresoHabitaciones.obtenerMaximaHabitacionDesbloqueada();
}

SnapshotProgreso GameEngine::exportarSnapshotProgreso() const {
    SnapshotProgreso snap = SerializadorProgreso::extraerSnapshot(progresoHabitaciones);
    snap.culpableActualId = this->casoRotativo.getCulpableActualId();

    // Exportamos todos los objetos acumulados en InventarioHash (SeparateChainingHashTable)
    // hacia un Designar::DynArray<SnapshotItemInventario> para persistirlos en disco.
    snap.inventario.clear();
    Designar::DynArray<ObjetoInventario> items = this->inventario.obtenerTodos();
    for (Designar::nat_t i = 0; i < items.size(); ++i) {
        const ObjetoInventario& obj = items[i];
        snap.inventario.append(SnapshotItemInventario(obj.clave, obj.nombre, obj.descripcion, obj.usado));
    }
    return snap;
}

bool GameEngine::aplicarSnapshotProgreso(const SnapshotProgreso& snapshot) {
    bool ok = SerializadorProgreso::aplicarSnapshot(progresoHabitaciones, snapshot);
    if (!ok) {
        return false;
    }

    // Si el archivo guardado incluye un culpable valido, lo restauramos sin alterar la partida
    if (!snapshot.culpableActualId.empty()) {
        this->casoRotativo.establecerCulpable(snapshot.culpableActualId);
    }

    // 1. Determinamos la habitacion actual de referencia para restaurar
    //    UNICAMENTE el inventario de las habitaciones estrictamente anteriores
    //    (1 .. habitacionObjetivo - 1), sin cargar objetos de la habitacion actual.
    int habitacionObjetivo = ReconstructorProgresoPrevio::determinarHabitacionObjetivoRestauracion(
        progresoHabitaciones.getHabitacionActual(),
        progresoHabitaciones.obtenerMaximaHabitacionDesbloqueada()
    );
    std::string culpable = this->casoRotativo.getCulpableActualId();

    this->inventario.limpiar();
    Designar::DynArray<SnapshotItemInventario> itemsPrevios =
        ReconstructorProgresoPrevio::generarInventarioPrevio(habitacionObjetivo, culpable);

    for (Designar::nat_t i = 0; i < itemsPrevios.size(); ++i) {
        const SnapshotItemInventario& item = itemsPrevios[i];
        this->inventario.insertar(item.clave, item.nombre, item.descripcion);
        if (item.clave == "oportunidad" && !fuePoderRecogido("oportunidad")) {
            obtenerPoder("oportunidad", "Oportunidad", item.descripcion, "res://assets/oportunidad.png", 1);
        } else if (item.clave == "oportunidad_hab2" && !fuePoderRecogido("oportunidad_hab2")) {
            obtenerPoder("oportunidad_hab2", "Oportunidad", item.descripcion, "res://assets/oportunidad.png", 2);
        }
    }

    // 2. Sincronizar interactuables y expediente AVL solo para habitaciones estrictamente anteriores
    const Designar::DynArray<EstadoHabitacion>& salas = progresoHabitaciones.obtenerTodas();
    for (Designar::nat_t i = 0; i < salas.size(); ++i) {
        const EstadoHabitacion& hab = salas[i];
        if (hab.id >= habitacionObjetivo) {
            continue;
        }
        for (Designar::DLList<std::string>::Iterator it(hab.pistasRecolectadas);
             it.has_current(); it.next()) {
            const std::string& pistaId = it.get_current();
            ObjetoInteractuable* obj = interactuables.buscar(pistaId);
            if (obj != nullptr) {
                obj->interactuado = true;
                if (!obj->otorgaObjetoClave.empty() && !tieneObjeto(obj->otorgaObjetoClave)) {
                    inventario.insertar(obj->otorgaObjetoClave, obj->otorgaObjetoNombre, obj->otorgaObjetoDesc);
                }
                if (!obj->otorgaPistaTitulo.empty()) {
                    agregarPista(obj->otorgaPistaTitulo, obj->otorgaPistaDesc, obj->otorgaPistaCat);
                }
            }
        }
    }

    registrarAccion(TipoEvento::SISTEMA,
        "Progreso cargado desde guardado persistente (hasta Habitacion " +
        std::to_string(progresoHabitaciones.obtenerMaximaHabitacionDesbloqueada()) + ").");
    return true;
}

// ---- Alertas y Historial ----

bool GameEngine::hayAlertasPendientes() const {
    return !alertas.estaVacia();
}

Evento GameEngine::siguienteAlerta() {
    return alertas.dequeue();
}

Designar::DynArray<Evento> GameEngine::obtenerHistorialReciente(int n) const {
    return historial.obtenerUltimos(n);
}

// ---- Estado General ----

int GameEngine::getTotalPistas() const {
    return expediente.getTotalPistas();
}

int GameEngine::getTotalObjetos() const {
    return inventario.contarObjetos();
}

void GameEngine::mostrarEstadoCompleto() const {
    std::cout << "\n========================================\n";
    std::cout << "  BYTELOCK - Estado de la Partida\n";
    std::cout << "  Investigadora: " << nombreJugadora << "\n";
    std::cout << "========================================\n";

    inventario.mostrarInventario();
    expediente.mostrarExpediente();
    historial.mostrarHistorial();
    alertas.mostrarAlertas();
    narrativa.mostrarEscenas();
}


// ---- Culpable Rotativo y Pistas Generales / por Culpable (DeSiGNAR) ----

std::string GameEngine::getCulpableActualId() const {
    return this->casoRotativo.getCulpableActualId();
}

std::string GameEngine::rotarCulpableCaso() {
    std::string nuevo = this->casoRotativo.rotarCulpable();
    registrarAccion(TipoEvento::SISTEMA, "Rotacion de culpable aplicada.");
    return nuevo;
}

std::string GameEngine::seleccionarCulpableAleatorioCaso(unsigned int semilla) {
    std::string nuevo = this->casoRotativo.seleccionarCulpableAleatorio(semilla);
    registrarAccion(TipoEvento::SISTEMA, "Culpable asignado automaticamente.");
    return nuevo;
}

bool GameEngine::establecerCulpableCaso(const std::string& idCulpable) {
    return this->casoRotativo.establecerCulpable(idCulpable);
}

bool GameEngine::registrarPistaGeneralCaso(const std::string& claveUnica, int habitacionId,
                                           const std::string& nombre, const std::string& descripcion,
                                           const std::string& rutaImagen) {
    return this->casoRotativo.registrarPistaGeneral(claveUnica, habitacionId, nombre, descripcion, rutaImagen);
}

bool GameEngine::registrarPistaPorCulpableCaso(const std::string& claveUnica, int habitacionId,
                                               const std::string& culpableId, const std::string& nombre,
                                               const std::string& descripcion, const std::string& rutaImagen) {
    return this->casoRotativo.registrarPistaPorCulpable(claveUnica, habitacionId, culpableId, nombre, descripcion, rutaImagen);
}

Designar::DynArray<PistaCaso> GameEngine::obtenerPistasActivasHabitacion(int habitacionId) const {
    return this->casoRotativo.obtenerPistasActivasParaHabitacion(habitacionId);
}

// ---- Poderes Especiales (ej. "oportunidad" en Tabla Hash + DLList DeSiGNAR) ----

bool GameEngine::obtenerPoder(const std::string& id, const std::string& nombre,
                              const std::string& descripcion, const std::string& rutaImagen,
                              int habitacionOrigen) {
    bool nuevo = this->gestorPoderes.obtenerPoder(id, nombre, descripcion, rutaImagen, habitacionOrigen);
    if (nuevo) {
        registrarAccion(TipoEvento::DESCUBRIMIENTO, "Poder obtenido: " + nombre);
    }
    return nuevo;
}

bool GameEngine::tienePoderDisponible(const std::string& id) const {
    return this->gestorPoderes.tienePoderDisponible(id);
}

bool GameEngine::fuePoderRecogido(const std::string& id) const {
    return this->gestorPoderes.fuePoderRecogido(id);
}

bool GameEngine::usarPoder(const std::string& id, int habitacionUso) {
    bool usado = this->gestorPoderes.usarPoder(id, habitacionUso);
    if (usado) {
        registrarAccion(TipoEvento::ACCION, "Poder utilizado: " + id);
    }
    return usado;
}

Designar::DynArray<PoderJugador> GameEngine::obtenerPoderesJugador() const {
    return this->gestorPoderes.obtenerTodosLosPoderes();
}
