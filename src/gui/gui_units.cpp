#include "gui_units.hpp"
#include "gui_templates.hpp"
#include "dcon_generated_ids.hpp"
#include "gui_graphics.hpp"
#include "gui_element_types.hpp"
#include "opengl_wrapper.hpp"
#include "sound.hpp"
#include "text.hpp"
#include "texture.hpp"
#include "gui_listbox_templates.hpp"
#include "gui_leaders.hpp"
#include "unit_tooltip.hpp"
#include "gui_leader_tooltip.hpp"
#include "gui_unit_panel_subwindow.hpp"
#include "gui_modifier_tooltips.hpp"
#include "game_scene.hpp"
#include "commands.hpp"
#include "economy_templates.hpp"
#include "concept_declarations.hpp"
#include "logistics.hpp"
#include "logistics_templates.hpp"
#include "economy.hpp"

namespace ui {

std::vector<dcon::ship_id> get_ships_to_split_half(sys::state& state, dcon::navy_id navy_to_split) {
	std::vector<dcon::ship_id> ships_to_split;

	bool big_split = false;
	bool sm_split = false;
	bool tra_split = false;

	auto navy_membership = state.world.navy_get_navy_membership(navy_to_split);
	for(auto t : navy_membership) {
		auto type = state.military_definitions.unit_base_definitions[t.get_ship().get_type()].type;
		if(type == military::unit_type::big_ship) {
			if(big_split) {
				ships_to_split.push_back(t.get_ship());
			}
			big_split = !big_split;
		} else if(type == military::unit_type::light_ship) {
			if(sm_split) {
				ships_to_split.push_back(t.get_ship());
			}
			sm_split = !sm_split;
		} else if(type == military::unit_type::transport) {
			if(tra_split) {
				ships_to_split.push_back(t.get_ship());
			}
			tra_split = !tra_split;
		}
	}

	// If the navy could not be split properly (because there are only 1 of each unit type) and the navy has more than 1 ship, then split out the first ship as a new navy
	if(ships_to_split.size() == 0 && navy_membership.end() - navy_membership.begin() > 1) {
		auto first_ship = (*navy_membership.begin()).get_ship();
		ships_to_split.push_back(first_ship);
	}

	return ships_to_split;
}

std::vector<dcon::regiment_id> get_regiments_to_split_half(sys::state& state, dcon::army_id army_to_split) {
	bool inf_split = false;
	bool cav_split = false;
	bool art_split = false;

	std::vector<dcon::regiment_id> regiments_to_split;
	auto army_membership = state.world.army_get_army_membership(army_to_split);
	for(auto t : army_membership) {
		auto type = state.military_definitions.unit_base_definitions[t.get_regiment().get_type()].type;
		if(type == military::unit_type::infantry) {
			if(inf_split) {
				regiments_to_split.push_back(t.get_regiment());
			}
			inf_split = !inf_split;
		} else if(type == military::unit_type::cavalry) {
			if(cav_split) {
				regiments_to_split.push_back(t.get_regiment());
			}
			cav_split = !cav_split;
		} else if(type == military::unit_type::support || type == military::unit_type::special) {
			if(art_split) {
				regiments_to_split.push_back(t.get_regiment());
			}
			art_split = !art_split;
		}
	}
	// If the army could not be split properly (because there are only 1 of each unit type) and the army has more than 1 regiment, then split out the first regiment as a new army
	if(regiments_to_split.size() == 0 && army_membership.end() - army_membership.begin() > 1) {
		auto first_reg = (*army_membership.begin()).get_regiment();
		regiments_to_split.push_back(first_reg);
	}
	return regiments_to_split;
}


class unit_frame_bg : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override;
	void button_action(sys::state& state) noexcept override;
	void button_shift_action(sys::state& state) noexcept override;
	tooltip_behavior has_tooltip(sys::state& state) noexcept override;
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override;
};

class unit_org_bar : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override;
};


class unit_status_image : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override;
};

class unit_strength : public color_text_element {
public:
	void on_update(sys::state& state) noexcept override;
};

class unit_dig_in_pips_image : public image_element_base {
public:
	bool visible = false;
	void on_update(sys::state& state) noexcept override;
	void render(sys::state& state, int32_t x, int32_t y) noexcept override;
};

class unit_most_prevalent : public image_element_base {
public:
	bool visible = true;
	void on_update(sys::state& state) noexcept override;
	void render(sys::state& state, int32_t x, int32_t y) noexcept override;
};

class unit_second_most_prevalent : public image_element_base {
public:
	bool visible = true;
	void on_update(sys::state& state) noexcept override;
	void render(sys::state& state, int32_t x, int32_t y) noexcept override;
};

class unit_controller_flag : public flag_button2 {
public:
	bool visible = true;
	message_result get(sys::state& state, Cyto::Any& payload) noexcept override;
	void on_update(sys::state& state) noexcept override;
	void render(sys::state& state, int32_t x, int32_t y) noexcept override;
	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override;
};


void unit_frame_bg::update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept {
	auto display_unit = retrieve< unit_var>(state, parent);
	if(std::holds_alternative<dcon::army_id>(display_unit))
		single_unit_tooltip(state, contents, std::get<dcon::army_id>(display_unit));
	else if(std::holds_alternative<dcon::navy_id>(display_unit))
		single_unit_tooltip(state, contents, std::get<dcon::navy_id>(display_unit));
	text::add_line(state, contents, "unit_controls_tooltip_1");
	if(state.network_mode != sys::network_mode_type::single_player)
		text::add_line(state, contents, "unit_controls_tooltip_2");
	text::add_line(state, contents, "unit_control_group_tooltip");
}
void unit_frame_bg::on_update(sys::state& state) noexcept {
	frame = int32_t(retrieve<outline_color>(state, parent));
}
void unit_frame_bg::button_action(sys::state& state) noexcept {
	auto u = retrieve< unit_var>(state, parent);
	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		// if(state.world.army_get_controller_from_army_control(a) == state.local_player_nation) {
		game_scene::deselect_units(state);
		state.select(a);
		// }
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		auto a = std::get<dcon::navy_id>(u);
		// if(state.world.navy_get_controller_from_navy_control(a) == state.local_player_nation) {
		game_scene::deselect_units(state);
		state.select(a);
		// }
	}
}
void unit_frame_bg::button_shift_action(sys::state& state) noexcept {
	auto u = retrieve< unit_var>(state, parent);
	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		if(military::get_effective_unit_commander(state, a) == state.local_player_nation && state.selected_navies.empty()) {
			if(!state.is_selected(a))
				state.select(a);
			else
				state.deselect(a);
		}
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		auto a = std::get<dcon::navy_id>(u);
		if(military::get_effective_unit_commander(state, a) == state.local_player_nation && state.selected_armies.empty()) {
			if(!state.is_selected(a))
				state.select(a);
			else
				state.deselect(a);
		}
	}
}
tooltip_behavior unit_frame_bg::has_tooltip(sys::state& state) noexcept {
	return tooltip_behavior::variable_tooltip;
}

void unit_org_bar::on_update(sys::state& state) noexcept {
	auto u = retrieve< unit_var>(state, parent);
	float avg = 0;
	if(std::holds_alternative<dcon::army_id>(u)) {
		float total = 0;
		float count = 0;
		auto a = std::get<dcon::army_id>(u);
		for(auto r : state.world.army_get_army_membership(a)) {
			total += r.get_regiment().get_org();
			++count;
		}
		if(count > 0) {
			avg = total / count;
		}
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		float total = 0;
		float count = 0;
		auto a = std::get<dcon::navy_id>(u);
		for(auto r : state.world.navy_get_navy_membership(a)) {
			total += r.get_ship().get_org();
			++count;
		}
		if(count > 0) {
			avg = total / count;
		}
	}
	progress = avg;
}

int32_t status_frame(sys::state& state, dcon::army_id a) {
	auto is_understr = [&]() {
		for(auto m : state.world.army_get_army_membership(a)) {
			if(m.get_regiment().get_strength() < 1.0f)
				return true;
		}
		return false;
		};
	if(state.world.army_get_black_flag(a)) {
		return 1;
	} else if(state.world.army_get_is_retreating(a)) {
		return 2;
	} else if(state.world.army_get_battle_from_army_battle_participation(a)) {
		return 6;
	} else if(state.world.army_get_navy_from_army_transport(a)) {
		return 5;
	} else if(state.world.army_get_arrival_time(a)) {
		return 7;
	} else if(military::will_recieve_attrition(state, a)) {
		return 3;
	} else if(is_understr()) {
		return 4;
	} else {
		return 0;
	}
}

int32_t status_frame(sys::state& state, dcon::navy_id a) {
	auto trange = state.world.navy_get_army_transport(a);

	auto is_understr = [&]() {
		for(auto m : state.world.navy_get_navy_membership(a)) {
			if(m.get_ship().get_strength() < 1.0f)
				return true;
		}
		return false;
		};

	auto nb_level = state.world.province_get_building_level(state.world.navy_get_location_from_navy_location(a), uint8_t(economy::province_building_type::naval_base));
	if(state.world.navy_get_is_retreating(a)) {
		return 2;
	} else if(state.world.navy_get_battle_from_navy_battle_participation(a)) {
		return 6;
	} else if(military::will_recieve_attrition(state, a)) {
		return 3;
	} else if(trange.begin() != trange.end()) {
		return 5;
	} else if(!(state.world.navy_get_arrival_time(a)) && nb_level > 0 && is_understr()) {
		return 4;
	} else if(state.world.navy_get_arrival_time(a)) {
		return 7;
	} else {
		return 0;
	}
}

void unit_status_image::on_update(sys::state& state) noexcept {
	auto u = retrieve< unit_var>(state, parent);
	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		frame = status_frame(state, a);
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		auto a = std::get<dcon::navy_id>(u);
		frame = status_frame(state, a);
	}
}

void unit_strength::on_update(sys::state& state) noexcept {
	auto u = retrieve< unit_var>(state, parent);
	color = text::text_color::gold;
	if(std::holds_alternative<dcon::army_id>(u)) {
		int64_t total = 0;
		auto a = std::get<dcon::army_id>(u);
		for(auto m : state.world.army_get_army_membership(a)) {
			total += int64_t(floor(m.get_regiment().get_strength() * state.defines.pop_size_per_regiment));
		}
		set_text(state, text::prettify(total));
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		int32_t total = 0;
		auto a = std::get<dcon::navy_id>(u);
		for(auto m : state.world.navy_get_navy_membership(a)) {
			total += 1;
		}
		set_text(state, text::format_wholenum(total));
	}
}

void unit_dig_in_pips_image::on_update(sys::state& state) noexcept {
	auto u = retrieve< unit_var>(state, parent);

	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		auto dig_in = state.world.army_get_dig_in(a);
		frame = dig_in;
		visible = true;
	} else {
		visible = false;
	}

}
void unit_dig_in_pips_image::render(sys::state& state, int32_t x, int32_t y) noexcept {
	if(visible) {
		image_element_base::render(state, x, y);
	}
}

void unit_most_prevalent::on_update(sys::state& state) noexcept {
	static std::vector<int32_t> by_icon_count;
	for(auto& i : by_icon_count)
		i = 0;

	auto u = retrieve< unit_var>(state, parent);

	visible = true;
	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		if(state.world.army_get_controller_from_army_control(a) != state.local_player_nation) {
			visible = false;
			return;
		}

		for(auto m : state.world.army_get_army_membership(a)) {
			auto icon = state.military_definitions.unit_base_definitions[m.get_regiment().get_type()].icon - 1;
			if(uint32_t(icon) >= by_icon_count.size()) {
				by_icon_count.resize(icon + 1, 0);
			}
			++(by_icon_count[icon]);
		}
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		auto a = std::get<dcon::navy_id>(u);
		if(state.world.navy_get_controller_from_navy_control(a) != state.local_player_nation) {
			visible = false;
			return;
		}

		for(auto m : state.world.navy_get_navy_membership(a)) {
			auto icon = state.military_definitions.unit_base_definitions[m.get_ship().get_type()].icon - 1;
			if(uint32_t(icon) >= by_icon_count.size()) {
				by_icon_count.resize(icon + 1, 0);
			}
			++(by_icon_count[icon]);
		}
	}

	int32_t max_index = 0;
	for(uint32_t i = 1; i < by_icon_count.size(); ++i) {
		if(by_icon_count[i] > by_icon_count[max_index])
			max_index = int32_t(i);
	}

	frame = max_index;
}
void unit_most_prevalent::render(sys::state& state, int32_t x, int32_t y) noexcept {
	if(visible)
		image_element_base::render(state, x, y);
}

void unit_second_most_prevalent::on_update(sys::state& state) noexcept {
	static std::vector<int32_t> by_icon_count;
	for(auto& i : by_icon_count)
		i = 0;

	auto u = retrieve< unit_var>(state, parent);

	visible = true;
	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		if(state.world.army_get_controller_from_army_control(a) != state.local_player_nation) {
			visible = false;
			return;
		}

		for(auto m : state.world.army_get_army_membership(a)) {
			auto icon = state.military_definitions.unit_base_definitions[m.get_regiment().get_type()].icon - 1;
			if(uint32_t(icon) >= by_icon_count.size()) {
				by_icon_count.resize(icon + 1, 0);
			}
			++(by_icon_count[icon]);
		}
	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		auto a = std::get<dcon::navy_id>(u);
		if(state.world.navy_get_controller_from_navy_control(a) != state.local_player_nation) {
			visible = false;
			return;
		}

		for(auto m : state.world.navy_get_navy_membership(a)) {
			auto icon = state.military_definitions.unit_base_definitions[m.get_ship().get_type()].icon - 1;
			if(uint32_t(icon) >= by_icon_count.size()) {
				by_icon_count.resize(icon + 1, 0);
			}
			++(by_icon_count[icon]);
		}
	}

	if(by_icon_count.size() == 0) {
		visible = false;
		return;
	}

	{
		int32_t max_index = 0;
		for(uint32_t i = 1; i < by_icon_count.size(); ++i) {
			if(by_icon_count[i] > by_icon_count[max_index])
				max_index = int32_t(i);
		}
		by_icon_count[max_index] = 0;
	}
	{
		int32_t max_index = 0;
		for(uint32_t i = 1; i < by_icon_count.size(); ++i) {
			if(by_icon_count[i] > by_icon_count[max_index])
				max_index = int32_t(i);
		}
		if(by_icon_count[max_index] == 0) {
			visible = false;
		} else {
			visible = true;
			frame = max_index;
		}
	}
}
void unit_second_most_prevalent::render(sys::state& state, int32_t x, int32_t y) noexcept {
	if(visible)
		image_element_base::render(state, x, y);
}

message_result unit_controller_flag::get(sys::state& state, Cyto::Any& payload) noexcept {
	if(payload.holds_type<dcon::nation_id>()) {
		auto u = retrieve< unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(u)) {
			auto a = std::get<dcon::army_id>(u);
			payload.emplace<dcon::nation_id>(state.world.army_get_controller_from_army_control(a));
		} else if(std::holds_alternative<dcon::navy_id>(u)) {
			auto a = std::get<dcon::navy_id>(u);
			payload.emplace<dcon::nation_id>(state.world.navy_get_controller_from_navy_control(a));
		} else {
			payload.emplace<dcon::nation_id>(dcon::nation_id{});
		}
		return message_result::consumed;
	} else if(payload.holds_type<dcon::rebel_faction_id>()) {
		auto u = retrieve< unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(u)) {
			auto a = std::get<dcon::army_id>(u);
			payload.emplace<dcon::rebel_faction_id>(state.world.army_get_controller_from_army_rebel_control(a));
		} else {
			payload.emplace<dcon::rebel_faction_id>(dcon::rebel_faction_id{});
		}
		return message_result::consumed;
	}
	return message_result::unseen;
}
void unit_controller_flag::on_update(sys::state& state) noexcept {

	visible = true;
	auto u = retrieve< unit_var>(state, parent);

	if(std::holds_alternative<dcon::army_id>(u)) {
		auto a = std::get<dcon::army_id>(u);
		if(state.world.army_get_controller_from_army_control(a) == state.local_player_nation) {
			visible = false;
			return;
		}

	} else if(std::holds_alternative<dcon::navy_id>(u)) {
		auto a = std::get<dcon::navy_id>(u);
		if(state.world.navy_get_controller_from_navy_control(a) == state.local_player_nation) {
			visible = false;
			return;
		}
	} else {
		visible = false;
		return;
	}

	flag_button2::on_update(state);
}
void unit_controller_flag::render(sys::state& state, int32_t x, int32_t y) noexcept {
	if(visible)
		flag_button2::render(state, x, y);
}
mouse_probe unit_controller_flag::impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept {
	if(visible)
		return flag_button2::impl_probe_mouse(state, x, y, type);
	else
		return mouse_probe{ nullptr, ui::xy_pair{} };
}
outline_color to_color(sys::state& state, unit_var display_unit) {
	dcon::nation_id controller;
	bool selected = false;
	if(std::holds_alternative<dcon::army_id>(display_unit)) {
		controller = military::get_effective_unit_commander(state, std::get<dcon::army_id>(display_unit));
		selected = state.is_selected(std::get<dcon::army_id>(display_unit));
	} else if(std::holds_alternative<dcon::navy_id>(display_unit)) {
		controller = military::get_effective_unit_commander(state, std::get<dcon::navy_id>(display_unit));
		selected = state.is_selected(std::get<dcon::navy_id>(display_unit));
	} else {
		return outline_color::gray;
	}

	auto subjects = nations::nation_get_subjects(state, state.local_player_nation);
	auto is_subject = std::find(subjects.begin(), subjects.end(), controller) != subjects.end();

	if(selected && controller == state.local_player_nation) {
		return outline_color::gold;
	} else if(controller == state.local_player_nation) {
		return outline_color::blue;
	} else if(!controller || military::are_at_war(state, controller, state.local_player_nation)) {
		return outline_color::red;
	} else if(military::are_on_same_side_in_common_war(state, controller, state.local_player_nation) || is_subject) {
		return outline_color::cyan;
	} else {
		return outline_color::gray;
	}
}

bool color_equivalent(outline_color a, outline_color b) {
	switch(a) {
	case outline_color::blue:
	case outline_color::gold:
		return b == outline_color::gold || b == outline_color::blue;
	default:
		return a == b;
	}
}
bool color_less(outline_color a, outline_color b) {
	if(a == outline_color::gray)
		return false;
	if(b == outline_color::gray)
		return true;
	return int32_t(a) < int32_t(b);
}

class base_unit_container : public window_element_base {
public:
	unit_var display_unit;
	outline_color color = outline_color::gray;
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override;
	void on_update(sys::state& state) noexcept override;
	message_result get(sys::state& state, Cyto::Any& payload) noexcept override;
	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override;
	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override;
};

