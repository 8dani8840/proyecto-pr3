#ifndef CONTROLADOR_PARPADEO_LINTERNA_HPP
#define CONTROLADOR_PARPADEO_LINTERNA_HPP

// ============================================================================
// ControladorParpadeoLinterna.hpp
// Modulo de dominio en C++17 + DeSiGNAR para gestionar la falla y parpadeo
// intermitente de `detective_con_linterna` en habitacion3 a partir de los
// 10 segundos de uso continuo.
//
// Estructura de DeSiGNAR utilizada (cero std::vector, std::map, arreglos crudos):
//   - Designar::DynArray<SegmentoParpadeo>:
//       Almacena la secuencia irregular de lapsos apagado/encendido que
//       deja al jugador brevemente sin aro de luz (a oscuras) creando una
//       atmosfera tetrica y tensa en los pasillos.
// ============================================================================

#include <array.hpp>

struct SegmentoParpadeo {
    double duracionSegundos;
    bool luzApagada;

    SegmentoParpadeo();
    SegmentoParpadeo(double p_duracion, bool p_luzApagada);
};

class ControladorParpadeoLinterna {
private:
    static constexpr double UMBRAL_INICIO_PARPADEO_SEG = 10.0;

    // Secuencia de parpadeo almacenada exclusivamente en Designar::DynArray
    Designar::DynArray<SegmentoParpadeo> secuenciaParpadeo;

    bool linternaActiva;
    double tiempoAcumuladoEncendida;
    bool faseParpadeoIniciada;
    bool avisoFallaEmitido;
    Designar::nat_t indiceSegmentoActual;
    double tiempoEnSegmentoActual;
    bool apagadaPorParpadeo;

    void inicializarSecuenciaDeSiGNAR();

public:
    ControladorParpadeoLinterna();
    ~ControladorParpadeoLinterna() = default;

    // Reinicia completamente el temporizador y deja la luz estable
    void reiniciar();

    // Activa o desactiva el conteo cuando el jugador equipa detective_con_linterna
    void establecerLinternaActiva(bool activa);

    // Avanza el reloj interno; devuelve true en el frame exacto en que llega a 10s
    bool actualizar(double delta);

    // Indica si en este instante el aro de luz del jugador debe estar apagado
    bool estaApagadaPorParpadeo() const;

    // Indica si ya se superaron los 10 segundos de uso continuo
    bool estaEnFaseParpadeo() const;
    double obtenerTiempoEncendida() const;
};

#endif // CONTROLADOR_PARPADEO_LINTERNA_HPP
