#include "structures/MapaPasillosHab3.hpp"
#include <cmath>

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas
// ============================================================================

RectParedHab3::RectParedHab3() {
    this->id = "";
    this->x = 0.0f;
    this->y = 0.0f;
    this->ancho = 0.0f;
    this->alto = 0.0f;
}

RectParedHab3::RectParedHab3(const std::string& idPared, float posX, float posY, float w, float h) {
    this->id = idPared;
    this->x = posX;
    this->y = posY;
    this->ancho = w;
    this->alto = h;
}

float RectParedHab3::centroX() const {
    return this->x + (this->ancho * 0.5f);
}

float RectParedHab3::centroY() const {
    return this->y + (this->alto * 0.5f);
}

bool RectParedHab3::contienePuntoConMargen(float px, float py, float margen) const {
    return (px >= (this->x - margen)) &&
           (px <= (this->x + this->ancho + margen)) &&
           (py >= (this->y - margen)) &&
           (py <= (this->y + this->alto + margen));
}

ZonaPasilloHab3::ZonaPasilloHab3() {
    this->clave = "";
    this->x = 0.0f;
    this->y = 0.0f;
    this->descripcion = "";
}

ZonaPasilloHab3::ZonaPasilloHab3(const std::string& idZona, float posX, float posY, const std::string& desc) {
    this->clave = idZona;
    this->x = posX;
    this->y = posY;
    this->descripcion = desc;
}

CeldaGridHab3::CeldaGridHab3() {
    this->col = 0;
    this->fila = 0;
}

CeldaGridHab3::CeldaGridHab3(int c, int f) {
    this->col = c;
    this->fila = f;
}

Punto2DHab3::Punto2DHab3() {
    this->x = 0.0f;
    this->y = 0.0f;
}

Punto2DHab3::Punto2DHab3(float px, float py) {
    this->x = px;
    this->y = py;
}

// ============================================================================
// Implementacion de MapaPasillosHab3 (DynArray + AVLTree + DynQueue DeSiGNAR)
// ============================================================================

MapaPasillosHab3::MapaPasillosHab3() {
    this->paredes.clear();
    this->zonasClave.clear();
    this->rejillaTransitable.clear();

    inicializarParedes();
    inicializarZonasClave();
    construirRejillaTransitable();
}