std::unique_ptr<element_base> base_unit_container::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "frame_bg") {
		return make_element_by_type<unit_frame_bg>(state, id);
	} else if(name == "org_bar") {
		return make_element_by_type<unit_org_bar>(state, id);
	} else if(name == "status") {
		return make_element_by_type<unit_status_image>(state, id);
	} else if(name == "dig_in") {
		return make_element_by_type<unit_dig_in_pips_image>(state, id);
	} else if(name == "strength") {
		return make_element_by_type<unit_strength>(state, id);
	} else if(name == "unit_2") {
		return make_element_by_type<unit_second_most_prevalent>(state, id);
	} else if(name == "unit_1") {
		return make_element_by_type<unit_most_prevalent>(state, id);
	} else if(name == "controller_flag") {
		return make_element_by_type<unit_controller_flag>(state, id);
	} else {
		return nullptr;
	}
}

void base_unit_container::on_update(sys::state& state) noexcept {
	color = to_color(state, display_unit);
}

message_result base_unit_container::get(sys::state& state, Cyto::Any& payload) noexcept {
	if(payload.holds_type<unit_var>()) {
		payload.emplace<unit_var>(display_unit);
		return message_result::consumed;
	} else if(payload.holds_type<outline_color>()) {
		payload.emplace<outline_color>(color);
		return message_result::consumed;
	}
	return message_result::unseen;
}

void base_unit_container::impl_render(sys::state& state, int32_t x, int32_t y) noexcept {
	if(!std::holds_alternative<std::monostate>(display_unit)) {
		window_element_base::impl_render(state, x, y);
	}
}

mouse_probe base_unit_container::impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept {
	if(!std::holds_alternative<std::monostate>(display_unit)) {
		return window_element_base::impl_probe_mouse(state, x, y, type);
	} else {
		return mouse_probe{ nullptr, ui::xy_pair{} };
	}
}

using grid_row = std::array<unit_var, 4>;

class unit_grid_row : public listbox_row_element_base<grid_row> {
public:
	std::array< base_unit_container*, 4> grid_items;

	void on_create(sys::state& state) noexcept override {
		listbox_row_element_base<grid_row>::on_create(state);
		{
			auto win = make_element_by_type<base_unit_container>(state, state.ui_state.defs_by_name.find(state.lookup_key("alice_base_unit_icon"))->second.definition);
			win->base_data.position.x = int16_t(3 + 67 * 0);
			win->base_data.position.y = int16_t(3);
			grid_items[0] = win.get();
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<base_unit_container>(state, state.ui_state.defs_by_name.find(state.lookup_key("alice_base_unit_icon"))->second.definition);
			win->base_data.position.x = int16_t(3 + 67 * 1);
			win->base_data.position.y = int16_t(3);
			grid_items[1] = win.get();
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<base_unit_container>(state, state.ui_state.defs_by_name.find(state.lookup_key("alice_base_unit_icon"))->second.definition);
			win->base_data.position.x = int16_t(3 + 67 * 2);
			win->base_data.position.y = int16_t(3);
			grid_items[2] = win.get();
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<base_unit_container>(state, state.ui_state.defs_by_name.find(state.lookup_key("alice_base_unit_icon"))->second.definition);
			win->base_data.position.x = int16_t(3 + 67 * 3);
			win->base_data.position.y = int16_t(3);
			grid_items[3] = win.get();
			add_child_to_front(std::move(win));
		}
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		return nullptr;
	}

	void on_update(sys::state& state) noexcept override {
		grid_items[0]->display_unit = content[0];
		grid_items[1]->display_unit = content[1];
		grid_items[2]->display_unit = content[2];
		grid_items[3]->display_unit = content[3];
	}
};

class unit_grid_lb : public listbox_element_base<unit_grid_row, grid_row> {
public:
	std::string_view get_row_element_name() override {
		return "alice_grid_row";
	}
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();

		static std::vector<unit_var> base_array;
		base_array.clear();

		auto prov = retrieve<dcon::province_id>(state, parent);
		bool as_port = retrieve<bool>(state, parent);

		if(as_port || (prov.index() >= state.province_definitions.first_sea_province.index())) {
			for(auto n : state.world.province_get_navy_location(prov)) {
				base_array.emplace_back(n.get_navy().id);
			}
		}
		if(as_port) {
			for(auto a : state.world.province_get_army_location(prov)) {
				if(a.get_army().get_navy_from_army_transport()) {
					base_array.emplace_back(a.get_army().id);
				}
			}
		} else if(prov.index() >= state.province_definitions.first_sea_province.index()) {
			for(auto a : state.world.province_get_army_location(prov)) {
				base_array.emplace_back(a.get_army().id);
			}
		} else {
			for(auto a : state.world.province_get_army_location(prov)) {
				if(!(a.get_army().get_navy_from_army_transport())) {
					base_array.emplace_back(a.get_army().id);
				}
			}
		}
		for(uint32_t i = 0; i < base_array.size(); i += 4) {
			grid_row new_row;
			for(uint32_t j = 0; j < 4 && (i + j) < base_array.size(); ++j) {
				new_row[j] = base_array[i + j];
			}
			row_contents.push_back(new_row);
		}

		update(state);
	}
};


std::unique_ptr<element_base> grid_box::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "grid_listbox") {
		return make_element_by_type<unit_grid_lb>(state, id);
	} else {
		return nullptr;
	}
}

message_result grid_box::get(sys::state& state, Cyto::Any& payload) noexcept {
	if(payload.holds_type<dcon::province_id>()) {
		payload.emplace<dcon::province_id>(for_province);
		return message_result::consumed;
	} else if(payload.holds_type<bool>()) {
		payload.emplace<bool>(as_port);
		return message_result::consumed;
	}
	return message_result::unseen;
}

void grid_box::open(sys::state& state, ui::xy_pair location, ui::xy_pair source_size, dcon::province_id p, bool port) {
	if(!as_port) {
		if(p.index() < state.province_definitions.first_sea_province.index() && !port) {
			auto pname = text::produce_simple_string(state, state.world.province_get_name(p));
			auto arange = state.world.province_get_army_location(p);
			if(int32_t(arange.end() - arange.begin()) <= 1)
				return;
		} else {
			auto arange = state.world.province_get_army_location(p);
			auto nrange = state.world.province_get_navy_location(p);
			if(int32_t(nrange.end() - nrange.begin()) <= 1 && arange.begin() == arange.end())
				return;
		}
	}

	as_port = port;
	for_province = p;

	auto mx = int32_t(state.mouse_x_position / state.user_settings.ui_scale);
	auto my = int32_t(state.mouse_y_position / state.user_settings.ui_scale);

	if(location.y + source_size.y + 3 + base_data.size.y < state.ui_state.root->base_data.size.y) { // position below
		auto desired_x = location.x + source_size.x / 2 - base_data.size.x / 2;
		auto actual_x = std::clamp(desired_x, 0, state.ui_state.root->base_data.size.x - base_data.size.x);
		base_data.position.x = int16_t(actual_x);
		base_data.position.y = int16_t(location.y + source_size.y + 3);

		state.ui_state.set_mouse_sensitive_target(state, this);
	} else if(location.x + source_size.x + 3 + base_data.size.x < state.ui_state.root->base_data.size.x) { // position right
		auto desired_y = location.y + source_size.y / 2 - base_data.size.y / 2;

		auto actual_y = std::clamp(desired_y, 0, state.ui_state.root->base_data.size.y - base_data.size.y);
		base_data.position.x = int16_t(location.x + source_size.x + 3);
		base_data.position.y = int16_t(actual_y);

		state.ui_state.set_mouse_sensitive_target(state, this);
	} else { //position left
		auto desired_y = location.y + source_size.y / 2 - base_data.size.y / 2;

		auto actual_y = std::clamp(desired_y, 0, state.ui_state.root->base_data.size.y - base_data.size.y);
		base_data.position.x = int16_t(location.x - base_data.size.x - 3);
		base_data.position.y = int16_t(actual_y);

		state.ui_state.set_mouse_sensitive_target(state, this);
	}
}

enum class unitpanel_action : uint8_t {
	close, reorg, split, disband, changeleader, temp, upgrade
};

class unit_selection_close_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		send(state, parent, element_selection_wrapper<unitpanel_action>{unitpanel_action{ unitpanel_action::close }});
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "deselect_unit");
	}
};

template<class T>
class unit_selection_new_unit_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		// No selected Regiments or Ships
		if(state.selected_regiments.size() == 0 && state.selected_ships.size() == 0) {
			send(state, parent, element_selection_wrapper<unitpanel_action>{unitpanel_action::reorg});
		} else {
			auto content = retrieve<T>(state, parent);
			if constexpr(std::is_same_v<T, dcon::army_id>) {
			
				command::split_army(state, state.local_player_nation, content, state.selected_regiments, true);
				sys::selected_regiments_clear(state);
			} else if constexpr(std::is_same_v<T, dcon::navy_id>) {
				command::split_navy(state, state.local_player_nation, content, state.selected_ships, true);
				sys::selected_ships_clear(state);
			}
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		// Check if the first regiment/ship would be allowed to be split off
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto army_membership = state.world.army_get_army_membership(content);
			auto first_reg = (*army_membership.begin()).get_regiment().id;
			disabled = !military::can_split_army<command::actor::player>(state, state.local_player_nation, content, std::span<const dcon::regiment_id>{&first_reg, size_t(1)} );
		} else if constexpr(std::is_same_v<T, dcon::navy_id>) {
			auto navy_membership = state.world.navy_get_navy_membership(content);
			auto first_ship = (*navy_membership.begin()).get_ship().id;
			disabled = !military::can_split_navy<command::actor::player>(state, state.local_player_nation, content, std::span<const dcon::ship_id>{ &first_ship, size_t(1)});
		}
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "new_unit");
	}
};

template<class T>
class unit_selection_split_in_half_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto to_split = get_regiments_to_split_half(state, content);
			command::split_army(state, state.local_player_nation, content, to_split, false);
		} else {
			auto to_split = get_ships_to_split_half(state, content);
			command::split_navy(state, state.local_player_nation, content, to_split, false);
		}
		state.select(content); //deselect original
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto to_split = get_regiments_to_split_half(state, content);
			disabled = !military::can_split_army<command::actor::player>(state, state.local_player_nation, content, to_split);
		} else {
			auto to_split = get_ships_to_split_half(state, content);
			disabled = !military::can_split_navy<command::actor::player>(state, state.local_player_nation, content, to_split);
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "splitinhalf");
	}
};


class disband_units_title : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto count = retrieve<size_t>(state, parent);
		if(count == 1) {
			set_text(state, text::produce_simple_string(state, "CONFIRM_DISBAND_TITLE"));
		} else if(count > 1) {
			set_text(state, text::produce_simple_string(state, "DISBAND_ALL_TITLE"));
		}
	}
};

class disband_units_desc : public multiline_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto count = retrieve<size_t>(state, parent);
		auto contents = text::create_endless_layout(state, internal_layout, text::layout_parameters{ 0, 0, static_cast<int16_t>(base_data.size.x), static_cast<int16_t>(base_data.size.y), base_data.data.text.font_handle, 0, text::alignment::center, text::text_color::white, true });
		auto box = text::open_layout_box(contents);
		if(count == 1) {
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, "CONFIRM_DISBAND_DESC"), text::text_color::white);
		} else if(count > 1) {
			text::substitution_map m;
			text::add_to_substitution_map(m, text::variable_type::num, int64_t(count));
			text::add_to_layout_box(state, contents, box, text::resolve_string_substitution(state, "DISBAND_ALL_DESC", m), text::text_color::white);
		}
		text::close_layout_box(contents, box);
	}
};

template<typename T>
struct disband_unit_wrapper {
	std::vector<T> to_be_deleted;
};

class disband_agree_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		const auto& armies = retrieve<std::vector<dcon::army_id>>(state, parent);
		const auto& navies = retrieve<std::vector<dcon::navy_id>>(state, parent);
		for(auto unit : armies) {
			if(!command::can_delete_army(state, state.local_player_nation, unit)) {
				disabled = true;
			}
		}
		disabled = false;

		for(auto unit : navies) {
			if(!command::can_delete_navy<command::actor::player>(state, state.local_player_nation, unit)) {
				disabled = true;
			}
		}
		disabled = false;

	}

	void button_action(sys::state& state) noexcept override {

		const auto& armies = retrieve<std::vector<dcon::army_id>>(state, parent);
		const auto& navies = retrieve<std::vector<dcon::navy_id>>(state, parent);
		for(auto unit : armies) {
			command::delete_army(state, state.local_player_nation, unit);
		}
		for(auto unit : navies) {
			command::delete_navy(state, state.local_player_nation, unit);
		}

		parent->set_visible(state, false); // Close parent window automatically
		//send(state, parent, element_selection_wrapper<unitpanel_action>{unitpanel_action{ unitpanel_action::close }});

	}
};

void disband_unit_confirmation::on_create(sys::state& state) noexcept {
	window_element_base::on_create(state);
	set_visible(state, false);
	base_data.position.x = base_data.position.y = 0;
}

void disband_unit_confirmation::set_units_to_be_disbanded(sys::state& state, const std::vector<dcon::army_id>& units_to_be_deleted) {
	armies.clear();
	navies.clear();
	for(auto unit : units_to_be_deleted) {
		armies.push_back(unit);
	}
}
void disband_unit_confirmation::set_units_to_be_disbanded(sys::state& state, const std::vector<dcon::navy_id>& units_to_be_deleted) {
	armies.clear();
	navies.clear();
	for(auto unit : units_to_be_deleted) {
		navies.push_back(unit);
	}
}

std::unique_ptr<element_base> disband_unit_confirmation::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "background") {
		auto ptr = make_element_by_type<draggable_target>(state, id);
		ptr->base_data.size = base_data.size; // Nudge
		return ptr;
	} else if(name == "default_popup_banner")
		return make_element_by_type<image_element_base>(state, id); // Not used in Vic2?
	else if(name == "title")
		return make_element_by_type<disband_units_title>(state, id);
	else if(name == "description")
		return make_element_by_type<disband_units_desc>(state, id);
	else if(name == "agreebutton")
		return make_element_by_type<disband_agree_button>(state, id);
	else if(name == "declinebutton")
		return make_element_by_type<generic_close_button>(state, id);
	else
		return nullptr;
}

message_result disband_unit_confirmation::get(sys::state& state, Cyto::Any& payload) noexcept {
	if(payload.holds_type<std::vector<dcon::army_id>>()) {
		payload = armies;
		return message_result::consumed;
	} else if(payload.holds_type<std::vector<dcon::navy_id>>()) {
		payload = navies;
		return message_result::consumed;
	} else if(payload.holds_type<size_t>()) {
		payload = armies.size() + navies.size();
		return message_result::consumed;
	} else if(payload.holds_type<disband_unit_wrapper<dcon::army_id>>()) {
		disband_unit_wrapper<dcon::army_id> item = any_cast<disband_unit_wrapper<dcon::army_id>>(payload);
		set_units_to_be_disbanded(state, item.to_be_deleted);
		set_visible(state, true);
		return message_result::consumed;
	} else if(payload.holds_type<disband_unit_wrapper<dcon::navy_id>>()) {
		disband_unit_wrapper<dcon::navy_id> item = any_cast<disband_unit_wrapper<dcon::navy_id>>(payload);
		set_units_to_be_disbanded(state, item.to_be_deleted);
		set_visible(state, true);
		return message_result::consumed;
	}
	return message_result::unseen;
}


template<class T>
class unit_selection_disband_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if(state.user_settings.unit_disband_confirmation) {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				std::vector<dcon::army_id> units;
				units.push_back(content);
				send(state, state.ui_state.disband_unit_window, disband_unit_wrapper<dcon::army_id> {units});
			} else {
				std::vector<dcon::navy_id> units;
				units.push_back(content);
				send(state, state.ui_state.disband_unit_window, disband_unit_wrapper<dcon::navy_id> {units});
			}
		} else {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				command::delete_army(state, state.local_player_nation, content);
			} else {
				command::delete_navy(state, state.local_player_nation, content);
			}
		}

	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			disabled = !command::can_delete_army(state, state.local_player_nation, content);
		} else {
			disabled = !command::can_delete_navy<command::actor::player>(state, state.local_player_nation, content);
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "disband_unit");
	}
};

class unit_selection_disband_too_small_button : public tinted_button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		disabled = !command::can_disband_undermanned_regiments(state, state.local_player_nation, retrieve<dcon::army_id>(state, parent));
		color = sys::pack_color(255, 196, 196);
		if(state.user_settings.color_blind_mode == sys::color_blind_mode::deutan || state.user_settings.color_blind_mode == sys::color_blind_mode::protan) {
			color = sys::pack_color(255, 255, 255); //remap to blue
		}
	}
	void button_action(sys::state& state) noexcept override {
		command::disband_undermanned_regiments(state, state.local_player_nation, retrieve<dcon::army_id>(state, parent));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "disband_too_small_unit");
	}
};

class unit_selection_unit_upgrade_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		disabled = (state.selected_regiments.size() == 0 && state.selected_ships.size() == 0);
	}
	void button_action(sys::state& state) noexcept override {
		send(state, parent, element_selection_wrapper<unitpanel_action>{unitpanel_action{ unitpanel_action::upgrade }});
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "unit_upgrade_button");
	}
};

template<typename T>
class unit_selection_unit_name_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		set_text(state, std::string(state.to_string_view(dcon::fatten(state.world, content).get_name())));
	}
};

template<typename T>
class unit_selection_leader_name : public simple_text_element_base {
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto fat = dcon::fatten(state.world, content);
			auto name = fat.get_general_from_army_leadership().get_name();
			if(bool(name)) {
				// if its a actual leader
				set_text(state, std::string(state.to_string_view(name)));
			} else {
				// if its no leader
				set_text(state, text::produce_simple_string(state, "no_leader"));
			}
		} else {
			auto fat = dcon::fatten(state.world, content);
			auto name = fat.get_admiral_from_navy_leadership().get_name();
			if(bool(name)) {
				// if its a actual leader
				set_text(state, std::string(state.to_string_view(name)));
			} else {
				// if its no leader
				set_text(state, text::produce_simple_string(state, "no_leader"));
			}
		}
	}
};

