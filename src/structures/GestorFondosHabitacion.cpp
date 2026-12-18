#include "structures/GestorFondosHabitacion.hpp"
#include <cctype>

// ============================================================================
// Implementacion de structs auxiliares con asignaciones explicitas en el cuerpo
// ============================================================================

ConfigFondoHabitacion::ConfigFondoHabitacion() {
    this->roomId = 1;
    this->nombrePrincipal = "habitacion1";
    this->nombreAlias = "";
    this->anchoObjetivo = 1280.0f;
    this->altoObjetivo = 720.0f;
}

ConfigFondoHabitacion::ConfigFondoHabitacion(int p_roomId,
                                             const std::string& p_nombrePrincipal,
                                             const std::string& p_nombreAlias,
                                             float p_anchoObjetivo,
                                             float p_altoObjetivo) {
    this->roomId = p_roomId;
    this->nombrePrincipal = p_nombrePrincipal;
    this->nombreAlias = p_nombreAlias;
    this->anchoObjetivo = p_anchoObjetivo;
    this->altoObjetivo = p_altoObjetivo;
}

RegistroFondoResuelto::RegistroFondoResuelto() {
    this->roomId = 0;
    this->rutaResuelta = "";
    this->anchoImagen = 0.0f;
    this->altoImagen = 0.0f;
    this->anchoMundo = 1280.0f;
    this->altoMundo = 720.0f;
    this->escalaX = 1.0f;
    this->escalaY = 1.0f;
    this->factorCoordX = 1.0f;
    this->factorCoordY = 1.0f;
    this->valido = false;
}

bool RegistroFondoResuelto::operator==(const RegistroFondoResuelto& otro) const {
    return this->roomId == otro.roomId;
}

// ============================================================================
// Implementacion de GestorFondosHabitacion (100% DeSiGNAR)
// ============================================================================

Designar::nat_t GestorFondosHabitacion::hashRegistroFondo(const RegistroFondoResuelto& reg) {
    // Dispersion simple y determinista por roomId
    Designar::nat_t id = static_cast<Designar::nat_t>(reg.roomId >= 0 ? reg.roomId : -reg.roomId);
    return (id * 2654435761u) ^ 0x9e3779b9u;
}

std::string GestorFondosHabitacion::normalizarSinEspaciosMinusculas(const std::string& texto) {
    std::string salida = "";
    for (std::size_t i = 0; i < texto.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(texto[i]);
        if (std::isspace(c) != 0) {
            continue;
        }
        salida.push_back(static_cast<char>(std::tolower(c)));
    }
    return salida;
}

std::string GestorFondosHabitacion::capitalizarPrimeraLetra(const std::string& texto) {
    if (texto.empty()) {
        return "";
    }
    std::string salida = texto;
    salida[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(salida[0])));
    return salida;
}

void GestorFondosHabitacion::agregarSiNoExiste(Designar::DynArray<std::string>& lista,
                                               const std::string& valor) {
    if (valor.empty()) {
        return;
    }
    for (Designar::nat_t i = 0; i < lista.size(); ++i) {
        if (lista[i] == valor) {
            return;
        }
    }
    lista.append(valor);
}

GestorFondosHabitacion::GestorFondosHabitacion()
    : cacheResueltos(11, CmpRegistroFondoResuelto(), &GestorFondosHabitacion::hashRegistroFondo) {
    this->configuraciones.clear();
    this->extensionesSoportadas.clear();
    this->cacheResueltos.clear();

    inicializarExtensiones();
    inicializarConfiguraciones();
}

void GestorFondosHabitacion::inicializarExtensiones() {
    this->extensionesSoportadas.clear();
    // Orden de prioridad de extensiones para fallback robusto en Godot 4.7
    this->extensionesSoportadas.append(".png");
    this->extensionesSoportadas.append(".jpeg");
    this->extensionesSoportadas.append(".jpg");
    this->extensionesSoportadas.append(".webp");
    this->extensionesSoportadas.append(".PNG");
    this->extensionesSoportadas.append(".JPEG");
    this->extensionesSoportadas.append(".JPG");
    this->extensionesSoportadas.append(".WEBP");
}

void GestorFondosHabitacion::inicializarConfiguraciones() {
    this->configuraciones.clear();

    // Insertamos las 5 habitaciones en el AVLTree de DeSiGNAR (O(log n))
    // Todas se encuadran en el espacio logico de 1280x720 para que colisiones,
    // pistas y camara queden 100% sincronizadas sin importar la resolucion real del archivo.
    this->configuraciones.insert(ConfigFondoHabitacion(
        1, "habitacion1", "habitacion_1", ANCHO_BASE_MUNDO, ALTO_BASE_MUNDO));
    this->configuraciones.insert(ConfigFondoHabitacion(
        2, "habitacion2", "biblioteca", ANCHO_BASE_MUNDO, ALTO_BASE_MUNDO));
    this->configuraciones.insert(ConfigFondoHabitacion(
        3, "habitacion3", "pasillos", ANCHO_BASE_MUNDO, ALTO_BASE_MUNDO));
    this->configuraciones.insert(ConfigFondoHabitacion(
        4, "habitacion4", "dormitorio", ANCHO_BASE_MUNDO, ALTO_BASE_MUNDO));
    this->configuraciones.insert(ConfigFondoHabitacion(
        5, "habitacion5", "atico", ANCHO_BASE_MUNDO, ALTO_BASE_MUNDO));
}

