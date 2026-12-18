#include "structures/TableroTresEnRaya.hpp"
#include <cstdlib>

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas
// ============================================================================

CoordenadaCelda::CoordenadaCelda() {
    this->fila = 0;
    this->columna = 0;
}

CoordenadaCelda::CoordenadaCelda(int f, int c) {
    this->fila = f;
    this->columna = c;
}

EventoExplosion::EventoExplosion() {
    this->fila = 0;
    this->columna = 0;
    this->tipoFicha = 0;
    this->nivelCombo = 1;
}

EventoExplosion::EventoExplosion(int f, int c, int tipo, int combo) {
    this->fila = f;
    this->columna = c;
    this->tipoFicha = tipo;
    this->nivelCombo = combo;
}

MovimientoTablero::MovimientoTablero() {
    this->filaA = 0;
    this->colA = 0;
    this->filaB = 0;
    this->colB = 0;
    this->fichasEliminadas = 0;
}

MovimientoTablero::MovimientoTablero(int fA, int cA, int fB, int cB, int eliminadas) {
    this->filaA = fA;
    this->colA = cA;
    this->filaB = fB;
    this->colB = cB;
    this->fichasEliminadas = eliminadas;
}

RegistroAciertoTresEnRaya::RegistroAciertoTresEnRaya() {
    this->numeroAcierto = 0;
    this->puntosSumados = 0;
    this->puntajeAcumulado = 0;
    this->fichasEliminadas = 0;
}

RegistroAciertoTresEnRaya::RegistroAciertoTresEnRaya(int num, int sumados, int acumulado, int eliminadas) {
    this->numeroAcierto = num;
    this->puntosSumados = sumados;
    this->puntajeAcumulado = acumulado;
    this->fichasEliminadas = eliminadas;
}

// ============================================================================
// Implementacion de TableroTresEnRaya (100% DeSiGNAR)
// ============================================================================

TableroTresEnRaya::TableroTresEnRaya() {
    this->filas = 6;
    this->columnas = 6;
    this->tiposFicha = 6;
    this->puntaje = 0;
    this->puntajeObjetivo = 2000;
    this->puntosPorAcierto = 200;
    this->combinacionesTotales = 0;
    this->comboActual = 0;
    this->estadoRng = 2463534242u;
    this->celdas.clear();
    this->ultimasCoincidencias.clear();
    this->colaExplosiones.clear();
    this->registroAciertosAVL.clear();
    this->historialMovimientos.clear();
}

int TableroTresEnRaya::indiceLineal(int fila, int columna) const {
    return (fila * this->columnas) + columna;
}

int TableroTresEnRaya::generarTipoAleatorio() {
    // Generador pseudoaleatorio lineal congruencial rapido y portable
    this->estadoRng = (1664525u * this->estadoRng) + 1013904223u;
    unsigned int valor = (this->estadoRng >> 16) & 0x7FFFu;
    return static_cast<int>(valor % static_cast<unsigned int>(this->tiposFicha));
}

bool TableroTresEnRaya::formaCoincidenciaEnInicializacion(int fila, int columna, int tipo) const {
    // Revisar si las dos fichas a la izquierda ya son del mismo tipo
    if (columna >= 2) {
        int izq1 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila, columna - 1))];
        int izq2 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila, columna - 2))];
        if (izq1 == tipo && izq2 == tipo) {
            return true;
        }
    }

    // Revisar si las dos fichas arriba ya son del mismo tipo
    if (fila >= 2) {
        int arr1 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila - 1, columna))];
        int arr2 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila - 2, columna))];
        if (arr1 == tipo && arr2 == tipo) {
            return true;
        }
    }

    // Revisar diagonal superior izquierda
    if (fila >= 2 && columna >= 2) {
        int d1 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila - 1, columna - 1))];
        int d2 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila - 2, columna - 2))];
        if (d1 == tipo && d2 == tipo) {
            return true;
        }
    }

    // Revisar diagonal superior derecha
    if (fila >= 2 && (columna + 2) < this->columnas) {
        int d1 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila - 1, columna + 1))];
        int d2 = this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila - 2, columna + 2))];
        if (d1 == tipo && d2 == tipo) {
            return true;
        }
    }

    return false;
}