template<class T>
class unit_selection_change_leader_button : public button_element_base {
public:

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return  tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto unit = retrieve<T>(state, parent);
		dcon::leader_id lid;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			lid = state.world.army_get_general_from_army_leadership(unit);
		} else {
			lid = state.world.navy_get_admiral_from_navy_leadership(unit);
		}
		display_leader_full(state, lid, contents, 0);
	}


	void button_action(sys::state& state) noexcept override {
		auto unit = retrieve<T>(state, parent);
		auto location = get_absolute_non_mirror_location(state, *this);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			if(command::can_change_general(state, state.local_player_nation, unit, dcon::leader_id{}))
				open_leader_selection(state, unit, dcon::navy_id{}, location.x, location.y);
		} else {
			if(command::can_change_admiral(state, state.local_player_nation, unit, dcon::leader_id{}))
				open_leader_selection(state, dcon::army_id{}, unit, location.x, location.y);
		}
	}
};

template<class T>
class unit_selection_leader_image : public button_element_base {
public:
	dcon::gfx_object_id default_img;

	void on_update(sys::state& state) noexcept override {
		if(!default_img) {
			if(base_data.get_element_type() == ui::element_type::image)
				default_img = base_data.data.image.gfx_object;
			else if(base_data.get_element_type() == ui::element_type::button)
				default_img = base_data.data.button.button_image;
		}

		auto unit = retrieve<T>(state, parent);
		dcon::nation_id controller;
		dcon::leader_id lid;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			lid = state.world.army_get_general_from_army_leadership(unit);
			controller = state.world.army_get_controller_from_army_control(unit);
			disabled = !command::can_change_general(state, state.local_player_nation, unit, dcon::leader_id{});
		} else {
			lid = state.world.navy_get_admiral_from_navy_leadership(unit);
			controller = state.world.navy_get_controller_from_navy_control(unit);
			disabled = !command::can_change_admiral(state, state.local_player_nation, unit, dcon::leader_id{});
		}

		auto pculture = state.world.nation_get_primary_culture(controller);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			if(!controller) {
				auto rebel = state.world.army_get_controller_from_army_rebel_control(unit);
				pculture = state.world.rebel_faction_get_primary_culture(rebel);
			}
		}
		auto ltype = pculture.get_group_from_culture_group_membership().get_leader();

		if(ltype && lid) {
			auto admiral = state.world.leader_get_is_admiral(lid);
			if(admiral) {
				auto arange = ltype.get_admirals();
				if(arange.size() > 0) {
					auto rval = rng::get_random(state, uint32_t(state.world.leader_get_since(lid).value), uint32_t(lid.value));
					auto in_range = rng::reduce(uint32_t(rval), arange.size());
					if(base_data.get_element_type() == ui::element_type::image)
						base_data.data.image.gfx_object = arange[in_range];
					else if(base_data.get_element_type() == ui::element_type::button)
						base_data.data.button.button_image = arange[in_range];
				}
			} else {
				auto grange = ltype.get_generals();
				if(grange.size() > 0) {
					auto rval = rng::get_random(state, uint32_t(state.world.leader_get_since(lid).value), uint32_t(lid.value));
					auto in_range = rng::reduce(uint32_t(rval), grange.size());
					if(base_data.get_element_type() == ui::element_type::image)
						base_data.data.image.gfx_object = grange[in_range];
					else if(base_data.get_element_type() == ui::element_type::button)
						base_data.data.button.button_image = grange[in_range];
				}
			}
		} else {
			if(base_data.get_element_type() == ui::element_type::image)
				base_data.data.image.gfx_object = default_img;
			else if(base_data.get_element_type() == ui::element_type::button)
				base_data.data.button.button_image = default_img;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return  tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto unit = retrieve<T>(state, parent);
		dcon::leader_id lid;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			lid = state.world.army_get_general_from_army_leadership(unit);
		} else {
			lid = state.world.navy_get_admiral_from_navy_leadership(unit);
		}
		display_leader_full(state, lid, contents, 0);
	}


	void button_action(sys::state& state) noexcept override {
		auto unit = retrieve<T>(state, parent);
		auto location = get_absolute_non_mirror_location(state, *this);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			open_leader_selection(state, unit, dcon::navy_id{}, location.x + base_data.size.x, location.y);
		} else {
			open_leader_selection(state, dcon::army_id{}, unit, location.x + base_data.size.x, location.y);
		}
	}
};

template<class T>
class unit_selection_unit_location_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			set_text(state, text::produce_simple_string(state, dcon::fatten(state.world, content).get_location_from_army_location().get_name()));
		} else {
			set_text(state, text::produce_simple_string(state, dcon::fatten(state.world, content).get_location_from_navy_location().get_name()));
		}
	}
};
template<class T>
class unit_selection_unit_location_button : public button_element_base {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "uw_loc_iro");
	}
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto p = dcon::fatten(state.world, content).get_location_from_army_location();
			state.map_state.center_map_on_province(state, p);
		} else {
			auto p = dcon::fatten(state.world, content).get_location_from_navy_location();
			state.map_state.center_map_on_province(state, p);
		}
	}
};

template<class T>
class unit_selection_str_bar : public vertical_progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);

		float total_strength = 0.0f;
		int32_t unit_count = 0;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			state.world.army_for_each_army_membership_as_army(content, [&](dcon::army_membership_id nmid) {
				auto regiment = dcon::fatten(state.world, state.world.army_membership_get_regiment(nmid));
				total_strength += regiment.get_strength();
				++unit_count;
			});
		} else {
			state.world.navy_for_each_navy_membership_as_navy(content, [&](dcon::navy_membership_id nmid) {
				auto ship = dcon::fatten(state.world, state.world.navy_membership_get_ship(nmid));
				total_strength += ship.get_strength();
				++unit_count;
			});
		}
		total_strength /= static_cast<float>(unit_count);
		progress = total_strength;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<T>(state, parent);
		float total_strength = 0.0f;
		int32_t unit_count = 0;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			state.world.army_for_each_army_membership_as_army(content, [&](dcon::army_membership_id nmid) {
				auto regiment = dcon::fatten(state.world, state.world.army_membership_get_regiment(nmid));
				total_strength += regiment.get_strength();
				++unit_count;
			});
		} else {
			state.world.navy_for_each_navy_membership_as_navy(content, [&](dcon::navy_membership_id nmid) {
				auto ship = dcon::fatten(state.world, state.world.navy_membership_get_ship(nmid));
				total_strength += ship.get_strength();
				++unit_count;
			});
		}
		total_strength /= static_cast<float>(unit_count);

		auto box = text::open_layout_box(contents, 0);
		text::localised_format_box(state, contents, box, std::string_view("curr_comb_str"));
		text::add_to_layout_box(state, contents, box, text::fp_percentage{ total_strength }, text::text_color::yellow);
		text::close_layout_box(contents, box);
	}
};

template<class T>
class unit_selection_org_bar : public vertical_progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);

		float total_org = 0.0f;
		int32_t unit_count = 0;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			state.world.army_for_each_army_membership_as_army(content, [&](dcon::army_membership_id nmid) {
				auto regiment = dcon::fatten(state.world, state.world.army_membership_get_regiment(nmid));
				total_org += regiment.get_org();
				++unit_count;
			});
		} else {
			state.world.navy_for_each_navy_membership_as_navy(content, [&](dcon::navy_membership_id nmid) {
				auto ship = dcon::fatten(state.world, state.world.navy_membership_get_ship(nmid));
				total_org += ship.get_org();
				++unit_count;
			});
		}
		total_org /= static_cast<float>(unit_count);
		progress = total_org;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<T>(state, parent);
		float total_org = 0.0f;
		int32_t unit_count = 0;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			state.world.army_for_each_army_membership_as_army(content, [&](dcon::army_membership_id nmid) {
				auto regiment = dcon::fatten(state.world, state.world.army_membership_get_regiment(nmid));
				total_org += regiment.get_org();
				++unit_count;
			});
		} else {
			state.world.navy_for_each_navy_membership_as_navy(content, [&](dcon::navy_membership_id nmid) {
				auto ship = dcon::fatten(state.world, state.world.navy_membership_get_ship(nmid));
				total_org += ship.get_org();
				++unit_count;
			});
		}
		total_org /= static_cast<float>(unit_count);

		auto box = text::open_layout_box(contents, 0);
		text::localised_format_box(state, contents, box, std::string_view("curr_comb_org"));
		text::add_to_layout_box(state, contents, box, text::fp_percentage{ total_org }, text::text_color::yellow);
		text::close_layout_box(contents, box);

		if constexpr(std::is_same_v<T, dcon::army_id>) {
			ui::active_modifiers_description(state, contents, state.local_player_nation, 0, sys::national_mod_offsets::land_organisation, true);
		} else {
			ui::active_modifiers_description(state, contents, state.local_player_nation, 0, sys::national_mod_offsets::naval_organisation, true);
		}
	}
};


template<class T>
class unit_selection_total_str_text : public simple_text_element_base {
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);

		int32_t total_strength = 0;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			state.world.army_for_each_army_membership_as_army(content, [&](dcon::army_membership_id nmid) {
				auto regiment = dcon::fatten(state.world, state.world.army_membership_get_regiment(nmid));
				total_strength += int32_t(regiment.get_strength() * state.defines.pop_size_per_regiment);
			});
		} else {
			state.world.navy_for_each_navy_membership_as_navy(content, [&](dcon::navy_membership_id nmid) {
				auto ship = dcon::fatten(state.world, state.world.navy_membership_get_ship(nmid));
				++total_strength;
			});
		}

		set_text(state, text::prettify(total_strength));
	}
};

template<class T>
class unit_selection_attrition_icon : public image_element_base {
public:
	bool visible = false;
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		visible = military::will_recieve_attrition(state, content);
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			image_element_base::render(state, x, y);
	}
};

template<class T>
class unit_selection_attrition_amount : public color_text_element {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		auto amount = military::attrition_amount(state, content);
		if(amount > 0) {
			set_text(state, text::format_percentage(amount, 1));
			color = text::text_color::red;
		} else {
			set_text(state, "");
		}
	}
};

class u_row_selectonly_button : public button_element_base {
private:
	void on_update(sys::state& state) noexcept override {
		
	}
	// On normal left click, select just the clicked unit and clear all other selected units
	void button_action(sys::state& state) noexcept override {
		game_scene::deselect_units(state);
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto army = std::get<dcon::army_id>(foru);
			state.select(army);

		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto navy = std::get<dcon::navy_id>(foru);
			state.select(navy);
		}
		state.game_state_updated.store(true);
	}
	// On shift left click, add the clicked unit the pending shift selected units. When shift stops being held-down it will select these units
	void button_shift_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto army = std::get<dcon::army_id>(foru);
			auto found = std::find(state.ui_state.pending_shift_selected_armies.begin(), state.ui_state.pending_shift_selected_armies.end(), army);
			if(found == state.ui_state.pending_shift_selected_armies.end()) {
				state.ui_state.pending_shift_selected_armies.push_back(army);
			}
			else {
				state.ui_state.pending_shift_selected_armies.erase(found);
			}

		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto navy = std::get<dcon::navy_id>(foru);
			auto found = std::find(state.ui_state.pending_shift_selected_navies.begin(), state.ui_state.pending_shift_selected_navies.end(), navy);
			if(found == state.ui_state.pending_shift_selected_navies.end()) {
				state.ui_state.pending_shift_selected_navies.push_back(navy);
			} else {
				state.ui_state.pending_shift_selected_navies.erase(found);
			}
		}
		state.game_state_updated.store(true);
	}



	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		// nudge to the right when it is selected
		constexpr int32_t selected_increment_x = 20;
		// Nudge to the right abit if the scrollbar is present
		int32_t scrollbar_x_increment = [&]() {
			if(state.selected_armies.size() > 6 || state.selected_navies.size() > 6) {
				return 16;
			}
			else {
				return 0;
			}
		}();
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto army = std::get<dcon::army_id>(foru);
			auto found = std::find(state.ui_state.pending_shift_selected_armies.begin(), state.ui_state.pending_shift_selected_armies.end(), army);
			// If already selected, nudge element to the right
			if(found != state.ui_state.pending_shift_selected_armies.end()) {
				button_element_base::render(state, x + selected_increment_x + scrollbar_x_increment, y);
				return;
			}

		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto navy = std::get<dcon::navy_id>(foru);
			auto found = std::find(state.ui_state.pending_shift_selected_navies.begin(), state.ui_state.pending_shift_selected_navies.end(), navy);
			// If already selected, nudge element to the right
			if(found != state.ui_state.pending_shift_selected_navies.end()) {
				button_element_base::render(state, x + selected_increment_x + scrollbar_x_increment, y);
				return;
			}
		}
		button_element_base::render(state, x + scrollbar_x_increment, y);

	}

};

template<class T>
class unit_panel_dynamic_tinted_bg : public opaque_element_base {
public:
	uint32_t color = 0;

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<T>(state, parent);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			if(military::get_effective_unit_commander(state, content) == state.local_player_nation) {
				color = sys::pack_color(210, 255, 210);
			} else {
				color = sys::pack_color(170, 190, 170);
			}
		} else {
			if(military::get_effective_unit_commander(state, content) == state.local_player_nation) {
				color = sys::pack_color(210, 210, 255);
			} else {
				color = sys::pack_color(170, 170, 190);
			}
		}
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		dcon::gfx_object_id gid;
		if(base_data.get_element_type() == element_type::image) {
			gid = base_data.data.image.gfx_object;
		} else if(base_data.get_element_type() == element_type::button) {
			gid = base_data.data.button.button_image;
		}
		if(gid) {
			auto const& gfx_def = state.ui_defs.gfx[gid];
			if(gfx_def.primary_texture_handle) {
				if(gfx_def.number_of_frames > 1) {
					ogl::render_tinted_subsprite(state, frame,
						gfx_def.number_of_frames, float(x), float(y), float(base_data.size.x), float(base_data.size.y),
						sys::red_from_int(color), sys::green_from_int(color), sys::blue_from_int(color),
						ogl::get_texture_handle(state, gfx_def.primary_texture_handle, gfx_def.is_partially_transparent()),
						base_data.get_rotation(), gfx_def.is_vertically_flipped(),
						state.world.locale_get_native_rtl(state.font_collection.get_current_locale()));
				} else {
					ogl::render_tinted_textured_rect(state, float(x), float(y), float(base_data.size.x), float(base_data.size.y),
						sys::red_from_int(color), sys::green_from_int(color), sys::blue_from_int(color),
						ogl::get_texture_handle(state, gfx_def.primary_texture_handle, gfx_def.is_partially_transparent()),
						base_data.get_rotation(), gfx_def.is_vertically_flipped(),
						state.world.locale_get_native_rtl(state.font_collection.get_current_locale()));
				}
			}
		}
	}
};

template<class T>
class unit_selection_panel : public window_element_base {
	dcon::gfx_object_id disband_gfx{};
	unit_selection_disband_too_small_button* disband_too_small_btn = nullptr;
public:
	window_element_base* reorg_window = nullptr;
	window_element_base* combat_window = nullptr;

	void on_create(sys::state& state) noexcept override {
		{
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				auto win2 = make_regiment_reorg_window(state, state.ui_state.defs_by_name.find(state.lookup_key("reorg_window"))->second.definition);
				win2->base_data.position.y = base_data.position.y - 29;
				win2->set_visible(state, false);
				reorg_window = win2.get();
				add_child_to_front(std::move(win2));
			} else {
				auto win2 = make_ship_reorg_window(state, state.ui_state.defs_by_name.find(state.lookup_key("reorg_window"))->second.definition);
				win2->base_data.position.y = base_data.position.y - 29;
				win2->set_visible(state, false);
				reorg_window = win2.get();
				add_child_to_front(std::move(win2));
			}
		}
		window_element_base::on_create(state);
		if(disband_too_small_btn && disband_gfx) {
			disband_too_small_btn->base_data.data.button.button_image = disband_gfx;
		}
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unitpanel_bg") {
			return make_element_by_type<unit_panel_dynamic_tinted_bg<T>>(state, id);
		} else if(name == "leader_prestige_icon") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "leader_prestige_bar") {
			return make_element_by_type<leader_prestige_progress_bar<T>>(state, id);
		} else if(name == "prestige_bar_frame") {
			return make_element_by_type<image_element_base>(state, id);
		} else if(name == "unitname") {
			auto ptr = make_element_by_type<unit_selection_unit_name_text<T>>(state, id);
			ptr->base_data.position.x += 9;
			ptr->base_data.position.y += 4;
			return ptr;
		} else if(name == "only_unit_from_selection_button") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "remove_unit_from_selection_button") {
			return make_element_by_type<unit_selection_close_button>(state, id);
		} else if(name == "newunitbutton") {
			return make_element_by_type<unit_selection_new_unit_button<T>>(state, id);
		} else if(name == "splitinhalf") {
			return make_element_by_type<unit_selection_split_in_half_button<T>>(state, id);
		} else if(name == "disbandbutton") {
			auto ptr = make_element_by_type<unit_selection_disband_button<T>>(state, id);
			disband_gfx = ptr->base_data.data.button.button_image;
			return ptr;
		} else if(name == "disbandtoosmallbutton") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				auto ptr = make_element_by_type<unit_selection_disband_too_small_button>(state, id);
				disband_too_small_btn = ptr.get();
				return ptr;
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "str_bar") {
			return make_element_by_type<unit_selection_str_bar<T>>(state, id);
		} else if(name == "org_bar") {
			return make_element_by_type<unit_selection_org_bar<T>>(state, id);
		} else if(name == "unitattrition_icon") {
			return make_element_by_type<unit_selection_attrition_icon<T>>(state, id);
		} else if(name == "unitattrition") {
			return make_element_by_type<unit_selection_attrition_amount<T>>(state, id);
		} else if(name == "unitstrength") {
			return make_element_by_type<unit_selection_total_str_text<T>>(state, id);
		} else if(name == "unitlocation") {
			return make_element_by_type<unit_selection_unit_location_text<T>>(state, id);
		} else if(name == "unit_location_button") {
			return make_element_by_type<unit_selection_unit_location_button<T>>(state, id);
		} else if(name == "unitleader") {
			return make_element_by_type<unit_selection_leader_name<T>>(state, id);
		} else if(name == "leader_button") {
			return make_element_by_type<unit_selection_change_leader_button<T>>(state, id);
		} else if(name == "unit_activity") {
			return make_element_by_type<image_element_base>(state, id);
		} else if(name == "leader_photo") {
			return make_element_by_type<unit_selection_leader_image<T>>(state, id);
		} else if(name == "unit_upgrade_button") {
			auto ptr = make_element_by_type<unit_selection_unit_upgrade_button>(state, id);
			move_child_to_front(ptr.get());
			return ptr;
		} else {
			return nullptr;
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<element_selection_wrapper<unitpanel_action>>()) {
			auto action = any_cast<element_selection_wrapper<unitpanel_action>>(payload).data;
			switch(action) {
			case unitpanel_action::close:
			{
				// Bucket Carry, we dont handle this, but the parent does
				parent->impl_get(state, payload);
				// Tell reorg window to clean up after itself
				Cyto::Any cpayload = element_selection_wrapper<reorg_win_action>{ reorg_win_action{reorg_win_action::close} };
				reorg_window->impl_get(state, cpayload);
				break;
			} case unitpanel_action::reorg:
			{
				reorg_window->is_visible() ? reorg_window->set_visible(state, false) : reorg_window->set_visible(state, true);
				reorg_window->impl_on_update(state);
				break;
			} case unitpanel_action::changeleader:
			{
				break;
			} case unitpanel_action::upgrade:
			{
				return message_result::unseen;
			}
			default:
			{
				break;
			}
			}
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

template<std::size_t N>
class selected_army_group_land_details_item : public window_element_base {
private:
	simple_text_element_base* unitamount_text = nullptr;
	simple_text_element_base* unitstrength_text = nullptr;
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unit_amount") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			unitamount_text = ptr.get();
			return ptr;
		} else if(name == "unit_strength") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			unitstrength_text = ptr.get();
			return ptr;
		} else if(name == "unit_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			ptr->frame = N;
			return ptr;
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(parent) {
			uint16_t totalunits = 0;
			uint32_t totalpops = 0;

			if(state.selected_army_group) {
				auto group = fatten(state.world, state.selected_army_group);
				for(auto regiment_membership : group.get_automated_army_group_membership_regiment()) {
					auto fat = regiment_membership.get_regiment().get_regiment_from_automation();
					auto strenght = fat.get_strength() * state.defines.pop_size_per_regiment;
					unitstrength_text->set_visible(state, true);

					dcon::unit_type_id utid = fat.get_type();
					auto result = utid ? state.military_definitions.unit_base_definitions[utid].type : military::unit_type::infantry;
					if constexpr(N == 0) {
						if(result == military::unit_type::infantry) {
							totalunits++;
							totalpops += uint32_t(strenght);
						}
					} else if constexpr(N == 1) {
						if(result == military::unit_type::cavalry) {
							totalunits++;
							totalpops += uint32_t(strenght);
						}
					} else if constexpr(N == 2) {
						if(result == military::unit_type::support || result == military::unit_type::special) {
							totalunits++;
							totalpops += uint32_t(strenght);
						}
					}
				}
			}
			unitamount_text->set_text(state, text::format_float(totalunits, 0));
			unitstrength_text->set_text(state, text::format_wholenum(totalpops));
		}
	}
};

