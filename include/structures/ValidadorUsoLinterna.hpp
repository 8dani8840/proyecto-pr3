#ifndef VALIDADOR_USO_LINTERNA_HPP
#define VALIDADOR_USO_LINTERNA_HPP

// ============================================================================
// ValidadorUsoLinterna.hpp
// Modulo de dominio 100% C++17 + DeSiGNAR para validar si la detective puede
// activar el modo `detective_con_linterna` en la habitacion actual.
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::AVLTree<int>:
//        Arbol AVL autobalanceado con los identificadores de habitaciones
//        autorizadas para activar la linterna (ej. habitacion3 -> id 3),
//        con consulta O(log n).
//   2) Designar::DynQueue<std::string>:
//        Cola FIFO de avisos no bloqueantes generados cuando el jugador
//        intenta usar la linterna fuera de la habitacion correspondiente.
// ============================================================================

#include <avltree.hpp>
#include <queue.hpp>
#include <string>

// Resultado de intentar activar la linterna en una habitacion especifica
struct ResultadoValidacionLinterna {
    bool permitido;
    std::string mensaje;

    ResultadoValidacionLinterna();
    ResultadoValidacionLinterna(bool p_permitido, const std::string& p_mensaje);
};

class ValidadorUsoLinterna {
private:
    // Arbol AVL de DeSiGNAR con los IDs de habitaciones donde la linterna se requiere
    Designar::AVLTree<int> habitacionesPermitidasAVL;

    // Cola FIFO de DeSiGNAR con avisos pendientes por mostrar en la interfaz
    Designar::DynQueue<std::string> colaAvisosBloqueo;

    // Mensaje estandar de bloqueo cuando se intenta usar fuera de la sala requerida
    std::string mensajeBloqueo;

    // Mensaje de bloqueo en habitacion3 cuando aun no se ha encontrado `aviso`
    std::string mensajeAvisoFaltante;

public:
    ValidadorUsoLinterna();
    ~ValidadorUsoLinterna() = default;

    // Reinicia las habitaciones autorizadas (por defecto habitacion 3)
    void reiniciarPorDefecto();

    // Registra un ID de habitacion autorizado en el AVLTree en O(log n)
    void registrarHabitacionPermitida(int roomId);

    // Consulta en O(log n) si la habitacion admite `detective_con_linterna`
    bool esHabitacionPermitida(int roomId) const;

    // Valida el uso en `roomId` (y en habitacion3 exige haber hallado `aviso`);
    // si esta bloqueado, encola el aviso en DynQueue.
    ResultadoValidacionLinterna validarUsoEnHabitacion(int roomId, bool avisoEncontradoHab3 = true);

    // Consumo FIFO de avisos pendientes desde Designar::DynQueue
    bool hayAvisoPendiente() const;
    std::string extraerSiguienteAviso();

    std::string getMensajeBloqueo() const;
};

#endif // VALIDADOR_USO_LINTERNA_HPP
