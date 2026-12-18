#ifndef GAME_ENGINE_HPP
#define GAME_ENGINE_HPP

#include "structures/InventarioHash.hpp"
#include "structures/ArbolAVL.hpp"
#include "structures/PilaEventos.hpp"
#include "structures/ColaAlertas.hpp"
#include "structures/GestorEscenas.hpp"
#include "structures/GestorInteractuables.hpp"
#include "structures/GestorSospechosos.hpp"
#include "structures/GestorProgresoHabitaciones.hpp"
#include "structures/SerializadorProgreso.hpp"
#include "structures/GestorCasoRotativo.hpp"
#include "structures/GestorPoderes.hpp"
#include "game/Pista.hpp"
#include "game/Evento.hpp"
#include <array.hpp>
#include <string>

// ============================================================
// GameEngine: Orquestador central del juego ByteLock.
// Integra todas las estructuras de datos de DeSiGNAR y coordina
// el estado de la partida: narrativa, inventario, pistas,
// objetos interactivos del mapa 2D, historial y alertas.
// ============================================================
class GameEngine {
private:
    InventarioHash inventario;
    ArbolAVL expediente;
    PilaEventos historial;
    ColaAlertas alertas;
    GestorEscenas narrativa;
    GestorInteractuables interactuables;
    GestorSospechosos sospechosos;
    GestorProgresoHabitaciones progresoHabitaciones;
    GestorCasoRotativo casoRotativo;
    GestorPoderes gestorPoderes;

    int proximoIdPista;
    std::string nombreJugadora;
    std::string textoIntroduccion;
    bool juegoTerminado;

    // Inicializa el mundo del juego con datos predefinidos
    void inicializarNarrativa();
    void inicializarInventarioInicial();
    void inicializarInteractuables();
    void inicializarSospechosos();

    // Helper: obtener claves del inventario para validar condiciones de escenas
    Designar::DynArray<std::string> obtenerClavesInventario() const;

    // Helper: registrar accion y agregar alerta
    void registrarAccion(TipoEvento tipo, const std::string& descripcion);

public:
    GameEngine();
    ~GameEngine() = default;

    // No permitir copia
    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    // Reinicia completamente la partida y todas las estructuras DeSiGNAR
    void reiniciar();

    // ---- Gestion de Inventario (Tabla Hash DeSiGNAR) ----
    bool recogerObjeto(const std::string& clave, const std::string& nombre, const std::string& desc);
    bool usarObjeto(const std::string& clave);
    bool tieneObjeto(const std::string& clave) const;
    ObjetoInventario* consultarObjeto(const std::string& clave);
    Designar::DynArray<ObjetoInventario> obtenerInventario() const;
    void limpiarInventario();

    // ---- Gestion de Pistas (Arbol AVL DeSiGNAR) ----
    bool agregarPista(const std::string& titulo, const std::string& desc, CategoriaPista cat);
    bool marcarPistaAnalizada(int id);
    Pista* buscarPista(int id);
    Designar::DynArray<Pista> obtenerExpediente() const;
    Designar::DynArray<Pista> filtrarPistasPorCategoria(const std::string& categoria) const;

    // ---- Narrativa y Decisiones (Tabla Hash + DLList DeSiGNAR) ----
    int getEscenaActualId() const { return narrativa.getNodoActual(); }
    NodoNarrativo* getEscenaActual();
    Designar::DynArray<AristaDecision> getDecisionesDisponibles() const;
    bool tomarDecision(int idDecision);

    // ---- Objetos Interactivos del Mapa 2D (Tabla Hash DeSiGNAR) ----
    void registrarInteractuable(const ObjetoInteractuable& obj);
    ObjetoInteractuable* consultarInteractuable(const std::string& id);
    const ObjetoInteractuable* consultarInteractuable(const std::string& id) const;
    bool puedeInteractuar(const std::string& id) const;
    ResultadoInteraccion interactuarCon(const std::string& id);