const ConfigFondoHabitacion* GestorFondosHabitacion::buscarConfiguracion(int roomId) const {
    ConfigFondoHabitacion clave(roomId, "", "", ANCHO_BASE_MUNDO, ALTO_BASE_MUNDO);
    Designar::AVLTree<ConfigFondoHabitacion, CmpConfigFondoHabitacion>& arbolMutable =
        const_cast<Designar::AVLTree<ConfigFondoHabitacion, CmpConfigFondoHabitacion>&>(
            this->configuraciones);
    return arbolMutable.search(clave);
}

Designar::DynArray<std::string> GestorFondosHabitacion::generarRutasCandidatas(
    int roomId,
    const std::string& rutaPreferida) const {
    Designar::DynArray<std::string> rutas;

    // 1. Si el controlador proporciono una ruta explicita, la probamos primero
    //    y tambien generamos su fallback de extensiones quitando la extension actual.
    if (!rutaPreferida.empty()) {
        agregarSiNoExiste(rutas, rutaPreferida);

        std::size_t ultimoPunto = rutaPreferida.find_last_of('.');
        std::size_t ultimaBarra = rutaPreferida.find_last_of("/\\");
        if (ultimoPunto != std::string::npos &&
            (ultimaBarra == std::string::npos || ultimoPunto > ultimaBarra)) {
            std::string prefijoSinExt = rutaPreferida.substr(0, ultimoPunto);
            for (Designar::nat_t i = 0; i < this->extensionesSoportadas.size(); ++i) {
                agregarSiNoExiste(rutas, prefijoSinExt + this->extensionesSoportadas[i]);
            }
        }
    }

    // 2. Consultamos en el AVLTree los nombres base de la habitacion (1..5)
    Designar::DynArray<std::string> nombresBase;
    const ConfigFondoHabitacion* cfg = buscarConfiguracion(roomId);
    if (cfg != nullptr) {
        std::string principalNorm = normalizarSinEspaciosMinusculas(cfg->nombrePrincipal);
        agregarSiNoExiste(nombresBase, principalNorm);
        agregarSiNoExiste(nombresBase, capitalizarPrimeraLetra(principalNorm));

        if (!cfg->nombreAlias.empty()) {
            std::string aliasNorm = normalizarSinEspaciosMinusculas(cfg->nombreAlias);
            agregarSiNoExiste(nombresBase, aliasNorm);
            agregarSiNoExiste(nombresBase, capitalizarPrimeraLetra(aliasNorm));
        }
    } else if (roomId >= 1) {
        std::string generico = "habitacion" + std::to_string(roomId);
        agregarSiNoExiste(nombresBase, generico);
        agregarSiNoExiste(nombresBase, capitalizarPrimeraLetra(generico));
    }

    // 3. Combinamos cada nombre base con todas las extensiones soportadas en res://assets/
    const std::string prefijoAssets = "res://assets/";
    for (Designar::nat_t n = 0; n < nombresBase.size(); ++n) {
        for (Designar::nat_t e = 0; e < this->extensionesSoportadas.size(); ++e) {
            agregarSiNoExiste(rutas, prefijoAssets + nombresBase[n] + this->extensionesSoportadas[e]);
        }
    }

    return rutas;
}

RegistroFondoResuelto GestorFondosHabitacion::calcularEncuadreYRegistrar(
    int roomId,
    const std::string& rutaResuelta,
    float anchoImagen,
    float altoImagen,
    float anchoObjetivo,
    float altoObjetivo) {
    RegistroFondoResuelto reg;
    reg.roomId = roomId;
    reg.rutaResuelta = rutaResuelta;
    reg.anchoImagen = anchoImagen;
    reg.altoImagen = altoImagen;
    reg.anchoMundo = (anchoObjetivo > 0.0f) ? anchoObjetivo : ANCHO_BASE_MUNDO;
    reg.altoMundo = (altoObjetivo > 0.0f) ? altoObjetivo : ALTO_BASE_MUNDO;

    if (anchoImagen > 0.0f && altoImagen > 0.0f) {
        // Escalamos el sprite de fondo para encajar exactamente en el viewport logico
        // de la habitacion (1280x720), evitando que imagenes de alta resolucion
        // (ej. 2692x1504 o 3067x1312) se vean gigantes o recortadas en pantalla.
        reg.escalaX = reg.anchoMundo / anchoImagen;
        reg.escalaY = reg.altoMundo / altoImagen;
        reg.factorCoordX = reg.anchoMundo / ANCHO_BASE_MUNDO;
        reg.factorCoordY = reg.altoMundo / ALTO_BASE_MUNDO;
        reg.valido = true;
    } else {
        reg.escalaX = 1.0f;
        reg.escalaY = 1.0f;
        reg.factorCoordX = 1.0f;
        reg.factorCoordY = 1.0f;
        reg.valido = false;
    }

    // Guardamos o actualizamos en la Tabla Hash O(1) de DeSiGNAR
    RegistroFondoResuelto* existente = this->cacheResueltos.search(reg);
    if (existente != nullptr) {
        *existente = reg;
    } else {
        this->cacheResueltos.insert(reg);
    }

    return reg;
}

const RegistroFondoResuelto* GestorFondosHabitacion::obtenerFondoResuelto(int roomId) const {
    RegistroFondoResuelto clave;
    clave.roomId = roomId;
    Designar::SeparateChainingHashTable<RegistroFondoResuelto, CmpRegistroFondoResuelto>& tablaMutable =
        const_cast<Designar::SeparateChainingHashTable<RegistroFondoResuelto, CmpRegistroFondoResuelto>&>(
            this->cacheResueltos);
    return tablaMutable.search(clave);
}