template<std::size_t N>
class selected_army_group_sea_details_item : public window_element_base {
private:
	simple_text_element_base* unitamount_text = nullptr;
	simple_text_element_base* unitstrength_text = nullptr;
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unit_amount") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			unitamount_text = ptr.get();
			return ptr;
		} else if(name == "unit_strength") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			unitstrength_text = ptr.get();
			return ptr;
		} else if(name == "unit_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			ptr->frame = 3 + N;
			return ptr;
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(parent) {
			unitstrength_text->set_visible(state, false);
			uint16_t total = 0;

			if(state.selected_army_group) {
				auto army_group = fatten(state.world, state.selected_army_group);

				for(auto navy_membership : army_group.get_automated_army_group_membership_navy()) {
					auto fat = navy_membership.get_navy();

					for(auto n : fat.get_navy_membership()) {
						dcon::unit_type_id utid = n.get_ship().get_type();
						auto result = utid ? state.military_definitions.unit_base_definitions[utid].type : military::unit_type::infantry;
						if constexpr(N == 0) {
							if(result == military::unit_type::big_ship) {
								total++;
							}
						} else if constexpr(N == 1) {
							if(result == military::unit_type::light_ship) {
								total++;
							}
						} else if constexpr(N == 2) {
							if(result == military::unit_type::transport) {
								total++;
							}
						}
					}
				}
			}

			unitamount_text->set_text(state, text::format_float(total, 0));
		}
	}
};

template<class T, std::size_t N>
class unit_details_type_item : public window_element_base {
private:
	simple_text_element_base* unitamount_text = nullptr;
	simple_text_element_base* unitstrength_text = nullptr;
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unit_amount") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			unitamount_text = ptr.get();
			return ptr;
		} else if(name == "unit_strength") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			unitstrength_text = ptr.get();
			return ptr;
		} else if(name == "unit_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				ptr->frame = N;
			} else {
				ptr->frame = 3 + N;
			}
			return ptr;
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(parent) {
			Cyto::Any payload = T{};
			parent->impl_get(state, payload);
			auto content = any_cast<T>(payload);
			auto fat = dcon::fatten(state.world, content);

			if constexpr(std::is_same_v<T, dcon::army_id>) {
				unitstrength_text->set_visible(state, true);

				uint16_t totalunits = 0;
				uint32_t totalpops = 0;
				for(auto n : fat.get_army_membership()) {
					dcon::unit_type_id utid = n.get_regiment().get_type();
					auto result = utid ? state.military_definitions.unit_base_definitions[utid].type : military::unit_type::infantry;
					if constexpr(N == 0) {
						if(result == military::unit_type::infantry) {
							totalunits++;
							totalpops += uint32_t(state.world.regiment_get_strength(n.get_regiment().id) * state.defines.pop_size_per_regiment);
						}
					} else if constexpr(N == 1) {
						if(result == military::unit_type::cavalry) {
							totalunits++;
							totalpops += uint32_t(state.world.regiment_get_strength(n.get_regiment().id) * state.defines.pop_size_per_regiment);
						}
					} else if constexpr(N == 2) {
						if(result == military::unit_type::support || result == military::unit_type::special) {
							totalunits++;
							totalpops += uint32_t(state.world.regiment_get_strength(n.get_regiment().id) * state.defines.pop_size_per_regiment);
						}
					}
				}
				unitamount_text->set_text(state, text::format_float(totalunits, 0));
				unitstrength_text->set_text(state, text::format_wholenum(totalpops));
			} else {
				unitstrength_text->set_visible(state, false);
				uint16_t total = 0;
				for(auto n : fat.get_navy_membership()) {
					dcon::unit_type_id utid = n.get_ship().get_type();
					auto result = utid ? state.military_definitions.unit_base_definitions[utid].type : military::unit_type::infantry;
					if constexpr(N == 0) {
						if(result == military::unit_type::big_ship) {
							total++;
						}
					} else if constexpr(N == 1) {
						if(result == military::unit_type::light_ship) {
							total++;
						}
					} else if constexpr(N == 2) {
						if(result == military::unit_type::transport) {
							total++;
						}
					}
				}
				unitamount_text->set_text(state, text::format_float(total, 0));
			}
		}
	}
};


class unit_details_load_army_button : public button_element_base {
public:
	bool visible = false;

	void button_action(sys::state& state) noexcept override {
		auto a = retrieve<dcon::army_id>(state, parent);
		auto p = state.world.army_get_location_from_army_location(a);
		auto army_owner = state.world.army_get_controller_from_army_control(a);
		int32_t max_cap = 0;
		for(auto n : state.world.province_get_navy_location(p)) {
			if(n.get_navy().get_controller_from_navy_control() == army_owner &&
				!bool(n.get_navy().get_battle_from_navy_battle_participation())) {
				max_cap = std::max(military::free_transport_capacity(state, n.get_navy()), max_cap);
			}
		}
		if(!command::can_embark_army(state, state.local_player_nation, a)
			&& max_cap > 0) { //require splitting
			auto regs = state.world.army_get_army_membership(a);
			int32_t army_cap = int32_t(regs.end() - regs.begin());
			int32_t to_split = army_cap - max_cap;
			// split extra regiments out first
			std::vector<dcon::regiment_id> regiments_to_split;
			for(auto reg : state.world.army_get_army_membership(a)) {
				if(to_split == 0)
					break;

				regiments_to_split.push_back(reg.get_regiment());
				--to_split;
			}
			command::split_army(state, state.local_player_nation, a, regiments_to_split);
			command::embark_army(state, state.local_player_nation, a);
		} else { //no split
			command::embark_army(state, state.local_player_nation, a);
		}
	}
	void on_update(sys::state& state) noexcept override {
		auto a = retrieve<dcon::army_id>(state, parent);
		auto p = state.world.army_get_location_from_army_location(a);
		auto army_owner = state.world.army_get_controller_from_army_control(a);
		visible = !bool(state.world.army_get_navy_from_army_transport(a)); //not already in ship
		disabled = true;
		frame = 0;
		if(visible) {
			int32_t max_cap = 0;
			for(auto n : state.world.province_get_navy_location(p)) {
				if(n.get_navy().get_controller_from_navy_control() == army_owner &&
					!bool(n.get_navy().get_battle_from_navy_battle_participation())) {
					max_cap = std::max(military::free_transport_capacity(state, n.get_navy()), max_cap);
				}
			}
			disabled = max_cap <= 0;
			//require splitting
			if(!command::can_embark_army(state, state.local_player_nation, a)
				&& max_cap > 0) {
				frame = 1;
			}
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto n = retrieve<dcon::army_id>(state, parent);
		auto loc = state.world.army_get_location_from_army_location(n);

		text::add_line(state, contents, "uw_load_is_valid");
		text::add_line_with_condition(state, contents, "alice_load_unload_1", command::can_embark_army(state, state.local_player_nation, n));
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			button_element_base::render(state, x, y);
	}
	message_result test_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type t) noexcept override {
		if(visible)
			return button_element_base::test_mouse(state, x, y, t);
		return message_result::unseen;
	}
};
class unit_details_unload_army_button : public button_element_base {
public:
	bool visible = false;

	void button_action(sys::state& state) noexcept override {
		auto n = retrieve<dcon::army_id>(state, parent);
		command::embark_army(state, state.local_player_nation, n);
	}
	void on_update(sys::state& state) noexcept override {
		auto n = retrieve<dcon::army_id>(state, parent);
		auto tprted = state.world.army_get_navy_from_army_transport(n);
		auto loc = state.world.army_get_location_from_army_location(n);

		visible = bool(tprted);

		if(loc.index() >= state.province_definitions.first_sea_province.index()) {
			disabled = true;
		} else {
			disabled = false;
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto n = retrieve<dcon::army_id>(state, parent);
		auto tprted = state.world.army_get_navy_from_army_transport(n);
		auto loc = state.world.army_get_location_from_army_location(n);

		text::add_line(state, contents, "uw_unload_valid");
		text::add_line_with_condition(state, contents, "alice_load_unload_2", bool(tprted));
		text::add_line_with_condition(state, contents, "alice_load_unload_3", loc.index() < state.province_definitions.first_sea_province.index());
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			button_element_base::render(state, x, y);
	}
	message_result test_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type t) noexcept override {
		if(visible)
			return button_element_base::test_mouse(state, x, y, t);
		return message_result::unseen;
	}
};
class unit_details_unload_navy_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto n = retrieve<dcon::navy_id>(state, parent);
		auto tprted = state.world.navy_get_army_transport(n);
		std::vector<dcon::army_id> tmp;
		for(auto t : tprted)
			tmp.push_back(t.get_army());
		for(auto a : tmp)
			command::embark_army(state, state.local_player_nation, a);
	}

	void on_update(sys::state& state) noexcept override {
		auto n = retrieve<dcon::navy_id>(state, parent);
		auto tprted = state.world.navy_get_army_transport(n);
		auto loc = state.world.navy_get_location_from_navy_location(n);

		if(tprted.begin() == tprted.end() || loc.index() >= state.province_definitions.first_sea_province.index()) {
			disabled = true;
		} else {
			disabled = false;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto n = retrieve<dcon::navy_id>(state, parent);
		auto tprted = state.world.navy_get_army_transport(n);
		auto loc = state.world.navy_get_location_from_navy_location(n);

		text::add_line(state, contents, "alice_unload_fleet");
		text::add_line_with_condition(state, contents, "alice_load_unload_4", tprted.begin() != tprted.end());
		text::add_line_with_condition(state, contents, "alice_load_unload_5", loc.index() < state.province_definitions.first_sea_province.index());
	}
};

class navy_transport_text : public simple_text_element_base {
public:
	void on_create(sys::state& state) noexcept override {
		base_data.position.x -= int16_t(50);
		simple_text_element_base::on_create(state);
	}
	void on_update(sys::state& state) noexcept override {
		auto n = retrieve<dcon::navy_id>(state, parent);

		auto tcap = military::transport_capacity(state, n);
		auto tfree = military::free_transport_capacity(state, n);
		text::substitution_map sub;
		if(tcap != tfree) {
			auto txt = std::to_string(tfree) + " (" + std::to_string(tcap) + ")";
			text::add_to_substitution_map(sub, text::variable_type::num, std::string_view(txt));
			set_text(state, text::resolve_string_substitution(state, std::string_view("load_capacity_label"), sub));
		} else {
			text::add_to_substitution_map(sub, text::variable_type::num, tcap);
			set_text(state, text::resolve_string_substitution(state, std::string_view("load_capacity_label"), sub));
		}
	}

};

class unit_details_hunt_rebels : public button_element_base {
public:
	bool visible = false;
	void on_update(sys::state& state) noexcept override {
		auto a = retrieve<dcon::army_id>(state, parent);
		visible = !state.world.army_get_is_rebel_hunter(a) && state.world.army_get_controller_from_army_control(a) == state.local_player_nation;
	}
	message_result test_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		if(visible)
			return button_element_base::test_mouse(state, x, y, type);
		return message_result::unseen;
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "unit_enable_rebel_hunt");
	}
	void button_action(sys::state& state) noexcept override {
		command::toggle_rebel_hunting(state, state.local_player_nation, retrieve<dcon::army_id>(state, parent));
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			button_element_base::render(state, x, y);
	}
};
class unit_details_dont_hunt_rebels : public button_element_base {
public:
	bool visible = false;
	void on_update(sys::state& state) noexcept override {
		auto a = retrieve<dcon::army_id>(state, parent);
		visible = state.world.army_get_is_rebel_hunter(a) && state.world.army_get_controller_from_army_control(a) == state.local_player_nation;
	}
	message_result test_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		if(visible)
			return button_element_base::test_mouse(state, x, y, type);
		return message_result::unseen;
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_unit_disable_rebel_hunt");
	}
	void button_action(sys::state& state) noexcept override {
		command::toggle_rebel_hunting(state, state.local_player_nation, retrieve<dcon::army_id>(state, parent));
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			button_element_base::render(state, x, y);
	}
};
class unit_details_ai_controlled : public checkbox_button {
public:
	bool is_active(sys::state& state) noexcept override {
		return state.world.army_get_is_ai_controlled(retrieve<dcon::army_id>(state, parent));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_ai_controlled_unit");
	}
	void button_action(sys::state& state) noexcept override {
		auto a = retrieve<dcon::army_id>(state, parent);
		command::toggle_unit_ai_control(state, state.local_player_nation, a);
	}
	void on_update(sys::state& state) noexcept override {
		auto a = retrieve<dcon::army_id>(state, parent);
		disabled = state.world.army_get_controller_from_army_control(a) != state.local_player_nation;
	}
};

template<military::unit_consumption_type consume_type, concepts::military_unit unit_type>
void explain_unit_consumption(sys::state& state, unit_type unit, text::columnar_layout& contents) {
	tagged_vector<float, dcon::commodity_id> commodities_satisfied_no_loss(state.world.commodity_size());
	tagged_vector<float, dcon::commodity_id> commodities_actual_satisfied(state.world.commodity_size());
	tagged_vector<float, dcon::commodity_id> commodities_satisfied_w_throughput(state.world.commodity_size());
	tagged_vector<float, dcon::commodity_id> commodities_satisfied_w_loss(state.world.commodity_size());

	// We get the last required supplies instead of the future required supplies because all the route data is current
	tagged_vector<float, dcon::commodity_id> commodities_required = military::unit_get_last_required_goods_need<consume_type>(state, unit);

	auto for_each_relevant_unit_commodity = [&]<typename F>(F && func) {
		if constexpr(consume_type == military::unit_consumption_type::supply) {
			state.world.for_each_unit_supply_commodity(func);
		} else if constexpr(consume_type == military::unit_consumption_type::reinforcement) {
			state.world.for_each_unit_build_commodity(func);
		}
	};

	float national_penalty = [&]() {
		if constexpr(std::is_same_v<unit_type, dcon::navy_id>) {
			return military::get_over_naval_cap_penalty_modifier(state, military::unit_get_controller(state, unit));
		}
		else {
			return 1.0f;
		}
	}();

	auto routes = military::unit_get_supply_routes(state, unit);

	for(auto route : routes) {
		float throughput = logistics::supply_route_get_throughput(state, route.id);
		float supply_loss = logistics::supply_route_get_supply_loss(state, route.id);
		if(logistics::supply_route_is_active(state, route.id)) {
			for_each_relevant_unit_commodity([&](auto com_id) {
				dcon::commodity_id base_commodity = economy::unit_commodity_get_base_commodity(state, com_id);
				float com_supply_loss_mod = state.world.commodity_get_supply_loss_rate(base_commodity);
				float loss_mult = logistics::supply_loss_to_loss_multiplier(state, supply_loss, com_supply_loss_mod);
				float buffered_amount = logistics::military_route_get_buffered_goods(state, route.id, com_id);
				commodities_actual_satisfied[base_commodity] += (buffered_amount * throughput * loss_mult * national_penalty);
				commodities_satisfied_no_loss[base_commodity] += buffered_amount * national_penalty;
				commodities_satisfied_w_throughput[base_commodity] += (buffered_amount * throughput * national_penalty);
				commodities_satisfied_w_loss[base_commodity] += (buffered_amount * loss_mult * national_penalty);
			});
		}
	}
	economy::for_each_commodity_no_money(state, [&](dcon::commodity_id com_id) {
		if(commodities_required[com_id] > 0.0f) {
			float satisfaction = commodities_actual_satisfied[com_id] / commodities_required[com_id];
			int32_t display_satisfaction = int32_t(satisfaction * 100);
			float supply_route_loss = (commodities_satisfied_no_loss[com_id] == 0.0f ? 0.0f : 1.0f - (commodities_satisfied_w_loss[com_id] / commodities_satisfied_no_loss[com_id]));
			float num_satisfied = commodities_actual_satisfied[com_id];
			float num_required = commodities_required[com_id];
			float avg_throughput = (commodities_satisfied_no_loss[com_id] == 0.0f ? 0.0f : std::min(commodities_satisfied_w_throughput[com_id] / commodities_satisfied_no_loss[com_id], 1.0f));

			text::substitution_map sub{};
			auto com_icon = text::get_commodity_text_icon(state, com_id);
			//text::add_to_substitution_map(sub, text::variable_type::what, std::string_view(com_icon));
			text::add_to_substitution_map(sub, text::variable_type::val, text::fp_three_places{ num_satisfied });
			text::add_to_substitution_map(sub, text::variable_type::value, text::fp_three_places{ num_required });
			text::add_to_substitution_map(sub, text::variable_type::total, text::int_wholenum{ display_satisfaction });
			text::add_to_substitution_map(sub, text::variable_type::x, text::fp_percentage_two_places{ supply_route_loss });
			text::add_to_substitution_map(sub, text::variable_type::y, text::fp_percentage_two_places{ avg_throughput });
			auto box = text::open_layout_box(contents);
			text::add_unparsed_text_to_layout_box(state, contents, box, com_icon);
			if(satisfaction == 1 || satisfaction >= 0.95) {
				text::localised_format_box(state, contents, box, "unit_current_supply_high", sub);
			} else if(satisfaction < 0.95 && satisfaction >= 0.5) {
				text::localised_format_box(state, contents, box, "unit_current_supply_mid", sub);
			} else {
				text::localised_format_box(state, contents, box, "unit_current_supply_low", sub);
			}
			text::close_layout_box(contents, box);
		}
	});
}