void TableroTresEnRaya::inicializar(int numFilas, int numColumnas, int numTipos, unsigned int semilla) {
    this->filas = (numFilas >= 4) ? numFilas : 6;
    this->columnas = (numColumnas >= 4) ? numColumnas : 6;
    this->tiposFicha = (numTipos >= 3) ? numTipos : 6;
    this->puntaje = 0;
    this->combinacionesTotales = 0;
    this->comboActual = 0;
    this->estadoRng = (semilla != 0u) ? semilla : 1337u;

    this->celdas.clear();
    this->ultimasCoincidencias.clear();
    this->colaExplosiones.clear();
    this->registroAciertosAVL.clear();
    this->historialMovimientos.clear();

    // Reservamos todas las celdas en el DynArray de DeSiGNAR inicializadas en CELDA_VACIA
    int total = this->filas * this->columnas;
    for (int i = 0; i < total; ++i) {
        this->celdas.append(CELDA_VACIA);
    }

    // Llenamos fila por fila evitando 3 iguales horizontales o verticales al arrancar
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            int tipo = generarTipoAleatorio();
            int intentos = 0;
            while (formaCoincidenciaEnInicializacion(f, c, tipo) && intentos < 20) {
                tipo = (tipo + 1) % this->tiposFicha;
                intentos = intentos + 1;
            }
            this->celdas[static_cast<Designar::nat_t>(indiceLineal(f, c))] = tipo;
        }
    }

    // Aseguramos que el tablero arranque con al menos un movimiento jugable
    rebarajarSiBloqueado();
}

int TableroTresEnRaya::getFilas() const {
    return this->filas;
}

int TableroTresEnRaya::getColumnas() const {
    return this->columnas;
}

int TableroTresEnRaya::getTiposFicha() const {
    return this->tiposFicha;
}

int TableroTresEnRaya::getPuntaje() const {
    return this->puntaje;
}

int TableroTresEnRaya::getPuntajeObjetivo() const {
    return this->puntajeObjetivo;
}

int TableroTresEnRaya::getPuntosPorAcierto() const {
    return this->puntosPorAcierto;
}

void TableroTresEnRaya::setPuntajeObjetivo(int objetivo) {
    this->puntajeObjetivo = (objetivo >= 200) ? objetivo : 2000;
}

void TableroTresEnRaya::setPuntosPorAcierto(int puntos) {
    this->puntosPorAcierto = (puntos > 0) ? puntos : 200;
}

bool TableroTresEnRaya::alcanzoPuntajeObjetivo() const {
    return this->puntaje >= this->puntajeObjetivo;
}

int TableroTresEnRaya::getCombinacionesTotales() const {
    return this->combinacionesTotales;
}

int TableroTresEnRaya::getTotalAciertosAVL() const {
    return static_cast<int>(this->registroAciertosAVL.size());
}

int TableroTresEnRaya::getComboActual() const {
    return this->comboActual;
}

bool TableroTresEnRaya::esCoordenadaValida(int fila, int columna) const {
    return fila >= 0 && fila < this->filas && columna >= 0 && columna < this->columnas;
}

int TableroTresEnRaya::getFicha(int fila, int columna) const {
    if (!esCoordenadaValida(fila, columna)) {
        return CELDA_VACIA;
    }
    return this->celdas[static_cast<Designar::nat_t>(indiceLineal(fila, columna))];
}

bool TableroTresEnRaya::sonAdyacentes(int f1, int c1, int f2, int c2) const {
    if (!esCoordenadaValida(f1, c1) || !esCoordenadaValida(f2, c2)) {
        return false;
    }
    int distFila = std::abs(f1 - f2);
    int distCol = std::abs(c1 - c2);
    // Adyacencia ortogonal (arriba, abajo, izquierda o derecha): distancia Manhattan == 1
    return (distFila + distCol) == 1;
}

