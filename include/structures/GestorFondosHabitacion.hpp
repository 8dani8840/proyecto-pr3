#ifndef GESTOR_FONDOS_HABITACION_HPP
#define GESTOR_FONDOS_HABITACION_HPP

// ============================================================================
// GestorFondosHabitacion.hpp
// Modulo de dominio en C++17 + DeSiGNAR encargado de:
//   1) Centralizar los nombres base y alias de los fondos de habitacion1..5
//      (incluyendo "biblioteca" como respaldo de habitacion2 y ".jpeg" para
//      habitacion5) en un Designar::AVLTree (busqueda O(log n) por room_id).
//   2) Generar dinamicamente la lista ordenada de rutas candidatas con
//      fallback de extensiones (.png, .jpg, .jpeg, .webp y variantes en
//      minusculas/mayusculas/sin espacios) usando Designar::DynArray<std::string>.
//   3) Calcular la escala exacta de encuadre para el viewport base (1280x720)
//      sin que la habitacion se vea "gigante" ni recortada, registrando el
//      resultado en una Designar::SeparateChainingHashTable O(1).
//
// CERO contenedores de la STL para colecciones de dominio (sin std::vector,
// sin std::map, sin std::set, sin arreglos crudos).
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <string>

// Configuracion de nombres base y dimensiones objetivo para una habitacion (1..5)
struct ConfigFondoHabitacion {
    int roomId;
    std::string nombrePrincipal;
    std::string nombreAlias;
    float anchoObjetivo;
    float altoObjetivo;

    ConfigFondoHabitacion();
    ConfigFondoHabitacion(int p_roomId,
                          const std::string& p_nombrePrincipal,
                          const std::string& p_nombreAlias,
                          float p_anchoObjetivo,
                          float p_altoObjetivo);
};

// Comparador estricto para Designar::AVLTree<ConfigFondoHabitacion>
struct CmpConfigFondoHabitacion {
    bool operator()(const ConfigFondoHabitacion& a, const ConfigFondoHabitacion& b) const {
        return a.roomId < b.roomId;
    }
};

// Resultado geometrico calculado al cargar la textura real desde assets/
struct RegistroFondoResuelto {
    int roomId;
    std::string rutaResuelta;
    float anchoImagen;
    float altoImagen;
    float anchoMundo;
    float altoMundo;
    float escalaX;
    float escalaY;
    float factorCoordX;
    float factorCoordY;
    bool valido;

    RegistroFondoResuelto();
    bool operator==(const RegistroFondoResuelto& otro) const;
};

struct CmpRegistroFondoResuelto {
    bool operator()(const RegistroFondoResuelto& a, const RegistroFondoResuelto& b) const {
        return a.roomId == b.roomId;
    }
};

class GestorFondosHabitacion {
private:
    static constexpr float ANCHO_BASE_MUNDO = 1280.0f;
    static constexpr float ALTO_BASE_MUNDO = 720.0f;

    // Arbol AVL (DeSiGNAR): catalogo balanceado de habitaciones 1..5
    Designar::AVLTree<ConfigFondoHabitacion, CmpConfigFondoHabitacion> configuraciones;

    // Arreglo dinamico (DeSiGNAR): extensiones soportadas para fallback seguro
    Designar::DynArray<std::string> extensionesSoportadas;

    // Tabla Hash (DeSiGNAR): cache O(1) de fondos ya resueltos y sus escalas
    Designar::SeparateChainingHashTable<RegistroFondoResuelto, CmpRegistroFondoResuelto> cacheResueltos;

    static Designar::nat_t hashRegistroFondo(const RegistroFondoResuelto& reg);
    static std::string normalizarSinEspaciosMinusculas(const std::string& texto);
    static std::string capitalizarPrimeraLetra(const std::string& texto);
    static void agregarSiNoExiste(Designar::DynArray<std::string>& lista, const std::string& valor);

    void inicializarConfiguraciones();
    void inicializarExtensiones();

public:
    GestorFondosHabitacion();
    ~GestorFondosHabitacion() = default;

    // Consulta O(log n) en AVLTree la configuracion de la habitacion (1..5)
    const ConfigFondoHabitacion* buscarConfiguracion(int roomId) const;

    // Genera en un Designar::DynArray todas las rutas candidatas en res://assets/
    // para la habitacion indicada (con fallback de extensiones y nombres).
    Designar::DynArray<std::string> generarRutasCandidatas(
        int roomId,
        const std::string& rutaPreferida = ""
    ) const;

    // Calcula la escala exacta para encuadrar la imagen real (anchoImg x altoImg)
    // en el espacio logico de la habitacion (1280 x 720 por defecto) sin zoom excesivo.
    RegistroFondoResuelto calcularEncuadreYRegistrar(
        int roomId,
        const std::string& rutaResuelta,
        float anchoImagen,
        float altoImagen,
        float anchoObjetivo = ANCHO_BASE_MUNDO,
        float altoObjetivo = ALTO_BASE_MUNDO
    );

    // Consulta O(1) en SeparateChainingHashTable el ultimo encuadre calculado
    const RegistroFondoResuelto* obtenerFondoResuelto(int roomId) const;
};

#endif // GESTOR_FONDOS_HABITACION_HPP