class unit_supply_bar : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto army = retrieve<dcon::army_id>(state, parent);
		auto navy = retrieve<dcon::navy_id>(state, parent);

		float total_satisfied = 0.0f;
		float total_required = 0.0f;
		if(army) {
			auto commodities_required = military::unit_get_last_required_goods_need<military::unit_consumption_type::supply>(state, army);
			auto commodities_fufilled = military::unit_get_last_fufilled_goods_need<military::unit_consumption_type::supply>(state, army);
			economy::for_each_commodity_no_money(state, [&](dcon::commodity_id com_id) {
				total_satisfied += commodities_fufilled[com_id];
				total_required += commodities_required[com_id];
			});
			
		} else if(navy) {
			auto commodities_required = military::unit_get_last_required_goods_need<military::unit_consumption_type::supply>(state, navy);
			auto commodities_fufilled = military::unit_get_last_fufilled_goods_need<military::unit_consumption_type::supply>(state, navy);
			economy::for_each_commodity_no_money(state, [&](dcon::commodity_id com_id) {
				total_satisfied += commodities_fufilled[com_id];
				total_required += commodities_required[com_id];
			});
		}
		if(total_required == 0.0f) {
			progress = 1.0f;
		} else {
			progress = total_satisfied / total_required;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto army = retrieve<dcon::army_id>(state, parent);
		auto navy = retrieve<dcon::navy_id>(state, parent);
		if(army) {
			text::add_line(state, contents, "unit_current_supply_land", text::variable_type::val, int16_t(progress * 100.0f));
			explain_unit_consumption<military::unit_consumption_type::supply>(state, army, contents);
		}
		else if(navy) {
			float naval_cap_penalty = military::get_over_naval_cap_penalty_modifier(state, state.world.navy_get_controller_from_navy_control(navy));
			text::add_line(state, contents, "unit_current_supply_naval", text::variable_type::val, int16_t(progress * 100.0f), text::variable_type::penalty, int16_t((1.0f - naval_cap_penalty) * 100.0f));
			explain_unit_consumption<military::unit_consumption_type::supply>(state, navy, contents);
		}

	}
};



class unit_reinforcement_bar : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto army = retrieve<dcon::army_id>(state, parent);
		auto navy = retrieve<dcon::navy_id>(state, parent);

		float total_satisfied = 0.0f;
		float total_required = 0.0f;
		if(army) {
			auto commodities_required = military::unit_get_last_required_goods_need<military::unit_consumption_type::reinforcement>(state, army);
			auto commodities_fufilled = military::unit_get_last_fufilled_goods_need<military::unit_consumption_type::reinforcement>(state, army);
			economy::for_each_commodity_no_money(state, [&](dcon::commodity_id com_id) {
				total_satisfied += commodities_fufilled[com_id];
				total_required += commodities_required[com_id];
			});
		} else if(navy) {
			auto commodities_required = military::unit_get_last_required_goods_need<military::unit_consumption_type::reinforcement>(state, navy);
			auto commodities_fufilled = military::unit_get_last_fufilled_goods_need<military::unit_consumption_type::reinforcement>(state, navy);
			economy::for_each_commodity_no_money(state, [&](dcon::commodity_id com_id) {
				total_satisfied += commodities_fufilled[com_id];
				total_required += commodities_required[com_id];
			});
		}
		if(total_required == 0.0f) {
			progress = 1.0f;
		} else {
			progress = total_satisfied / total_required;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto army = retrieve<dcon::army_id>(state, parent);
		auto navy = retrieve<dcon::navy_id>(state, parent);
		if(army) {
			text::add_line(state, contents, "unit_current_reinforcement_land", text::variable_type::val, int16_t(progress * 100.0f));
			explain_unit_consumption<military::unit_consumption_type::reinforcement>(state, army, contents);
		}
		else if(navy) {
			float naval_limit_penalty = military::get_over_naval_cap_penalty_modifier(state, state.world.navy_get_controller_from_navy_control(navy));
			text::add_line(state, contents, "unit_current_reinforcement_naval", text::variable_type::val, int16_t(progress * 100.0f), text::variable_type::penalty, int16_t((1.0f - naval_limit_penalty) * 100.0f));
			explain_unit_consumption<military::unit_consumption_type::reinforcement>(state, navy, contents);
		}

	}
};













class main_template_composition_label : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto contents = text::create_endless_layout(
			state,
			internal_layout,
			text::layout_parameters{
				0,
				0,
				static_cast<int16_t>(base_data.size.x),
				static_cast<int16_t>(base_data.size.y),
				base_data.data.text.font_handle,
				0,
				text::alignment::left,
				text::text_color::white,
				true
			});

		auto box = text::open_layout_box(contents);

		for(dcon::unit_type_id::value_base_t i = 0; i < state.military_definitions.unit_base_definitions.size(); i++) {
			auto amount = state.ui_state.current_template == -1 ? uint8_t(0) : state.ui_state.templates[state.ui_state.current_template].amounts[i];

			if(amount < 1) {
				continue;
			}

			auto const utid = dcon::unit_type_id(i);

			std::string padding = i < 10 ? "0" : "";

			text::add_to_layout_box(state, contents, box, text::int_wholenum{ amount });

			std::string description = "@*" + padding + std::to_string(i);

			text::add_unparsed_text_to_layout_box(state, contents, box, description);
		}

		text::close_layout_box(contents, box);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "unit_macro_template_tooltip");
	}
};

class apply_template_to_army_location_button : public button_element_base {
	std::vector<dcon::province_id> provinces;
public:
	void on_create(sys::state& state) noexcept override {
		button_element_base::on_create(state);
	}
	void on_update(sys::state& state) noexcept override {
		disabled = false;
	}
	void button_action(sys::state& state) noexcept override {
		if(state.ui_state.current_template == -1)
			return;

		auto army = retrieve<dcon::army_id>(state, parent);
		auto army_location = state.world.army_get_location_from_army_location(army);

		state.fill_vector_of_connected_provinces(army_location, true, provinces);
		if(provinces.empty())
			return;

		std::array<uint8_t, sys::macro_builder_template::max_types> current_distribution;
		current_distribution.fill(0);

		for(auto reg : state.world.army_get_army_membership(army)) {
			current_distribution[reg.get_regiment().get_type().index()] += 1;
		}

		state.build_up_to_template_land(
			state.ui_state.templates[state.ui_state.current_template],
			army_location,
			provinces,
			current_distribution
		);
	}
};

class apply_template_container : public window_element_base {
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "composition") {
			// Macro builder template label on unit panel window
			return make_element_by_type<main_template_composition_label>(state, id);
		} else if(name == "background") {
			return make_element_by_type< apply_template_to_army_location_button>(state, id);
		} else {
			return nullptr;
		}
	}
};

class move_siege_order_button : public button_element_base {
	void on_update(sys::state& state) noexcept override {
		bool order_selected = state.ui_state.selected_army_order == military::special_army_order::move_to_siege;

		if(order_selected) {
			frame = 1;
		} else {
			frame = 0;
		}
	}

	// US7AC2 Enable "Move and Siege" with a button
	void button_action(sys::state& state) noexcept override {
		// First click selects the order
		if(state.ui_state.selected_army_order != military::special_army_order::move_to_siege) {
			state.ui_state.selected_army_order = military::special_army_order::move_to_siege;
		}
		// Second click deselects it
		else {
			state.ui_state.selected_army_order = military::special_army_order::none;
		}
		impl_on_update(state);
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		on_update(state);
		button_element_base::render(state, x, y);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	// US8AC3 Toggle move and siege order on V.
	message_result impl_on_key_down(sys::state& state, sys::virtual_key key, sys::key_modifiers mods) noexcept override {
		message_result res = message_result::unseen;

		if(key == sys::virtual_key::V) {
			button_action(state);
		}

		return res;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "move_to_siege");
		text::add_line(state, contents, "move_to_siege_desc");
	}
};

class strategic_redeployment_order_button : public button_element_base {
	void on_update(sys::state& state) noexcept override {
		bool order_selected = state.ui_state.selected_army_order == military::special_army_order::strategic_redeployment;

		if(order_selected) {
			frame = 3;
		} else {
			frame = 2;
		}
	}

	// US8AC2 Button to order Strategic Redeployment
	void button_action(sys::state& state) noexcept override {
		// First click selects the order
		if(state.ui_state.selected_army_order != military::special_army_order::strategic_redeployment) {
			state.ui_state.selected_army_order = military::special_army_order::strategic_redeployment;
		}
		// Second click deselects it
		else {
			state.ui_state.selected_army_order = military::special_army_order::none;
		}
		impl_on_update(state);
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		on_update(state);
		button_element_base::render(state, x, y);
	}

	// US8AC3 Toggle strategic redeployment order on B.
	message_result impl_on_key_down(sys::state& state, sys::virtual_key key, sys::key_modifiers mods) noexcept override {
		message_result res = message_result::unseen;

		if(key == sys::virtual_key::B) {
			button_action(state);
		}

		return res;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "strategic_redeployment");
		text::add_line(state, contents, "strategic_redeployment_desc");
	}
};


class u_row_supply_priority_button : public button_element_base {
private:
	void on_update(sys::state& state) noexcept override {
		military::unit_priority priority;
		auto unit = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(unit)) {
			auto army = std::get<dcon::army_id>(unit);
			disabled = !military::can_set_army_supply_priority<command::actor::player>(state, state.local_player_nation, army, military::unit_priority::normal_priority);
			priority = state.world.army_get_supply_priority(army);
		} else {
			auto navy = std::get<dcon::navy_id>(unit);
			disabled = !military::can_set_navy_supply_priority<command::actor::player>(state, state.local_player_nation, navy, military::unit_priority::normal_priority);
			priority = state.world.navy_get_supply_priority(navy);
		}
		switch(priority) {
		case military::unit_priority::high_priority:
			frame = 0;
			break;
		case military::unit_priority::low_priority:
			frame = 1;
			break;
		case military::unit_priority::normal_priority:
			frame = 2;
			break;
		}
	}
	void button_action(sys::state& state) noexcept override {
		military::unit_priority current_priority;
		auto unit = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(unit)) {
			auto army = std::get<dcon::army_id>(unit);
			current_priority = state.world.army_get_supply_priority(army);
			command::set_army_supply_priority(state, state.local_player_nation, army, military::increment_priority(current_priority));
		} else {
			auto navy = std::get<dcon::navy_id>(unit);
			current_priority = state.world.navy_get_supply_priority(navy);
			command::set_navy_supply_priority(state, state.local_player_nation, navy, military::increment_priority(current_priority));
		}
	}
	void button_right_action(sys::state& state) noexcept override {
		military::unit_priority current_priority;
		auto unit = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(unit)) {
			auto army = std::get<dcon::army_id>(unit);
			current_priority = state.world.army_get_supply_priority(army);
			command::set_army_supply_priority(state, state.local_player_nation, army, military::decrement_priority(current_priority));
		} else {
			auto navy = std::get<dcon::navy_id>(unit);
			current_priority = state.world.navy_get_supply_priority(navy);
			command::set_navy_supply_priority(state, state.local_player_nation, navy, military::decrement_priority(current_priority));
		}
	}




	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	virtual void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		military::unit_priority priority;
		military::unit_priority effective_prio;
		auto unit = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(unit)) {
			auto army = std::get<dcon::army_id>(unit);
			priority = state.world.army_get_supply_priority(army);
			effective_prio = military::get_effective_unit_supply_priority(state, army, military::unit_get_controller(state, army));
		} else {
			auto navy = std::get<dcon::navy_id>(unit);
			priority = state.world.navy_get_supply_priority(navy);
			effective_prio = military::get_effective_unit_supply_priority(state, navy, military::unit_get_controller(state, navy));
		}
		switch(priority) {
		case military::unit_priority::high_priority:
			text::add_line(state, contents, "unit_supply_priority_high_tooltip_1");
			break;
		case military::unit_priority::low_priority:
			text::add_line(state, contents, "unit_supply_priority_low_tooltip_1");
			break;
		case military::unit_priority::normal_priority:
			text::add_line(state, contents, "unit_supply_priority_normal_tooltip_1");
			break;
		}
		text::add_line(state, contents, "unit_priority_tooltip_2");
		text::add_line(state, contents, "unit_priority_tooltip_2");
		if(effective_prio == military::unit_priority::high_priority && priority != military::unit_priority::high_priority) {
			text::add_line(state, contents, "unit_priority_tooltip_3");
		}

	}

};

template<typename T>
class supply_priority_button : public button_element_base {
private:
	void on_update(sys::state& state) noexcept override {
		military::unit_priority priority;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto army = retrieve<dcon::army_id>(state, parent);
			disabled = !military::can_set_army_supply_priority<command::actor::player>(state, state.local_player_nation, army, military::unit_priority::normal_priority);
			priority = state.world.army_get_supply_priority(army);
		} else {
			auto navy = retrieve<dcon::navy_id>(state, parent);
			disabled = !military::can_set_navy_supply_priority<command::actor::player>(state, state.local_player_nation, navy, military::unit_priority::normal_priority);
			priority = state.world.navy_get_supply_priority(navy);
		}
		switch(priority) {
		case military::unit_priority::high_priority:
			frame = 0;
			break;
		case military::unit_priority::low_priority:
			frame = 1;
			break;
		case military::unit_priority::normal_priority:
			frame = 2;
			break;
		}
	}
	void button_action(sys::state& state) noexcept override {
		military::unit_priority current_priority;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto army = retrieve<dcon::army_id>(state, parent);
			current_priority = state.world.army_get_supply_priority(army);
			command::set_army_supply_priority(state, state.local_player_nation, army, military::increment_priority(current_priority));
		} else {
			auto navy = retrieve<dcon::navy_id>(state, parent);
			current_priority = state.world.navy_get_supply_priority(navy);
			command::set_navy_supply_priority(state, state.local_player_nation, navy, military::increment_priority(current_priority));
		}
	}
	void button_right_action(sys::state& state) noexcept override {
		military::unit_priority current_priority;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto army = retrieve<dcon::army_id>(state, parent);
			current_priority = state.world.army_get_supply_priority(army);
			command::set_army_supply_priority(state, state.local_player_nation, army, military::decrement_priority(current_priority));
		} else {
			auto navy = retrieve<dcon::navy_id>(state, parent);
			current_priority = state.world.navy_get_supply_priority(navy);
			command::set_navy_supply_priority(state, state.local_player_nation, navy, military::decrement_priority(current_priority));
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	virtual void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		military::unit_priority priority;
		military::unit_priority effective_prio;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto army = retrieve<dcon::army_id>(state, parent);
			priority = state.world.army_get_supply_priority(army);
			effective_prio = military::get_effective_unit_supply_priority(state, army, military::unit_get_controller(state, army) );
		} else {
			auto navy = retrieve<dcon::navy_id>(state, parent);
			priority = state.world.navy_get_supply_priority(navy);
			effective_prio = military::get_effective_unit_supply_priority(state, navy, military::unit_get_controller(state, navy));
		}
		switch(priority) {
		case military::unit_priority::high_priority:
			text::add_line(state, contents, "unit_supply_priority_high_tooltip_1");
			break;
		case military::unit_priority::low_priority:
			text::add_line(state, contents, "unit_supply_priority_low_tooltip_1");
			break;
		case military::unit_priority::normal_priority:
			text::add_line(state, contents, "unit_supply_priority_normal_tooltip_1");
			break;
		}
		text::add_line(state, contents, "unit_priority_tooltip_2");
		if(effective_prio == military::unit_priority::high_priority && priority != military::unit_priority::high_priority) {
			text::add_line(state, contents, "unit_priority_tooltip_3");
		}

	}
};








class pursue_to_engage_order_button : public button_element_base {
	void on_update(sys::state& state) noexcept override {
		bool order_selected = state.ui_state.selected_army_order == military::special_army_order::pursue_to_engage;

		if(order_selected) {
			frame = 5;
		} else {
			frame = 4;
		}
	}

	// US9AC3 Button to order pursue_to_engage
	void button_action(sys::state& state) noexcept override {
		// First click selects the order
		if(state.ui_state.selected_army_order != military::special_army_order::pursue_to_engage) {
			state.ui_state.selected_army_order = military::special_army_order::pursue_to_engage;
		}
		// Second click deselects it
		else {
			state.ui_state.selected_army_order = military::special_army_order::none;
		}
		impl_on_update(state);
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		on_update(state);
		button_element_base::render(state, x, y);
	}

	// US9AC4 Toggle pursue order on N.
	message_result impl_on_key_down(sys::state& state, sys::virtual_key key, sys::key_modifiers mods) noexcept override {
		message_result res = message_result::unseen;

		if(key == sys::virtual_key::N) {
			button_action(state);
		}

		return res;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "pursue_to_engage");
		text::add_line(state, contents, "pursue_to_engage_desc");
	}
};

template<class T>
class unit_details_buttons : public window_element_base {
private:
	simple_text_element_base* navytransport_text = nullptr;
public:
	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			auto ptr = make_element_by_type<unit_details_ai_controlled>(state, "alice_enable_ai_controlled");
			add_child_to_front(std::move(ptr));
		}
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "load_button" && std::is_same_v<T, dcon::army_id>) {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<unit_details_load_army_button>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "unload_button") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<unit_details_unload_army_button>(state, id);
			} else {
				return make_element_by_type<unit_details_unload_navy_button>(state, id);
			}
		} else if(name == "enable_rebel_button") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<unit_details_hunt_rebels>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "disable_rebel_button") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<unit_details_dont_hunt_rebels>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "attach_unit_button"
			|| name == "detach_unit_button"
			|| name == "select_land") {

			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "header") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<invisible_element>(state, id);
			} else {
				return make_element_by_type< navy_transport_text>(state, id);
			}
		} else if(name == "alice_build_up_to_template_window") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<apply_template_container>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "move_siege_order") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<move_siege_order_button>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "strategic_redeployment_order") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<strategic_redeployment_order_button>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else if(name == "pursue_order") {
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				return make_element_by_type<pursue_to_engage_order_button>(state, id);
			} else {
				return make_element_by_type<invisible_element>(state, id);
			}
		} else {
			return nullptr;
		}
	}
};