void MapaPasillosHab3::inicializarParedes() {
    this->paredes.clear();

    // ------------------------------------------------------------------------
    // 1. Muros perimetrales exteriores de habitacion3.png (1280 x 720)
    //    Sincronizados al pixel con Habitacion3.tscn para cubrir por completo
    //    el muro superior de ladrillo, el borde inferior y los laterales,
    //    dejando unicamente el piso transitable libre.
    // ------------------------------------------------------------------------
    this->paredes.append(RectParedHab3("borde_superior",     0.0f,   0.0f, 1280.0f,  88.0f));
    this->paredes.append(RectParedHab3("borde_inferior",     0.0f, 696.0f, 1280.0f,  24.0f));
    this->paredes.append(RectParedHab3("borde_izquierdo",    0.0f,   0.0f,   40.0f, 720.0f));
    this->paredes.append(RectParedHab3("borde_derecho",   1240.0f,   0.0f,   40.0f, 720.0f));

    // ------------------------------------------------------------------------
    // 2. Bloques de muros interiores calibrados exactamente sobre el cuerpo y
    //    frente visual de ladrillo de habitacion3.png (almacenados en
    //    Designar::DynArray<RectParedHab3> y replicados en Habitacion3.tscn).
    //    Impiden que la detective suba o atraviese muros sin bloquear pasillos.
    // ------------------------------------------------------------------------

    // Cuadrante superior izquierdo (galeria superior + pilares + muro en L)
    this->paredes.append(RectParedHab3("muro_sup_izq_horiz",     88.0f, 127.0f, 528.0f,  96.0f));
    this->paredes.append(RectParedHab3("muro_sup_izq_pata_izq",  89.0f, 220.0f, 125.0f, 119.0f));
    this->paredes.append(RectParedHab3("muro_sup_izq_pata_der", 515.0f, 225.0f, 102.0f, 112.0f));
    this->paredes.append(RectParedHab3("muro_med_izq_horiz",    277.0f, 268.0f, 172.0f,  69.0f));
    this->paredes.append(RectParedHab3("muro_med_izq_vert",     381.0f, 327.0f,  70.0f,  78.0f));

    // Cuadrante superior centro-derecha
    this->paredes.append(RectParedHab3("muro_sup_centro_horiz", 672.0f, 129.0f, 228.0f, 102.0f));
    this->paredes.append(RectParedHab3("muro_sup_centro_pata",  672.0f, 222.0f,  99.0f, 115.0f));

    // Cuadrante superior derecho
    this->paredes.append(RectParedHab3("muro_sup_der_horiz",    961.0f, 125.0f, 228.0f,  95.0f));
    this->paredes.append(RectParedHab3("muro_sup_der_pata",    1084.0f, 225.0f, 105.0f, 110.0f));
    this->paredes.append(RectParedHab3("muro_med_der_horiz",    834.0f, 270.0f, 182.0f,  85.0f));
    this->paredes.append(RectParedHab3("muro_med_der_vert",     901.0f, 345.0f,  64.0f,  60.0f));

    // Cuadrante inferior izquierdo (pasillos horizontales y retorno)
    this->paredes.append(RectParedHab3("muro_inf_izq_sup_a",     89.0f, 383.0f, 202.0f, 100.0f));
    this->paredes.append(RectParedHab3("muro_inf_izq_vert",      91.0f, 473.0f,  64.0f,  80.0f));
    this->paredes.append(RectParedHab3("muro_inf_izq_sup_b",    341.0f, 388.0f, 270.0f,  95.0f));
    this->paredes.append(RectParedHab3("muro_inf_izq_base",      91.0f, 536.0f, 520.0f, 112.0f));

    // Cuadrante inferior derecho (ajustado a los pasillos y puertas de habitacion3.png)
    this->paredes.append(RectParedHab3("muro_inf_der_sup",      669.0f, 386.0f, 526.0f, 101.0f));
    this->paredes.append(RectParedHab3("muro_inf_der_vert",    1131.0f, 473.0f,  61.0f,  80.0f));
    this->paredes.append(RectParedHab3("muro_inf_der_base_a",   669.0f, 537.0f, 296.0f, 104.0f));
    this->paredes.append(RectParedHab3("muro_inf_der_base_b",  1019.0f, 539.0f, 177.0f, 102.0f));
}

void MapaPasillosHab3::inicializarZonasClave() {
    this->zonasClave.clear();

    // Todas las zonas clave se almacenan en Designar::AVLTree para consulta O(log n)
    // y estan ubicadas exactamente en el centro de los pasillos transitables.
    this->zonasClave.insert(ZonaPasilloHab3(
        "spawn_jugador", 64.0f, 668.0f, "Entrada inferior izquierda del pasillo."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "spawn_mounstruo", 64.0f, 668.0f, "Punto de aparicion inicial de mounstruo detras del jugador."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "aviso_oculto", 316.0f, 362.0f, "Pasillo central izquierdo donde yace el aviso oculto."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_damian_reloj", 1216.0f, 110.0f, "Esquina superior derecha para el reloj (Damian)."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_alice_instantanea", 1216.0f, 668.0f, "Pasillo inferior derecho para la instantanea (Alice)."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_alice_guante", 928.0f, 110.0f, "Pasillo superior derecho para el Guante oculto (Alice)."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_kael_llave", 316.0f, 110.0f, "Pasillo superior izquierdo para la llave con minijuego memory (Kael)."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_damian_perfume", 928.0f, 668.0f, "Pasillo inferior derecho para el perfume (Damian)."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_huellas", 640.0f, 504.0f, "Pasillo vertical central inferior donde se ocultan las huellas (Damian y Kael)."));
    this->zonasClave.insert(ZonaPasilloHab3(
        "pista_cinta", 640.0f, 260.0f, "Pasillo vertical central donde se oculta la cinta de cabello (Kael o Alice)."));
}

