#ifndef ESTILIZADOR_BOTON_SIGUIENTE_HPP
#define ESTILIZADOR_BOTON_SIGUIENTE_HPP

// ============================================================================
// EstilizadorBotonSiguiente.hpp
// Modulo reutilizable en C++17 + DeSiGNAR para Godot 4.7 que gestiona el boton
// "Siguiente habitacion" en las escenas de habitacion (Habitacion1..5):
//   1) Garantiza que el boton aparezca UNICAMENTE anclado en la esquina
//      inferior derecha de la pantalla (reparentandolo al HUD si en una escena
//      antigua quedo dentro de la barra superior, sin duplicarlo).
//   2) Aplica un estilo oscuro y tetrico acorde a la atmosfera del misterio
//      (negro/carbon y vino apagado, borde sobrio marcado, sombra profunda y
//      texto claro legible, sin colores chillones ni emojis).
//   3) Lo mantiene oculto y deshabilitado hasta que se cumpla la condicion
//      estricta de haber recolectado todas las pistas de la sala actual.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - Designar::AVLTree<PerfilEstiloBoton, CmpPerfilEstiloBoton>:
//       Almacena en O(log n) los perfiles visuales ("normal", "hover", "pressed").
//   - Designar::DynArray<std::string>:
//       Lista ordenada de estados de tema de Godot a aplicar sobre el boton.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <godot_cpp/classes/base_button.hpp>
#include <godot_cpp/classes/button.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
#include <godot_cpp/variant/color.hpp>
#include <string>

struct PerfilEstiloBoton {
    std::string estado;
    float bgR;
    float bgG;
    float bgB;
    float bgA;
    float bordeR;
    float bordeG;
    float bordeB;
    float bordeA;
    int grosorBorde;

    PerfilEstiloBoton();
    PerfilEstiloBoton(const std::string& p_estado,
                      float p_bgR, float p_bgG, float p_bgB, float p_bgA,
                      float p_bR, float p_bG, float p_bB, float p_bA,
                      int p_grosor);
};

struct CmpPerfilEstiloBoton {
    bool operator()(const PerfilEstiloBoton& a, const PerfilEstiloBoton& b) const {
        return a.estado < b.estado;
    }
};

class EstilizadorBotonSiguiente {
private:
    // Arbol AVL (DeSiGNAR): perfiles visuales oscuros y tetricos (normal/hover/pressed)
    Designar::AVLTree<PerfilEstiloBoton, CmpPerfilEstiloBoton> perfilesEstilo;

    // Arreglo dinamico (DeSiGNAR): estados de StyleBox que se inyectan en Godot
    Designar::DynArray<std::string> estadosTema;

    double tiempoPulso;
    float velocidadPulso;
    bool configurado;

    void inicializarPerfilesDeSiGNAR();
    const PerfilEstiloBoton* buscarPerfil(const std::string& estado) const;
    godot::Ref<godot::StyleBoxFlat> construirStyleBox(const PerfilEstiloBoton& perfil) const;

public:
    EstilizadorBotonSiguiente();
    ~EstilizadorBotonSiguiente() = default;

    // Reubica (si estaba en TopBar) y ancla el boton EXCLUSIVAMENTE en la
    // esquina inferior derecha, aplicando estilo oscuro/tetrico y ocultandolo al inicio.
    void configurar_en_esquina_inferior_derecha(godot::BaseButton* boton,
                                                godot::Node* contenedor_hud = nullptr);

    // Controla visibilidad/habilitacion estricta y reinicia la fase del pulso al aparecer.
    void actualizar_visibilidad(godot::BaseButton* boton, bool visible_y_habilitado);

    // Aplica un pulso atmosferico sutil cada fotograma mientras el boton esta visible.
    void actualizar_pulso(godot::BaseButton* boton, double delta);
};

#endif // ESTILIZADOR_BOTON_SIGUIENTE_HPP