class unit_type_listbox_entry_image : public image_element_base {
	void on_update(sys::state& state) noexcept override {
		auto regiment_type = retrieve<dcon::unit_type_id>(state, parent);

		if(regiment_type) {
			frame = state.military_definitions.unit_base_definitions[regiment_type].icon - 1;
		}
	}
};

class unit_type_listbox_entry_label : public button_element_base {
	void on_update(sys::state& state) noexcept override {
		auto unit_type = retrieve<dcon::unit_type_id>(state, parent);

		if(unit_type) {
			auto name_string_def = state.military_definitions.unit_base_definitions[unit_type].name;
			set_button_text(state, text::produce_simple_string(state, name_string_def));
		}

		auto const& unit_type_def = state.military_definitions.unit_base_definitions[unit_type];
		if(unit_type_def.is_land) {
			bool allowed_transition = [&]() {
				for(auto regiment : state.selected_regiments) {
					if(!military::can_change_land_unit_type<command::actor::player>(state, state.local_player_nation, regiment, unit_type)) {
						return false;
					}
				}
				return true;
			}();
			if(!allowed_transition) {
				disabled = true; return;
			}
		}
		else {
			bool allowed_transition = [&]() {
				for(auto ship : state.selected_ships) {
					if(!military::can_change_naval_unit_type<command::actor::player>(state, state.local_player_nation, ship, unit_type)) {
						return false;
					}
				}
				return true;
				}();
			if(!allowed_transition) {
				disabled = true; return;
			}
			
		}

		disabled = false;
	}

	void button_action(sys::state& state) noexcept override {
		auto unit_type = retrieve<dcon::unit_type_id>(state, parent);

		auto const& unit_type_def = state.military_definitions.unit_base_definitions[unit_type];

		if(unit_type_def.is_land) {
			command::change_land_unit_type(state, state.local_player_nation, state.selected_regiments, unit_type);
		}
		else {
			command::change_naval_unit_type(state, state.local_player_nation, state.selected_ships, unit_type);
		}
		sys::selected_regiments_clear(state);
		sys::selected_ships_clear(state);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "unit_upgrade_desc", text::variable_type::days, int64_t(state.defines.discredit_days));
		text::add_line_break_to_layout(state, contents);

		auto new_type = retrieve<dcon::unit_type_id>(state, parent);
		auto const& ut = state.military_definitions.unit_base_definitions[new_type];

		ui::display_unit_stats(state, contents, state.local_player_nation, new_type);

		text::add_line_break_to_layout(state, contents);

		text::add_line_with_condition(state, contents, "unit_upgrade_explain_1", state.selected_regiments.size() > 0 || state.selected_ships.size() > 0);
		text::add_line_with_condition(state, contents, "unit_upgrade_explain_2", ut.active || state.world.nation_get_active_unit(state.local_player_nation, new_type));

		if(!ut.is_land && ut.type == military::unit_type::big_ship) {
			auto any_non_big_ship = false;
			for(unsigned i = 0; i < state.selected_ships.size(); i++) {
				auto shiptype = state.world.ship_get_type(state.selected_ships[i]);
				auto st = state.military_definitions.unit_base_definitions[shiptype];
				if(st.type != military::unit_type::big_ship) {
					any_non_big_ship = true;
				}
			}

			text::add_line_with_condition(state, contents, "unit_upgrade_explain_3", !any_non_big_ship);
		}

		if(ut.is_land) {
			auto any_breaking_army_check = false;
			for(auto regiment : state.selected_regiments) {
				auto a = state.world.regiment_get_army_from_army_membership(regiment);

				if(state.world.army_get_controller_from_army_control(a) != state.local_player_nation || state.world.army_get_is_retreating(a) || state.world.army_get_navy_from_army_transport(a) ||
				bool(state.world.army_get_battle_from_army_battle_participation(a))) {
					any_breaking_army_check = true;
				}
			}

			text::add_line_with_condition(state, contents, "unit_upgrade_explain_4", !any_breaking_army_check);
		}

		if(!ut.is_land) {
			auto any_breaking_navy_check = false;
			auto any_breaking_navy_base_check = false;
			// Navy-level checks
			for(auto ship : state.selected_ships) {
				auto n = state.world.ship_get_navy_from_navy_membership(ship);
				auto embarked = state.world.navy_get_army_transport(n);
				if(state.world.navy_get_controller_from_navy_control(n) != state.local_player_nation || state.world.navy_get_is_retreating(n) ||
					bool(state.world.navy_get_battle_from_navy_battle_participation(n)) || embarked.begin() != embarked.end()) {
					any_breaking_navy_check = true;
				}

				if(ut.min_port_level) {
					auto fnid = dcon::fatten(state.world, n);

					auto loc = fnid.get_location_from_navy_location();

					// Ship requires naval base level for construction but province location doesn't have one
					if(loc.get_building_level(uint8_t(economy::province_building_type::naval_base)) < ut.min_port_level) {
						any_breaking_navy_base_check = true;
					}
				}
			}

			text::add_line_with_condition(state, contents, "unit_upgrade_explain_5", !any_breaking_navy_check);
			text::add_line_with_condition(state, contents, "unit_upgrade_explain_6", !any_breaking_navy_base_check);
		}
	}
};

class unit_type_listbox_entry : public listbox_row_element_base<dcon::unit_type_id> {
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unit_type_icon") {
			return make_element_by_type<unit_type_listbox_entry_image>(state, id);
		} else if(name == "unit_type_select") {
			return make_element_by_type<unit_type_listbox_entry_label>(state, id);
		} else {
			return nullptr;
		}
	}
};

template<class T>
class unit_type_listbox : public listbox_element_base<unit_type_listbox_entry, dcon::unit_type_id> {
protected:
	std::string_view get_row_element_name() override {
		return "unit_type_item";
	}

public:
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();

		auto is_land = true;

		if constexpr(std::is_same_v<T, dcon::army_id>) {
			if(parent) {

			}
		} else if constexpr(std::is_same_v<T, dcon::navy_id>) {
			if(parent) {
				is_land = false;
			}
		}

		for(dcon::unit_type_id::value_base_t i = 2; i < state.military_definitions.unit_base_definitions.size(); i++) {
			auto const utid = dcon::unit_type_id(i);
			auto const& ut = state.military_definitions.unit_base_definitions[utid];
			if(ut.is_land == is_land) {
				row_contents.push_back(utid);
			}
		}

		update(state);
	}
};

template<class T>
class unit_upgrade_window : public window_element_base {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unit_type_list") {
			return make_element_by_type<unit_type_listbox<T>>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_regiments.size() == 0 && state.selected_ships.size() == 0) {
			set_visible(state, false);
			return;
		}
	}
};


class dug_in_icon : public image_element_base {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto army = retrieve<dcon::army_id>(state, parent);
		uint8_t current_dig_in = state.world.army_get_dig_in(army);
		auto controller = military::tech_nation_for_army(state, army);
		uint8_t max_dig_in = uint8_t(state.world.nation_get_modifier_values(controller, sys::national_mod_offsets::dig_in_cap));
		text::add_line(state, contents, "DIG_IN_TOOLTIP_1", text::variable_type::lev, text::format_wholenum(current_dig_in), text::variable_type::max, text::format_wholenum(max_dig_in));
		text::add_line(state, contents, "DIG_IN_TOOLTIP_2", text::variable_type::days, text::format_wholenum(uint32_t(state.defines.dig_in_increase_each_days)), text::variable_type::val, text::format_wholenum(1));

	}
};

template<class T>
void unit_details_window<T>::on_create(sys::state& state) noexcept {
	window_element_base::on_create(state);
	base_data.position.y = 250;

	xy_pair base_position = { 20,
			0 }; // state.ui_defs.gui[state.ui_state.defs_by_name.find("unittype_item_start")->second.definition].position;
	xy_pair base_offset = state.ui_defs.gui[state.ui_state.defs_by_name.find(state.lookup_key("unittype_item_offset"))->second.definition].position;

	{
		auto win = make_element_by_type<unit_details_type_item<T, 0>>(state,
				state.ui_state.defs_by_name.find(state.lookup_key("alice_unittype_item"))->second.definition);
		win->base_data.position.x = base_position.x + (0 * base_offset.x); // Flexnudge
		win->base_data.position.y = base_position.y + (0 * base_offset.y); // Flexnudge
		add_child_to_front(std::move(win));
	}
	{
		auto win = make_element_by_type<unit_details_type_item<T, 1>>(state,
				state.ui_state.defs_by_name.find(state.lookup_key("alice_unittype_item"))->second.definition);
		win->base_data.position.x = base_position.x + (1 * base_offset.x); // Flexnudge
		win->base_data.position.y = base_position.y + (1 * base_offset.y); // Flexnudge
		add_child_to_front(std::move(win));
	}
	{
		auto win = make_element_by_type<unit_details_type_item<T, 2>>(state,
				state.ui_state.defs_by_name.find(state.lookup_key("alice_unittype_item"))->second.definition);
		win->base_data.position.x = base_position.x + (2 * base_offset.x); // Flexnudge
		win->base_data.position.y = base_position.y + (2 * base_offset.y); // Flexnudge
		add_child_to_front(std::move(win));
	}

	const xy_pair item_offset = state.ui_defs.gui[state.ui_state.defs_by_name.find(state.lookup_key("alice_unittype_item"))->second.definition].position;
	if constexpr(std::is_same_v<T, dcon::army_id>) {
		auto ptr = make_army_details_listbox(
			state,
			state.ui_state.defs_by_name.find(state.lookup_key("alice_sup_subunits"))->second.definition
		);
		ptr->base_data.position.y = base_position.y + item_offset.y + (3 * base_offset.y) + 72 - 9;
		ptr->base_data.size.y += 32;
		add_child_to_front(std::move(ptr));
	} else {
		auto ptr = make_navy_details_listbox(
			state,
			state.ui_state.defs_by_name.find(state.lookup_key("alice_sup_subunits"))->second.definition
		);
		ptr->base_data.position.y = base_position.y + item_offset.y + (3 * base_offset.y) + 72 - 9;
		ptr->base_data.size.y += 32;
		add_child_to_front(std::move(ptr));
	}

	{
		auto ptr = make_element_by_type<unit_details_buttons<T>>(state,
				state.ui_state.defs_by_name.find(state.lookup_key("alice_sup_buttons_window"))->second.definition);
		ptr->base_data.position.y = base_data.size.y; // Nudge
		add_child_to_front(std::move(ptr));
	}

	{
		auto ptr =
			make_element_by_type<unit_selection_panel<T>>(state, state.ui_state.defs_by_name.find(state.lookup_key("unitpanel"))->second.definition);
		unit_selection_win = ptr.get();
		ptr->base_data.position.y = -80;
		add_child_to_front(std::move(ptr));
	}

	{
		auto ptr =
			make_element_by_type<unit_upgrade_window<T>>(state, state.ui_state.defs_by_name.find(state.lookup_key("unit_upgrade_window"))->second.definition);
		unit_upgrade_win = ptr.get();
		add_child_to_front(std::move(ptr));
		unit_upgrade_win->set_visible(state, false);
	}
}
template<class T>
std::unique_ptr<element_base> unit_details_window<T>::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "alice_unit_bottom_bg") {
		return make_element_by_type<unit_panel_dynamic_tinted_bg<T>>(state, id);
	} else if(name == "icon_speed") {
		return make_element_by_type<image_element_base>(state, id);
	} else if(name == "speed") {
		auto ptr = make_element_by_type<simple_text_element_base>(state, id);
		unitspeed_text = ptr.get();
		return ptr;
	} else if(name == "icon_recon") {
		auto ptr = make_element_by_type<image_element_base>(state, id);
		unitrecon_icon = ptr.get();
		return ptr;
	} else if(name == "recon") {
		auto ptr = make_element_by_type<simple_text_element_base>(state, id);
		unitrecon_text = ptr.get();
		return ptr;
	} else if(name == "icon_engineer") {
		auto ptr = make_element_by_type<image_element_base>(state, id);
		unitengineer_icon = ptr.get();
		return ptr;
	} else if(name == "engineer") {
		auto ptr = make_element_by_type<simple_text_element_base>(state, id);
		unitengineer_text = ptr.get();
		return ptr;
	} else if(name == "icon_supplies_small") {
		return make_element_by_type<image_element_base>(state, id);
	} else if(name == "supply_status") {
		auto ptr = make_element_by_type<unit_supply_bar>(state, id);
		return ptr;
	} else if(name == "unitstatus_dugin") {
		auto ptr = make_element_by_type<dug_in_icon>(state, id);
		return ptr;
	}else if(name == "icon_reinforcement") {
		return make_element_by_type<image_element_base>(state, id);
	} else if(name == "reinforcement_status") {
		return make_element_by_type<unit_reinforcement_bar>(state, id);
	} else if(name == "supply_prio_button") {
		return make_element_by_type<supply_priority_button<T>>(state, id);
	} else {
		return nullptr;
	}
}
template<class T>
void unit_details_window<T>::on_update(sys::state& state) noexcept {
	if constexpr(std::is_same_v<T, dcon::navy_id>) {
		unitengineer_icon->set_visible(state, false);
		unitengineer_text->set_visible(state, false);
		unitrecon_icon->set_visible(state, false);
		unitrecon_text->set_visible(state, false);

		text::substitution_map sub;
		text::add_to_substitution_map(sub, text::variable_type::val, uint16_t(military::effective_navy_speed(state, unit_id)));
		unitspeed_text->set_text(state, text::resolve_string_substitution(state, std::string_view("speed"), sub));
	} else if constexpr(std::is_same_v<T, dcon::army_id>) {
		unitengineer_icon->set_visible(state, true);
		unitengineer_text->set_visible(state, true);
		unitengineer_text->set_text(state, text::format_percentage(military::get_army_siege_eff(state, unit_id), 0));
		unitrecon_icon->set_visible(state, true);
		unitrecon_text->set_visible(state, true);
		unitrecon_text->set_text(state, text::format_percentage(military::get_army_recon_eff(state, unit_id), 0));

		text::substitution_map sub;
		text::add_to_substitution_map(sub, text::variable_type::val, uint16_t(military::effective_army_speed(state, unit_id)));
		unitspeed_text->set_text(state, text::resolve_string_substitution(state, std::string_view("speed"), sub));
	}
}
template<class T>
message_result unit_details_window<T>::get(sys::state& state, Cyto::Any& payload) noexcept {
	if(payload.holds_type<T>()) {
		payload.emplace<T>(unit_id);
		return message_result::consumed;
	} else if(payload.holds_type<element_selection_wrapper<T>>()) {
		unit_id = any_cast<element_selection_wrapper<T>>(payload).data;
		impl_on_update(state);
		return message_result::consumed;
	} else if(payload.holds_type<element_selection_wrapper<dcon::leader_id>>()) {
		auto content = any_cast<element_selection_wrapper<dcon::leader_id>>(payload).data;
		if constexpr(std::is_same_v<T, dcon::army_id>) {
			command::change_general(state, state.local_player_nation, unit_id, content);
		} else {
			command::change_admiral(state, state.local_player_nation, unit_id, content);
		}
		return message_result::consumed;
	} else if(payload.holds_type<element_selection_wrapper<unitpanel_action>>()) {
		auto content = any_cast<element_selection_wrapper<unitpanel_action>>(payload).data;
		switch(content) {
		case unitpanel_action::close:
		{
			Cyto::Any cpayload = element_selection_wrapper<reorg_win_action>{ reorg_win_action{reorg_win_action::close} };
			unit_selection_win->reorg_window->impl_get(state, cpayload);
			game_scene::deselect_units(state);
			set_visible(state, false);
			state.game_state_updated.store(true, std::memory_order_release);
			break;
		}
		case unitpanel_action::upgrade:
		{
			unit_upgrade_win->is_visible() ? unit_upgrade_win->set_visible(state, false) : unit_upgrade_win->set_visible(state, true);
			unit_upgrade_win->impl_on_update(state);
			break;
		}
		default:
			break;
		};
		return message_result::consumed;
	}
	return message_result::unseen;
}

class units_selected_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		text::substitution_map m;
		text::add_to_substitution_map(m, text::variable_type::x, int64_t(state.selected_armies.size() + state.selected_navies.size()));
		set_text(state, text::resolve_string_substitution(state, "multiunit_header", m));
	}
};

class merge_all_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		if(state.selected_armies.size() > 0) {
			auto first = state.selected_armies[0];
			for(uint32_t i = 1; i < state.selected_armies.size(); ++i) {
				command::merge_armies(state, state.local_player_nation, first, state.selected_armies[i]);
			}
		}
		if(state.selected_navies.size() > 0) {
			auto first = state.selected_navies[0];
			for(uint32_t i = 1; i < state.selected_navies.size(); ++i) {
				command::merge_navies(state, state.local_player_nation, first, state.selected_navies[i]);
			}
		}
	}

	void on_update(sys::state& state) noexcept override {
		disabled = false;

		if(state.selected_armies.size() > 0) {

			auto first = state.selected_armies[0];

			for(uint32_t i = 1; i < state.selected_armies.size(); ++i) {
				if(!command::can_merge_armies(state, state.local_player_nation, first, state.selected_armies[i])) {
					disabled = true;
					return;
				}
			}
		}
		if(state.selected_navies.size() > 0) {
			auto first = state.selected_navies[0];

			for(uint32_t i = 1; i < state.selected_navies.size(); ++i) {
				if(!command::can_merge_navies(state, state.local_player_nation, first, state.selected_navies[i])) {
					disabled = true;
					return;
				}
			}
		}
	}
};