void MapaPasillosHab3::construirRejillaTransitable() {
    int totalCeldas = COLUMNAS * FILAS;
    this->rejillaTransitable.clear();
    for (int i = 0; i < totalCeldas; ++i) {
        this->rejillaTransitable.append(1);
    }

    // Marcamos como no transitable (0) cualquier celda cuyo centro choque con un muro
    for (int fila = 0; fila < FILAS; ++fila) {
        for (int col = 0; col < COLUMNAS; ++col) {
            Punto2DHab3 centro = celdaAMundo(col, fila);
            bool libre = esPosicionTransitable(centro.x, centro.y, MARGEN_REJILLA_ENTIDAD);
            this->rejillaTransitable[static_cast<Designar::nat_t>(indiceCelda(col, fila))] = libre ? 1 : 0;
        }
    }
}

int MapaPasillosHab3::indiceCelda(int col, int fila) const {
    return (fila * COLUMNAS) + col;
}

bool MapaPasillosHab3::esCeldaValida(int col, int fila) const {
    return (col >= 0 && col < COLUMNAS && fila >= 0 && fila < FILAS);
}

CeldaGridHab3 MapaPasillosHab3::mundoACelda(float x, float y) const {
    int col = static_cast<int>(x / static_cast<float>(TAM_CELDA));
    int fila = static_cast<int>(y / static_cast<float>(TAM_CELDA));
    if (col < 0) col = 0;
    if (col >= COLUMNAS) col = COLUMNAS - 1;
    if (fila < 0) fila = 0;
    if (fila >= FILAS) fila = FILAS - 1;
    return CeldaGridHab3(col, fila);
}

Punto2DHab3 MapaPasillosHab3::celdaAMundo(int col, int fila) const {
    float px = (static_cast<float>(col) + 0.5f) * static_cast<float>(TAM_CELDA);
    float py = (static_cast<float>(fila) + 0.5f) * static_cast<float>(TAM_CELDA);
    return Punto2DHab3(px, py);
}

CeldaGridHab3 MapaPasillosHab3::buscarCeldaLibreCercana(CeldaGridHab3 origen) const {
    if (this->rejillaTransitable[static_cast<Designar::nat_t>(indiceCelda(origen.col, origen.fila))] == 1) {
        return origen;
    }

    // Busqueda radial pequeña para proyectar una posicion pegada a un muro hacia el pasillo
    for (int radio = 1; radio <= 4; ++radio) {
        for (int df = -radio; df <= radio; ++df) {
            for (int dc = -radio; dc <= radio; ++dc) {
                int nc = origen.col + dc;
                int nf = origen.fila + df;
                if (esCeldaValida(nc, nf) &&
                    this->rejillaTransitable[static_cast<Designar::nat_t>(indiceCelda(nc, nf))] == 1) {
                    return CeldaGridHab3(nc, nf);
                }
            }
        }
    }
    return origen;
}

const Designar::DynArray<RectParedHab3>& MapaPasillosHab3::obtenerParedes() const {
    return this->paredes;
}

const ZonaPasilloHab3* MapaPasillosHab3::buscarZonaClave(const std::string& clave) const {
    if (clave.empty()) {
        return nullptr;
    }
    ZonaPasilloHab3 busqueda(clave, 0.0f, 0.0f, "");
    Designar::AVLTree<ZonaPasilloHab3, CmpZonaPasilloHab3>& arbolMutable =
        const_cast<Designar::AVLTree<ZonaPasilloHab3, CmpZonaPasilloHab3>&>(this->zonasClave);
    return arbolMutable.search(busqueda);
}

bool MapaPasillosHab3::esPosicionTransitable(float x, float y, float margen) const {
    if (x < margen || x > (ANCHO_MUNDO - margen) || y < margen || y > (ALTO_MUNDO - margen)) {
        return false;
    }

    for (Designar::nat_t i = 0; i < this->paredes.size(); ++i) {
        if (this->paredes[i].contienePuntoConMargen(x, y, margen)) {
            return false;
        }
    }
    return true;
}

