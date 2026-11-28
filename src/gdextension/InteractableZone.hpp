#ifndef INTERACTABLE_ZONE_HPP
#define INTERACTABLE_ZONE_HPP

// InteractableZone.hpp — Zona Area2D en el mapa de la mansión enlazada a GestorInteractuables (C++ / DeSiGNAR)
#include <godot_cpp/classes/area2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

class InteractableZone : public godot::Area2D {
    GDCLASS(InteractableZone, godot::Area2D)

private:
    godot::String object_id;
    godot::String custom_prompt;

protected:
    static void _bind_methods();

public:
    InteractableZone() = default;
    ~InteractableZone() override = default;

    void set_object_id(const godot::String& p_id);
    godot::String get_object_id() const;

    void set_custom_prompt(const godot::String& p_prompt);
    godot::String get_custom_prompt() const;
};

#endif // INTERACTABLE_ZONE_HPP