static const int8_t unknown_unit_priority = -128;
// Tries to get the aggregated priority across all selected units as a int8_t. Returns unknown_priority if no single aggregate was found
int8_t selected_units_aggregated_priority(const sys::state& state) {
	uint32_t low_prio = 0;
	uint32_t med_prio = 0;
	uint32_t high_prio = 0;
	for(auto army : state.selected_armies) {
		military::unit_priority priority;
		priority = state.world.army_get_supply_priority(army);
		switch(priority) {
		case military::unit_priority::low_priority:
			low_prio++;
			break;
		case military::unit_priority::normal_priority:
			med_prio++;
			break;
		case military::unit_priority::high_priority:
			high_prio++;
			break;
		}
	}
	for(auto navy : state.selected_navies) {
		military::unit_priority priority;
		priority = state.world.navy_get_supply_priority(navy);
		switch(priority) {
		case military::unit_priority::low_priority:
			low_prio++;
			break;
		case military::unit_priority::normal_priority:
			med_prio++;
			break;
		case military::unit_priority::high_priority:
			high_prio++;
			break;
		}
	}
	if(med_prio > 0 && low_prio == 0 && high_prio == 0) {
		return int8_t(military::unit_priority::normal_priority);
	} else if(low_prio > 0 && med_prio == 0 && high_prio == 0) {
		return int8_t(military::unit_priority::low_priority);
	} else if(high_prio > 0 && med_prio == 0 && low_prio == 0) {
		return int8_t(military::unit_priority::high_priority);
	} else {
		return unknown_unit_priority;
	}
}

class selected_units_supply_priority_button : public button_element_base {
private:


	void on_update(sys::state& state) noexcept override {
		auto priority = selected_units_aggregated_priority(state);
		switch(priority) {
		case int8_t(military::unit_priority::high_priority):
			frame = 0;
			break;
		case int8_t(military::unit_priority::low_priority):
			frame = 1;
			break;
		case int8_t(military::unit_priority::normal_priority):
			frame = 2;
			break;
		case unknown_unit_priority:
			frame = 2;
			break;
		}
	}
	void button_action(sys::state& state) noexcept override {
		auto priority = selected_units_aggregated_priority(state);
		military::unit_priority converted_priority = (priority == unknown_unit_priority ? military::unit_priority::normal_priority : military::unit_priority(priority));
		for(auto army : state.selected_armies) {
			if(military::can_set_army_supply_priority<command::actor::player>(state, state.local_player_nation, army, military::increment_priority(converted_priority))) {
				command::set_army_supply_priority(state, state.local_player_nation, army, military::increment_priority(converted_priority));
			}
		}
		for(auto navy : state.selected_navies) {
			if(military::can_set_navy_supply_priority<command::actor::player>(state, state.local_player_nation, navy, military::increment_priority(converted_priority))) {
				command::set_navy_supply_priority(state, state.local_player_nation, navy, military::increment_priority(converted_priority));
			}
		}
	}
	void button_right_action(sys::state& state) noexcept override {
		auto priority = selected_units_aggregated_priority(state);
		military::unit_priority converted_priority = (priority == unknown_unit_priority ? military::unit_priority::normal_priority : military::unit_priority(priority));
		for(auto army : state.selected_armies) {
			if(military::can_set_army_supply_priority<command::actor::player>(state, state.local_player_nation, army, military::decrement_priority(converted_priority))) {
				command::set_army_supply_priority(state, state.local_player_nation, army, military::decrement_priority(converted_priority));
			}
		}
		for(auto navy : state.selected_navies) {
			if(military::can_set_navy_supply_priority<command::actor::player>(state, state.local_player_nation, navy, military::decrement_priority(converted_priority))) {
				command::set_navy_supply_priority(state, state.local_player_nation, navy, military::decrement_priority(converted_priority));
			}
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	virtual void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto priority = selected_units_aggregated_priority(state);
		switch(priority) {
		case int8_t(military::unit_priority::high_priority):
			text::add_line(state, contents, "selected_units_supply_priority_high_tooltip_1");
			break;
		case int8_t(military::unit_priority::low_priority):
			text::add_line(state, contents, "selected_units_supply_priority_low_tooltip_1");
			break;
		case int8_t(military::unit_priority::normal_priority):
			text::add_line(state, contents, "selected_units_supply_priority_normal_tooltip_1");
			break;
		case unknown_unit_priority:
			text::add_line(state, contents, "selected_units_supply_priority_unknown_tooltip_1");
			break;
		}
		text::add_line(state, contents, "selected_units_priority_tooltip_2");

	}
};







class deselect_all_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		game_scene::deselect_units(state);
		state.game_state_updated.store(true, std::memory_order_release);
	}
};

class disband_all_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		if(state.user_settings.unit_disband_confirmation) {
			if(!state.selected_armies.empty()) {
				std::vector<dcon::army_id> units = state.selected_armies;
				send(state, state.ui_state.disband_unit_window, disband_unit_wrapper<dcon::army_id> {units});
			} else if(!state.selected_navies.empty()) {
				std::vector<dcon::navy_id> units = state.selected_navies;
				send(state, state.ui_state.disband_unit_window, disband_unit_wrapper<dcon::navy_id> {units});
			}
		} else {
			for(auto army : state.selected_armies) {
				if(command::can_delete_army(state, state.local_player_nation, army)) {
					command::delete_army(state, state.local_player_nation, army);
				}
			}
			for(auto navy : state.selected_navies) {
				if(command::can_delete_navy<command::actor::player>(state, state.local_player_nation, navy)) {
					command::delete_navy(state, state.local_player_nation, navy);
				}
			}
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "disband_all");
	}
};

class whole_panel_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			game_scene::deselect_units(state);
			state.select(std::get<dcon::army_id>(foru));
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			game_scene::deselect_units(state);
			state.select(std::get<dcon::navy_id>(foru));
		}
	}
	void button_shift_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			state.deselect(std::get<dcon::army_id>(foru));
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			state.deselect(std::get<dcon::navy_id>(foru));
		}
	}
};

class u_row_strength : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			float total = 0.0f;
			for(auto r : state.world.army_get_army_membership(a)) {
				total += r.get_regiment().get_strength() * state.defines.pop_size_per_regiment;
			}
			set_text(state, text::format_wholenum(int32_t(total)));
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			uint32_t total = 0;
			for(auto r : state.world.navy_get_navy_membership(a)) {
				total += 1;
			}
			set_text(state, text::format_wholenum(total));
		}
	}
};
class u_row_attrition_text : public color_text_element {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<unit_var>(state, parent);
		float amount = 0.0;
		if(std::holds_alternative<dcon::army_id>(content)) {
			amount = military::attrition_amount(state, std::get<dcon::army_id>(content));
		} else if(std::holds_alternative<dcon::navy_id>(content)) {
			amount = military::attrition_amount(state, std::get<dcon::navy_id>(content));
		}
		if(amount > 0.0f) {
			set_text(state, text::format_percentage(amount, 1));
			color = text::text_color::red;
		} else {
			set_text(state, "");
		}
	}
};

class u_row_attrit_icon : public image_element_base {
	bool visible = false;
	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			visible = military::will_recieve_attrition(state, a);
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			visible = military::will_recieve_attrition(state, a);
		} else {
			visible = false;
		}
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			image_element_base::render(state, x, y);
	}
};

class u_row_org_bar : public vertical_progress_bar {
	void on_update(sys::state& state) noexcept override {
		float current = 0.0f;
		float total = 0.0f;
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			for(auto r : state.world.army_get_army_membership(a)) {
				current += r.get_regiment().get_org();
				total += 1.0f;
			}
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			for(auto r : state.world.navy_get_navy_membership(a)) {
				current += r.get_ship().get_org();
				total += 1.0f;
			}
		}
		progress = total > 0.0f ? current / total : 0.0f;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, text::format_percentage(progress));
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			ui::active_modifiers_description(state, contents, state.local_player_nation, 0, sys::national_mod_offsets::land_organisation, true);
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			ui::active_modifiers_description(state, contents, state.local_player_nation, 0, sys::national_mod_offsets::naval_organisation, true);
		}
	}
};

class u_row_str_bar : public vertical_progress_bar {
	void on_update(sys::state& state) noexcept override {
		float current = 0.0f;
		float total = 0.0f;
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			for(auto r : state.world.army_get_army_membership(a)) {
				current += r.get_regiment().get_strength();
				total += 1.0f;
			}
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			for(auto r : state.world.navy_get_navy_membership(a)) {
				current += r.get_ship().get_strength();
				total += 1.0f;
			}
		}
		progress = total > 0.0f ? current / total : 0.0f;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, text::format_percentage(progress));
	}
};

class u_row_disband : public button_element_base {
public:

	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			disabled = !command::can_delete_army(state, state.local_player_nation, std::get<dcon::army_id>(foru));
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			disabled = !command::can_delete_navy<command::actor::player>(state, state.local_player_nation, std::get<dcon::navy_id>(foru));
		}
	}
	void button_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(state.user_settings.unit_disband_confirmation) {
			if(std::holds_alternative<dcon::army_id>(foru)) {
				std::vector<dcon::army_id> units;
				units.push_back(std::get<dcon::army_id>(foru));
				send(state, state.ui_state.disband_unit_window, disband_unit_wrapper<dcon::army_id> {units});
			} else if(std::holds_alternative<dcon::navy_id>(foru)) {
				std::vector<dcon::navy_id> units;
				units.push_back(std::get<dcon::navy_id>(foru));
				send(state, state.ui_state.disband_unit_window, disband_unit_wrapper<dcon::navy_id> {units});
			}
		} else {
			if(std::holds_alternative<dcon::army_id>(foru)) {
				command::delete_army(state, state.local_player_nation, std::get<dcon::army_id>(foru));
			} else if(std::holds_alternative<dcon::navy_id>(foru)) {
				command::delete_navy(state, state.local_player_nation, std::get<dcon::navy_id>(foru));
			}
		}

	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "disband_unit");
	}
};

class u_row_remove : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			state.deselect(std::get<dcon::army_id>(foru));
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			state.deselect(std::get<dcon::navy_id>(foru));
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "deselect_unit");
	}
};

class u_row_split : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto army = std::get<dcon::army_id>(foru);
			auto to_split = get_regiments_to_split_half(state, army);
			military::split_army<command::actor::player>(state, state.local_player_nation, army, to_split);
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto navy = std::get<dcon::navy_id>(foru);
			auto to_split = get_ships_to_split_half(state, navy);
			military::split_navy<command::actor::player>(state, state.local_player_nation, navy, to_split);
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto army = std::get<dcon::army_id>(foru);
			auto to_split = get_regiments_to_split_half(state, army);
			disabled = !military::can_split_army<command::actor::player>(state, state.local_player_nation, army, to_split);
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto navy = std::get<dcon::navy_id>(foru);
			auto to_split = get_ships_to_split_half(state, navy);
			disabled = !military::can_split_navy<command::actor::player>(state, state.local_player_nation, navy, to_split);
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "splitinhalf");
	}
};

class u_row_new : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		// TODO
	}
};

class u_row_inf : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			frame = 0;
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			frame = 3;
		}
	}
};

class u_row_cav : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			frame = 1;
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			frame = 4;
		}
	}
};

class u_row_art : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			frame = 2;
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			frame = 5;
		}
	}
};

class u_row_inf_count : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		int32_t total = 0;
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			for(auto r : state.world.army_get_army_membership(a)) {
				if(state.military_definitions.unit_base_definitions[r.get_regiment().get_type()].type == military::unit_type::infantry) {
					++total;
				}
			}
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			for(auto r : state.world.navy_get_navy_membership(a)) {
				if(state.military_definitions.unit_base_definitions[r.get_ship().get_type()].type == military::unit_type::big_ship) {
					++total;
				}
			}
		}

		set_text(state, std::to_string(total));
	}
};

class u_row_cav_count : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		int32_t total = 0;
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			for(auto r : state.world.army_get_army_membership(a)) {
				if(state.military_definitions.unit_base_definitions[r.get_regiment().get_type()].type == military::unit_type::cavalry) {
					++total;
				}
			}
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			for(auto r : state.world.navy_get_navy_membership(a)) {
				if(state.military_definitions.unit_base_definitions[r.get_ship().get_type()].type == military::unit_type::light_ship) {
					++total;
				}
			}
		}

		set_text(state, std::to_string(total));
	}
};

class u_row_art_count : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		int32_t total = 0;
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			for(auto r : state.world.army_get_army_membership(a)) {
				if(state.military_definitions.unit_base_definitions[r.get_regiment().get_type()].type == military::unit_type::support || state.military_definitions.unit_base_definitions[r.get_regiment().get_type()].type == military::unit_type::special) {
					++total;
				}
			}
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			for(auto r : state.world.navy_get_navy_membership(a)) {
				if(state.military_definitions.unit_base_definitions[r.get_ship().get_type()].type == military::unit_type::transport) {
					++total;
				}
			}
		}

		set_text(state, std::to_string(total));
	}
};

class u_row_location : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		dcon::province_id loc;
		auto foru = retrieve<unit_var>(state, parent);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto a = std::get<dcon::army_id>(foru);
			loc = state.world.army_get_location_from_army_location(a);
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			auto a = std::get<dcon::navy_id>(foru);
			loc = state.world.navy_get_location_from_navy_location(a);
		}

		set_text(state, text::produce_simple_string(state, state.world.province_get_name(loc)));
	}
};


class multi_selection_leader_image : public button_element_base {
public:
	dcon::gfx_object_id default_img;

	void on_update(sys::state& state) noexcept override {
		if(!default_img) {
			if(base_data.get_element_type() == ui::element_type::image)
				default_img = base_data.data.image.gfx_object;
			else if(base_data.get_element_type() == ui::element_type::button)
				default_img = base_data.data.button.button_image;
		}

		auto foru = retrieve<unit_var>(state, parent);
		dcon::leader_id lid;
		dcon::nation_id owner;
		if(std::holds_alternative<dcon::army_id>(foru)) {
			auto army = std::get<dcon::army_id>(foru);
			lid = state.world.army_get_general_from_army_leadership(army);
			owner = state.world.army_get_controller_from_army_control(army);
			disabled = !command::can_change_general(state, state.local_player_nation, army, dcon::leader_id{});
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			lid = state.world.navy_get_admiral_from_navy_leadership(std::get<dcon::navy_id>(foru));
			owner = state.world.navy_get_controller_from_navy_control(std::get<dcon::navy_id>(foru));
			disabled = !command::can_change_admiral(state, state.local_player_nation, std::get<dcon::navy_id>(foru), dcon::leader_id{});
		}


		auto pculture = state.world.nation_get_primary_culture(state.local_player_nation);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			if(!owner) {
				auto army = std::get<dcon::army_id>(foru);
				auto rebel = state.world.army_get_controller_from_army_rebel_control(army);
				pculture = state.world.rebel_faction_get_primary_culture(rebel);
			}
		}

		auto ltype = pculture.get_group_from_culture_group_membership().get_leader();

		if(ltype && lid) {
			auto admiral = state.world.leader_get_is_admiral(lid);
			if(admiral) {
				auto arange = ltype.get_admirals();
				if(arange.size() > 0) {
					auto rval = rng::get_random(state, uint32_t(state.world.leader_get_since(lid).value), uint32_t(lid.value));
					auto in_range = rng::reduce(uint32_t(rval), arange.size());

					if(base_data.get_element_type() == ui::element_type::image)
						base_data.data.image.gfx_object = arange[in_range];
					else if(base_data.get_element_type() == ui::element_type::button)
						base_data.data.button.button_image = arange[in_range];
				}
			} else {
				auto grange = ltype.get_generals();
				if(grange.size() > 0) {
					auto rval = rng::get_random(state, uint32_t(state.world.leader_get_since(lid).value), uint32_t(lid.value));
					auto in_range = rng::reduce(uint32_t(rval), grange.size());

					if(base_data.get_element_type() == ui::element_type::image)
						base_data.data.image.gfx_object = grange[in_range];
					else if(base_data.get_element_type() == ui::element_type::button)
						base_data.data.button.button_image = grange[in_range];
				}
			}
		} else {
			if(base_data.get_element_type() == ui::element_type::image)
				base_data.data.image.gfx_object = default_img;
			else if(base_data.get_element_type() == ui::element_type::button)
				base_data.data.button.button_image = default_img;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return  tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		dcon::leader_id lid;
		if(std::holds_alternative<dcon::army_id>(foru)) {
			lid = state.world.army_get_general_from_army_leadership(std::get<dcon::army_id>(foru));
		} else if(std::holds_alternative<dcon::navy_id>(foru)) {
			lid = state.world.navy_get_admiral_from_navy_leadership(std::get<dcon::navy_id>(foru));
		}
		display_leader_full(state, lid, contents, 0);
	}


	void button_action(sys::state& state) noexcept override {
		auto foru = retrieve<unit_var>(state, parent);
		auto location = get_absolute_non_mirror_location(state, *this);
		if(std::holds_alternative<dcon::army_id>(foru)) {
			open_leader_selection(state, std::get<dcon::army_id>(foru), dcon::navy_id{}, location.x + base_data.size.x, location.y);
		} else {
			open_leader_selection(state, dcon::army_id{}, std::get<dcon::navy_id>(foru), location.x + base_data.size.x, location.y);
		}
	}
};

class selected_unit_item : public listbox_row_element_base<unit_var> {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "unitpanel_bg") {
			return make_element_by_type<whole_panel_button>(state, id);
		} else if(name == "leader_photo") {
			return make_element_by_type<multi_selection_leader_image>(state, id);
		} else if(name == "unitstrength") {
			return make_element_by_type <u_row_strength>(state, id);
		} else if(name == "unitattrition_icon") {
			return make_element_by_type<u_row_attrit_icon>(state, id);
		} else if(name == "unitattrition") {
			return make_element_by_type<u_row_attrition_text>(state, id);
		} else if(name == "org_bar") {
			return make_element_by_type<u_row_org_bar>(state, id);
		} else if(name == "str_bar") {
			return make_element_by_type<u_row_str_bar>(state, id);
		} else if(name == "disbandbutton") {
			return make_element_by_type<u_row_disband>(state, id);
		} else if(name == "supply_prio_button") {
			return make_element_by_type<u_row_supply_priority_button>(state, id);
		} else if(name == "splitinhalf") {
			return make_element_by_type<u_row_split>(state, id);
		} else if(name == "newunitbutton") {
			return make_element_by_type<u_row_new>(state, id);
		} else if(name == "remove_unit_from_selection_button") {
			return make_element_by_type<u_row_remove>(state, id);
		} else if(name == "only_unit_from_selection_button") {
			return make_element_by_type<u_row_selectonly_button>(state, id);
		} else if(name == "unit_inf") {
			return make_element_by_type<u_row_inf>(state, id);
		} else if(name == "unit_inf_count") {
			return make_element_by_type<u_row_inf_count>(state, id);
		} else if(name == "unit_cav") {
			return make_element_by_type<u_row_cav>(state, id);
		} else if(name == "unit_cav_count") {
			return make_element_by_type<u_row_cav_count>(state, id);
		} else if(name == "unit_art") {
			return make_element_by_type<u_row_art>(state, id);
		} else if(name == "unit_art_count") {
			return make_element_by_type<u_row_art_count>(state, id);
		} else if(name == "location") {
			return make_element_by_type<u_row_location>(state, id);
		} else {
			return nullptr;
		}
	}
};

