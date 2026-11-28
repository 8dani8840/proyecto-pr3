#include "InteractableZone.hpp"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void InteractableZone::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_object_id", "id"), &InteractableZone::set_object_id);
    ClassDB::bind_method(D_METHOD("get_object_id"), &InteractableZone::get_object_id);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "object_id"), "set_object_id", "get_object_id");

    ClassDB::bind_method(D_METHOD("set_custom_prompt", "prompt"), &InteractableZone::set_custom_prompt);
    ClassDB::bind_method(D_METHOD("get_custom_prompt"), &InteractableZone::get_custom_prompt);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "custom_prompt"), "set_custom_prompt", "get_custom_prompt");
}

void InteractableZone::set_object_id(const godot::String& p_id) {
    object_id = p_id;
}

godot::String InteractableZone::get_object_id() const {
    return object_id;
}

void InteractableZone::set_custom_prompt(const godot::String& p_prompt) {
    custom_prompt = p_prompt;
}

godot::String InteractableZone::get_custom_prompt() const {
    return custom_prompt;
}
