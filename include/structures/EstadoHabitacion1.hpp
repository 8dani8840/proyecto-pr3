#ifndef ESTADO_HABITACION1_HPP
#define ESTADO_HABITACION1_HPP

// ============================================================================
// EstadoHabitacion1.hpp
// Modelo de dominio 100% DeSiGNAR para rastrear el estado de los objetos
// interactivos de habitacion1 segun el culpable activo:
//   - Damian: pista1 (copa y anillo), cofre/minijuego, daga
//   - Kael:   picaporte oculto, cofre/minijuego, daga
//   - Alice:  jarron oculto, cofre/minijuego, daga
//
// Estructuras de DeSiGNAR utilizadas:
//   - Designar::SeparateChainingHashTable<ObjetoEstadoHab1, CmpObjetoEstadoHab1>:
//       Acceso O(1) al estado de cada objeto por su identificador textual.
//   - Designar::AVLTree<std::string>:
//       Indice autobalanceado O(log n) de pistas recolectadas en habitacion1.
//   - Designar::DynStack<AccionHab1>:
//       Historial LIFO de las acciones realizadas dentro de habitacion1.
//   - Designar::DynArray<AccionHab1>:
//       Arreglo dinamico para consultar las acciones mas recientes sin std::vector.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <stack.hpp>
#include <string>

// Fases exactas del ciclo interactivo del cofre escondido en habitacion1:
//   0 = OCULTO              -> Aun no se ha pulsado el cofre.
//   1 = INSPECCIONADO_GRANDE -> Primer clic: se mostro cofre.png en grande ("Pista encontrada").
//   2 = MINIJUEGO_ACTIVO    -> Segundo clic: se abrio el minijuego 3 en raya / Candy Crush.
//   3 = COMPLETADO_DAGA     -> Minijuego finalizado: se obtuvo daga.png y se guardo en AVL.
enum class FaseCofreHab1 {
    OCULTO = 0,
    INSPECCIONADO_GRANDE = 1,
    MINIJUEGO_ACTIVO = 2,
    COMPLETADO_DAGA = 3
};

// Estado individual de un objeto clickable en habitacion1.
struct ObjetoEstadoHab1 {
    std::string id;            // Clave en la Tabla Hash (ej. "pista1", "cofre", "daga")
    int clics;                 // Numero de clics realizados sobre el objeto
    bool recolectado;          // Indica si su pista ya fue guardada en el AVL
    std::string ultimoMensaje; // Ultimo texto narrativo asociado al objeto

    ObjetoEstadoHab1();
    ObjetoEstadoHab1(const std::string& idObjeto, const std::string& mensajeInicial);

    bool operator==(const ObjetoEstadoHab1& otro) const;
};

// Funtor de igualdad requerido por Designar::SeparateChainingHashTable.
struct CmpObjetoEstadoHab1 {
    bool operator()(const ObjetoEstadoHab1& a, const ObjetoEstadoHab1& b) const {
        return a.id == b.id;
    }
};

// Registro de accion para el historial LIFO (DynStack) de habitacion1.
struct AccionHab1 {
    std::string objetoId;
    std::string detalle;

    AccionHab1();
    AccionHab1(const std::string& idObjeto, const std::string& descripcionAccion);
};

// Contenedor de estado completo de habitacion1 con 100% estructuras DeSiGNAR.
class EstadoHabitacion1 {
private:
    // Tabla Hash con encadenamiento separado de DeSiGNAR para acceso O(1) por id
    Designar::SeparateChainingHashTable<ObjetoEstadoHab1, CmpObjetoEstadoHab1> estadosObjetos;

    // Arbol AVL de DeSiGNAR con los ids de pistas recolectadas en habitacion1
    Designar::AVLTree<std::string> pistasRecolectadasAVL;

    // Pila LIFO de DeSiGNAR para guardar el historial cronologico inverso de acciones
    Designar::DynStack<AccionHab1> historialAcciones;

    // Culpable activo en habitacion1 ("damian", "kael", "alice")
    std::string culpableActivoId;

    // Estado rapido de los hitos principales de habitacion1
    FaseCofreHab1 faseCofre;
    bool pista1Recolectada;
    bool picaporteRecolectado;
    bool jarronRecolectado;
    bool dagaObtenida;

    // Funcion hash FNV-1a para strings compatibles con Designar::nat_t
    static Designar::nat_t hashObjetoEstado(const ObjetoEstadoHab1& obj);

    // Helper interno para buscar un objeto en la Tabla Hash
    ObjetoEstadoHab1* buscarObjeto(const std::string& id);
    const ObjetoEstadoHab1* buscarObjeto(const std::string& id) const;

public:
    EstadoHabitacion1();
    ~EstadoHabitacion1() = default;

    // Reinicia todos los objetos y el historial de habitacion1 a su estado inicial
    void reiniciar();

    // Configura el culpable activo; si cambio respecto al anterior, reinicia el estado
    void configurarParaCulpable(const std::string& culpableId);
    std::string getCulpableActivoId() const;

    // Registra la inspeccion/recoleccion de pista1 (solo Damian).
    // Devuelve true la primera vez que se recolecta, false si ya habia sido recolectada.
    bool registrarInspeccionPista1();

    // Registra la recoleccion del picaporte oculto (solo Kael).
    bool registrarInspeccionPicaporte();

    // Registra la recoleccion del jarron oculto (solo Alice).
    bool registrarInspeccionJarron();

    // Registra un clic sobre el cofre escondido y devuelve la nueva fase resultante:
    //   - 1er clic: pasa a INSPECCIONADO_GRANDE (mostrar cofre.png en grande + "Pista encontrada")
    //   - 2do clic: pasa a MINIJUEGO_ACTIVO (abrir minijuego 3 en raya)
    //   - Si ya esta COMPLETADO_DAGA, permanece en COMPLETADO_DAGA.
    FaseCofreHab1 registrarClicCofre();

    // Si el jugador cierra el minijuego antes de completarlo, vuelve a INSPECCIONADO_GRANDE
    // para que pueda volver a pulsar el cofre y reabrir el minijuego.
    void cancelarMinijuegoSiNoCompletado();

    // Pasa directamente a MINIJUEGO_ACTIVO cuando el jugador hace clic o doble clic
    // sobre la imagen grande del cofre.
    bool activarMinijuegoDesdeModal();

    // Si el minijuego expira sin movimientos validos, reinicia la fase del cofre a OCULTO
    // para que el jugador deba volver a tocar el cofre en habitacion1 e intentarlo de nuevo.
    void reiniciarFaseCofrePorFallo();

    // Marca el minijuego como completado y la daga como obtenida.
    // Devuelve true la primera vez que se completa.
    bool marcarMinijuegoCompletado();

    // Consultas de estado
    bool estaPista1Recolectada() const;
    bool estaPicaporteRecolectado() const;
    bool estaJarronRecolectado() const;
    bool estaPistaPrincipalCulpableRecolectada() const;
    bool estaDagaObtenida() const;
    FaseCofreHab1 getFaseCofre() const;
    int getClicsObjeto(const std::string& id) const;
    std::string getUltimoMensajeObjeto(const std::string& id) const;

    // Devuelve hasta `maxElementos` acciones mas recientes desde el DynStack en un DynArray
    Designar::DynArray<AccionHab1> obtenerHistorialReciente(int maxElementos) const;
};

#endif // ESTADO_HABITACION1_HPP