int TableroTresEnRaya::detectarYMarcarCoincidencias(int nivelCombo) {
    this->ultimasCoincidencias.clear();

    // Mascara booleana en DynArray de DeSiGNAR para marcar sin duplicar cruces en L o T
    Designar::DynArray<bool> marcadas;
    int total = this->filas * this->columnas;
    for (int i = 0; i < total; ++i) {
        marcadas.append(false);
    }

    // 1. Escaneo horizontal (filas): buscamos rachas de 3 o mas fichas iguales
    for (int f = 0; f < this->filas; ++f) {
        int c = 0;
        while (c < this->columnas) {
            int tipo = getFicha(f, c);
            if (tipo == CELDA_VACIA) {
                c = c + 1;
                continue;
            }

            int longitud = 1;
            while ((c + longitud) < this->columnas && getFicha(f, c + longitud) == tipo) {
                longitud = longitud + 1;
            }

            if (longitud >= 3) {
                for (int k = 0; k < longitud; ++k) {
                    int idx = indiceLineal(f, c + k);
                    marcadas[static_cast<Designar::nat_t>(idx)] = true;
                }
            }

            c = c + longitud;
        }
    }

    // 2. Escaneo vertical (columnas): buscamos rachas de 3 o mas fichas iguales
    for (int c = 0; c < this->columnas; ++c) {
        int f = 0;
        while (f < this->filas) {
            int tipo = getFicha(f, c);
            if (tipo == CELDA_VACIA) {
                f = f + 1;
                continue;
            }

            int longitud = 1;
            while ((f + longitud) < this->filas && getFicha(f + longitud, c) == tipo) {
                longitud = longitud + 1;
            }

            if (longitud >= 3) {
                for (int k = 0; k < longitud; ++k) {
                    int idx = indiceLineal(f + k, c);
                    marcadas[static_cast<Designar::nat_t>(idx)] = true;
                }
            }

            f = f + longitud;
        }
    }

    // 2B. Escaneo diagonal descendente (\\): buscamos rachas de 3 o mas fichas iguales
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            int tipo = getFicha(f, c);
            if (tipo == CELDA_VACIA) {
                continue;
            }
            if ((f + 2) < this->filas && (c + 2) < this->columnas &&
                getFicha(f + 1, c + 1) == tipo && getFicha(f + 2, c + 2) == tipo) {
                int k = 0;
                while ((f + k) < this->filas && (c + k) < this->columnas &&
                       getFicha(f + k, c + k) == tipo) {
                    int idx = indiceLineal(f + k, c + k);
                    marcadas[static_cast<Designar::nat_t>(idx)] = true;
                    k = k + 1;
                }
            }
        }
    }

    // 2C. Escaneo diagonal ascendente (/): buscamos rachas de 3 o mas fichas iguales
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            int tipo = getFicha(f, c);
            if (tipo == CELDA_VACIA) {
                continue;
            }
            if ((f + 2) < this->filas && (c - 2) >= 0 &&
                getFicha(f + 1, c - 1) == tipo && getFicha(f + 2, c - 2) == tipo) {
                int k = 0;
                while ((f + k) < this->filas && (c - k) >= 0 &&
                       getFicha(f + k, c - k) == tipo) {
                    int idx = indiceLineal(f + k, c - k);
                    marcadas[static_cast<Designar::nat_t>(idx)] = true;
                    k = k + 1;
                }
            }
        }
    }

    // 3. Recolectamos las celdas marcadas en DLList, encolamos sus mini-explosiones
    //    en DynQueue y vaciamos la celda (-1) para que actue la gravedad.
    int eliminadas = 0;
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            int idx = indiceLineal(f, c);
            if (marcadas[static_cast<Designar::nat_t>(idx)]) {
                int tipoOriginal = this->celdas[static_cast<Designar::nat_t>(idx)];
                this->ultimasCoincidencias.append(CoordenadaCelda(f, c));
                this->colaExplosiones.put(EventoExplosion(f, c, tipoOriginal, nivelCombo));
                this->celdas[static_cast<Designar::nat_t>(idx)] = CELDA_VACIA;
                eliminadas = eliminadas + 1;
            }
        }
    }

    if (eliminadas > 0) {
        this->combinacionesTotales = this->combinacionesTotales + 1;
        this->puntaje = this->puntaje + this->puntosPorAcierto;
        this->registroAciertosAVL.insert(RegistroAciertoTresEnRaya(
            this->combinacionesTotales,
            this->puntosPorAcierto,
            this->puntaje,
            eliminadas
        ));
    }

    return eliminadas;
}

