#pragma once
#include "game_scene_default.hpp"

// The city view: float over a province as a town. Open it from the province window, leave with Escape.
namespace city_view {

bool available(sys::state& state, dcon::province_id p); // every province on land: those without a town file get an invented town
void open(sys::state& state, dcon::province_id p);
void close(sys::state& state);

game_scene::scene_properties scene();

void on_mouse_move(sys::state& state, int32_t x, int32_t y);
void on_button(sys::state& state, int32_t button, bool down, int32_t x, int32_t y); // 0 left, 1 right, 2 middle
void on_wheel(sys::state& state, float amount);

} // namespace city_view
