#ifndef ESTADO_HABITACION3_HPP
#define ESTADO_HABITACION3_HPP

// ============================================================================
// EstadoHabitacion3.hpp
// Modelo de dominio 100% C++17 + DeSiGNAR para habitacion3 (pasillos, aviso,
// linterna LED `detective_con_linterna`, 2 estrellas de oportunidad, monstruo
// y pistas reveladas/encontradas segun el culpable activo).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::SeparateChainingHashTable<ObjetoEstadoHab3, CmpObjetoEstadoHab3>:
//        Consulta y actualizacion O(1) promedio del estado de cada hito.
//   2) Designar::DLList<PistaLinternaHab3>:
//        Lista doblemente enlazada que inicia VACIA antes de cambiar a
//        `detective_con_linterna`. Al activarse la linterna LED, se incorporan
//        dinamicamente (append) unicamente las pistas del culpable activo
//        (`reloj` para Damian, `guante` para Kael, `instantanea` para Alice)
//        y `cinta`, garantizando que no existan ni se crucen pistas antes de
//        tiempo o entre culpables.
//   3) Designar::AVLTree<PistaLinternaHab3, CmpPistaLinternaHab3>:
//        Arbol AVL autobalanceado que registra en O(log n) cada pista hallada
//        en habitacion3 sin duplicados y ordenada alfabeticamente, en espejo
//        con el AVLTree global del panel de Pistas (GestorPistasVisuales).
//   4) Designar::DynArray<PistaLinternaHab3>:
//        Arreglo dinamico para exportar hacia Godot 4.7 las pistas reveladas
//        y las pistas encontradas en O(1) por indice sin usar std::vector.
//   5) Designar::DynStack<EstrellaOportunidad> y Designar::DynStack<AccionHab3>:
//        Pilas LIFO para controlar las 2 estrellas `oportunidad` y la bitacora.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <list.hpp>
#include <stack.hpp>
#include <string>

struct ObjetoEstadoHab3 {
    std::string id;
    bool activo;
    bool completado;
    std::string detalle;

    ObjetoEstadoHab3();
    ObjetoEstadoHab3(const std::string& idObjeto, const std::string& textoDetalle);

    bool operator==(const ObjetoEstadoHab3& otro) const;
};

struct CmpObjetoEstadoHab3 {
    bool operator()(const ObjetoEstadoHab3& a, const ObjetoEstadoHab3& b) const {
        return a.id == b.id;
    }
};

enum class TipoMinijuegoHab3 {
    NINGUNO = 0,
    PUZZLE_FOTO = 1,
    MEMORY = 2
};

// Registro de pista revelada exclusivamente tras activar `detective_con_linterna`.
struct PistaLinternaHab3 {
    std::string id;                   // Clave logica: "reloj", "perfume", "guante", "llave", "instantanea", "cinta"
    std::string culpableId;           // "damian", "kael", "alice" o "kael_alice"
    std::string nombrePista;          // Nombre visible al agregarse al panel de Pistas (AVLTree)
    std::string rutaAsset;            // Ruta del recurso en Godot (res://assets/...)
    std::string zonaClave;            // Clave en MapaPasillosHab3 (Designar::AVLTree)
    std::string descripcion;          // Descripcion narrativa mostrada al encontrarla
    bool esPistaCulpable;             // true si forma parte de los requisitos de habitacion3
    TipoMinijuegoHab3 tipoMinijuego;  // NINGUNO, PUZZLE_FOTO (Alice) o MEMORY (Kael -> llave)
    bool encontrada;                  // true cuando ya fue hallada e insertada en el AVLTree

    PistaLinternaHab3();
    PistaLinternaHab3(const std::string& p_id,
                      const std::string& p_culpable,
                      const std::string& p_nombre,
                      const std::string& p_rutaAsset,
                      const std::string& p_zonaClave,
                      const std::string& p_descripcion,
                      bool p_esPistaCulpable,
                      TipoMinijuegoHab3 p_tipoMinijuego);
};