bool TableroTresEnRaya::intentarIntercambio(int f1, int c1, int f2, int c2) {
    if (!sonAdyacentes(f1, c1, f2, c2)) {
        return false;
    }

    int idx1 = indiceLineal(f1, c1);
    int idx2 = indiceLineal(f2, c2);

    // Intercambio temporal en el DynArray de DeSiGNAR
    int tmp = this->celdas[static_cast<Designar::nat_t>(idx1)];
    this->celdas[static_cast<Designar::nat_t>(idx1)] = this->celdas[static_cast<Designar::nat_t>(idx2)];
    this->celdas[static_cast<Designar::nat_t>(idx2)] = tmp;

    // Evaluamos si el intercambio genera al menos 3 iguales en fila o columna
    int eliminadas = detectarYMarcarCoincidencias(1);
    if (eliminadas == 0) {
        // Movimiento invalido: revertimos el intercambio
        this->celdas[static_cast<Designar::nat_t>(idx2)] = this->celdas[static_cast<Designar::nat_t>(idx1)];
        this->celdas[static_cast<Designar::nat_t>(idx1)] = tmp;
        this->comboActual = 0;
        return false;
    }

    // Movimiento valido: iniciamos racha de combo y apilamos en DynStack
    this->comboActual = 1;
    this->historialMovimientos.push(MovimientoTablero(f1, c1, f2, c2, eliminadas));
    return true;
}

int TableroTresEnRaya::aplicarGravedadYRelleno() {
    int nuevasFichas = 0;

    // Recorremos cada columna de abajo hacia arriba compactando fichas existentes
    for (int c = 0; c < this->columnas; ++c) {
        int filaEscritura = this->filas - 1;

        for (int f = this->filas - 1; f >= 0; --f) {
            int tipo = getFicha(f, c);
            if (tipo != CELDA_VACIA) {
                this->celdas[static_cast<Designar::nat_t>(indiceLineal(filaEscritura, c))] = tipo;
                filaEscritura = filaEscritura - 1;
            }
        }

        // Rellenamos las celdas vacias que quedaron arriba con fichas nuevas aleatorias
        for (int f = filaEscritura; f >= 0; --f) {
            int nueva = generarTipoAleatorio();
            this->celdas[static_cast<Designar::nat_t>(indiceLineal(f, c))] = nueva;
            nuevasFichas = nuevasFichas + 1;
        }
    }

    return nuevasFichas;
}

bool TableroTresEnRaya::evaluarCascada() {
    int siguienteCombo = this->comboActual + 1;
    int eliminadas = detectarYMarcarCoincidencias(siguienteCombo);
    if (eliminadas > 0) {
        this->comboActual = siguienteCombo;
        return true;
    }
    this->comboActual = 0;
    return false;
}

bool TableroTresEnRaya::tieneMovimientosPosibles() const {
    // Comprobacion ligera: probamos virtualmente cada par adyacente horizontal y vertical
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            // Probar intercambio con el vecino derecho
            if (c + 1 < this->columnas) {
                TableroTresEnRaya copia = *this;
                if (copia.intentarIntercambio(f, c, f, c + 1)) {
                    return true;
                }
            }
            // Probar intercambio con el vecino inferior
            if (f + 1 < this->filas) {
                TableroTresEnRaya copia = *this;
                if (copia.intentarIntercambio(f, c, f + 1, c)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool TableroTresEnRaya::rebarajarSiBloqueado() {
    if (tieneMovimientosPosibles()) {
        return false;
    }

    // Regeneramos las fichas sin crear coincidencias inmediatas
    for (int f = 0; f < this->filas; ++f) {
        for (int c = 0; c < this->columnas; ++c) {
            int tipo = generarTipoAleatorio();
            int intentos = 0;
            while (formaCoincidenciaEnInicializacion(f, c, tipo) && intentos < 20) {
                tipo = (tipo + 1) % this->tiposFicha;
                intentos = intentos + 1;
            }
            this->celdas[static_cast<Designar::nat_t>(indiceLineal(f, c))] = tipo;
        }
    }
    return true;
}

bool TableroTresEnRaya::hayExplosionesPendientes() const {
    return !this->colaExplosiones.is_empty();
}

EventoExplosion TableroTresEnRaya::extraerSiguienteExplosion() {
    if (this->colaExplosiones.is_empty()) {
        return EventoExplosion();
    }
    return this->colaExplosiones.get();
}

const Designar::DLList<CoordenadaCelda>& TableroTresEnRaya::getUltimasCoincidencias() const {
    return this->ultimasCoincidencias;
}

int TableroTresEnRaya::getTotalMovimientos() const {
    return static_cast<int>(this->historialMovimientos.size());
}