bool MapaPasillosHab3::tieneLineaDirectaSinMuros(float x1, float y1,
                                                 float x2, float y2,
                                                 float margen) const {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dist = std::sqrt((dx * dx) + (dy * dy));
    if (dist <= 1.0f) {
        return true;
    }

    // Muestreamos cada 8 pixeles a lo largo del segmento validando contra
    // todos los muros del Designar::DynArray<RectParedHab3>.
    int pasos = static_cast<int>(dist / 8.0f) + 1;
    for (int i = 1; i < pasos; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(pasos);
        float px = x1 + (dx * t);
        float py = y1 + (dy * t);
        if (!esPosicionTransitable(px, py, margen)) {
            return false;
        }
    }
    return true;
}

Punto2DHab3 MapaPasillosHab3::obtenerCentroCeldaLibreCercana(float x, float y) const {
    CeldaGridHab3 libre = buscarCeldaLibreCercana(mundoACelda(x, y));
    return celdaAMundo(libre.col, libre.fila);
}

Punto2DHab3 MapaPasillosHab3::calcularSiguientePasoBFS(float origenX, float origenY,
                                                       float destinoX, float destinoY) const {
    CeldaGridHab3 inicio = buscarCeldaLibreCercana(mundoACelda(origenX, origenY));
    CeldaGridHab3 meta = buscarCeldaLibreCercana(mundoACelda(destinoX, destinoY));

    int idxInicio = indiceCelda(inicio.col, inicio.fila);
    int idxMeta = indiceCelda(meta.col, meta.fila);
    if (idxInicio == idxMeta) {
        return Punto2DHab3(destinoX, destinoY);
    }

    int totalCeldas = COLUMNAS * FILAS;
    // Arreglos DeSiGNAR (cero std::vector) para rastrear padres y visitados en BFS
    Designar::DynArray<int> padre;
    for (int i = 0; i < totalCeldas; ++i) {
        padre.append(-1);
    }

    // Cola FIFO de DeSiGNAR para explorar los pasillos por niveles
    Designar::DynQueue<CeldaGridHab3> cola;
    cola.put(inicio);
    padre[static_cast<Designar::nat_t>(idxInicio)] = idxInicio;

    const int dCol[4] = {1, -1, 0, 0};
    const int dFila[4] = {0, 0, 1, -1};
    bool encontrado = false;

    while (!cola.is_empty()) {
        CeldaGridHab3 actual = cola.get();
        int idxActual = indiceCelda(actual.col, actual.fila);
        if (idxActual == idxMeta) {
            encontrado = true;
            break;
        }

        for (int dir = 0; dir < 4; ++dir) {
            int nc = actual.col + dCol[dir];
            int nf = actual.fila + dFila[dir];
            if (!esCeldaValida(nc, nf)) {
                continue;
            }
            int idxVecino = indiceCelda(nc, nf);
            if (this->rejillaTransitable[static_cast<Designar::nat_t>(idxVecino)] == 0) {
                continue;
            }
            if (padre[static_cast<Designar::nat_t>(idxVecino)] != -1) {
                continue;
            }
            padre[static_cast<Designar::nat_t>(idxVecino)] = idxActual;
            cola.put(CeldaGridHab3(nc, nf));
        }
    }

    if (!encontrado) {
        return Punto2DHab3(destinoX, destinoY);
    }

    // Retrocedemos desde la meta hasta encontrar el primer paso inmediato desde `inicio`
    int cursor = idxMeta;
    int pasoSiguiente = idxMeta;
    while (cursor != idxInicio && padre[static_cast<Designar::nat_t>(cursor)] != -1) {
        pasoSiguiente = cursor;
        cursor = padre[static_cast<Designar::nat_t>(cursor)];
    }

    int colPaso = pasoSiguiente % COLUMNAS;
    int filaPaso = pasoSiguiente / COLUMNAS;
    return celdaAMundo(colPaso, filaPaso);
}
