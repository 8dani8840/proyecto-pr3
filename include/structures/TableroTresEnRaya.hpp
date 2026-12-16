#ifndef TABLERO_TRES_EN_RAYA_HPP
#define TABLERO_TRES_EN_RAYA_HPP

// ============================================================================
// TableroTresEnRaya.hpp
// Motor lógico 100% C++17 + DeSiGNAR para el minijuego tipo 3 en raya /
// Candy Crush (Match-3) del sello oculto en habitacion1.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, cero arreglos crudos):
//   - Designar::DynArray<int>:
//       Matriz linealizada de celdas (fila * columnas + columna) con los
//       tipos de ficha (0..5) o -1 si la celda está vacía tras una explosión.
//   - Designar::DLList<CoordenadaCelda>:
//       Lista doblemente enlazada de coordenadas que formaron 3 o más iguales
//       en una fila o columna durante el último paso de evaluación.
//   - Designar::DynQueue<EventoExplosion>:
//       Cola FIFO de eventos de mini-explosión para que el controlador de
//       Godot dispare partículas, destellos y animaciones en orden exacto.
//   - Designar::DynStack<MovimientoTablero>:
//       Pila LIFO que registra el historial de intercambios exitosos del jugador.
// ============================================================================

#include <array.hpp>
#include <list.hpp>
#include <queue.hpp>
#include <stack.hpp>

// Coordenada (fila, columna) dentro de la cuadrícula del minijuego.
struct CoordenadaCelda {
    int fila;
    int columna;

    CoordenadaCelda();
    CoordenadaCelda(int f, int c);
};

// Evento visual de mini-explosión que se encola en DynQueue para Godot.
struct EventoExplosion {
    int fila;
    int columna;
    int tipoFicha;  // 0..5 para colorear las partículas según el tipo de ficha
    int nivelCombo; // 1 = combinación directa, 2+ = cascada encadenada

    EventoExplosion();
    EventoExplosion(int f, int c, int tipo, int combo);
};

// Registro de intercambio válido almacenado en DynStack.
struct MovimientoTablero {
    int filaA;
    int colA;
    int filaB;
    int colB;
    int fichasEliminadas;

    MovimientoTablero();
    MovimientoTablero(int fA, int cA, int fB, int cB, int eliminadas);
};

// Motor del tablero Match-3 / Candy Crush respaldado 100% por DeSiGNAR.
class TableroTresEnRaya {
private:
    int filas;
    int columnas;
    int tiposFicha;
    int puntaje;
    int combinacionesTotales;
    int comboActual;
    unsigned int estadoRng; // Generador LCG determinista / ligero

    // Cuadrícula linealizada en DynArray de DeSiGNAR
    Designar::DynArray<int> celdas;

    // Últimas celdas detectadas con 3+ iguales en fila o columna
    Designar::DLList<CoordenadaCelda> ultimasCoincidencias;

    // Cola FIFO de mini-explosiones pendientes por animar en Godot
    Designar::DynQueue<EventoExplosion> colaExplosiones;

    // Pila LIFO con el historial de movimientos válidos
    Designar::DynStack<MovimientoTablero> historialMovimientos;

    // Helpers internos
    int indiceLineal(int fila, int columna) const;
    int generarTipoAleatorio();
    bool formaCoincidenciaEnInicializacion(int fila, int columna, int tipo) const;
    int detectarYMarcarCoincidencias(int nivelCombo);

public:
    static constexpr int CELDA_VACIA = -1;

    TableroTresEnRaya();
    ~TableroTresEnRaya() = default;

    // Inicializa la cuadrícula (ej. 6x6 con 6 tipos de fichas de tres_en_raya.jpg)
    // garantizando que no existan 3 iguales prearmados al comenzar.
    void inicializar(int numFilas, int numColumnas, int numTipos, unsigned int semilla);

    // Consultas de dimensiones y estado
    int getFilas() const;
    int getColumnas() const;
    int getTiposFicha() const;
    int getPuntaje() const;
    int getCombinacionesTotales() const;
    int getComboActual() const;
    bool esCoordenadaValida(int fila, int columna) const;
    int getFicha(int fila, int columna) const;

    // Verifica si dos celdas son ortogonalmente adyacentes (arriba/abajo/izq/der)
    bool sonAdyacentes(int f1, int c1, int f2, int c2) const;

    // Intenta intercambiar dos fichas adyacentes.
    // Si forman 3 o más iguales en fila o columna:
    //   - Guarda las coordenadas en DLList,
    //   - Encola las mini-explosiones en DynQueue,
    //   - Vacía esas celdas (-1),
    //   - Registra el movimiento en DynStack y devuelve true.
    // Si NO forman 3 o más iguales, revierte el intercambio y devuelve false.
    bool intentarIntercambio(int f1, int c1, int f2, int c2);

    // Hace caer las fichas superiores hacia los espacios vacíos (-1) y rellena
    // la parte superior de cada columna con nuevas fichas aleatorias.
    // Devuelve cuántas fichas nuevas fueron generadas.
    int aplicarGravedadYRelleno();

    // Evalúa si tras la gravedad y el relleno se formaron nuevas combinaciones
    // en cadena (cascada). Si hay coincidencias, incrementa el combo, encola
    // nuevas mini-explosiones, vacía las celdas y devuelve true.
    bool evaluarCascada();

    // Verifica si existe al menos un movimiento válido en el tablero.
    bool tieneMovimientosPosibles() const;

    // Si no quedan movimientos posibles, rebaraja el tablero evitando matches iniciales.
    bool rebarajarSiBloqueado();

    // Consumo de la cola FIFO de mini-explosiones (DeSiGNAR::DynQueue)
    bool hayExplosionesPendientes() const;
    EventoExplosion extraerSiguienteExplosion();

    // Acceso de solo lectura a la lista DLList de últimas coincidencias
    const Designar::DLList<CoordenadaCelda>& getUltimasCoincidencias() const;

    // Cantidad de movimientos registrados en el DynStack
    int getTotalMovimientos() const;
};

#endif // TABLERO_TRES_EN_RAYA_HPP
