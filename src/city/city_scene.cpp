#include "city_scene.hpp"
#include "city_gl.hpp"
#include "system_state.hpp"
#include "demographics.hpp"
#include "game_scene.hpp"
#include "gui_element_types.hpp"
#include "map_modes.hpp"
#include "opengl_wrapper.hpp"
#include "simple_fs.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>

namespace city_view {

namespace {

struct view_state {
	renderer gl;
	dcon::province_id province;
	int32_t loaded_id = -1;
	camera now, aim;
	look town;
	bool held[3] = {false, false, false};
	int32_t mx = 0, my = 0;
	bool forward = false, backward = false, left = false, right = false, turn_left = false, turn_right = false;
	std::chrono::steady_clock::time_point last;
	std::unique_ptr<ui::container_base> root;
};
view_state v;

std::optional<simple_fs::file> town_file(sys::state& state, int32_t id, char const* ending) {
	auto folder = simple_fs::open_directory(simple_fs::open_directory(simple_fs::get_root(state.common_fs), NATIVE("assets")), NATIVE("city"));
	return simple_fs::open_file(folder, simple_fs::utf8_to_native(std::to_string(id) + ending));
}

// Townspeople against the year the real Copenhagen had that many (census, 1801 to 1930)
float year_of(float people) {
	static constexpr float t[][2] = {{80000.f, 1770.f}, {100975.f, 1801.f}, {120819.f, 1840.f}, {155143.f, 1860.f}, {181291.f, 1870.f}, {234850.f, 1880.f}, {312859.f, 1890.f}, {378235.f, 1901.f}, {462161.f, 1911.f}, {561344.f, 1921.f}, {617069.f, 1930.f}, {700000.f, 1937.f}};
	if(people <= t[0][0])
		return t[0][1];
	for(size_t i = 1; i < std::size(t); ++i) {
		if(people <= t[i][0])
			return t[i - 1][1] + (t[i][1] - t[i - 1][1]) * (people - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
	}
	return 1937.f;
}

// Everyone who doesn't work the land. A pop counts grown men, so four times that gives the people in town.
float townspeople(sys::state& state, dcon::province_id p) {
	auto n = state.world.province_get_demographics(p, demographics::total);
	for(auto t : {state.culture_definitions.farmers, state.culture_definitions.laborers, state.culture_definitions.slaves}) {
		if(t)
			n -= state.world.province_get_demographics(p, demographics::to_key(state, t));
	}
	return std::max(0.f, n * 4.f);
}

void render(sys::state& state) {
	auto t = std::chrono::steady_clock::now();
	float dt = std::clamp(std::chrono::duration<float>(t - v.last).count(), 0.f, .1f);
	v.last = t;
	v.town.time += dt;

	float fx = float(v.right) - float(v.left), fy = float(v.forward) - float(v.backward), speed = v.aim.distance * .8f * dt;
	v.aim.heading += (float(v.turn_right) - float(v.turn_left)) * dt * 1.1f;
	v.aim.x += (std::cos(v.aim.heading) * fx + std::sin(v.aim.heading) * fy) * speed;
	v.aim.y += (std::cos(v.aim.heading) * fy - std::sin(v.aim.heading) * fx) * speed;
	v.aim.x = std::clamp(v.aim.x, -3100.f, 3100.f);
	v.aim.y = std::clamp(v.aim.y, -3100.f, 3100.f);
	v.aim.distance = std::clamp(v.aim.distance, 70.f, 5200.f);
	v.aim.pitch = std::clamp(v.aim.pitch, .07f, 1.45f);
	float k = 1.f - std::exp(-dt * 4.5f);
	for(auto m : {&camera::x, &camera::y, &camera::distance, &camera::heading, &camera::pitch})
		v.now.*m += (v.aim.*m - v.now.*m) * k;

	// the town follows the province while the game runs
	float year = year_of(townspeople(state, v.province));
	float walls = state.world.province_get_building_level(v.province, uint8_t(economy::province_building_type::fort)) > 0 ? 1.f : 0.f;
	float g = 1.f - std::exp(-dt * 2.2f);
	v.town.year += (year - v.town.year) * g;
	v.town.walls += (walls - v.town.walls) * g;

	GLint target = 0;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &target);
	v.gl.draw(state.x_size, state.y_size, v.now, v.town, GLuint(target));
}

void keys(sys::virtual_key k, bool down) {
	switch(k) {
	case sys::virtual_key::W: case sys::virtual_key::UP: v.forward = down; break;
	case sys::virtual_key::S: case sys::virtual_key::DOWN: v.backward = down; break;
	case sys::virtual_key::A: case sys::virtual_key::LEFT: v.left = down; break;
	case sys::virtual_key::D: case sys::virtual_key::RIGHT: v.right = down; break;
	case sys::virtual_key::Q: v.turn_left = down; break;
	case sys::virtual_key::E: v.turn_right = down; break;
	default: break;
	}
}

} // namespace

bool available(sys::state& state, dcon::province_id p) {
	return p && bool(town_file(state, int32_t(state.world.province_get_provid(p)), ".city"));
}

void open(sys::state& state, dcon::province_id p) {
	auto id = int32_t(state.world.province_get_provid(p));
	if(!v.gl.ready() || v.loaded_id != id) {
		auto town = town_file(state, id, ".city");
		auto land = town_file(state, id, "_land.png"), built = town_file(state, id, "_town.png"), mask = town_file(state, id, "_mask.png"), far_land = town_file(state, id, "_far.png");
		if(!town || !land || !built || !mask || !far_land) {
			state.console_log("City view: some files for province " + std::to_string(id) + " are missing from assets/city");
			return;
		}
		auto a = ogl::load_stb_image(*land), b = ogl::load_stb_image(*built), c = ogl::load_stb_image(*mask), d = ogl::load_stb_image(*far_land);
		auto pic = [](ogl::image const& i) { return picture{i.data, i.size_x, i.size_y}; };
		auto content = simple_fs::view_contents(*town);
		if(!a.data || !b.data || !c.data || !d.data || !v.gl.load(content.data, content.file_size, pic(a), pic(b), pic(c), pic(d))) {
			state.console_log("City view: " + (v.gl.error().empty() ? std::string("a picture could not be read") : v.gl.error()));
			return;
		}
		v.loaded_id = id;
	}
	if(!v.root)
		v.root = std::make_unique<ui::container_base>();
	v.root->base_data.size.x = int16_t(state.x_size / state.user_settings.ui_scale);
	v.root->base_data.size.y = int16_t(state.y_size / state.user_settings.ui_scale);
	v.province = p;
	v.aim = camera{};
	v.now = camera{-400.f, -400.f, 3600.f, 1.1f, .5f};
	v.town.year = year_of(townspeople(state, p));
	v.town.walls = state.world.province_get_building_level(p, uint8_t(economy::province_building_type::fort)) > 0 ? 1.f : 0.f;
	v.town.hour = 0;
	for(auto& h : v.held)
		h = false;
	v.forward = v.backward = v.left = v.right = v.turn_left = v.turn_right = false;
	v.last = std::chrono::steady_clock::now();
	state.ui_state.under_mouse = nullptr;
	state.ui_state.left_mouse_hold_target = nullptr;
	game_scene::switch_scene(state, game_scene::scene_id::in_game_city_view);
}

void close(sys::state& state) {
	state.ui_state.under_mouse = nullptr;
	game_scene::switch_scene(state, game_scene::scene_id::in_game_basic);
	map_mode::update_map_mode(state);
	state.ui_state.root->impl_on_update(state);
}

void on_mouse_move(sys::state& state, int32_t x, int32_t y) {
	float dx = float(x - v.mx), dy = float(y - v.my);
	v.mx = x;
	v.my = y;
	if(v.held[1] || v.held[2]) { // turn and tilt
		v.aim.heading += dx * .005f;
		v.aim.pitch += dy * .004f;
	} else if(v.held[0]) { // drag the ground along
		float s = v.now.distance * .768f / float(std::max(1, state.y_size)), u = -dx * s, w = dy * s / std::max(.35f, std::sin(v.now.pitch));
		v.aim.x += std::cos(v.aim.heading) * u + std::sin(v.aim.heading) * w;
		v.aim.y += std::cos(v.aim.heading) * w - std::sin(v.aim.heading) * u;
	}
}

void on_button(sys::state& state, int32_t button, bool down, int32_t x, int32_t y) {
	v.held[std::clamp(button, 0, 2)] = down;
	v.mx = x;
	v.my = y;
}

void on_wheel(sys::state& state, float amount) {
	v.aim.distance *= std::exp(-std::clamp(amount, -3.f, 3.f) * .14f);
}

game_scene::scene_properties scene() {
	return game_scene::scene_properties{
		.id = game_scene::scene_id::in_game_city_view,

		.get_root = [](sys::state& state) -> ui::element_base* { return v.root.get(); },
		.based_on_map = false,
		.is_lobby = false,
		.game_in_progress = true,

		.rbutton_selected_units = game_scene::do_nothing_province_target,
		.rbutton_province = game_scene::do_nothing_province_target,
		.allow_drag_selection = false,
		.on_drag_start = game_scene::do_nothing_screen,
		.drag_selection = game_scene::do_nothing_screen,
		.lbutton_up = game_scene::do_nothing,
		.on_province_selected = game_scene::do_nothing,
		.keycode_mapping = game_scene::replace_keycodes_identity,
		.handle_hotkeys_key_down = [](sys::state& state, sys::virtual_key k, sys::key_modifiers) {
			if(k == sys::virtual_key::ESCAPE)
				close(state);
			else if(k >= sys::virtual_key::NUM_1 && k <= sys::virtual_key::NUM_4)
				v.town.hour = int32_t(k) - int32_t(sys::virtual_key::NUM_1);
			else
				keys(k, true);
		},
		.handle_hotkeys_key_up = [](sys::state&, sys::virtual_key k, sys::key_modifiers) { keys(k, false); },
		.console_log = game_scene::console_log_other,

		.render_map = render,
		.on_game_state_update = game_scene::do_nothing,
	};
}

} // namespace city_view