    // ---- Sospechosos (DynArray + DLList + Tabla Hash DeSiGNAR) ----
    const Designar::DynArray<Sospechoso>& obtenerSospechosos() const;
    const Sospechoso* consultarSospechoso(const std::string& id) const;
    const Sospechoso* consultarSospechosoPorIndice(int indice) const;
    std::string obtenerTextoSospechosos() const;
    int getTotalSospechosos() const;
    std::string getTextoIntroduccion() const;

    // ---- Culpable Rotativo y Pistas Generales / por Culpable (DeSiGNAR) ----
    std::string getCulpableActualId() const;
    std::string rotarCulpableCaso();
    std::string seleccionarCulpableAleatorioCaso(unsigned int semilla);
    bool establecerCulpableCaso(const std::string& idCulpable);
    bool registrarPistaGeneralCaso(const std::string& claveUnica, int habitacionId,
                                   const std::string& nombre, const std::string& descripcion,
                                   const std::string& rutaImagen);
    bool registrarPistaPorCulpableCaso(const std::string& claveUnica, int habitacionId,
                                       const std::string& culpableId, const std::string& nombre,
                                       const std::string& descripcion, const std::string& rutaImagen);
    Designar::DynArray<PistaCaso> obtenerPistasActivasHabitacion(int habitacionId) const;

    // ---- Poderes Especiales (ej. "oportunidad" en Tabla Hash + DLList DeSiGNAR) ----
    bool obtenerPoder(const std::string& id, const std::string& nombre,
                      const std::string& descripcion, const std::string& rutaImagen,
                      int habitacionOrigen);
    bool tienePoderDisponible(const std::string& id) const;
    bool fuePoderRecogido(const std::string& id) const;
    bool usarPoder(const std::string& id, int habitacionUso);
    Designar::DynArray<PoderJugador> obtenerPoderesJugador() const;

    // ---- Progreso de Habitaciones 1..5 (DynArray + Hash + DLList + DynStack + DynQueue DeSiGNAR) ----
    bool estaHabitacionDesbloqueada(int idHabitacion) const;
    bool estaHabitacionResuelta(int idHabitacion) const;
    const EstadoHabitacion* obtenerEstadoHabitacion(int idHabitacion) const;
    const Designar::DynArray<EstadoHabitacion>& obtenerTodasLasHabitaciones() const;
    int getHabitacionActualId() const;
    void setHabitacionActualId(int idHabitacion);
    ResultadoAccesoHabitacion intentarEntrarHabitacion(int idHabitacion);
    bool registrarPistaRequeridaHabitacion(int idHabitacion, const std::string& pistaId);
    bool registrarPistaHabitacion(const std::string& pistaId, int* outHabitacionResuelta = nullptr,
                                  int* outHabitacionDesbloqueada = nullptr);
    bool marcarHabitacionResuelta(int idHabitacion, int* outHabitacionDesbloqueada = nullptr);
    bool hayMensajesMapa() const;
    std::string extraerMensajeMapa();
    Designar::DynArray<int> obtenerHistorialHabitaciones(int maxElementos = 10) const;
    int getMaximaHabitacionDesbloqueada() const;

    // ---- Persistencia (SnapshotProgreso 100% DeSiGNAR) ----
    SnapshotProgreso exportarSnapshotProgreso() const;
    bool aplicarSnapshotProgreso(const SnapshotProgreso& snapshot);

    // ---- Alertas (Cola FIFO) e Historial (Pila LIFO) ----
    bool hayAlertasPendientes() const;
    Evento siguienteAlerta();
    Designar::DynArray<Evento> obtenerHistorialReciente(int n = 10) const;

    // ---- Estado General ----
    bool estaTerminado() const { return juegoTerminado; }
    std::string getNombreJugadora() const { return nombreJugadora; }
    void setNombreJugadora(const std::string& nombre) { nombreJugadora = nombre; }
    int getTotalPistas() const;
    int getTotalObjetos() const;

    // ---- Debug / Test ----
    void mostrarEstadoCompleto() const;
};

#endif // GAME_ENGINE_HPP