class selected_unit_list : public listbox_element_base<selected_unit_item, unit_var> {
public:
	std::string_view get_row_element_name() override {
		return "alice_unit_row";
	}
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();
		for(auto i : state.selected_armies)
			row_contents.push_back(i);
		for(auto i : state.selected_navies)
			row_contents.push_back(i);
		update(state);
	}
};

class multi_unit_details_ai_controlled : public checkbox_button {
	bool visible = true;
public:
	bool is_active(sys::state& state) noexcept override {
		for(auto i : state.selected_armies) {
			if(state.world.army_get_is_ai_controlled(i) == false)
				return false;
		}
		return true;
	}
	void on_update(sys::state& state) noexcept override {
		checkbox_button::on_update(state);
		visible = state.selected_navies.empty();
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_ai_controlled_unit");
	}
	void button_action(sys::state& state) noexcept override {
		bool all_on = true;
		for(auto i : state.selected_armies) {
			if(state.world.army_get_is_ai_controlled(i) == false) {
				all_on = false;
				break;
			}
		}
		for(auto a : state.selected_armies) {
			if(all_on) { //all on -> turn all off
				command::toggle_unit_ai_control(state, state.local_player_nation, a);
			} else { //some on -> turn all that are off into on, all off -> turn all on
				if(!state.world.army_get_is_ai_controlled(a)) {
					command::toggle_unit_ai_control(state, state.local_player_nation, a);
				}
			}
		}
	}
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(visible)
			checkbox_button::render(state, x, y);
	}
};


void mulit_unit_selection_panel::on_create(sys::state& state) noexcept {
	window_element_base::on_create(state);
	auto ptr = make_element_by_type<multi_unit_details_ai_controlled>(state, "alice_enable_ai_controlled_multi");
	add_child_to_front(std::move(ptr));
}
std::unique_ptr<element_base> mulit_unit_selection_panel::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "desc") {
		return make_element_by_type<units_selected_text>(state, id);
	} else if(name == "mergebutton") {
		return make_element_by_type<merge_all_button>(state, id);
	} else if(name == "close_multiunit") {
		return make_element_by_type<deselect_all_button>(state, id);
	} else if(name == "disband_multiunit") {
		return make_element_by_type<disband_all_button>(state, id);
	} else if(name == "unit_listbox") {
		return make_element_by_type<selected_unit_list>(state, id);
	} else if(name == "supply_priority_button_multiunit") {
		return make_element_by_type<selected_units_supply_priority_button>(state, id);
	} else {
		return nullptr;
	}
}

struct army_group_unit_type_info {
	dcon::unit_type_id id;
	uint32_t amount;

	bool operator==(army_group_unit_type_info const& o) const {
		return id == o.id && amount == o.amount;
	}
	bool operator!=(army_group_unit_type_info const& o) const {
		return !(*this == o);
	}
};

using army_group_unit_type_info_optional = std::variant<std::monostate, army_group_unit_type_info>;

using army_group_unit_type_info_grid_row = std::array<army_group_unit_type_info_optional, 3>;

class unit_type_row_image : public image_element_base {
	void on_update(sys::state& state) noexcept override {
		auto regiment_type_data = retrieve<army_group_unit_type_info_optional>(state, parent);
		if(!std::holds_alternative<std::monostate>(regiment_type_data)) {
			frame = state.military_definitions.unit_base_definitions[std::get<army_group_unit_type_info>(regiment_type_data).id].icon - 1;
		}
	}
};

class unit_type_row_label : public simple_text_element_base {
	void on_update(sys::state& state) noexcept override {
		auto regiment_type_data = retrieve<army_group_unit_type_info_optional>(state, parent);
		if(!std::holds_alternative<std::monostate>(regiment_type_data)) {
			auto name_string_def = state.military_definitions.unit_base_definitions[std::get<army_group_unit_type_info>(regiment_type_data).id].name;
			set_text(state, text::produce_simple_string(state, name_string_def));
		}
	}
};

class unit_type_row_amount : public simple_text_element_base {
	void on_update(sys::state& state) noexcept override {
		auto regiment_type_data = retrieve<army_group_unit_type_info_optional>(state, parent);
		if(!std::holds_alternative<std::monostate>(regiment_type_data)) {
			set_text(state, std::to_string(std::get<army_group_unit_type_info>(regiment_type_data).amount));
		}
	}
};

class unit_type_grid_item : public window_element_base {
public:
	army_group_unit_type_info_optional display_unit;

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "alice_army_group_unit_type_entry_icon") {
			return make_element_by_type<unit_type_row_image>(state, id);
		} else if(name == "alice_army_group_unit_type_entry_name") {
			return make_element_by_type<unit_type_row_label>(state, id);
		} else if(name == "alice_army_group_unit_type_entry_amount") {
			return make_element_by_type<unit_type_row_amount>(state, id);
		}
		return nullptr;
	}

	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		if(!std::holds_alternative<std::monostate>(display_unit)) {
			window_element_base::impl_render(state, x, y);
		}
	}

	mouse_probe impl_probe_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		if(!std::holds_alternative<std::monostate>(display_unit)) {
			return window_element_base::impl_probe_mouse(state, x, y, type);
		} else {
			return mouse_probe{ nullptr, ui::xy_pair{} };
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<army_group_unit_type_info_optional>()) {
			payload.emplace<army_group_unit_type_info_optional>(display_unit);
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

class unit_type_row : public listbox_row_element_base<army_group_unit_type_info_grid_row> {
public:
	std::array< unit_type_grid_item*, 3> grid_items;

	void on_create(sys::state& state) noexcept override {
		listbox_row_element_base<army_group_unit_type_info_grid_row>::on_create(state);
		auto def = state.ui_state.defs_by_name.find(state.lookup_key("alice_army_group_unit_type_grid_item"))->second.definition;

		uint8_t additional_padding = 5;

		{
			auto win = make_element_by_type<unit_type_grid_item>(state, def);
			win->base_data.position.x = int16_t(additional_padding);
			win->base_data.position.y = int16_t(3);
			grid_items[0] = win.get();
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<unit_type_grid_item>(state, def);
			win->base_data.position.x = int16_t(additional_padding * 2 + win->base_data.size.x);
			win->base_data.position.y = int16_t(3);
			grid_items[1] = win.get();
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<unit_type_grid_item>(state, def);
			win->base_data.position.x = int16_t(additional_padding * 3 + win->base_data.size.x * 2);
			win->base_data.position.y = int16_t(3);
			grid_items[2] = win.get();
			add_child_to_front(std::move(win));
		}
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		return nullptr;
	}

	void on_update(sys::state& state) noexcept override {
		grid_items[0]->display_unit = content[0];
		grid_items[1]->display_unit = content[1];
		grid_items[2]->display_unit = content[2];
	}
};

class selected_army_group_land_units_list : public listbox_element_base<unit_type_row, army_group_unit_type_info_grid_row> {
public:
	std::string_view get_row_element_name() override {
		return "alice_army_group_unit_type_row";
	}

	void on_update(sys::state& state) noexcept override {
		row_contents.clear();

		std::vector<uint32_t> regiments_by_type{ };
		regiments_by_type.resize(state.military_definitions.unit_base_definitions.size() + 2);

		if(state.selected_army_group) {
			auto group = fatten(state.world, state.selected_army_group);

			for(auto regiment_membership : group.get_automated_army_group_membership_regiment()) {
				auto regiment = regiment_membership.get_regiment().get_regiment_from_automation();
				auto type = regiment.get_type();
				if(type) {
					regiments_by_type[type.index()] += 1;
				}
			}
			for(auto navy_membership : group.get_automated_army_group_membership_navy()) {
				for(auto ship_membership : state.world.navy_get_navy_membership(navy_membership.get_navy())) {
					auto type = ship_membership.get_ship().get_type();
					if(type) {
						regiments_by_type[type.index()] += 1;
					}
				}
			}
		}

		size_t unit_types = state.military_definitions.unit_base_definitions.size();
		for(size_t i = 2; i < unit_types; i += 3) {
			army_group_unit_type_info_grid_row content_of_grid_row;

			for(size_t j = 0; (j + i < unit_types) && (j < 3); j += 1) {
				dcon::unit_type_id type_id{ dcon::unit_type_id::value_base_t(j + i) };

				army_group_unit_type_info new_item = {
					.id = type_id,
					.amount = regiments_by_type[type_id.index()]
				};

				content_of_grid_row[j] = new_item;
			}

			row_contents.push_back({
				content_of_grid_row
			});
		}
		update(state);
	}
};

class selected_army_group_sea_units_list : public listbox_element_base<selected_unit_item, unit_var> {
public:
	std::string_view get_row_element_name() override {
		return "alice_unit_row";
	}
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();
		if(state.selected_army_group) {
			auto group = dcon::fatten(state.world, state.selected_army_group);
			for(auto navy_membership : group.get_automated_army_group_membership_navy()) {
				row_contents.push_back(navy_membership.get_navy());
			}
		}
		update(state);
	}
};

class army_group_details_window_header : public window_element_base {
public:
	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);

		xy_pair base_position = { 15, 0 };
		uint16_t base_offset = 95;

		{
			auto win = make_element_by_type<selected_army_group_land_details_item<0>>(state,
					state.ui_state.defs_by_name.find(state.lookup_key("unittype_item"))->second.definition);
			win->base_data.position.x = base_position.x + (0 * base_offset); // Flexnudge
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<selected_army_group_land_details_item<1>>(state,
					state.ui_state.defs_by_name.find(state.lookup_key("unittype_item"))->second.definition);
			win->base_data.position.x = base_position.x + (1 * base_offset); // Flexnudge
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<selected_army_group_land_details_item<2>>(state,
					state.ui_state.defs_by_name.find(state.lookup_key("unittype_item"))->second.definition);
			win->base_data.position.x = base_position.x + (2 * base_offset); // Flexnudge
			add_child_to_front(std::move(win));
		}

		{
			auto win = make_element_by_type<selected_army_group_sea_details_item<0>>(state,
					state.ui_state.defs_by_name.find(state.lookup_key("unittype_item"))->second.definition);
			win->base_data.position.x = base_position.x + (0 * base_offset); // Flexnudge
			win->base_data.position.y = 40;
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<selected_army_group_sea_details_item<1>>(state,
					state.ui_state.defs_by_name.find(state.lookup_key("unittype_item"))->second.definition);
			win->base_data.position.x = base_position.x + (1 * base_offset); // Flexnudge
			win->base_data.position.y = 40;
			add_child_to_front(std::move(win));
		}
		{
			auto win = make_element_by_type<selected_army_group_sea_details_item<2>>(state,
					state.ui_state.defs_by_name.find(state.lookup_key("unittype_item"))->second.definition);
			win->base_data.position.x = base_position.x + (2 * base_offset); // Flexnudge
			win->base_data.position.y = 40;
			add_child_to_front(std::move(win));
		}
	}
};

class army_group_details_window_body : public window_element_base {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "alice_army_group_unit_listbox") {
			return make_element_by_type<selected_army_group_land_units_list>(state, id);
		}
		return nullptr;
	}
};

class toggle_defend_order_button : public button_element_base {
	void button_action(sys::state& state) noexcept final {
		if(state.selected_army_group_order == sys::army_group_order::defend) {
			state.selected_army_group_order = sys::army_group_order::none;
		} else {
			state.selected_army_group_order = sys::army_group_order::defend;
		}
		on_update(state);
		state.game_state_updated.store(true, std::memory_order_release);
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group_order == sys::army_group_order::defend) {
			frame = 1;
		} else {
			frame = 0;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_battleplanner_defend_order");
	}
};

class toggle_enforce_control_order_button : public button_element_base {
	void button_action(sys::state& state) noexcept final {
		if(state.selected_army_group_order == sys::army_group_order::siege) {
			state.selected_army_group_order = sys::army_group_order::none;
		} else {
			state.selected_army_group_order = sys::army_group_order::siege;
		}

		on_update(state);
		state.game_state_updated.store(true, std::memory_order_release);
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group_order == sys::army_group_order::siege) {
			frame = 1;
		} else {
			frame = 0;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_battleplanner_enforce_control_order");
	}
};

class toggle_ferry_origin_order_button : public button_element_base {
	void button_action(sys::state& state) noexcept final {
		if(state.selected_army_group_order == sys::army_group_order::designate_port) {
			state.selected_army_group_order = sys::army_group_order::none;
		} else {
			state.selected_army_group_order = sys::army_group_order::designate_port;
		}
		on_update(state);
		state.game_state_updated.store(true, std::memory_order_release);
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group_order == sys::army_group_order::designate_port) {
			frame = 1;
		} else {
			frame = 0;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_battleplanner_travel_origin_order");
	}
};

class add_selected_units_to_army_group_button : public button_element_base {
	void button_action(sys::state& state) noexcept final {
		for(auto item : state.selected_armies) {
			state.world.for_each_automated_army_group([&](dcon::automated_army_group_id group) {
				state.remove_army_army_group_clean(group, item);
			});
			state.add_army_to_army_group(state.selected_army_group, item);
		}
		for(auto item : state.selected_navies) {
			state.world.for_each_automated_army_group([&](dcon::automated_army_group_id group) {
				state.remove_navy_from_army_group(group, item);
			});
			state.add_navy_to_army_group(state.selected_army_group, item);
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group) {
			disabled = false;
		} else {
			disabled = true;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_armygroup_go_to_selection");
	}
};

class remove_selected_units_from_army_group_button : public button_element_base {
	void button_action(sys::state& state) noexcept final {
		if(state.selected_army_group) {
			for(auto item : state.selected_armies) {
				state.remove_army_army_group_clean(state.selected_army_group, item);
			}
			for(auto item : state.selected_navies) {
				state.remove_navy_from_army_group(state.selected_army_group, item);
			}
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group) {
			disabled = false;
		} else {
			disabled = true;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_battleplanner_travel_origin_order");
	}
};

class new_army_group_button : public button_element_base {
	void button_action(sys::state& state) noexcept override {
		auto selected = state.map_state.selected_province;
		if(selected) {
			state.new_army_group(selected);
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(state.map_state.selected_province) {
			disabled = false;
			return;
		}
		disabled = true;
	}
};

class delete_army_group_button : public button_element_base {
	void button_action(sys::state& state) noexcept override {
		auto selected = state.selected_army_group;
		if(selected) {
			state.delete_army_group(selected);
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group) {
			disabled = false;
			return;
		}
		disabled = true;
	}
};

class army_group_location : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::automated_army_group_id>(state, parent);
		auto hq = state.world.automated_army_group_get_hq(content);
		set_text(state, text::get_name_as_string(state, dcon::fatten(state.world, hq)));
	}
};

void select_army_group_button::button_action(sys::state& state) noexcept {
	auto info = retrieve<dcon::automated_army_group_id>(state, parent);
	state.select_army_group(info);
}

void select_army_group_button::on_update(sys::state& state) noexcept {
	auto info = retrieve<dcon::automated_army_group_id>(state, parent);


	if(state.selected_army_group) {
		if(info) {
			auto local_hq = state.world.automated_army_group_get_hq(info);
			auto selected_hq = state.world.automated_army_group_get_hq(state.selected_army_group);
			if(local_hq == selected_hq) {
				frame = 1;
				return;
			}
		}
	}
	frame = 0;
}

class army_group_entry : public listbox_row_element_base<dcon::automated_army_group_id> {
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "alice_select_army_group_button") {
			return make_element_by_type<select_army_group_button>(state, id);
		} else if(name == "alice_army_group_location") {
			return make_element_by_type<army_group_location>(state, id);
		} else {
			return nullptr;
		}
	}
};

class army_groups_list : public listbox_element_base<army_group_entry, dcon::automated_army_group_id> {
public:
	std::string_view get_row_element_name() override {
		return "alice_army_group_entry";
	}
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();
		state.world.for_each_automated_army_group([&](dcon::automated_army_group_id item) {
			row_contents.push_back(item);
		});
		update(state);
	}
};

class army_groups_list_wrapper : public window_element_base {
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "alice_army_group_listbox") {
			return make_element_by_type<army_groups_list>(state, id);
		} else {
			return nullptr;
		}
	}
};


std::unique_ptr<element_base> battleplanner_control::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "alice_armygroup_new_button") {
		return make_element_by_type<new_army_group_button>(state, id);
	} else if(name == "alice_armygroup_delete_button") {
		return make_element_by_type<delete_army_group_button>(state, id);
	} else if(name == "alice_battleplanner_remove_selected") {
		return make_element_by_type<remove_selected_units_from_army_group_button>(state, id);
	} else if(name == "alice_army_group_listbox_wrapper") {
		return make_element_by_type<army_groups_list_wrapper>(state, id);
	} else {
		return nullptr;
	}
}

std::unique_ptr<element_base> battleplanner_selection_control::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "alice_battleplanner_add_selected") {
		return make_element_by_type<add_selected_units_to_army_group_button>(state, id);
	} if(name == "alice_battleplanner_remove_selected") {
		return make_element_by_type<remove_selected_units_from_army_group_button>(state, id);
	} else {
		return nullptr;
	}
}

class go_to_battleplanner_selection_button : public button_element_base {
	void button_action(sys::state& state) noexcept final {
		game_scene::switch_scene(state, game_scene::scene_id::in_game_military_selector);
	}

	void on_update(sys::state& state) noexcept override {
		if(state.selected_army_group) {
			disabled = false;
		} else {
			disabled = true;
		}
	}
};

class army_group_control_window : public window_element_base {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "alice_armygroup_defend_button") {
			return make_element_by_type<toggle_defend_order_button>(state, id);
		} else if(name == "alice_armygroup_enforce_control_button") {
			return make_element_by_type<toggle_enforce_control_order_button>(state, id);
		} else if(name == "alice_armygroup_naval_travel_origin_button") {
			return make_element_by_type<toggle_ferry_origin_order_button>(state, id);
		} else if(name == "alice_armygroup_go_to_selection") {
			return make_element_by_type<go_to_battleplanner_selection_button>(state, id);
		} else {
			return nullptr;
		}
	}
};

std::unique_ptr<element_base> army_group_details_window::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "alice_army_group_regiments_list_header") {
		return make_element_by_type<army_group_details_window_header>(state, id);
	}
	if(name == "alice_army_group_control") {
		return make_element_by_type<army_group_control_window>(state, id);
	}
	if(name == "alice_army_group_unit_listbox_wrapper") {
		return make_element_by_type<army_group_details_window_body>(state, id);
	}
	return nullptr;
}

std::unique_ptr<element_base> army_management_window::make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept {
	if(name == "new_army_group_button") {
		return make_element_by_type<new_army_group_button>(state, id);
	} else {
		return nullptr;
	}
}


template class unit_details_window<dcon::army_id>;
template class unit_details_window<dcon::navy_id>;

}