// Funtor de orden estricto para Designar::AVLTree<PistaLinternaHab3> (evita duplicados por id).
struct CmpPistaLinternaHab3 {
    bool operator()(const PistaLinternaHab3& a, const PistaLinternaHab3& b) const {
        return a.id < b.id;
    }
};

struct EstrellaOportunidad {
    int numero;
    std::string etiqueta;

    EstrellaOportunidad();
    EstrellaOportunidad(int num, const std::string& texto);
};

struct AccionHab3 {
    std::string evento;
    std::string detalle;

    AccionHab3();
    AccionHab3(const std::string& ev, const std::string& desc);
};

class EstadoHabitacion3 {
private:
    // Tabla Hash O(1) con el estado de cada hito de habitacion3
    Designar::SeparateChainingHashTable<ObjetoEstadoHab3, CmpObjetoEstadoHab3> estadosObjetos;

    // Lista DLList de pistas agregadas dinamicamente al activar `detective_con_linterna`
    Designar::DLList<PistaLinternaHab3> pistasReveladasPorLinterna;

    // Arbol AVL O(log n) de pistas ya encontradas en habitacion3 (sin duplicados, ordenadas)
    Designar::AVLTree<PistaLinternaHab3, CmpPistaLinternaHab3> pistasEncontradasAVL;

    // Pilas LIFO de estrellas `oportunidad` e historial de acciones
    Designar::DynStack<EstrellaOportunidad> pilaEstrellas;
    Designar::DynStack<AccionHab3> historialAcciones;

    std::string culpableActivoId;
    bool avisoRecogido;
    bool linternaActivada;
    bool mounstruoAparecio;
    bool pistaCulpableObtenida;
    bool cintaRecogida;

    static Designar::nat_t hashObjetoEstado(const ObjetoEstadoHab3& obj);
    ObjetoEstadoHab3* buscarObjeto(const std::string& id);
    void agregarPistaReveladaSiNoExiste(const PistaLinternaHab3& pista);

public:
    EstadoHabitacion3();
    ~EstadoHabitacion3() = default;

    // Reinicia completamente habitacion3 (tambien cuando `mounstruo` atrapa al jugador)
    void reiniciar();

    // Hitos de habitacion3
    bool marcarAvisoRecogido();
    bool activarLinternaLED();

    // Activa `detective_con_linterna` y agrega a `pistasReveladasPorLinterna` (DLList)
    // unicamente la pista correspondiente al culpable activo (`reloj` para Damian,
    // `guante` para Kael, `instantanea` para Alice) + `cinta` (general con linterna).
    bool activarLinternaYRevelarPistas(const std::string& culpableId);

    bool marcarMounstruoAparecido();
    bool marcarPistaCulpableObtenida(const std::string& nombrePista);
    bool marcarCintaRecogida();

    // Registra una pista revelada como encontrada: actualiza su estado en la DLList
    // y la inserta en `pistasEncontradasAVL` (Designar::AVLTree) en O(log n).
    bool registrarPistaEncontrada(const std::string& idPista);

    // Exportacion hacia Godot 4.7 usando Designar::DynArray (cero std::vector)
    Designar::DynArray<PistaLinternaHab3> obtenerPistasReveladas() const;
    Designar::DynArray<PistaLinternaHab3> obtenerPistasEncontradasOrdenadas() const;
    Designar::DynArray<std::string> obtenerNombresPistasHabitacion3ParaEliminar(const std::string& culpableId) const;
    bool fuePistaEncontradaEnAVL(const std::string& idPista) const;

    // Control de las 2 estrellas de `oportunidad` mediante Designar::DynStack
    int obtenerEstrellasRestantes() const;
    bool consumirUnaEstrella();

    // Consultas rapidas
    std::string getCulpableActivoId() const;
    bool estaAvisoRecogido() const;
    bool estaLinternaActivada() const;
    bool haAparecidoMounstruo() const;
    bool estaPistaCulpableObtenida() const;
    bool estaCintaRecogida() const;
    bool estaHabitacion3Completa() const;
    int contarPistasPendientes() const;
};

#endif // ESTADO_HABITACION3_HPP
