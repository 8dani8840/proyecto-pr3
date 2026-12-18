#ifndef TABLERO_TRES_EN_RAYA_HPP
#define TABLERO_TRES_EN_RAYA_HPP

// ============================================================================
// TableroTresEnRaya.hpp
// Motor logico 100% C++17 + DeSiGNAR para el minijuego tipo 3 en raya /
// Candy Crush (Match-3) del sello oculto en habitacion1.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, cero arreglos crudos):
//   - Designar::DynArray<int>:
//       Matriz linealizada de celdas (fila * columnas + columna) con los
//       tipos de ficha (0..5) o -1 si la celda esta vacia tras una explosion.
//   - Designar::DLList<CoordenadaCelda>:
//       Lista doblemente enlazada de coordenadas que formaron 3 o mas iguales
//       (horizontal, vertical o diagonal) durante el ultimo paso de evaluacion.
//   - Designar::DynQueue<EventoExplosion>:
//       Cola FIFO de eventos de mini-explosion para que el controlador de
//       Godot dispare particulas, destellos y animaciones en orden exacto.
//   - Designar::AVLTree<RegistroAciertoTresEnRaya, CmpRegistroAciertoTresEnRaya>:
//       Arbol AVL autobalanceado que indexa cada acierto valido (+200 pts)
//       con su puntaje acumulado hasta alcanzar la meta de 2000 puntos.
//   - Designar::DynStack<MovimientoTablero>:
//       Pila LIFO que registra el historial de intercambios exitosos del jugador.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <list.hpp>
#include <queue.hpp>
#include <stack.hpp>

// Coordenada (fila, columna) dentro de la cuadricula del minijuego.
struct CoordenadaCelda {
    int fila;
    int columna;

    CoordenadaCelda();
    CoordenadaCelda(int f, int c);
};

// Evento visual de mini-explosion que se encola en DynQueue para Godot.
struct EventoExplosion {
    int fila;
    int columna;
    int tipoFicha;  // 0..5 para colorear las particulas segun el tipo de ficha
    int nivelCombo; // 1 = combinacion directa, 2+ = cascada encadenada

    EventoExplosion();
    EventoExplosion(int f, int c, int tipo, int combo);
};

// Registro de intercambio valido almacenado en DynStack.
struct MovimientoTablero {
    int filaA;
    int colA;
    int filaB;
    int colB;
    int fichasEliminadas;

    MovimientoTablero();
    MovimientoTablero(int fA, int cA, int fB, int cB, int eliminadas);
};

// Registro de cada acierto (+200 puntos) indexado en Designar::AVLTree
struct RegistroAciertoTresEnRaya {
    int numeroAcierto;
    int puntosSumados;
    int puntajeAcumulado;
    int fichasEliminadas;

    RegistroAciertoTresEnRaya();
    RegistroAciertoTresEnRaya(int num, int sumados, int acumulado, int eliminadas);
};

struct CmpRegistroAciertoTresEnRaya {
    bool operator()(const RegistroAciertoTresEnRaya& a, const RegistroAciertoTresEnRaya& b) const {
        return a.numeroAcierto < b.numeroAcierto;
    }
};

// Motor del tablero Match-3 / Tres en Raya por puntos respaldado 100% por DeSiGNAR.
class TableroTresEnRaya {
private:
    int filas;
    int columnas;
    int tiposFicha;
    int puntaje;
    int puntajeObjetivo;
    int puntosPorAcierto;
    int combinacionesTotales;
    int comboActual;
    unsigned int estadoRng; // Generador LCG determinista / ligero

    // Cuadricula linealizada en DynArray de DeSiGNAR
    Designar::DynArray<int> celdas;

    // Ultimas celdas detectadas con 3+ iguales en fila, columna o diagonal
    Designar::DLList<CoordenadaCelda> ultimasCoincidencias;

    // Cola FIFO de mini-explosiones pendientes por animar en Godot
    Designar::DynQueue<EventoExplosion> colaExplosiones;

    // Arbol AVL de aciertos validos (+200 pts cada uno hasta llegar a 2000 pts)
    Designar::AVLTree<RegistroAciertoTresEnRaya, CmpRegistroAciertoTresEnRaya> registroAciertosAVL;

    // Pila LIFO con el historial de movimientos validos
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

    // Inicializa la cuadricula (ej. 6x6 con 6 tipos de fichas de tres_en_raya.jpg)
    // garantizando que no existan 3 iguales prearmados al comenzar.
    void inicializar(int numFilas, int numColumnas, int numTipos, unsigned int semilla);

    // Consultas de dimensiones, puntaje y estado
    int getFilas() const;
    int getColumnas() const;
    int getTiposFicha() const;
    int getPuntaje() const;
    int getPuntajeObjetivo() const;
    int getPuntosPorAcierto() const;
    void setPuntajeObjetivo(int objetivo);
    void setPuntosPorAcierto(int puntos);
    bool alcanzoPuntajeObjetivo() const;
    int getCombinacionesTotales() const;
    int getTotalAciertosAVL() const;
    int getComboActual() const;
    bool esCoordenadaValida(int fila, int columna) const;
    int getFicha(int fila, int columna) const;

    // Verifica si dos celdas son ortogonalmente adyacentes (arriba/abajo/izq/der)
    bool sonAdyacentes(int f1, int c1, int f2, int c2) const;

    // Intenta intercambiar dos fichas adyacentes.
    // Si forman 3 o mas iguales en fila o columna:
    //   - Guarda las coordenadas en DLList,
    //   - Encola las mini-explosiones en DynQueue,
    //   - Vacia esas celdas (-1),
    //   - Registra el movimiento en DynStack y devuelve true.
    // Si NO forman 3 o mas iguales, revierte el intercambio y devuelve false.
    bool intentarIntercambio(int f1, int c1, int f2, int c2);

    // Hace caer las fichas superiores hacia los espacios vacios (-1) y rellena
    // la parte superior de cada columna con nuevas fichas aleatorias.
    // Devuelve cuantas fichas nuevas fueron generadas.
    int aplicarGravedadYRelleno();

    // Evalua si tras la gravedad y el relleno se formaron nuevas combinaciones
    // en cadena (cascada). Si hay coincidencias, incrementa el combo, encola
    // nuevas mini-explosiones, vacia las celdas y devuelve true.
    bool evaluarCascada();

    // Verifica si existe al menos un movimiento valido en el tablero.
    bool tieneMovimientosPosibles() const;

    // Si no quedan movimientos posibles, rebaraja el tablero evitando matches iniciales.
    bool rebarajarSiBloqueado();

    // Consumo de la cola FIFO de mini-explosiones (DeSiGNAR::DynQueue)
    bool hayExplosionesPendientes() const;
    EventoExplosion extraerSiguienteExplosion();

    // Acceso de solo lectura a la lista DLList de ultimas coincidencias
    const Designar::DLList<CoordenadaCelda>& getUltimasCoincidencias() const;

    // Cantidad de movimientos registrados en el DynStack
    int getTotalMovimientos() const;
};

#endif // TABLERO_TRES_EN_RAYA_HPP
