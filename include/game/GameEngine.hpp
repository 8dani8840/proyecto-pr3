#ifndef GAME_ENGINE_HPP
#define GAME_ENGINE_HPP

#include "structures/InventarioHash.hpp"
#include "structures/ArbolAVL.hpp"
#include "structures/PilaEventos.hpp"
#include "structures/ColaAlertas.hpp"
#include "structures/GestorEscenas.hpp"
#include "structures/GestorInteractuables.hpp"
#include "structures/GestorSospechosos.hpp"
#include "game/Pista.hpp"
#include "game/Evento.hpp"
#include <string>
#include <vector>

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
    std::vector<std::string> obtenerClavesInventario() const;

    // Helper: registrar acción y agregar alerta
    void registrarAccion(TipoEvento tipo, const std::string& descripcion);

public:
    GameEngine();
    ~GameEngine() = default;

    // No permitir copia
    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    // Reinicia completamente la partida y todas las estructuras DeSiGNAR
    void reiniciar();

    // ---- Gestión de Inventario (Tabla Hash DeSiGNAR) ----
    bool recogerObjeto(const std::string& clave, const std::string& nombre, const std::string& desc);
    bool usarObjeto(const std::string& clave);
    bool tieneObjeto(const std::string& clave) const;
    ObjetoInventario* consultarObjeto(const std::string& clave);
    std::vector<ObjetoInventario> obtenerInventario() const;

    // ---- Gestión de Pistas (Árbol AVL DeSiGNAR) ----
    bool agregarPista(const std::string& titulo, const std::string& desc, CategoriaPista cat);
    bool marcarPistaAnalizada(int id);
    Pista* buscarPista(int id);
    std::vector<Pista> obtenerExpediente() const;
    std::vector<Pista> filtrarPistasPorCategoria(const std::string& categoria) const;

    // ---- Narrativa y Decisiones (Tabla Hash + DLList DeSiGNAR) ----
    int getEscenaActualId() const { return narrativa.getNodoActual(); }
    NodoNarrativo* getEscenaActual();
    std::vector<AristaDecision> getDecisionesDisponibles() const;
    bool tomarDecision(int idDecision);

    // ---- Objetos Interactivos del Mapa 2D (Tabla Hash DeSiGNAR) ----
    void registrarInteractuable(const ObjetoInteractuable& obj);
    ObjetoInteractuable* consultarInteractuable(const std::string& id);
    const ObjetoInteractuable* consultarInteractuable(const std::string& id) const;
    bool puedeInteractuar(const std::string& id) const;
    ResultadoInteraccion interactuarCon(const std::string& id);

    // ---- Sospechosos (DLList + Tabla Hash DeSiGNAR) ----
    std::vector<Sospechoso> obtenerSospechosos() const;
    const Sospechoso* consultarSospechoso(const std::string& id) const;
    std::string obtenerTextoSospechosos() const;
    int getTotalSospechosos() const;
    std::string getTextoIntroduccion() const;

    // ---- Alertas (Cola FIFO) e Historial (Pila LIFO) ----
    bool hayAlertasPendientes() const;
    Evento siguienteAlerta();
    std::vector<Evento> obtenerHistorialReciente(int n = 10) const;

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
