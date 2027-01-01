#include <algorithm>
#include <functional>
#include <thread>
#include "system_state.hpp"
#include "lua_alice_api.hpp"
#include "map_modes.hpp"
#include "opengl_wrapper.hpp"
#include "window.hpp"
#include "blake2.h"
#include "fif_common.hpp"
#include "gui_element_base.hpp"
#include "gui_deserialize.hpp"
#include "parsers_declarations.hpp"
#include "create_windows.hpp"
#include "demographics.hpp"
#include "rebels.hpp"
#include "ai.hpp"
#include "ai_alliances.hpp"
#include "ai_focuses.hpp"
#include "ai_economy.hpp"
#include "ai_influence.hpp"
#include "ai_campaign.hpp"
#include "ai_war.hpp"
#include "effects.hpp"
#include "advanced_province_buildings.hpp"
#include "military_templates.hpp"
#include "economy_pops.hpp"
#include "user_interactions.hpp"
#include "serialization.hpp"
#include "province_templates.hpp"
#include "gui_event.hpp"
#include "city_scene.hpp"
#include "game_scene.hpp"
#include "economy_production.hpp"
#include "money.hpp"
#include "diplomatic_messages.hpp"
#include "economy_constants.hpp"
#include "alice_ui.hpp"
#include "commands.hpp"
#include "dcon_oos_reporter_generated.hpp"
#include "logistics.hpp"
#include "logistics_templates.hpp"
#include "math_fns.hpp"
#include "trade_network.hpp"
#include "nations_templates.hpp"

namespace sys {


state::state() : untrans_key_to_text_sequence(0, text::vector_backed_ci_hash(key_data), text::vector_backed_ci_eq(key_data)), locale_key_to_text_sequence(0, text::vector_backed_ci_hash(key_data), text::vector_backed_ci_eq(key_data)), current_scene(game_scene::nation_picker()), singleplayer_commands(4096), new_n_event(1024), new_f_n_event(1024), new_p_event(1024), new_f_p_event(1024), new_requests(256), new_messages(2048), naval_battle_reports(256), land_battle_reports(256), error_windows(256), pending_log_messages(256) {


	key_data.push_back(0);
	logger_thread = start_logger_thread(); // create logger thread to handle incoming log message asynchronously
}

state::~state() {
	quit_signaled.store(true, std::memory_order::release);
	// Usually not needed if the game is quit, but if multiple scenarios are being created in the same session, the state destructor might run multiple times. Also just good practice
	if(lua_ui_environment) {
		lua_close(lua_ui_environment);
	}
	if(lua_game_loop_environment) {
		lua_close(lua_game_loop_environment);
	}
	logger_thread.join(); // wait for logger thread to quit after signalling
}

void state::start_state_selection(state_selection_data& data) {
	state_selection = data;

	game_scene::switch_scene(*this, game_scene::scene_id::in_game_state_selector);

	if(ui_state.select_states_legend) {
		ui_state.select_states_legend->impl_on_update(*this);
	}
}

glm::vec2 put_in_local(glm::vec2 new_point, glm::vec2 base_point, float size_x) {
	auto uadjx = std::abs(new_point.x - base_point.x);
	auto ladjx = std::abs(new_point.x - size_x - base_point.x);
	auto radjx = std::abs(new_point.x + size_x - base_point.x);
	if(uadjx < ladjx) {
		return uadjx < radjx ? new_point : glm::vec2{ new_point.x + size_x, new_point.y };
	} else {
		return ladjx < radjx ? glm::vec2{ new_point.x - size_x, new_point.y } : glm::vec2{ new_point.x + size_x, new_point.y };
	}
}
bool is_shift(virtual_key key) {
	return key == virtual_key::SHIFT || key == virtual_key::LSHIFT || key == virtual_key::RSHIFT;
}
bool is_ctrl(virtual_key key) {
	return key == virtual_key::CONTROL || key == virtual_key::LCONTROL || key == virtual_key::RCONTROL;
}

void state::start_national_identity_selection(national_identity_selection_data& data) {
	national_identity_selection = data;

	game_scene::switch_scene(*this, game_scene::scene_id::in_game_national_identity_selector);

	if(ui_state.select_national_identity_root) {
		ui_state.select_national_identity_root->impl_on_update(*this);
	}
	ui_state.root->impl_on_update(*this);
}

void state::state_select(dcon::state_definition_id sdef) {
	assert(state_selection);
	if(std::find(state_selection->selectable_states.begin(), state_selection->selectable_states.end(), sdef) != state_selection->selectable_states.end()) {
		if(state_selection->single_state_select) {
			game_scene::switch_scene(*this, game_scene::scene_id::in_game_basic);
			state_selection->on_select(*this, sdef);
			state_selection.reset();
			// Order of calls is important since callback can switch us to another scene with selector
		} else {
			// Multi-state selection is not supported
			/*auto it = std::find(state.selected_states.begin(), state.selected_states.end(), sdef);
			if(it == state.selected_states.end()) {
				on_select(sdef);
			} else {
				state.selected_states.erase(std::remove(state.selected_states.begin(), state.selected_states.end(), sdef), state.selected_states.end());
			}*/
			std::abort();
		}
	}
	map_state.update(*this);
}

// A national identity was selected from the legend
void state::national_identity_select(dcon::national_identity_id ni) {
	assert(national_identity_selection);
	if(std::find(national_identity_selection->selectable_identities.begin(), national_identity_selection->selectable_identities.end(), ni) != national_identity_selection->selectable_identities.end()) {
		national_identity_selection->on_select(*this, ni);
		game_scene::switch_scene(*this, game_scene::scene_id::in_game_basic);
		national_identity_selection.reset();
	}
	map_state.update(*this);
}

// A province was selected on the map
void state::national_identity_select(dcon::province_id prov) {
	assert(national_identity_selection);

	for(auto core : world.province_get_core(prov)) {
		auto ni = core.get_identity();
		if(std::find(national_identity_selection->selectable_identities.begin(), national_identity_selection->selectable_identities.end(), ni) != national_identity_selection->selectable_identities.end()) {
			national_identity_selection->on_select(*this, ni);
			game_scene::switch_scene(*this, game_scene::scene_id::in_game_basic);
		}
	}
	map_state.update(*this);
}

//
// window event functions
//

void state::on_rbutton_down(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view) {
		city_view::on_button(*this, 1, true, x, y);
		return;
	}
	game_scene::on_rbutton_down(*this, x, y, mod);
}

void state::on_mbutton_down(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view) {
		city_view::on_button(*this, 2, true, x, y);
		return;
	}
	// Lose focus on text
	ui_state.set_focus_target(*this, nullptr);
	map_state.on_mbuttom_down(x, y, x_size, y_size, mod);
}

void state::on_lbutton_down(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view) {
		city_view::on_button(*this, 0, true, x, y);
		return;
	}
	if(ui_state.current_drag_and_drop_data_type != ui::drag_and_drop_data::none) {
		if(!current_scene.get_root)
			return;

		auto root = current_scene.get_root(*this);

		auto qresult = root->impl_drag_and_drop_query(*this, int32_t(x / user_settings.ui_scale), int32_t(y / user_settings.ui_scale), ui_state.current_drag_and_drop_data_type);
		if(qresult.under_mouse) {
			//TODO: implement targets other than center depending on qresult return
			auto finished = qresult.under_mouse->recieve_drag_and_drop(*this, ui_state.current_drag_and_drop_data, ui_state.current_drag_and_drop_data_type, ui::drag_and_drop_target::center, ui_state.shift_held_down);
			if(finished) {
				ui_state.current_drag_and_drop_data_type = ui::drag_and_drop_data::none;
				ui_state.current_drag_and_drop_data.reset();
			}
			return;
		}
	} 
	if(iui_state.over_ui)
		iui_state.mouse_pressed = true;
	else
		game_scene::on_lbutton_down(*this, x, y, mod);
	
}

void state::on_rbutton_up(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view)
		city_view::on_button(*this, 1, false, x, y);
}
void state::on_mbutton_up(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view) {
		city_view::on_button(*this, 2, false, x, y);
		return;
	}
	map_state.on_mbuttom_up(x, y, mod);
}
void state::on_lbutton_up(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view) {
		city_view::on_button(*this, 0, false, x, y);
		return;
	}
	game_scene::on_lbutton_up(*this, x, y, mod);
}
void state::on_mouse_move(int32_t x, int32_t y, key_modifiers mod) {
	if(current_scene.id == game_scene::scene_id::in_game_city_view) {
		city_view::on_mouse_move(*this, x, y);
		return;
	}
	map_state.on_mouse_move(x, y, x_size, y_size, mod);
	if(map_state.is_dragging) {
		if(ui_state.mouse_sensitive_target) {
			ui_state.mouse_sensitive_target->set_visible(*this, false);
			ui_state.mouse_sensitive_target = nullptr;
		}
	} else if(ui_state.under_mouse != nullptr) {
		auto r = ui_state.under_mouse->impl_on_mouse_move(*this, ui_state.relative_mouse_location.x,
				ui_state.relative_mouse_location.y, mod);
	}
	if(ui_state.mouse_sensitive_target) {
		auto mx = int32_t(x / user_settings.ui_scale);
		auto my = int32_t(y / user_settings.ui_scale);

		auto x_distance = std::max(std::max(ui_state.target_ul_bounds.x - mx, 0), std::max(mx - ui_state.target_lr_bounds.x, 0));
		auto y_distance = std::max(std::max(ui_state.target_ul_bounds.y - my, 0), std::max(my - ui_state.target_lr_bounds.y, 0));
		auto new_target_distance = std::max(x_distance, y_distance);
		if(new_target_distance > ui_state.target_distance + 5) {
			ui_state.mouse_sensitive_target->set_visible(*this, false);
			ui_state.mouse_sensitive_target = nullptr;
		} else {
			ui_state.target_distance = std::min(ui_state.target_distance, new_target_distance);
		}
	}
}
void state::on_mouse_drag(int32_t x, int32_t y, key_modifiers mod) { // called when the left button is held down
	is_dragging = true;
	if(ui_state.drag_target) {
		ui_state.drag_target->on_drag(*this, int32_t(mouse_x_position / user_settings.ui_scale),
			int32_t(mouse_y_position / user_settings.ui_scale), int32_t(x / user_settings.ui_scale),
			int32_t(y / user_settings.ui_scale), mod);
	}
}
void state::on_drag_finished(int32_t x, int32_t y, key_modifiers mod) { // called when the left button is released after one or more drag events
	if(ui_state.drag_target) {
		ui_state.drag_target->on_drag_finish(*this);
		ui_state.drag_target = nullptr;
	}
}
void state::on_resize(int32_t x, int32_t y, window::window_state win_state) {
	ogl::deinitialize_msaa(*this);
	ogl::initialize_msaa(*this, x, y);

	ogl::deinitialize_framebuffer_for_province_indices(*this);
	ogl::initialize_framebuffer_for_province_indices(*this, x, y);



	if(win_state != window::window_state::minimized) {
		ui_state.for_each_root([&](ui::element_base& elm) {
			elm.base_data.size.x = int16_t(x / user_settings.ui_scale);
			elm.base_data.size.y = int16_t(y / user_settings.ui_scale);
		});
		if(ui_state.outliner_window) {
			ui_state.outliner_window->impl_on_update(*this);
		}
		if(current_scene.id == game_scene::scene_id::in_game_production_view) {
			alice_ui::display_at_front<alice_ui::make_production_main>(*this, alice_ui::display_closure_command::return_pointer)->base_data.size.y = int16_t(y / user_settings.ui_scale);
			alice_ui::display_at_front<alice_ui::make_production_rh_view>(*this, alice_ui::display_closure_command::return_pointer)->base_data.size.y = int16_t(y / user_settings.ui_scale);
		}
	}
}

void state::on_key_down(virtual_key keycode, key_modifiers mod) {
	if(is_ctrl(keycode))
		ui_state.ctrl_held_down = true;
	if(is_shift(keycode))
		ui_state.shift_held_down = true;
	if(keycode == virtual_key::ESCAPE && ui_state.current_drag_and_drop_data_type != ui::drag_and_drop_data::none) {
		ui_state.current_drag_and_drop_data_type = ui::drag_and_drop_data::none;
		return;
	}

	game_scene::on_key_down(*this, keycode, mod);
}

void state::on_key_up(virtual_key keycode, key_modifiers mod) {
	if(is_ctrl(keycode))
		ui_state.ctrl_held_down = false;
	if(is_shift(keycode))
		ui_state.shift_held_down = false;

	//TODO: move to according scenes
	if(user_settings.wasd_for_map_movement) {
		if(keycode == sys::virtual_key::W)
			keycode = sys::virtual_key::UP;
		else if(keycode == sys::virtual_key::A)
			keycode = sys::virtual_key::LEFT;
		else if(keycode == sys::virtual_key::S)
			keycode = sys::virtual_key::DOWN;
		else if(keycode == sys::virtual_key::D)
			keycode = sys::virtual_key::RIGHT;
	}
	game_scene::on_key_up(*this, keycode, mod);
}
void state::on_text(char32_t c) { // c is win1250 codepage value
	if(ui_state.edit_target_internal)
		ui_state.edit_target_internal->on_text(*this, c);
}
bool state::filter_tso_mouse_events(int32_t x, int32_t y, uint32_t buttons) {
	if(ui_state.edit_target_internal && ui_state.edit_target_internal->edit_consume_mouse_event(*this, x, y, buttons))
		return true;
	return false;
}
void state::pass_edit_command(ui::edit_command command, sys::key_modifiers mod) {
	if(ui_state.edit_target_internal)
		ui_state.edit_target_internal->on_edit_command(*this, command, mod);
}
bool state::send_edit_mouse_move(int32_t x, int32_t y, bool extend_selection) {
	if(ui_state.edit_target_internal) {
		auto abs_pos = ui::get_absolute_location(*this, *ui_state.edit_target_internal);
		auto posx = int32_t(x / user_settings.ui_scale);
		auto posy = int32_t(y / user_settings.ui_scale);
		if(posx < abs_pos.x || posy < abs_pos.y || posx > abs_pos.x + ui_state.edit_target_internal->base_data.size.x || posy > abs_pos.y + ui_state.edit_target_internal->base_data.size.y)
			return false;

		ui_state.edit_target_internal->edit_move_cursor_to_screen_point(*this, posx - abs_pos.x, posy - abs_pos.y, extend_selection);
		return true;
	}
	return false;
}
text_mouse_test_result state::detailed_text_mouse_test(int32_t x, int32_t y) {
	if(ui_state.edit_target_internal) {
		auto abs_pos = ui::get_absolute_location(*this, *ui_state.edit_target_internal);
		auto posx = int32_t(x / user_settings.ui_scale);
		auto posy = int32_t(y / user_settings.ui_scale);
		if(posx < abs_pos.x || posy < abs_pos.y || posx > abs_pos.x + ui_state.edit_target_internal->base_data.size.x || posy > abs_pos.y + ui_state.edit_target_internal->base_data.size.y)
			return text_mouse_test_result{ 0,0 };

		return ui_state.edit_target_internal->detailed_text_mouse_test(*this, posx - abs_pos.x, posy - abs_pos.y);
	}
	return text_mouse_test_result{0,0};
}


int state::get_edit_x() {
	if (ui_state.edit_target_internal) {
		return ui::get_absolute_location(*this, *ui_state.edit_target_internal).x;
	}
	return 0;
}
int state::get_edit_y(){
	if (ui_state.edit_target_internal) {
		return ui::get_absolute_location(*this, *ui_state.edit_target_internal).y;
	}
	return 0;
}


cache_response commodity_per_nation_cache_slot::update(sys::state& state) {
	if(progress >= state.world.nation_size()) return cache_response::ready;
	if(!commodity) return cache_response::ready;

	int64_t counter_start_before = state.tick_start_counter.load();
	int64_t counter_end_before = state.tick_end_counter.load();

	if(counter_start_before != counter_end_before) {
		// check that we are not in the update
		// otherwise redo the work later
		progress = 0;
		return cache_response::busy;
	}

	dcon::nation_id current_nation{ progress };

	// ACTUAL CALCULATIONS BEGIN

	auto export_temp = economy::export_volume(state, current_nation, commodity);
	auto import_temp = economy::import_volume(state, current_nation, commodity);
	auto consumption_temp = economy::consumption(state, current_nation, commodity);
	auto production_temp = std::max(0.f, economy::supply(state, current_nation, commodity) - economy::trade_supply(state, current_nation, commodity));

	// ACTUAL CALCULATIONS END

	int64_t counter_start_after = state.tick_start_counter.load();
	if(counter_start_after != counter_start_before) {
		// check that new update haven't started yet
		// otherwise redo the work later
		progress = 0;
		return cache_response::busy;
	}

	// SAFE PLACE TO STORE RESULTS

	export_volume.set(progress, export_temp);
	import_volume.set(progress, import_temp);
	production_volume.set(progress, production_temp);
	consumption_volume.set(progress, consumption_temp);

	progress++;
	return cache_response::in_progress;
}

cache_response nation_per_nation_cache_slot::update(sys::state& state) {
	if(!nation) return cache_response::ready;

	int64_t counter_start_before = state.tick_start_counter.load();
	int64_t counter_end_before = state.tick_end_counter.load();
	if(counter_start_before != counter_end_before) {
		return cache_response::busy;
	}

	// ACTUAL CALCULATIONS BEGIN

	auto import_temp = economy::trade_value_flow_all_to_nation(state, nation);
	auto export_temp = economy::trade_value_flow_nation_to_all(state, nation);

	// ACTUAL CALCULATIONS END


	int64_t counter_start_after = state.tick_start_counter.load();
	if(counter_start_after != counter_start_before) {
		return cache_response::busy;
	}

	// SAFE PLACE TO STORE RESULTS

	export_value.assign_data(export_temp);
	import_value.assign_data(import_temp);

	return cache_response::ready;
}

cache_response nation_per_commodity_cache_slot::update(sys::state& state) {
	if(progress >= state.world.commodity_size()) return cache_response::ready;
	if(!nation) return cache_response::ready;

	int64_t counter_start_before = state.tick_start_counter.load();
	int64_t counter_end_before = state.tick_end_counter.load();

	if(counter_start_before != counter_end_before) {
		progress = 0;
		return cache_response::busy;
	}

	dcon::commodity_id current_item{ progress };

	// ACTUAL CALCULATIONS BEGIN

	auto export_temp = economy::export_volume(state, nation, current_item);
	auto import_temp = economy::import_volume(state, nation, current_item);

	// ACTUAL CALCULATIONS END

	int64_t counter_start_after = state.tick_start_counter.load();
	if(counter_start_after != counter_start_before) {
		progress = 0;
		return cache_response::busy;
	}

	// SAFE PLACE TO STORE RESULTS

	export_volume.set(progress, export_temp);
	import_volume.set(progress, import_temp);

	progress++;
	return cache_response::in_progress;
}

cache_response per_province_cache_slot::update(sys::state& state) {
	// we can't create provinces thankfully
	if(progress >= state.world.province_size()) {
		// update sorting
		std::sort(sorted_by_gdp_per_capita.unsafe_data.begin(), sorted_by_gdp_per_capita.unsafe_data.end(), [&](auto a, auto b) {
			if(gdp.unsafe_data[a.index()].total_non_negative / (population.unsafe_data[a.index()] + 1) == gdp.unsafe_data[b.index()].total_non_negative / (population.unsafe_data[b.index()] + 1)) {
				return a.index() > b.index();
			} else {
				return gdp.unsafe_data[a.index()].total_non_negative / (population.unsafe_data[a.index()] + 1) > gdp.unsafe_data[b.index()].total_non_negative / (population.unsafe_data[b.index()] + 1);
			}
		});

		std::sort(sorted_by_gdp.unsafe_data.begin(), sorted_by_gdp.unsafe_data.end(), [&](auto a, auto b) {
			if(gdp.unsafe_data[a.index()].total_non_negative == gdp.unsafe_data[b.index()].total_non_negative) {
				return a.index() > b.index();
			} else {
				return gdp.unsafe_data[a.index()].total_non_negative > gdp.unsafe_data[b.index()].total_non_negative;
			}
		});
		return cache_response::ready;
	}

	// validate size
	if(sorted_by_gdp.unsafe_data.size() < state.world.province_size()) {
		sorted_by_gdp.clear();
		sorted_by_gdp_per_capita.clear();
		state.world.for_each_province([&](auto pid) {
			sorted_by_gdp.push_back(pid);
		});
		state.world.for_each_province([&](auto pid) {
			sorted_by_gdp_per_capita.push_back(pid);
		});
	}

	int64_t counter_start_before = state.tick_start_counter.load();
	int64_t counter_end_before = state.tick_end_counter.load();

	if(counter_start_before != counter_end_before) {
		// check that we are not in the update
		// otherwise redo the work later
		progress = 0;
		return cache_response::busy;
	}

	dcon::province_id current_item{ progress };

	// ACTUAL CALCULATIONS BEGIN

	auto gdp_value = economy::gdp::breakdown_province(state, current_item);
	auto population_value = state.world.province_get_demographics(current_item, demographics::total);

	// ACTUAL CALCULATIONS END

	int64_t counter_start_after = state.tick_start_counter.load();
	if(counter_start_after != counter_start_before) {
		// check that new update haven't started yet
		// otherwise redo the work later
		progress = 0;
		return cache_response::busy;
	}

	// SAFE PLACE TO STORE RESULTS

	gdp.set(progress, gdp_value);
	population.set(progress, population_value);

	progress++;
	return cache_response::in_progress;
}

cache_response per_nation_cache_slot::update(sys::state& state) {
	if(progress >= state.world.nation_size() && progress_sphere >= state.world.nation_size()) return cache_response::ready;

	int64_t counter_start_before = state.tick_start_counter.load();
	int64_t counter_end_before = state.tick_end_counter.load();

	if(counter_start_before != counter_end_before) {
		reset_progress();
		return cache_response::busy;
	}

	if(progress < state.world.nation_size()) {

		dcon::nation_id current_item{ progress };

		// ACTUAL CALCULATIONS BEGIN


		auto gdp = std::max(0.f, economy::gdp::value_nation(state, current_item));

		auto temp = current_item;
		auto sphere = state.world.nation_get_in_sphere_of(temp);
		while(!sphere) {
			auto overlord = state.world.overlord_get_ruler(state.world.nation_get_overlord_as_subject(temp));
			if(overlord) {
				temp = overlord;
				sphere = state.world.nation_get_in_sphere_of(temp);
			} else {
				break;
			}
		}

		auto parent_of_current = current_item;
		if(sphere) {
			parent_of_current = sphere;
		} else {
			parent_of_current = temp;
		}

		// ACTUAL CALCULATIONS END

		int64_t counter_start_after = state.tick_start_counter.load();
		if(counter_start_after != counter_start_before) {
			reset_progress();
			return cache_response::busy;
		}

		// SAFE PLACE TO STORE RESULTS

		national_gdp.set(progress, gdp);
		sphere_parent.set(progress, parent_of_current);

		progress++;
		return cache_response::in_progress;
	} else {
		dcon::nation_id current_item{ progress_sphere };

		// ACTUAL CALCULATIONS BEGIN

		auto total = 0.f;
		state.world.for_each_nation([&](auto nid) {
			if(sphere_parent.unsafe_data[nid.index()] == current_item) {
				auto value = national_gdp.unsafe_data[nid.index()];
				total += value;
			}
		});

		// ACTUAL CALCULATIONS END

		int64_t counter_start_after = state.tick_start_counter.load();
		if(counter_start_after != counter_start_before) {
			reset_progress();
			return cache_response::busy;
		}

		// SAFE PLACE TO STORE RESULTS

		sphere_gdp.set(progress_sphere, total);

		progress_sphere++;
		return cache_response::in_progress;
	}
}

cache_response commodity_per_province_cache_slot::update(sys::state& state) {
	if(progress >= state.world.province_size()) {
		// update sorting
		std::sort(sorted_by_production.unsafe_data.begin(), sorted_by_production.unsafe_data.end(), [&](auto a, auto b) {
			if(production_volume.unsafe_data[a.index()] == production_volume.unsafe_data[b.index()]) {
				return a.index() > b.index();
			} else {
				return production_volume.unsafe_data[a.index()] > production_volume.unsafe_data[b.index()];
			}
		});

		std::sort(sorted_by_consumption.unsafe_data.begin(), sorted_by_consumption.unsafe_data.end(), [&](auto a, auto b) {
			if(consumption_volume.unsafe_data[a.index()] == consumption_volume.unsafe_data[b.index()]) {
				return a.index() > b.index();
			} else {
				return consumption_volume.unsafe_data[a.index()] > consumption_volume.unsafe_data[b.index()];
			}
		});
		return cache_response::ready;
	}
	// validate size
	if(sorted_by_production.unsafe_data.size() < state.world.province_size()) {
		sorted_by_production.clear();
		sorted_by_consumption.clear();
		state.world.for_each_province([&](auto pid) {
			sorted_by_production.push_back(pid);
		});
		state.world.for_each_province([&](auto pid) {
			sorted_by_consumption.push_back(pid);
		});
	}

	int64_t counter_start_before = state.tick_start_counter.load();
	int64_t counter_end_before = state.tick_end_counter.load();

	if(counter_start_before != counter_end_before) {
		// check that we are not in the update
		// otherwise redo the work later
		progress = 0;
		return cache_response::busy;
	}

	dcon::province_id current_item{ progress };

	// ACTUAL CALCULATIONS BEGIN

	auto consumption_value = economy::estimate_intermediate_consumption(state, commodity, current_item) + economy::estimate_pops_consumption(state, commodity, current_item);
	auto production_value = economy::estimate_production(state, commodity, current_item);

	// ACTUAL CALCULATIONS END

	int64_t counter_start_after = state.tick_start_counter.load();
	if(counter_start_after != counter_start_before) {
		// check that new update haven't started yet
		// otherwise redo the work later
		progress = 0;
		return cache_response::busy;
	}

	// SAFE PLACE TO STORE RESULTS

	production_volume.set(progress, production_value);
	consumption_volume.set(progress, consumption_value);

	progress++;
	return cache_response::in_progress;
}

void ui_cache::update_ui(sys::state& state) {
	state.game_state_updated.store(true, std::memory_order_release);
}

template<typename SLOT>
void ui_cache::update_slot(sys::state& state, SLOT& slot, bool& updates_running) {
	auto requested_update = slot.update_requested.exchange(false);
	if(requested_update) {
		slot.reset_progress();
		updates_running = true;
	}
	if(!slot.update_completed) {
		std::shared_lock lock(state.game_state_resetting_lock);
		state.game_state_resetting_cv.wait(lock, [&] { return !state.yield_game_state_resetting_lock; });
		updates_running = true;
		auto res = slot.update(state);
		if(res == cache_response::ready) {
			slot.update_completed = true;
			update_ui(state);
			delay = std::max(0.1f, delay * 0.95f);
		} else if (res == cache_response::busy) {
			delay = std::min(100.f, delay * 1.05f);
		} else if(res == cache_response::in_progress) {
			delay = std::max(0.1f, delay * 0.95f);
		}
	}
}

void ui_cache::process_update(sys::state& state) {
	while(state.quit_signaled.load(std::memory_order::acquire) == false) {
		bool updates_running = false;
		update_slot(state, commodity_per_nation, updates_running);
		update_slot(state, per_province, updates_running);
		update_slot(state, commodity_per_province, updates_running);
		update_slot(state, nation_per_nation, updates_running);
		update_slot(state, nation_per_commodity, updates_running);
		update_slot(state, per_nation, updates_running);

		if (!updates_running) {
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			sleep_iterations = std::min(1000, (sleep_iterations + 1));
		} else {
			sleep_iterations = 0;
		}

		if(delay > 1.f) {
			std::this_thread::sleep_for(std::chrono::milliseconds((int)delay));
		}
	}
};

GLuint request_query(std::vector<GLuint>& ids, std::vector<bool>& free_ids) {
	unsigned int first_free_index = 0;
	while(first_free_index < free_ids.size() && !free_ids[first_free_index]) first_free_index++;
	if(first_free_index >= free_ids.size()) {
		GLuint query_id;
		glGenQueries(1, &query_id);
		ids.push_back(query_id);
		free_ids.push_back(true);
	}
	free_ids[first_free_index] = false;
	return ids[first_free_index];
}

void state::render() { // called to render the frame may (and should) delay returning until the frame is rendered, including
	// waiting for vsync
	if(!current_scene.get_root)
		return;


	if(ui_state.fps_counter) {
		if(ui_state.fps_counter->is_visible()) {
			glBeginQuery(GL_TIME_ELAPSED, request_query(query_frame_time_other, query_frame_time_other_free));
		}
	}


	auto game_state_was_updated = game_state_updated.exchange(false, std::memory_order::acq_rel);
	// Process queued ui function invocations from command thread
	auto* queued_func = ui_state.queued_invocations.front();
	while(queued_func) {
		(*queued_func->first)(*this, queued_func->second);
		ui_state.queued_invocations.pop();
		queued_func = ui_state.queued_invocations.front();
	}

	auto ownership_update = province_ownership_changed.exchange(false, std::memory_order::acq_rel);
	if(ownership_update) {
		map_state.map_data.update_borders_mesh();
		map_state.request_fresh_border_index = true;
	}

	if (
		user_settings.map_label != sys::map_label_mode::none 
	) {
		if (ownership_update){
			if (map_state.map_labels_current_state == map::map_labels_state::idle) {
				map_state.map_labels_current_state = map::map_labels_state::generate_text;
			} else {
				map_state.scheduled_map_labels_update = true;
			}
		}
		if(map_state.map_labels_current_state == map::map_labels_state::commit) {
			map::commit_text_lines(*this, map_state.map_data);
			if (map_state.scheduled_map_labels_update) {
				map_state.map_labels_current_state = map::map_labels_state::generate_text;
				map_state.scheduled_map_labels_update = false;
			} else {
				map_state.map_labels_current_state = map::map_labels_state::idle;
			}
		}
		if(map_state.map_labels_current_state == map::map_labels_state::load_glyphs) {
			map::load_map_text_glyphs(*this);
			map_state.map_labels_current_state = map::map_labels_state::update;
		}

		if(map_state.province_labels_require_lines) {
			//auto glyphid = FT_Get_Char_Index(font_collection.mfont.face, 0x2026);
			//bool ellipsis_valid = true;
			//font_collection.mfont.make_glyph(uint16_t(glyphid));
			//auto& gso = font_collection.mfont.glyphs[uint16_t(glyphid)];
			//auto width_of_ellipsis = float(gso.ft_width);

			// TODO: figure out how to use actual ellpsis with map fonts.
			/*
			std::string ellipsis = "...";
			text::stored_glyphs ellipsis_glyphs;
			font_collection.mfont.remake_map_cache(*this, ellipsis_glyphs, ellipsis);
			auto dot_g = FT_Get_Char_Index(font_collection.mfont.face, '.');
			font_collection.mfont.make_glyph(uint16_t(dot_g));
			auto& gso2 = font_collection.mfont.glyphs[uint16_t(dot_g)];
			auto width_of_ellipsis = font_collection.mfont.text_extent(*this, ellipsis_glyphs, 0, ellipsis_glyphs.glyph_info.size());
			*/

			auto sample_province = [&](float x, float y) {
				x = fmod(x, (float)map_state.map_data.size_x);
				if (x < 0.f) {
					x += (float)map_state.map_data.size_x;
				}
				if(y < 0.f) return dcon::province_id{};
				if((uint32_t)y >= map_state.map_data.size_y) return dcon::province_id{};
				glm::vec2 candidate = { x, y };
				auto idx = int32_t(y) * int32_t(map_state.map_data.size_x) + int32_t(x);
				if(!(0 <= idx && size_t(idx) < map_state.map_data.province_id_map.size())) return dcon::province_id{};
				auto pid = province::from_map_id(map_state.map_data.province_id_map[idx]);
				return pid;
			};

			for(auto candidate : world.in_province) {
				auto avoid_point = [&](float x, float y) {
					return sample_province(x, y) != candidate.id;
				};

				auto expected_letter_size = 0.01f;
				if(auto n = candidate.get_name(); n) {
					std::string name = text::produce_simple_string(*this, n);
					std::string adjusted_name = name;
					text::stored_glyphs temp;
					font_collection.mfont.remake_map_cache(*this, temp, name);

					auto grid_sphere = std::vector<sphere_R3::point> { };
					auto grid_rect = std::vector<equirectangular::point>{ };
					auto grid_square = std::vector<square::point>{ };

					for(auto border_index : map_state.map_data.province_to_edges[candidate.id.value]) {
						auto border = map_state.map_data.border_edges[border_index];
						auto adj = border.adj;
						if(!adj || border.count == 0) {
							continue;
						}
						int quarter = border.count / 4;
						for(int segment = 0; segment < 4; segment++) {
							square::point node_square {map_state.map_data.province_border_vertices[border.offset + quarter * segment].position};
							grid_square.push_back(node_square);
							grid_sphere.push_back(sphere_R3::from_square(node_square));
							grid_rect.push_back(equirectangular::from_square(node_square, (float)map_state.map_data.size_x, (float)map_state.map_data.size_y));
						}
					}

					float best_distance = 0.f;
					int best_start = -1;
					int best_end = -1;

					float letter_size = 0.001f;

					for(int start_node = 0; start_node < (int)grid_rect.size(); start_node++) {	
						auto start = grid_sphere[start_node];
						for(int end_node = start_node + 1; end_node < (int)grid_rect.size(); end_node++) {
							auto end = grid_sphere[end_node];
							auto direction = end.data - start.data;
							auto dist = glm::distance(grid_sphere[start_node].data, grid_sphere[end_node].data);
							if (dist <= best_distance) continue;

							bool failed = false;
							for(int step_forward = 2; step_forward < 8; step_forward++) {
								float s = (float)step_forward / 9.f;
								sphere_R3::point current {start.data * s + end.data * (1.f - s)};
								current.data /= glm::length(current.data);
								auto away = current.data;
								auto forward = direction - glm::dot(direction, away);
								forward /= glm::length(forward);
								auto aside = glm::cross(forward, away);

								for(int step_aside = -3; step_aside < 4; step_aside++) {
									float t = (float)step_aside / 3.f;
									sphere_R3::point next_point {current.data + aside * t * letter_size};

									auto sq = sphere_R3::to_square(next_point);
									auto rct = equirectangular::from_square(sq, (float)map_state.map_data.size_x, (float)map_state.map_data.size_y);
									if(avoid_point(rct.data.x, rct.data.y)) {
										failed = true;
										break;
									}
								}
								if (failed) break;
							}

							if (failed) continue;

							best_distance = dist;
							best_start = start_node;
							best_end = end_node;
						}
					}


					auto available_length = best_distance * (float)(map_state.map_data.size_x);
					auto base_text_extent = font_collection.mfont.text_extent(*this, temp, (uint32_t)0, (uint32_t)temp.glyph_info.size());
					bool requires_ellipsis = base_text_extent > available_length * 32.f;
					auto initial_size = name.size();
					while(requires_ellipsis && name.size() > 0.f && font_collection.mfont.text_extent(*this, temp, (uint32_t)0, (uint32_t)temp.glyph_info.size()) > available_length * 32.f) {
						name.pop_back();
						font_collection.mfont.remake_map_cache(*this, temp, name);
						requires_ellipsis = true;
					}
					if (name.size() * 2 <= initial_size) continue;

					//map_state.map_data.province_text_data.emplace_back(std::move(temp), glm::vec4(0.f, 0.f, 0.f, 0.f), candidate.get_mid_point() - glm::vec2(5.f, 0.f), glm::vec2(10.f, 10.f), 0.f, 1.f);

					if (best_start == -1) continue;
					if(best_end == -1) continue;
					auto A = grid_rect[best_start].data;
					auto B = grid_rect[best_end].data;

					if(A.x < B.x) {
						map_state.map_data.province_text_data.emplace_back(std::move(temp), glm::vec4(0.f, 0.f, 1.f, 1.f), A, B - A, 0.f, 1.f);
					} else {
						map_state.map_data.province_text_data.emplace_back(std::move(temp), glm::vec4(0.f, 0.f, 1.f, 1.f), B, A - B, 0.f, 1.f);
					}
				}
			}
			map_state.province_labels_require_lines = false;
		}

		if(
			map_state.map_labels_current_state != map::map_labels_state::load_glyphs
			&& !map_state.province_labels_require_lines
			&& map_state.province_labels_require_text_changes
		) {
			map::load_map_province_text_glyphs(*this);
			map_state.map_data.set_province_text_lines(*this);
			map_state.province_labels_require_text_changes = false;
		}
	}

	if(game_state_was_updated) {
		map_state.map_data.update_fog_of_war(*this);
	}
	ui_state.update_timing();
	ui_state.update_scroll(*this);
	current_scene.clean_up(*this);

	if(!map_state.last_map_movement_handled && std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - map_state.last_map_movement).count() > 50) {
		map_state.last_map_movement_handled = true;
		current_scene.on_map_movement_stopped(*this);
		map_state.update_cache_on_map_movement = true;
	}

	if (!map_state.last_map_movement_handled) {
		map_state.update_cache_on_map_movement = true;
	}

	ui::element_base* root_elm = current_scene.get_root(*this);

	root_elm->base_data.size.x = ui_state.root->base_data.size.x;
	root_elm->base_data.size.y = ui_state.root->base_data.size.y;

	auto mouse_probe = root_elm->impl_probe_mouse(*this, int32_t(mouse_x_position / user_settings.ui_scale),
		int32_t(mouse_y_position / user_settings.ui_scale), ui::mouse_probe_type::click);
	auto tooltip_probe = root_elm->impl_probe_mouse(*this, int32_t(mouse_x_position / user_settings.ui_scale),
		int32_t(mouse_y_position / user_settings.ui_scale), ui::mouse_probe_type::tooltip);

	bool recalculate_probes = !mouse_probe.under_mouse && map_state.get_zoom() > map::zoom_close;
	if(recalculate_probes) {
		mouse_probe = current_scene.recalculate_mouse_probe(*this, mouse_probe, tooltip_probe);
	}
	
	bool update_tooltip = false;
	if(game_state_was_updated) {
		if(!ui_state.tech_queue.empty()) {
			if(!world.nation_get_current_research(local_player_nation)) {
				for(auto it = ui_state.tech_queue.begin(); it != ui_state.tech_queue.end(); it++) {
					if(world.nation_get_active_technologies(local_player_nation, *it)) {
						ui_state.tech_queue.erase(it);
						break;
					}
					if(command::can_start_research(*this, local_player_nation, *it)) {
						// can research, so research it
						command::start_research(*this, local_player_nation, *it);
						/*
						It's possible that the command is not executed immediately.
						In this case this loop could run again BEFORE the nation gets the current research set.
						If we remove the tech here from the queue, then the game will see that the next tech
						can be researched and will send a command to start research of the next tech.
						But it means that the tech research from the last command would be overwritten and skipped.
						So no, we do not remove tech from the queue here, it will be removed eventually in the condition above,
						when it will be actually researched.
						OLD CODE here: ui_state.tech_queue.erase(it);
						*/
						break;
					}
				}
			}
		}

		world.for_each_automated_army_group([&](dcon::automated_army_group_id item) {
			update_armies_and_fleets(item);
			army_group_distribute_tasks(item);
			army_group_update_tasks(item);
			army_group_update_regiment_status(item);
		});

		current_scene.on_game_state_update(*this);

		nations::update_ui_rankings(*this);
		// Processing of (gamestate <=> ui) queues
		if(current_scene.accept_events) {
			process_dialog_boxes(*this);
		}
		process_errorpopup_boxes(*this);
		root_elm->impl_on_update(*this);

		current_scene.on_game_state_update_update_ui(*this);

		update_tooltip = true;
	} // END game state was updated


	ui::urect tooltip_bounds;
	int32_t tooltip_sub_index = -1;
	if(recalculate_probes) {
		tooltip_probe = current_scene.recalculate_tooltip_probe(*this, mouse_probe, tooltip_probe);
	}
	if(tooltip_probe.under_mouse) {
		tooltip_probe.under_mouse->tooltip_position(
			*this,
			tooltip_probe.relative_location.x,
			tooltip_probe.relative_location.y,
			tooltip_sub_index,
			tooltip_bounds
		);
	}
	if(update_tooltip) {
		ui_state.update_tooltip(*this, tooltip_probe, tooltip_sub_index, int16_t(root_elm->base_data.size.y - 20));
	}
	ui_state.populate_tooltip(*this, tooltip_probe, tooltip_sub_index, int16_t(root_elm->base_data.size.y - 20));
	ui_state.reposition_tooltip(tooltip_bounds, root_elm->base_data.size.y, root_elm->base_data.size.x);

	if(current_scene.based_on_map && !mouse_probe.under_mouse && !tooltip_probe.under_mouse) {
		dcon::province_id prov = map_state.get_province_under_mouse(*this, int32_t(mouse_x_position), int32_t(mouse_y_position), x_size, y_size);
		map_state.under_mouse_province = prov;
		if(map_state.get_zoom() <= map::zoom_close)
			prov = dcon::province_id{};
		if(prov) {
			if(!drag_selecting && (selected_armies.size() > 0 || selected_navies.size() > 0)) {
				bool can_move = [this, prov]() {
					for(auto a : selected_armies) {
						auto army_loc = world.army_get_location_from_army_location(a);
						if(!command::can_retreat_move_or_stop_army(*this, local_player_nation, a, prov)) {
							return false;
						}
					}
					for(auto a : selected_navies) {
						auto navy_loc = world.navy_get_location_from_navy_location(a);
						if(!command::can_move_retreat_or_stop_navy(*this, local_player_nation, a, prov)) {
							return false;
						}
					}
					return true;

				}();

				if(can_move) {
					auto c = world.province_get_nation_from_province_control(prov);
					if(c != local_player_nation && military::are_at_war(*this, c, local_player_nation)) {
						window::change_cursor(*this, window::cursor_type::hostile_move);
					} else {
						window::change_cursor(*this, window::cursor_type::friendly_move);
					}
				} else {
					window::change_cursor(*this, window::cursor_type::no_move);
				}
			}
		}
	}

	// Have to have the map tooltip down here, and we must check both of the probes
	// Not doing this causes the map tooltip to override some of the regular tooltips (namely the score tooltips)
	if(current_scene.based_on_map
		&& !mouse_probe.under_mouse
		&& !tooltip_probe.under_mouse
	) {
		ui_state.handle_map_tooltip(*this, int16_t(root_elm->base_data.size.y - 20));		
	}

	if(ui_state.under_mouse != mouse_probe.under_mouse) {
		if(ui_state.under_mouse)
			ui_state.under_mouse->on_hover_end(*this);
		ui_state.under_mouse = mouse_probe.under_mouse;
		if(ui_state.under_mouse)
			ui_state.under_mouse->on_hover(*this);
	}

	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	if(ui_state.bg_gfx_id && current_scene.based_on_map) {
		// Render default background
		glUseProgram(open_gl.ui_shader_program);
		glUniform1i(open_gl.ui_shader_texture_sampler_uniform, 0);
		glUniform1i(open_gl.ui_shader_secondary_texture_sampler_uniform, 1);
		glUniform1f(open_gl.ui_shader_screen_width_uniform, float(x_size));
		glUniform1f(open_gl.ui_shader_screen_height_uniform, float(y_size));
		glUniform1f(open_gl.ui_shader_gamma_uniform, user_settings.gamma);
		glViewport(0, 0, x_size, y_size);
		glDepthRange(-1.0f, 1.0f);
		auto const& gfx_def = ui_defs.gfx[ui_state.bg_gfx_id];
		if(gfx_def.primary_texture_handle) {
			ogl::render_textured_rect(*this, ui::get_color_modification(false, false, false), 0.f, 0.f, float(x_size), float(y_size),
				ogl::get_texture_handle(*this, gfx_def.primary_texture_handle, gfx_def.is_partially_transparent()),
				ui::rotation::upright, gfx_def.is_vertically_flipped(),
				false);
		}
	}

	current_scene.render_map(*this);

	//UI rendering
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glUseProgram(open_gl.ui_shader_program);
	glUniform1i(open_gl.ui_shader_texture_sampler_uniform, 0);
	glUniform1i(open_gl.ui_shader_secondary_texture_sampler_uniform, 1);
	glUniform1f(open_gl.ui_shader_screen_width_uniform, float(x_size) / user_settings.ui_scale);
	glUniform1f(open_gl.ui_shader_screen_height_uniform, float(y_size) / user_settings.ui_scale);
	glUniform1f(open_gl.ui_shader_gamma_uniform, user_settings.gamma);
	glViewport(0, 0, x_size, y_size);
	glDepthRange(-1.0f, 1.0f);

	ui_state.relative_mouse_location = mouse_probe.relative_location;

	current_scene.render_ui(*this);

	root_elm->impl_render(*this, 0, 0);
	ui_animation.render(*this);
	ui_state.render_tooltip(*this, user_settings.bind_tooltip_mouse, mouse_x_position, mouse_y_position, x_size, y_size, user_settings.ui_scale);

	lua_getfield(lua_ui_environment, LUA_GLOBALSINDEX, "alice");
	lua_getfield(lua_ui_environment, -1, "on_ui_thread_update");
	lua_remove(lua_ui_environment, -2);
	lua_pushinteger(lua_ui_environment, ui_state.time_since_last_render.count());
	lua_pushinteger(lua_ui_environment, int32_t(x_size/user_settings.ui_scale));
	lua_pushinteger(lua_ui_environment, int32_t(y_size/user_settings.ui_scale));
	//lua_call(lua_ui_environment, 3, 0);
	auto result = lua_pcall(lua_ui_environment, 3, 0, 0);
	if(result) {
		console_log(lua_tostring(lua_ui_environment, -1));
		lua_settop(lua_ui_environment, 0);
	}

	assert(lua_gettop(lua_ui_environment) == 0);


	if(ui_state.current_drag_and_drop_data_type != ui::drag_and_drop_data::none) {
		auto win_x_size = 18 + 10 + ui_state.drag_and_drop_image.cap_width;
		auto win_y_size = std::max(18, ui_state.drag_and_drop_image.cap_height) + 10;

		static auto popup_bg = template_project::background_by_name(ui_templates, "outset_region.asvg");
		static auto dad_icon = template_project::icon_by_name(ui_templates, "ic_fluent_document_briefcase_32_regular.svg");
		static auto dad_color = template_project::color_by_name(ui_templates, "med red");

		ogl::render_textured_rect_direct(*this, float((x_size / user_settings.ui_scale) / 2 - win_x_size/2), float((y_size / user_settings.ui_scale) - win_y_size), float(win_x_size), float(win_y_size), ui_templates.backgrounds[popup_bg].renders.get_render(*this, float(win_x_size) / float(9), float(win_y_size) / float(9), int32_t(9), user_settings.ui_scale));

		ogl::render_textured_rect_direct(*this, float((x_size / user_settings.ui_scale) / 2 - win_x_size / 2 + 5), float((y_size / user_settings.ui_scale) - win_y_size + 5), float(18), float(18),
			ui_templates.icons[dad_icon].renders.get_render(*this, 18, 18, user_settings.ui_scale, ui_templates.colors[dad_color].r, ui_templates.colors[dad_color].g, ui_templates.colors[dad_color].b));

		ui_state.drag_and_drop_image.render(*this, int32_t((x_size / user_settings.ui_scale) / 2) - win_x_size / 2 + 5 + 18, int32_t(y_size / user_settings.ui_scale) - win_y_size + 5);
	}

	if(ui_state.fps_counter) {
		if(ui_state.fps_counter->is_visible()) {
			glEndQuery(GL_TIME_ELAPSED);
		}
	}

	/*render_semaphore.release();*/
}

void state::on_create() {
	// lua ui environment

	lua_alice_api::setup_ui_environment(*this);


	// populate the table with scripted functions from lua_ui_script and the combined script (read during scenario generation)
	{
		int status;
		status = luaL_dostring(lua_ui_environment, lua_combined_script.c_str());
		if(status) {
#ifdef _WIN32
			OutputDebugStringA(lua_tostring(lua_ui_environment, -1));
#endif
			lua_settop(lua_ui_environment, 0);
			std::abort();
		}

		status = luaL_dostring(lua_ui_environment, lua_ui_script.c_str());
		if(status) {
#ifdef _WIN32
			OutputDebugStringA(lua_tostring(lua_ui_environment, -1));
#endif
			lua_settop(lua_ui_environment, 0);
			std::abort();
		}
	}

	ui_state.tooltip_font = text::name_into_font_id(*this, "ToolTip_Font");
	ui_state.default_header_font = text::name_into_font_id(*this, "vic_22");
	ui_state.default_body_font = text::name_into_font_id(*this, "vic_18");

	// Load late ui defs
	auto root = get_root(common_fs);
	auto assets = simple_fs::open_directory(root, NATIVE("assets"));

	auto uitemplates = simple_fs::open_file(assets, NATIVE("the.tui"));
	if(uitemplates) {
		auto content = view_contents(*uitemplates);
		serialization::in_buffer buffer(content.data, content.file_size);
		ui_templates = template_project::bytes_to_project(buffer);
		ui_templates.svg_directory.pop_back();
		svg_image_files.root_directory = simple_fs::utf16_to_native(ui_templates.svg_directory);
		auto svgdir = simple_fs::open_directory(assets, simple_fs::utf16_to_native(ui_templates.svg_directory));
		for(auto& i : ui_templates.icons) {
			auto f = simple_fs::open_file(svgdir, simple_fs::utf8_to_native(i.file_name));
			if(f) {
				auto contents = simple_fs::view_contents(*f);
				i.renders = asvg::simple_svg(contents.data, size_t(contents.file_size));
			}
		}
		for(auto& b : ui_templates.backgrounds) {
			auto f = simple_fs::open_file(svgdir, simple_fs::utf8_to_native(b.file_name));
			if(f) {
				auto contents = simple_fs::view_contents(*f);
				b.renders = asvg::svg(contents.data, size_t(contents.file_size), b.base_x, b.base_y);
			}
		}
	}

	for(auto gui_file : list_files(assets, NATIVE(".aui"))) {
		auto file_name = simple_fs::get_file_name(gui_file);
		auto opened_file = open_file(gui_file);
		if(opened_file) {
			file_name.pop_back(); file_name.pop_back(); file_name.pop_back(); file_name.pop_back();
			auto afile_name = simple_fs::native_to_utf8(file_name);
			auto content = view_contents(*opened_file);
			bytes_to_windows(content.data, content.file_size, afile_name, ui_state.new_ui_windows);
			ui_state.held_open_ui_files.emplace_back(std::move(*opened_file));
		}
	}

	ui::adjust_in_game_windows(*this);
	map_mode::set_map_mode(*this, map_mode::mode::political);
	// Create the ingame windows early, to prevent a message in the message loop to refer to a UI item before it has been created (nullptr deref).
	// Could happen if the player clicked stuff while the game was transitioning from nation_picker to ingame_basic for the first time
	ui::create_in_game_windows(*this); 
}
//
// string pool functions
//


void remove_carriage_returns(std::string& str) {
	str.erase(std::remove(str.begin(), str.end(), '\r'), str.end());
}

std::string_view state::to_string_view(dcon::text_key tag) const {
	if(!tag)
		return std::string_view();
	assert(size_t(tag.index()) < key_data.size());
	auto start_position = key_data.data() + tag.index();
	auto data_size = key_data.size();
	auto end_position = start_position;
	for(; end_position < key_data.data() + data_size; ++end_position) {
		if(*end_position == 0)
			break;
	}
	return std::string_view(key_data.data() + tag.index(), size_t(end_position - start_position));
}

std::string_view state::locale_string_view(uint32_t tag) const {
	assert(size_t(tag) < locale_text_data.size());
	auto start_position = locale_text_data.data() + tag;
	auto data_size = locale_text_data.size();
	auto end_position = start_position;
	for(; end_position < locale_text_data.data() + data_size; ++end_position) {
		if(*end_position == 0)
			break;
	}
	return std::string_view(locale_text_data.data() + tag, size_t(end_position - start_position));
}

void state::reset_locale_pool() {
	locale_text_data.clear();
	locale_key_to_text_sequence.clear();
	locale_text_data.push_back(0);
}

void state::load_locale_strings(std::string_view locale_name) {
	auto root_dir = get_root(common_fs);
	auto assets_dir = open_directory(root_dir, NATIVE("assets/localisation"));

	auto load_base_files = [&](int32_t column) {
		auto text_dir = open_directory(root_dir, NATIVE("localisation"));
		// sort list of files so that it will read them in alphabetical order from A-Z, to conform with modding expactations.
		auto loc_files = list_files(text_dir, NATIVE(".csv"));
		std::sort(loc_files.begin(), loc_files.end(), [](const simple_fs::unopened_file& a, const simple_fs::unopened_file& b) {
			return simple_fs::get_file_name(a) > simple_fs::get_file_name(b);
		});
		for(auto& file : loc_files) {
			if(auto ofile = open_file(file); ofile) {
				auto content = view_contents(*ofile);
				text::consume_csv_file(*this, content.data, content.file_size, column, false);
			}
		}
		for(auto& file : list_files(assets_dir, NATIVE(".csv"))) {
			if(auto ofile = open_file(file); ofile) {
				auto content = view_contents(*ofile);
				text::consume_csv_file(*this, content.data, content.file_size, column, false);
			}
		}
		};

	if(locale_name.starts_with("en")) {
		load_base_files(1);
	} else if(locale_name.starts_with("fr")) {
		load_base_files(2);
	} else if(locale_name.starts_with("de")) {
		load_base_files(3);
	} else if(locale_name.starts_with("pl")) {
		load_base_files(4);
	} else if(locale_name.starts_with("es")) {
		load_base_files(5);
	} else if(locale_name.starts_with("it")) {
		load_base_files(6);
	} else if(locale_name.starts_with("sv")) {
		load_base_files(7);
	} else if(locale_name.starts_with("cs")) {
		load_base_files(8);
	} else if(locale_name.starts_with("hu")) {
		load_base_files(9);
	} else if(locale_name.starts_with("nl")) {
		load_base_files(10);
	} else if(locale_name.starts_with("pt")) {
		load_base_files(11);
	} else if(locale_name.starts_with("ru")) {
		load_base_files(12);
	} else if(locale_name.starts_with("fi")) {
		load_base_files(13);
	}

	auto locale_dir = open_directory(assets_dir, simple_fs::utf8_to_native(locale_name));
	for(auto& file : list_files(locale_dir, NATIVE(".csv"))) {
		if(auto ofile = open_file(file); ofile) {
			auto content = view_contents(*ofile);
			text::consume_csv_file(*this, content.data, content.file_size, 1, true);
		}
	}
}

bool state::key_is_localized(dcon::text_key tag) const {
	if(!tag)
		return false;
	assert(size_t(tag.index()) < key_data.size());
	return locale_key_to_text_sequence.find(tag) != locale_key_to_text_sequence.end();
}
bool state::key_is_localized(std::string_view key) const {
	return locale_key_to_text_sequence.find(key) != locale_key_to_text_sequence.end();
}
dcon::text_key state::lookup_key(std::string_view text) const {
	if(auto it = untrans_key_to_text_sequence.find(text); it != untrans_key_to_text_sequence.end()) {
		return *it;
	}
	return dcon::text_key{};
}

dcon::text_key state::add_key_win1252(std::string const& text) {
	return add_key_win1252(std::string_view(text));
}
dcon::text_key state::add_key_win1252(std::string_view text) {
	std::string temp;
	for(auto c : text) {
		auto unicode = text::win1250toUTF16(c);
		if(unicode == 0x00A7)
			unicode = uint16_t('?'); // convert section symbol to ?
		if(unicode <= 0x007F) {
			temp.push_back(char(unicode));
		} else if(unicode <= 0x7FF) {
			temp.push_back(char(0xC0 | uint8_t(0x1F & (unicode >> 6))));
			temp.push_back(char(0x80 | uint8_t(0x3F & unicode)));
		} else { // if unicode <= 0xFFFF
			temp.push_back(char(0xE0 | uint8_t(0x0F & (unicode >> 12))));
			temp.push_back(char(0x80 | uint8_t(0x3F & (unicode >> 6))));
			temp.push_back(char(0x80 | uint8_t(0x3F & unicode)));
		}
	}
	assert(temp[temp.size()] == '\0');
	return add_key_utf8(temp);
}
dcon::text_key state::add_key_utf8(std::string const& new_text) {
	return add_key_utf8(std::string_view(new_text.data()));
}
dcon::text_key state::add_key_utf8(std::string_view new_text) {
	auto ekey = lookup_key(new_text);
	if(ekey)
		return ekey;

	auto start = key_data.size();
	auto length = new_text.length();
	if(length == 0)
		return dcon::text_key();
	key_data.resize(start + length + 1, char(0));
	std::copy_n(new_text.data(), length, key_data.data() + start);
	key_data.back() = 0;

	auto ret = dcon::text_key(dcon::text_key::value_base_t(start));
	untrans_key_to_text_sequence.insert(ret);
	return ret;
}
uint32_t state::add_locale_data_win1252(std::string const& text) {
	return add_locale_data_win1252(std::string_view(text));
}
uint32_t state::add_locale_data_win1252(std::string_view text) {
	auto start = locale_text_data.size();
	for(auto c : text) {
		auto unicode = text::win1250toUTF16(c);
		if(unicode == 0x00A7)
			unicode = uint16_t('?'); // convert section symbol to ?
		if(unicode <= 0x007F) {
			locale_text_data.push_back(char(unicode));
		} else if(unicode <= 0x7FF) {
			locale_text_data.push_back(char(0xC0 | uint8_t(0x1F & (unicode >> 6))));
			locale_text_data.push_back(char(0x80 | uint8_t(0x3F & unicode)));
		} else { // if unicode <= 0xFFFF
			locale_text_data.push_back(char(0xE0 | uint8_t(0x0F & (unicode >> 12))));
			locale_text_data.push_back(char(0x80 | uint8_t(0x3F & (unicode >> 6))));
			locale_text_data.push_back(char(0x80 | uint8_t(0x3F & unicode)));
		}
	}
	locale_text_data.push_back(0);
	return uint32_t(start);
}
uint32_t state::add_locale_data_utf8(std::string const& new_text) {
	return add_locale_data_utf8(std::string_view(new_text));
}
uint32_t state::add_locale_data_utf8(std::string_view new_text) {
	auto start = locale_text_data.size();
	auto length = new_text.length();
	if(length == 0)
		return 0;
	locale_text_data.resize(start + length + 1, char(0));
	std::copy_n(new_text.data(), length, locale_text_data.data() + start);
	locale_text_data.back() = 0;
	return uint32_t(start);
}

dcon::unit_name_id state::add_unit_name(std::string_view text) {
	if(text.empty())
		return dcon::unit_name_id();

	std::string temp;
	for(auto c : text) {
		auto unicode = text::win1250toUTF16(c);
		if(unicode == 0x00A7)
			unicode = uint16_t('?'); // convert section symbol to ?
		if(unicode <= 0x007F) {
			temp.push_back(char(unicode));
		} else if(unicode <= 0x7FF) {
			temp.push_back(char(0xC0 | uint8_t(0x1F & (unicode >> 6))));
			temp.push_back(char(0x80 | uint8_t(0x3F & unicode)));
		} else { // if unicode <= 0xFFFF
			temp.push_back(char(0xE0 | uint8_t(0x0F & (unicode >> 12))));
			temp.push_back(char(0x80 | uint8_t(0x3F & (unicode >> 6))));
			temp.push_back(char(0x80 | uint8_t(0x3F & unicode)));
		}
	}
	assert(temp.size() > 0);
	assert(temp[temp.size()] == '\0');
	auto start = unit_names.size();
	unit_names.resize(start + temp.length() + 1, char(0));
	std::copy_n(temp.data(), temp.length(), unit_names.data() + start);
	unit_names.back() = 0;
	unit_names_indices.push_back(int32_t(start));
	return dcon::unit_name_id(dcon::unit_name_id::value_base_t(unit_names_indices.size() - 1));
}
std::string_view state::to_string_view(dcon::unit_name_id tag) const {
	if(!tag)
		return std::string_view();
	assert(size_t(tag.index()) < unit_names_indices.size());
	auto start_position = unit_names.data() + unit_names_indices[tag.index()];
	auto data_size = unit_names.size();
	auto end_position = start_position;
	for(; end_position < unit_names.data() + data_size; ++end_position) {
		if(*end_position == 0)
			break;
	}
	return std::string_view(unit_names.data() + unit_names_indices[tag.index()], size_t(end_position - start_position));
}

dcon::trigger_key state::commit_trigger_data(std::vector<uint16_t> data) {
	if(trigger_data_indices.empty()) { // Create placeholder for invalid triggers
		trigger_data_indices.push_back(0);
		trigger_data.push_back(uint16_t(trigger::always | trigger::no_payload | trigger::association_ne));
	}

	if(data.empty()) {
		return dcon::trigger_key();
	}

	auto search_result = std::search(trigger_data.data() + 1, trigger_data.data() + trigger_data.size(),
			std::default_searcher(data.data(), data.data() + data.size()));
	if(search_result != trigger_data.data() + trigger_data.size()) {
		auto const start = search_result - trigger_data.data();
		auto it = std::find(trigger_data_indices.begin(), trigger_data_indices.end(), int32_t(start));
		if(it != trigger_data_indices.end()) {
			auto d = std::distance(trigger_data_indices.begin(), it);
			return dcon::trigger_key(dcon::trigger_key::value_base_t(d - 1));
		} else {
			trigger_data_indices.push_back(int32_t(start));
			assert(trigger_data_indices.size() <= std::numeric_limits<uint16_t>::max());
			return dcon::trigger_key(dcon::trigger_key::value_base_t(trigger_data_indices.size() - 1 - 1));
		}
	} else {
		auto start = trigger_data.size();
		auto size = data.size();
		trigger_data.resize(start + size, uint16_t(0));
		std::copy_n(data.data(), size, trigger_data.data() + start);
		trigger_data_indices.push_back(int32_t(start));
		assert(trigger_data_indices.size() <= std::numeric_limits<uint16_t>::max());
		return dcon::trigger_key(dcon::trigger_key::value_base_t(trigger_data_indices.size() - 1 - 1));
	}
}

dcon::effect_key state::commit_effect_data(std::vector<uint16_t> data) {
	if(effect_data_indices.empty()) { // Create placeholder for invalid effects
		effect_data_indices.push_back(0);
		effect_data.push_back(uint16_t(effect::no_payload));
	}

	if(data.empty()) {
		return dcon::effect_key();
	}

	auto search_result = std::search(effect_data.data() + 1, effect_data.data() + effect_data.size(),
			std::default_searcher(data.data(), data.data() + data.size()));
	if(search_result != effect_data.data() + effect_data.size()) {
		auto const start = search_result - effect_data.data();
		auto it = std::find(effect_data_indices.begin(), effect_data_indices.end(), int32_t(start));
		if(it != effect_data_indices.end()) {
			auto d = std::distance(effect_data_indices.begin(), it);
			return dcon::effect_key(dcon::effect_key::value_base_t(d - 1));
		} else {
			effect_data_indices.push_back(int32_t(start));
			assert(effect_data_indices.size() <= std::numeric_limits<uint16_t>::max());
			return dcon::effect_key(dcon::effect_key::value_base_t(effect_data_indices.size() - 1 - 1));
		}
	} else {
		auto start = effect_data.size();
		auto size = data.size();
		effect_data.resize(start + size, uint16_t(0));
		std::copy_n(data.data(), size, effect_data.data() + start);
		effect_data_indices.push_back(int32_t(start));
		assert(effect_data_indices.size() <= std::numeric_limits<uint16_t>::max());
		return dcon::effect_key(dcon::effect_key::value_base_t(effect_data_indices.size() - 1 - 1));
	}
}

void state::save_user_settings() const {
	auto settings_location = simple_fs::get_or_create_settings_directory();

	char buffer[sizeof(user_settings_s)];
	char* ptr = &buffer[0];

#define US_SAVE(x) \
		std::memcpy(ptr, &user_settings.x, sizeof(user_settings.x)); \
		ptr += sizeof(user_settings.x);
	US_SAVE(ui_scale);
	US_SAVE(master_volume);
	US_SAVE(music_volume);
	US_SAVE(effects_volume);
	US_SAVE(interface_volume);
	US_SAVE(prefer_fullscreen);
	US_SAVE(map_is_globe);
	US_SAVE(autosaves);
	US_SAVE(bind_tooltip_mouse);
	US_SAVE(use_classic_fonts);
	US_SAVE(outliner_views);
	constexpr size_t lower_half_count = 98;
	std::memcpy(ptr, user_settings.self_message_settings, lower_half_count);
	ptr += 98;
	std::memcpy(ptr, user_settings.interesting_message_settings, lower_half_count);
	ptr += 98;
	std::memcpy(ptr, user_settings.other_message_settings, lower_half_count);
	ptr += 98;
	US_SAVE(show_all_saves);
	constexpr size_t upper_half_count = 128 - 98;
	std::memcpy(ptr, &user_settings.self_message_settings[98], upper_half_count);
	ptr += upper_half_count;
	std::memcpy(ptr, &user_settings.interesting_message_settings[98], upper_half_count);
	ptr += upper_half_count;
	std::memcpy(ptr, &user_settings.other_message_settings[98], upper_half_count);
	ptr += upper_half_count;
	US_SAVE(map_label);
	US_SAVE(antialias_level);
	US_SAVE(gaussianblur_level);
	US_SAVE(gamma);
	US_SAVE(railroads_enabled);
	US_SAVE(rivers_enabled);
	US_SAVE(zoom_mode);
	US_SAVE(vassal_color);
	US_SAVE(left_mouse_click_hold_and_release);
	US_SAVE(render_models);
	US_SAVE(mouse_edge_scrolling);
	US_SAVE(black_map_font);
	US_SAVE(spoilers);
	US_SAVE(zoom_speed);
	US_SAVE(mute_on_focus_lost);
	US_SAVE(diplomatic_message_popup);
	US_SAVE(wasd_for_map_movement);
	US_SAVE(notify_rebels_defeat);
	US_SAVE(color_blind_mode);
	US_SAVE(UNUSED_UINT32_T);
	US_SAVE(locale);
	US_SAVE(graphics_mode);
	US_SAVE(unit_disband_confirmation);
	US_SAVE(trade_particles_count);
	US_SAVE(current_borders_style);
#undef US_SAVE

	simple_fs::write_file(settings_location, NATIVE("user_settings.dat"), &buffer[0], uint32_t(ptr - buffer));
}
void state::load_user_settings() {
	auto settings_location = simple_fs::get_or_create_settings_directory();
	auto settings_file = open_file(settings_location, NATIVE("user_settings.dat"));
	if(settings_file) {
		auto content = view_contents(*settings_file);
		auto ptr = content.data;

#define US_LOAD(x) \
		if(ptr > content.data + content.file_size - sizeof(user_settings.x)) break; \
		std::memcpy(&user_settings.x, ptr, sizeof(user_settings.x)); \
		ptr += sizeof(user_settings.x);

		do {
			US_LOAD(ui_scale);
			US_LOAD(master_volume);
			US_LOAD(music_volume);
			US_LOAD(effects_volume);
			US_LOAD(interface_volume);
			US_LOAD(prefer_fullscreen);
			US_LOAD(map_is_globe);
			US_LOAD(autosaves);
			US_LOAD(bind_tooltip_mouse);
			US_LOAD(use_classic_fonts);
			US_LOAD(outliner_views);
			constexpr size_t lower_half_count = 98;

			std::memcpy(&user_settings.self_message_settings, ptr, std::min(lower_half_count, size_t(std::max(ptrdiff_t(0), (content.data + content.file_size) - ptr))));
			ptr += 98;

			std::memcpy(&user_settings.interesting_message_settings, ptr, std::min(lower_half_count, size_t(std::max(ptrdiff_t(0), (content.data + content.file_size) - ptr))));
			ptr += 98;

			std::memcpy(&user_settings.other_message_settings, ptr, std::min(lower_half_count, size_t(std::max(ptrdiff_t(0), (content.data + content.file_size) - ptr))));
			ptr += 98;

			US_LOAD(show_all_saves);
			constexpr size_t upper_half_count = 128 - 98;
			std::memcpy(&user_settings.self_message_settings[98], ptr, std::min(upper_half_count, size_t(std::max(ptrdiff_t(0), (content.data + content.file_size) - ptr))));
			ptr += upper_half_count;
			std::memcpy(&user_settings.interesting_message_settings[98], ptr, std::min(upper_half_count, size_t(std::max(ptrdiff_t(0), (content.data + content.file_size) - ptr))));
			ptr += upper_half_count;
			std::memcpy(&user_settings.other_message_settings[98], ptr, std::min(upper_half_count, size_t(std::max(ptrdiff_t(0), (content.data + content.file_size) - ptr))));
			ptr += upper_half_count;
			US_LOAD(map_label);
			US_LOAD(antialias_level);
			US_LOAD(gaussianblur_level);
			US_LOAD(gamma);
			US_LOAD(railroads_enabled);
			US_LOAD(rivers_enabled);
			US_LOAD(zoom_mode);
			US_LOAD(vassal_color);
			US_LOAD(left_mouse_click_hold_and_release);
			US_LOAD(render_models);
			US_LOAD(mouse_edge_scrolling);
			US_LOAD(black_map_font);
			US_LOAD(spoilers);
			US_LOAD(zoom_speed);
			US_LOAD(mute_on_focus_lost);
			US_LOAD(diplomatic_message_popup);
			US_LOAD(wasd_for_map_movement);
			US_LOAD(notify_rebels_defeat);
			US_LOAD(color_blind_mode);
			US_LOAD(UNUSED_UINT32_T);
			US_LOAD(locale);
			US_LOAD(graphics_mode);
			US_LOAD(unit_disband_confirmation);
			US_LOAD(trade_particles_count);
			US_LOAD(current_borders_style);
#undef US_LOAD
		} while(false);

		//NaN will not get clamped, so use special std::isfinite test to set to reasonable values
		if(!std::isfinite(user_settings.interface_volume)) user_settings.interface_volume = 0.0f;
		user_settings.interface_volume = std::clamp(user_settings.interface_volume, 0.0f, 1.0f);

		if(!std::isfinite(user_settings.music_volume)) user_settings.music_volume = 0.0f;
		user_settings.music_volume = std::clamp(user_settings.music_volume, 0.0f, 1.0f);

		if(!std::isfinite(user_settings.effects_volume)) user_settings.effects_volume = 0.0f;
		user_settings.effects_volume = std::clamp(user_settings.effects_volume, 0.0f, 1.0f);

		if(!std::isfinite(user_settings.master_volume)) user_settings.master_volume = 0.0f;
		user_settings.master_volume = std::clamp(user_settings.master_volume, 0.0f, 1.0f);

		if(user_settings.antialias_level > 16) user_settings.antialias_level = 0;

		if(!std::isfinite(user_settings.gaussianblur_level)) user_settings.gaussianblur_level = 1.0f;
		user_settings.gaussianblur_level = std::clamp(user_settings.gaussianblur_level, 1.0f, 1.5f);

		if(!std::isfinite(user_settings.gamma)) user_settings.gamma = 0.5f;
		user_settings.gamma = std::clamp(user_settings.gamma, 0.5f, 2.5f);

		if(!std::isfinite(user_settings.zoom_speed)) user_settings.zoom_speed = 15.0f;
		user_settings.zoom_speed = std::clamp(user_settings.zoom_speed, 15.f, 25.f);

		//user_settings.use_classic_fonts = false;
	}

	// find most recent autosave

	auto saves = simple_fs::get_or_create_save_game_directory(mod_save_dir);
	uint64_t max_timestamp = 0;
	for(int32_t i = 0; i < sys::max_autosaves; ++i) {
		auto asfile = simple_fs::open_file(saves, native_string(NATIVE("autosave_")) + simple_fs::utf8_to_native(std::to_string(i)) + native_string(NATIVE(".bin")));
		if(asfile) {
			auto content = simple_fs::view_contents(*asfile);
			save_header header;
			if(content.file_size > sizeof_save_header(header)) {
				read_save_header((uint8_t const*)(content.data), header);
				if(header.timestamp > max_timestamp) {
					max_timestamp = header.timestamp;
					autosave_counter = (i + 1) % sys::max_autosaves;
				}
			}
		}
	}

	user_settings.locale[15] = 0;
	std::string lname(user_settings.locale);
	bool locale_loaded = false;

	auto rt = get_root(common_fs);
	auto assets = simple_fs::open_directory(rt, NATIVE("assets"));
	auto loc = simple_fs::open_directory(assets, NATIVE("localisation"));
	for(auto& ld : simple_fs::list_subdirectories(loc)) {
		auto def_file = simple_fs::open_file(ld, NATIVE("locale.txt"));
		if(def_file) {
			auto contents = simple_fs::view_contents(*def_file);
			auto ld_name = simple_fs::get_full_name(ld);
			auto dir_lname = ld_name.substr(ld_name.find_last_of(NATIVE_DIR_SEPARATOR) + 1);
			parsers::add_locale(*this, simple_fs::native_to_utf8(dir_lname), contents.data, contents.data + contents.file_size);
		}
	}

	for(auto l : world.in_locale) {
		auto ln = l.get_locale_name();
		auto ln_sv = std::string_view{ (char const*)ln.begin(), ln.size() };
		if(ln_sv == lname) {
			font_collection.change_locale(*this, l);
			locale_loaded = true;
			break;
		}
	}

	if(!locale_loaded) {
		for(auto l : world.in_locale) {
			auto ln = l.get_locale_name();
			auto ln_sv = std::string_view{ (char const*)ln.begin(), ln.size() };
			if(ln_sv == "en-US") {
				font_collection.change_locale(*this, l);
				locale_loaded = true;
				break;
			}
		}
	}

	if(!locale_loaded) {
		font_collection.change_locale(*this, dcon::locale_id{ 0 });
	}
}

void state::load_gamerule_settings() {
	auto sdir = simple_fs::get_or_create_gamerules_directory();
	auto f = simple_fs::open_file(sdir, loaded_scenario_file);
	if(f) {
		auto contents = simple_fs::view_contents(*f);
		auto data_ptr = reinterpret_cast<const uint8_t*>(contents.data);
		uint32_t num_gamerule_settings = contents.file_size / sizeof(uint8_t);
		//Corruption protection
		if(num_gamerule_settings >= 8192 * 4)
			num_gamerule_settings = 8192 * 4;

		for(uint32_t i = 0; i < num_gamerule_settings; i++) {
			uint8_t setting = data_ptr[i];
			dcon::gamerule_id gamerule{ dcon::gamerule_id::value_base_t{ uint8_t(i) } };
			if(world.gamerule_is_valid(gamerule) && world.gamerule_get_settings_count(gamerule) > setting) {
				gamerule::set_gamerule_no_lua_exec(*this, gamerule, setting);
			}
		}
	}
}


void state::save_gamerule_settings() const {
	auto sdir = simple_fs::get_or_create_gamerules_directory();
	std::vector<uint8_t> current_gamerule_settings;
	current_gamerule_settings.reserve(world.gamerule_size());
	for(auto gr : world.in_gamerule) {
		current_gamerule_settings.push_back(gr.get_current_setting());
	}
	simple_fs::write_file(sdir, loaded_scenario_file, reinterpret_cast<const char*>(current_gamerule_settings.data()), uint32_t(current_gamerule_settings.size()));

}


void state::update_ui_scale(float new_scale) {
	user_settings.ui_scale = new_scale;
	ui_state.for_each_root([&](ui::element_base& elm) {
		elm.base_data.size.x = int16_t(x_size / user_settings.ui_scale);
		elm.base_data.size.y = int16_t(y_size / user_settings.ui_scale);
	});

	if(ui_state.outliner_window)
		ui_state.outliner_window->impl_on_update(*this);
	//if(current_scene.game_in_progress)
	//	alice_ui::display_at_front<alice_ui::make_production_main>(*this, alice_ui::display_closure_command::return_pointer)->base_data.size.y = int16_t(y_size / user_settings.ui_scale);

	for(auto& s : ui_templates.backgrounds) {
		s.renders.release_renders();
	}
	for(auto& s : ui_templates.icons) {
		s.renders.release_renders();
	}
	//font_collection.reset_fonts();

	ui_state.for_each_root([&](ui::element_base& elm) {
		elm.impl_on_reset_text(*this);
	});

	province_ownership_changed.store(true, std::memory_order::release); //update map
	game_state_updated.store(true, std::memory_order::release); //update ui

	// TODO move windows
}

void list_pop_types(sys::state& state, parsers::scenario_building_context& context) {
	auto root = get_root(state.common_fs);
	auto poptypes = open_directory(root, NATIVE("poptypes"));

	for(auto& file : simple_fs::list_files(poptypes, NATIVE(".txt"))) {
		auto full_name = get_full_name(file);
		auto last = full_name.c_str() + full_name.length();
		auto first = full_name.c_str();
		for(; last > first; --last) {
			if(*last == NATIVE('.'))
				break;
		}
		auto start_of_name = last;
		for(; start_of_name >= first; --start_of_name) {
			if(*start_of_name == NATIVE('\\') || *start_of_name == NATIVE('/')) {
				++start_of_name;
				break;
			}
		}
		auto utf8typename = simple_fs::native_to_utf8(native_string_view(start_of_name, last - start_of_name));

		auto name_id = text::find_or_add_key(context.state, utf8typename, true);
		auto type_id = state.world.create_pop_type();
		state.world.pop_type_set_name(type_id, name_id);
		context.map_of_poptypes.insert_or_assign(std::string(utf8typename), type_id);
	}
}

void state::open_diplomacy(dcon::nation_id target) {
	sys::open_diplomacy_window(*this, target);
}

struct pixel_heap_member {
	int x;
	int y;
	float dist;
	float heur;

	int8_t dx;
	int8_t dy;
	uint8_t speed;

	auto operator<=>(const pixel_heap_member & other) const {
		return (dist + heur) <=> (other.dist + other.heur);
	}
};


void state::load_scenario_data(parsers::error_handler& err, sys::year_month_day bookmark_date) {
	auto root = get_root(common_fs);
	auto common = open_directory(root, NATIVE("common"));

	parsers::scenario_building_context context(*this);

	lua_alice_api::set_state(this);
	lua_alice_api::setup_gameloop_environment(*this);

	// read lua scripts
	lua_combined_script.clear();
	auto assets = simple_fs::open_directory(root, NATIVE("assets"));
	auto assets_lua = simple_fs::open_directory(assets, NATIVE("lua"));
	{
		// read dcon wrappers
		auto engine_lua = open_directory(assets_lua, NATIVE("engine"));
		for(auto province_file : list_files(engine_lua, NATIVE(".lua"))) {
			auto opened_file = open_file(province_file);
			if(opened_file) {
				auto content = view_contents(*opened_file);
				lua_combined_script += content.data;
				simple_fs::standardize_newlines(lua_combined_script);
				lua_combined_script += "\n";
			}
		}

		auto hand_written_wrappers = open_file(assets_lua, NATIVE("custom_ffi.lua"));
		if(hand_written_wrappers) {
			auto content = view_contents(*hand_written_wrappers);
			lua_combined_script += content.data;
			simple_fs::standardize_newlines(lua_combined_script);
			lua_combined_script += "\n";
		}

		// read loader for game thread
		lua_game_loop_script.clear();
		auto game_loop = open_file(assets_lua, NATIVE("loader_game_loop.lua"));
		if(game_loop) {
			auto content = view_contents(*game_loop);
			lua_game_loop_script += content.data;
			simple_fs::standardize_newlines(lua_game_loop_script);
			lua_game_loop_script += "\n";
		}

		// read loader for ui thread
		lua_ui_script.clear();
		auto ui_script = open_file(assets_lua, NATIVE("loader_ui.lua"));
		if(ui_script) {
			auto content = view_contents(*ui_script);
			lua_ui_script += content.data;
			simple_fs::standardize_newlines(lua_ui_script);
			lua_ui_script += "\n";
		}

		// game scripts
		auto game_scripts_dir = open_directory(assets_lua, NATIVE("game_scripts"));
		for(auto lua_file : list_files(game_scripts_dir, NATIVE(".lua"))) {
			auto opened_file = open_file(lua_file);
			if(opened_file) {
				auto content = view_contents(*opened_file);
				lua_combined_script += content.data;
				simple_fs::standardize_newlines(lua_combined_script);
				lua_combined_script += "\n";
			}
		}

		// custom scripts
		auto custom_scripts_dir = open_directory(assets_lua, NATIVE("custom_scripts"));
		for(auto lua_file : list_files(custom_scripts_dir, NATIVE(".lua"))) {
			auto opened_file = open_file(lua_file);
			if(opened_file) {
				auto content = view_contents(*opened_file);
				lua_combined_script += content.data;
				simple_fs::standardize_newlines(lua_combined_script);
				lua_combined_script += "\n";
			}
		}
	}

	{
		int status;
		status = luaL_dostring(lua_game_loop_environment, lua_combined_script.c_str());
		if(status) {
			auto error_string = lua_tostring(lua_game_loop_environment, -1);
			window::emit_error_message(error_string, true);
#ifdef _WIN32
			OutputDebugStringA(error_string);
#endif
			lua_settop(lua_game_loop_environment, 0);
			std::abort();
		}
		status = luaL_dostring(lua_game_loop_environment, lua_game_loop_script.c_str());
		if(status) {
			auto error_string = lua_tostring(lua_game_loop_environment, -1);
			window::emit_error_message(error_string, true);
#ifdef _WIN32
			OutputDebugStringA(error_string);
#endif
			lua_settop(lua_game_loop_environment, 0);
			std::abort();
		}
	}

	if(lua_alice_api::has_named_function(*this, "update_administrative_efficiency")) {
		err.accumulated_warnings += "update_administrative_efficiency function was overidden from LUA\n";
	}

	// Start with loading Lua scenario data.

	lua_getfield(lua_game_loop_environment, LUA_GLOBALSINDEX, "LOAD_SCENARIO_DATA");
	auto result = lua_pcall(lua_game_loop_environment, 0, 0, 0);
	if(result) {
		auto error_string = lua_tostring(lua_game_loop_environment, -1);
		window::emit_error_message(error_string, true);
		console_log(lua_tostring(lua_game_loop_environment, -1));
		lua_settop(lua_game_loop_environment, 0);
	}
	assert(lua_gettop(lua_game_loop_environment) == 0);

	//text::name_into_font_id(*this, "garamond_14");
	ui::load_text_gui_definitions(*this, context.gfx_context, err);

	auto map = open_directory(root, NATIVE("map"));
	// parse default.map
	{
		auto def_map_file = open_file(map, NATIVE("default.map"));
		if(def_map_file) {
			auto content = view_contents(*def_map_file);
			err.file_name = "default.map";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_default_map_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File map/default.map could not be opened\n";
		}
	}
	// parse definition.csv
	{
		auto def_csv_file = open_file(map, NATIVE("definition.csv"));
		if(def_csv_file) {
			auto content = view_contents(*def_csv_file);
			err.file_name = "definition.csv";
			parsers::read_map_colors(content.data, content.data + content.file_size, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File map/definition.csv could not be opened\n";
		}
	}

	{
		err.file_name = "adjacencies.csv";
		auto adj_csv_file = open_file(map, NATIVE("adjacencies.csv"));
		if(adj_csv_file) {
			auto adj_content = view_contents(*adj_csv_file);
			parsers::read_map_adjacency(adj_content.data, adj_content.data + adj_content.file_size, err, context);
		}
	}

	/*
	240,208,1 Tsushima --> 240,208,0 Nagasaki
	128,65,97 Fehmarn--> 128,65,96 Kiel
	*/

	if(auto it = context.map_color_to_province_id.find(sys::pack_color(240, 208, 0));
			it != context.map_color_to_province_id.end() &&
			context.map_color_to_province_id.find(sys::pack_color(240, 208, 1)) == context.map_color_to_province_id.end()) {
		context.map_color_to_province_id.insert_or_assign(sys::pack_color(240, 208, 1), it->second);
	}
	if(auto it = context.map_color_to_province_id.find(sys::pack_color(128, 65, 96));
			it != context.map_color_to_province_id.end() &&
			context.map_color_to_province_id.find(sys::pack_color(128, 65, 97)) == context.map_color_to_province_id.end()) {
		context.map_color_to_province_id.insert_or_assign(sys::pack_color(128, 65, 97), it->second);
	}

	/*
	// DO NOT RESTORE
	// 1, 222, 200 --> 51, 221, 251 -- randomly misplaced sea
	// Apparently this color is not just found in the corner of the map, but scattered around it as well
	// thus substituting a valid province color for it causes the sea tile to connect to all sorts of place
	// (a very undesirable behavior
	if(auto it = context.map_color_to_province_id.find(sys::pack_color(51, 221, 251));
			it != context.map_color_to_province_id.end() &&
			context.map_color_to_province_id.find(sys::pack_color(1, 222, 200)) == context.map_color_to_province_id.end()) {
		context.map_color_to_province_id.insert_or_assign(sys::pack_color(1, 222, 200), it->second);
	}
	*/

	// 94, 53, 41 --> 89, 202, 202 -- random dots in the sea tiles
	// 247, 248, 245 -- > 89, 202, 202


	if(auto it = context.map_color_to_province_id.find(sys::pack_color(89, 202, 202));
			it != context.map_color_to_province_id.end() &&
			context.map_color_to_province_id.find(sys::pack_color(94, 53, 41)) == context.map_color_to_province_id.end()) {
		context.map_color_to_province_id.insert_or_assign(sys::pack_color(94, 53, 41), it->second);
	}
	if(auto it = context.map_color_to_province_id.find(sys::pack_color(89, 202, 202));
			it != context.map_color_to_province_id.end() &&
			context.map_color_to_province_id.find(sys::pack_color(247, 248, 245)) == context.map_color_to_province_id.end()) {
		context.map_color_to_province_id.insert_or_assign(sys::pack_color(247, 248, 245), it->second);
	}

	std::thread map_loader([&]() {
		map_state.load_map_data(context);
	});

	parsers::make_leader_images(context);

	// Read national tags from countries.txt
	{
		auto countries = open_file(common, NATIVE("countries.txt"));
		if(countries) {
			auto content = view_contents(*countries);
			err.file_name = "countries.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_national_identity_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/countries.txt could not be opened\n";
		}
	}
	// read religions from religion.txt
	{
		auto religion = open_file(common, NATIVE("religion.txt"));
		if(religion) {
			auto content = view_contents(*religion);
			err.file_name = "religion.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_religion_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/religion.txt could not be opened\n";
		}
	}
	// read cultures from cultures.txt
	{
		auto cultures = open_file(common, NATIVE("cultures.txt"));
		if(cultures) {
			auto content = view_contents(*cultures);
			err.file_name = "cultures.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_culture_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/cultures.txt could not be opened\n";
		}
	}
	// read commodities from goods.txt

	if(world.commodity_size() == 0) {
		// if lua haven't created any commodity

		// FIRST: make sure that we have a money good
		if(world.commodity_size() == 0) {
			// create money
			auto money_id = world.create_commodity();
			assert(money_id.index() == 0);
		}
		auto goods = open_file(common, NATIVE("goods.txt"));
		err.file_name = "goods.txt";
		if(!goods) {
			goods = open_file(common, NATIVE("tradegoods"));
			err.file_name = "tradegoods.txt";
		}
		if(goods) {
			auto content = view_contents(*goods);
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_goods_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/goods.txt nor common/tradegoods.txt could be opened\n";
		}
	} else {
		// register lua commodity names
		world.for_each_commodity( [&](auto cid){
			auto name_id = world.commodity_get_name(cid);
			auto name = to_string_view(name_id);
			auto name_str = std::string(name);
			context.map_of_commodity_names.insert_or_assign(name_str, cid);
		});
	}

	{
		// trade goods are set up, we are ready to emit related meta file
		lua_alice_api::setup_trade_goods_enumeration(*this);
	}

	// read buildings.text
	// world.factory_type_resize_construction_costs(world.commodity_size());
	if(world.factory_type_size() == 0) {
		context.lua_factories = false;
	} else {
		// register factory names
		world.for_each_factory_type([&](auto cid) {
			auto name_id = world.factory_type_get_name(cid);
			auto name = to_string_view(name_id);
			auto name_str = std::string (name);
			context.map_of_factory_names.insert_or_assign(name_str, cid);
		});
		context.lua_factories = true;
	}

	{
		auto buildings = open_file(common, NATIVE("buildings.txt"));
		if(buildings) {
			auto content = view_contents(*buildings);
			err.file_name = "buildings.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_building_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/buildings.txt could not be opened\n";
		}
	}
	// pre parse ideologies.txt
	{
		context.ideologies_file = open_file(common, NATIVE("ideologies.txt"));
		if(context.ideologies_file) {
			auto content = view_contents(*context.ideologies_file);
			err.file_name = "ideologies.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_ideology_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/ideologies.txt could not be opened\n";
		}
	}
	// pre parse issues.txt
	{
		context.issues_file = open_file(common, NATIVE("issues.txt"));
		if(context.issues_file) {
			auto content = view_contents(*context.issues_file);
			err.file_name = "issues.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_issues_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/ideologies.txt could not be opened\n";
		}
	}
	for(auto i : culture_definitions.party_issues) {
		world.issue_set_issue_type(i, uint8_t(culture::issue_type::party));
	}
	for(auto i : culture_definitions.military_issues) {
		world.reform_set_reform_type(i, uint8_t(culture::issue_type::military));
	}
	for(auto i : culture_definitions.economic_issues) {
		world.reform_set_reform_type(i, uint8_t(culture::issue_type::economic));
	}
	for(auto i : culture_definitions.social_issues) {
		world.issue_set_issue_type(i, uint8_t(culture::issue_type::social));
	}
	for(auto i : culture_definitions.political_issues) {
		world.issue_set_issue_type(i, uint8_t(culture::issue_type::political));
	}
	// parse governments.txt
	{
		auto governments = open_file(common, NATIVE("governments.txt"));
		if(governments) {
			auto content = view_contents(*governments);
			err.file_name = "governments.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_governments_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/governments.txt could not be opened\n";
		}
	}
	// pre parse cb_types.txt
	{
		context.cb_types_file = open_file(common, NATIVE("cb_types.txt"));
		if(context.cb_types_file) {
			auto content = view_contents(*context.cb_types_file);
			err.file_name = "cb_types.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_cb_types_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/cb_types.txt could not be opened\n";
		}
	}
	// parse traits.txt
	{
		auto traits = open_file(common, NATIVE("traits.txt"));
		if(traits) {
			auto content = view_contents(*traits);
			err.file_name = "traits.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_traits_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/traits.txt could not be opened\n";
		}
	}
	// pre parse crimes.txt
	{
		context.crimes_file = open_file(common, NATIVE("crime.txt"));
		if(context.crimes_file) {
			auto content = view_contents(*context.crimes_file);
			err.file_name = "crime.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_crimes_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/crime.txt could not be opened\n";
		}
	}
	// pre parse triggered_modifiers.txt
	{
		context.triggered_modifiers_file = open_file(common, NATIVE("triggered_modifiers.txt"));
		if(context.triggered_modifiers_file) {
			auto content = view_contents(*context.triggered_modifiers_file);
			err.file_name = "triggered_modifiers.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_triggered_modifiers_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/triggered_modifiers.txt could not be opened\n";
		}
	}
	// parse nationalvalues.txt
	{
		auto nv_file = open_file(common, NATIVE("nationalvalues.txt"));
		if(nv_file) {
			auto content = view_contents(*nv_file);
			err.file_name = "nationalvalues.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_national_values_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/nationalvalues.txt could not be opened\n";
		}
	}
	// parse static_modifiers.txt
	{
		auto sm_file = open_file(common, NATIVE("static_modifiers.txt"));
		if(sm_file) {
			auto content = view_contents(*sm_file);
			err.file_name = "static_modifiers.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_static_modifiers_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/static_modifiers.txt could not be opened\n";
		}
	}
	// parse event_modifiers.txt
	{
		auto em_file = open_file(common, NATIVE("event_modifiers.txt"));
		if(em_file) {
			auto content = view_contents(*em_file);
			err.file_name = "event_modifiers.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_event_modifiers_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/event_modifiers.txt could not be opened\n";
		}
	}
	// read *.lua, not being able to read the defines isn't fatal per se
	{
		// Default vanilla dates used if ones are not defined
		start_date = sys::absolute_time_point(sys::year_month_day{ 1836, 1, 1 });
		end_date = sys::absolute_time_point(sys::year_month_day{ 1935, 12, 31 });
		for(auto defines_file : simple_fs::list_files(common, NATIVE(".lua"))) {
			auto opened_file = open_file(defines_file);
			if(opened_file) {
				auto content = view_contents(*opened_file);
				err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
				defines.parse_file(*this, std::string_view(content.data, content.data + content.file_size), err);
			}
		}
		current_date = sys::date(bookmark_date, start_date); //relative to start date
	}

	// create the hardcoded gamerules
	gamerule::load_hardcoded_gamerules(context, err);
	// pre parse scripted gamerules
	{

		auto gamerule_file = open_file(common, NATIVE("gamerules.txt"));
		if(gamerule_file) {

			err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*gamerule_file));
			auto content = view_contents(*gamerule_file);
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_scan_gamerule_file(gen, err, context);
		}
		// some sanity checks
		for(auto gamerule : context.state.world.in_gamerule) {
			if(gamerule.get_settings_count() == uint8_t(0)) {
				err.accumulated_errors += "Gamerule with name " + text::produce_simple_string(context.state, gamerule.get_name()) + " has no defined options\n";
			}
		}

	}

	// gather names of poptypes
	list_pop_types(*this, context);
	// pre parse rebel_types.txt
	{
		context.rebel_types_file = open_file(common, NATIVE("rebel_types.txt"));
		if(context.rebel_types_file) {
			auto content = view_contents(*context.rebel_types_file);
			err.file_name = "rebel_types.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_rebel_types_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/rebel_types.txt could not be opened\n";
		}
	}

	// parse terrain.txt
	{
		auto terrain_file = open_file(map, NATIVE("terrain.txt"));
		if(terrain_file) {
			auto content = view_contents(*terrain_file);
			err.file_name = "terrain.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_terrain_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File map/terrain.txt could not be opened\n";
		}
	}
	// parse region.txt
	{
		auto region_file = open_file(map, NATIVE("region.txt"));
		if(region_file) {
			auto content = view_contents(*region_file);
			err.file_name = "region.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_region_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File map/region.txt could not be opened\n";
		}
	}
	// parse super_region.txt
	{
		auto super_region_file = open_file(map, NATIVE("super_region.txt"));
		if(super_region_file) {
			auto content = view_contents(*super_region_file);
			err.file_name = "super_region.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_region_file(gen, err, context);
		} else {
			// OK for this file to be missing
		}
	}
	// parse continent.txt
	{
		auto continent_file = open_file(map, NATIVE("continent.txt"));
		if(continent_file) {
			auto content = view_contents(*continent_file);
			err.file_name = "continent.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_continent_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File map/continent.txt could not be opened\n";
		}
	}
	// parse climate.txt
	{
		auto climate_file = open_file(map, NATIVE("climate.txt"));
		if(climate_file) {
			auto content = view_contents(*climate_file);
			err.file_name = "climate.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_climate_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File map/climate.txt could not be opened\n";
		}
	}
	// parse technology.txt
	{
		auto tech_file = open_file(common, NATIVE("technology.txt"));
		if(tech_file) {
			auto content = view_contents(*tech_file);
			err.file_name = "technology.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_technology_main_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/technology.txt could not be opened\n";
		}
	}
	// pre parse inventions
	{
		auto inventions = open_directory(root, NATIVE("inventions"));
		for(auto& invf : simple_fs::list_files(inventions, NATIVE(".txt"))) {
			culture::tech_category cat = culture::tech_category::unknown;
			if(simple_fs::get_file_name(invf) == NATIVE("army_inventions.txt")) {
				cat = culture::tech_category::army;
			} else if(simple_fs::get_file_name(invf) == NATIVE("navy_inventions.txt")) {
				cat = culture::tech_category::navy;
			} else if(simple_fs::get_file_name(invf) == NATIVE("commerce_inventions.txt")) {
				cat = culture::tech_category::commerce;
			} else if(simple_fs::get_file_name(invf) == NATIVE("culture_inventions.txt")) {
				cat = culture::tech_category::culture;
			} else if(simple_fs::get_file_name(invf) == NATIVE("industry_inventions.txt")) {
				cat = culture::tech_category::industry;
				//non vanilla
			} else if(simple_fs::get_file_name(invf) == NATIVE("military_theory_inventions.txt")) {
				cat = culture::tech_category::military_theory;
			} else if(simple_fs::get_file_name(invf) == NATIVE("diplomacy_inventions.txt")) {
				cat = culture::tech_category::diplomacy;
			} else if(simple_fs::get_file_name(invf) == NATIVE("population_inventions.txt")) {
				cat = culture::tech_category::population;
			} else if(simple_fs::get_file_name(invf) == NATIVE("flavor_inventions.txt")) {
				cat = culture::tech_category::flavor;
			}

			parsers::tech_group_context invention_context{ context, cat };
			auto i_file = open_file(invf);
			if(i_file) {
				auto content = view_contents(*i_file);
				err.file_name = simple_fs::native_to_utf8(simple_fs::get_file_name(invf));
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_inventions_file(gen, err, invention_context);
				context.tech_and_invention_files.emplace_back(std::move(*i_file));
			}
		}
	}
	// load unit type definitions
	{
		parsers::make_base_units(context);

		auto units = open_directory(root, NATIVE("units"));
		for(auto unit_file : simple_fs::list_files(units, NATIVE(".txt"))) {
			auto opened_file = open_file(unit_file);
			if(opened_file) {
				auto content = view_contents(*opened_file);
				err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_unit_file(gen, err, context);
			}
		}

		if(!bool(military_definitions.irregular)) {
			err.accumulated_errors += "No irregular (or equivalent unit type) found\n";
		}
		if(!bool(military_definitions.artillery)) {
			err.accumulated_errors += "No artillery (or equivalent unit type) found\n";
		}
	}
	// make space in arrays

	world.national_identity_resize_unit_names_count(uint32_t(military_definitions.unit_base_definitions.size()));
	world.national_identity_resize_unit_names_first(uint32_t(military_definitions.unit_base_definitions.size()));

	world.political_party_resize_party_issues(world.issue_size());

	world.province_resize_party_loyalty(world.ideology_size());
	world.province_resize_building_level(economy::max_building_types);

	world.pop_type_resize_everyday_needs(world.commodity_size());
	world.pop_type_resize_luxury_needs(world.commodity_size());
	world.pop_type_resize_life_needs(world.commodity_size());
	world.pop_type_resize_ideology(world.ideology_size());
	world.pop_type_resize_issues(world.issue_option_size());
	world.pop_type_resize_promotion(world.pop_type_size());

	world.national_focus_resize_production_focus(world.commodity_size());

	world.technology_resize_activate_building(world.factory_type_size());
	world.technology_resize_activate_unit(uint32_t(military_definitions.unit_base_definitions.size()));
	world.technology_resize_increase_building(uint32_t(economy::max_building_types));
	world.invention_resize_increase_building(uint32_t(economy::max_building_types));

	world.invention_resize_activate_building(world.factory_type_size());
	world.invention_resize_activate_unit(uint32_t(military_definitions.unit_base_definitions.size()));
	world.invention_resize_activate_crime(uint32_t(culture_definitions.crimes.size()));

	world.rebel_type_resize_government_change(world.government_type_size());

	world.nation_resize_max_building_level(economy::max_building_types);
	world.nation_resize_active_inventions(world.invention_size());
	world.nation_resize_active_technologies(world.technology_size());
	world.nation_resize_upper_house(world.ideology_size());

	world.national_identity_resize_government_flag_type(world.government_type_size());
	world.national_identity_resize_government_name(world.government_type_size());
	world.national_identity_resize_government_adjective(world.government_type_size());
	world.national_identity_resize_government_ruler_name(world.government_type_size());
	world.national_identity_resize_government_color(world.government_type_size());

	// add special names
	for(auto ident : world.in_national_identity) {
		auto const tag = nations::int_to_tag(ident.get_identifying_int());
		for(auto const& named_gov : context.map_of_governments) {
			auto const name = tag + "_" + named_gov.first;
			auto name_k = add_key_win1252(name);
			ident.set_government_name(named_gov.second, name_k);
			auto const adj = tag + "_" + named_gov.first + "_ADJ";
			auto adj_k = add_key_win1252(adj);
			ident.set_government_adjective(named_gov.second, adj_k);
			auto const ruler = tag + "_" + named_gov.first + "_ruler";
			auto ruler_k = add_key_win1252(ruler);
			ident.set_government_ruler_name(named_gov.second, ruler_k);
		}
	}

	// load scripted triggers
	auto stdir = open_directory(root, NATIVE("scripted triggers"));
	for(auto st_file : simple_fs::list_files(stdir, NATIVE(".txt"))) {
		auto opened_file = open_file(st_file);
		if(opened_file) {
			auto content = view_contents(*opened_file);
			err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_scripted_trigger_file(gen, err, context);
		}
	}

	// load country files
	world.for_each_national_identity([&](dcon::national_identity_id i) {
		auto country_file = open_file(common, simple_fs::win1250_to_native(context.file_names_for_idents[i]));
		if(country_file) {
			parsers::country_file_context c_context{ context, i };
			auto content = view_contents(*country_file);
			err.file_name = context.file_names_for_idents[i];
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_country_file(gen, err, c_context);
		}
	});

	world.province_resize_rgo_size(world.commodity_size());
	world.province_resize_rgo_potential(world.commodity_size());
	world.province_resize_rgo_efficiency(world.commodity_size());
	world.province_resize_rgo_max_efficiency(world.commodity_size());
	world.province_resize_rgo_base_efficiency(world.commodity_size());
	world.province_resize_rgo_target_employment(world.commodity_size());
	world.province_resize_rgo_output(world.commodity_size());
	world.province_resize_rgo_output_per_worker(world.commodity_size());
	world.province_resize_rgo_max_size(world.commodity_size());
	world.province_resize_factory_max_size(world.commodity_size());

	// load province history files
	auto history = open_directory(root, NATIVE("history"));
	{
		auto prov_history = open_directory(history, NATIVE("provinces"));
		auto const load_from_dir = [&](auto const subdir) {
			// Modding extension:
			for(auto province_file : list_files(subdir, NATIVE(".csv"))) {
				auto opened_file = open_file(province_file);
				if(opened_file) {
					err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
					auto content = view_contents(*opened_file);
					parsers::parse_csv_province_history_file(*this, content.data, content.data + content.file_size, err, context);
				}
			}
			for(auto prov_file : list_files(subdir, NATIVE(".txt"))) {
				auto file_name = simple_fs::native_to_utf8(get_file_name(prov_file));
				auto name_start = file_name.c_str();
				auto name_end = name_start + file_name.length();
				// exclude files starting with "~" for example
				if(name_start < name_end && !isdigit(*name_start))
					continue;

				auto value_start = name_start;
				for(; value_start < name_end; ++value_start) {
					if(isdigit(*value_start))
						break;
				}
				auto value_end = value_start;
				for(; value_end < name_end; ++value_end) {
					if(!isdigit(*value_end))
						break;
				}

				err.file_name = simple_fs::native_to_utf8(get_full_name(prov_file));
				auto province_id = parsers::parse_uint(std::string_view(value_start, value_end), 0, err);
				if(province_id > 0 && uint32_t(province_id) < context.original_id_to_prov_id_map.size()) {
					auto opened_file = open_file(prov_file);
					if(opened_file) {
						auto pid = context.original_id_to_prov_id_map[province_id];
						parsers::province_file_context pf_context{ context, pid };
						auto content = view_contents(*opened_file);
						parsers::token_generator gen(content.data, content.data + content.file_size);
						parsers::parse_province_history_file(gen, err, pf_context);
						context.state.world.province_set_provid(pid, province_id);

					}
				}
			}
			};
		load_from_dir(prov_history);
		for(auto const& subdir : list_subdirectories(prov_history)) {
			load_from_dir(subdir);
		}
	}
	// Check each land province has an rgo, and no sea province or uncolonized provinces has any factories defined
	province::for_each_land_province(*this, [&](dcon::province_id p) {
		if(auto rgo = world.province_get_rgo(p); !rgo) {
			auto name = world.province_get_name(p);
			err.accumulated_errors += std::string("province ") + text::produce_simple_string(*this, name) + " is missing an rgo\n";
			world.province_set_rgo(p, economy::money);
		}
		auto factories = world.province_get_factory_location(p);
		bool has_owner = bool(world.province_get_nation_from_province_ownership(p));
		if(!has_owner && factories.end() != factories.begin()) {
			auto name = world.province_get_name(p);
			err.accumulated_errors += std::string("Uncolonized province ") + text::produce_simple_string(*this, name) + " has factories defined\n";
			while(factories.end() != factories.begin()) {
				world.delete_factory((*factories.begin()).get_factory());
			}
		}
	});
	province::for_each_sea_province(*this, [&](dcon::province_id p) {
		if(auto rgo = world.province_get_rgo(p); rgo) {
			auto name = world.province_get_name(p);
			err.accumulated_errors += std::string("Sea province ") + text::produce_simple_string(*this, name) + " has an rgo defined\n";
			world.province_set_rgo(p, dcon::commodity_id{ });
		}
		auto factories = world.province_get_factory_location(p);
		auto name = world.province_get_name(p);
		if(factories.end() != factories.begin()) {
			err.accumulated_errors += std::string("Sea province ") + text::produce_simple_string(*this, name) + " has factories defined\n";
			while(factories.end() != factories.begin()) {
				world.delete_factory((*factories.begin()).get_factory());
			}
		}
	});
	// check that all land provinces are assigned to a state
	// it's required to avoid issues with functions which assume that every land province is in a state
	for(int32_t i = 0; i < province_definitions.first_sea_province.index(); i++) {
		auto pid = dcon::province_id{ dcon::province_id::value_base_t(i) };
		auto v2id = world.province_get_provid(pid);
		if (!world.province_get_state_from_abstract_state_membership(pid)) {
			// Set the province to the first state defined as a placeholder, so the later code dosen't crash and burn before the fatal error is checked
			world.province_set_state_from_abstract_state_membership(pid, dcon::state_definition_id{0 });
			err.accumulated_errors += "Province with ID " + std::to_string(v2id) + " is not assigned to any state\n";
			err.fatal = true;
		}

	}

	culture::set_default_issue_and_reform_options(*this);
	// load pop history files
	{
		auto pop_history = open_directory(history, NATIVE("pops"));
		auto startdate = current_date.to_ymd(start_date);
		auto start_dir_name = std::to_string(startdate.year) + "." + std::to_string(startdate.month) + "." + std::to_string(startdate.day);
		auto date_directory = open_directory(pop_history, simple_fs::utf8_to_native(start_dir_name));
		// NICK:
		// Attempts to look through the start date as defined by the mod.
		// If it does not find any pop files there, it defaults to looking through 1836.1.1
		// This is to deal with mods that have their start date defined as something else, but have pop history within 1836.1.1 (converters).
		auto directory_file_count = list_files(date_directory, NATIVE(".txt")).size();
		// assert(directory_file_count > 0); // Since we expect to test on vanilla and proper mods - this is a useful test.
		// // Zombie:
		// if there is no exact match, check if any subdirs match with just the year. If none of those exist, use 1836.1.1 default (Vanilla files does this)
		if(directory_file_count == 0) {
			bool found_dir = false;
			auto potential_dirs = simple_fs::list_subdirectories(pop_history);
			for(simple_fs::directory dir : potential_dirs) {
				auto dir_name = get_dir_name(dir);
				auto year = to_native_string(startdate.year);
				if(dir_name.starts_with(year.c_str())) {
					date_directory = open_directory(pop_history, dir_name);
					found_dir = true;
					break;
				}
			}
			if(!found_dir) {
				date_directory = open_directory(pop_history, simple_fs::utf8_to_native("1836.1.1"));
			}
		}
		for(auto pop_file : list_files(date_directory, NATIVE(".txt"))) {
			auto opened_file = open_file(pop_file);
			if(opened_file) {
				err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_pop_history_file(gen, err, context);
			}
		}
		// Modding extension:
		// Support loading pops from a CSV file, this to condense them better and allow
		// for them to load faster and better ordered, editable with a spreadsheet program
		for(auto pop_file : list_files(date_directory, NATIVE(".csv"))) {
			auto opened_file = open_file(pop_file);
			if(opened_file) {
				err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::parse_csv_pop_history_file(*this, content.data, content.data + content.file_size, err, context);
			}
		}
	}

	// load poptype definitions
	{
		auto poptypes = open_directory(root, NATIVE("poptypes"));
		for(auto pr : context.map_of_poptypes) {
			auto opened_file = open_file(poptypes, simple_fs::utf8_to_native(pr.first + ".txt"));
			if(opened_file) {
				err.file_name = pr.first + ".txt";
				auto content = view_contents(*opened_file);
				parsers::poptype_context inner_context{ context, pr.second };
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_poptype_file(gen, err, inner_context);
			}
		}
	}

	// load ideology contents
	{
		err.file_name = "ideologies.txt";
		for(auto& pr : context.map_of_ideologies) {
			parsers::individual_ideology_context new_context{ context, pr.second.id };
			parsers::parse_individual_ideology(pr.second.generator_state, err, new_context);
		}
	}
	if(!culture_definitions.conservative) {
		if(auto it = context.map_of_ideologies.find("conservative"); it != context.map_of_ideologies.end()) {
			culture_definitions.conservative = it->second.id;
			err.accumulated_warnings += "conservative ideology lacks \"can_reduce_militancy = 1\" key\n";
		}
		if(!culture_definitions.conservative) {
			err.accumulated_errors += "NO CONSERVATIVE IDEOLOGY (fatal error)\n";
			err.fatal = true;
		}
	}
	// triggered modifier contents
	{
		err.file_name = "triggered_modifiers.txt";
		for(auto& r : context.set_of_triggered_modifiers) {
			national_definitions.triggered_modifiers[r.index].trigger_condition =
				parsers::read_triggered_modifier_condition(r.generator_state, err, context);
		}
	}
	// cb contents
	{
		err.file_name = "cb_types.txt";
		for(auto& r : context.map_of_cb_types) {
			parsers::individual_cb_context new_context{ context, r.second.id };
			parsers::parse_cb_body(r.second.generator_state, err, new_context);
		}
	}
	// pending crimes
	{
		err.file_name = "crime.txt";
		for(auto& r : context.map_of_crimes) {
			parsers::read_pending_crime(r.second.id, r.second.generator_state, err, context);
		}
	}
	world.issue_option_resize_support_modifiers(world.issue_option_size());
	// pending issue options
	{
		err.file_name = "issues.txt";
		for(auto& r : context.map_of_ioptions) {
			parsers::read_pending_option(r.second.id, r.second.generator_state, err, context);
		}
	}
	// pending reform options
	{
		err.file_name = "issues.txt";
		for(auto& r : context.map_of_roptions) {
			parsers::read_pending_reform(r.second.id, r.second.generator_state, err, context);
		}
	}
	// parse national_focus.txt
	{
		auto nat_focus = open_file(common, NATIVE("national_focus.txt"));
		if(nat_focus) {
			auto content = view_contents(*nat_focus);
			err.file_name = "national_focus.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_national_focus_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/national_focus.txt could not be opened\n";
		}
	}
	// load pop_types.txt
	{
		auto pop_types_file = open_file(common, NATIVE("pop_types.txt"));
		if(pop_types_file) {
			auto content = view_contents(*pop_types_file);
			err.file_name = "pop_types.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_main_pop_type_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/pop_types.txt could not be opened\n";
		}
	}
	// read pending techs
	{
		err.file_name = "technology file";
		for(auto& r : context.map_of_technologies) {
			parsers::read_pending_technology(r.second.id, r.second.generator_state, err, context);
		}
	}
	// read pending inventions
	{
		err.file_name = "inventions file";
		for(auto& r : context.map_of_inventions) {
			parsers::read_pending_invention(r.second.id, r.second.generator_state, err, context);
		}

		// fix invention tech category
		for(auto inv : world.in_invention) {
			if(inv.get_technology_type() == uint8_t(culture::tech_category::unknown)) {
				auto lim_trigger = inv.get_limit();
				if(lim_trigger) {
					trigger::recurse_over_triggers(trigger_data.data() + trigger_data_indices[lim_trigger.index() + 1],
					[&](uint16_t* tval) {
						if((tval[0] & trigger::code_mask) == trigger::technology) {
							auto findex = this->world.technology_get_folder_index(trigger::payload(tval[1]).tech_id);
							inv.set_technology_type(uint8_t(this->culture_definitions.tech_folders[findex].category));
						}
					});
				}
			}
			if(inv.get_technology_type() == uint8_t(culture::tech_category::unknown)) {
				err.accumulated_warnings += "failed to find a technology category for invention ";
				err.accumulated_warnings += text::produce_simple_string(*this, inv.get_name()) + "\n";
			}
		}
	}
	// parse on_actions.txt
	{
		auto on_action = open_file(common, NATIVE("on_actions.txt"));
		if(on_action) {
			auto content = view_contents(*on_action);
			err.file_name = "on_actions.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_on_action_file(gen, err, context);
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/on_actions.txt could not be opened\n";
		}
	}
	// parse production_types.txt
	{
		auto prod_types = open_file(common, NATIVE("production_types.txt"));
		if(prod_types) {
			auto content = view_contents(*prod_types);
			err.file_name = "production_types.txt";
			parsers::token_generator gen(content.data, content.data + content.file_size);

			parsers::production_context new_context{ context };
			parsers::parse_production_types_file(gen, err, new_context);

			for(const auto ft : world.in_factory_type) {
				if(!bool(world.factory_type_get_output(ft))) {
					err.accumulated_errors += "No output defined for factory " + std::string(text::produce_simple_string(*this, world.factory_type_get_name(ft))) + " (" + err.file_name + ")\n";
				}
			}
			if(!new_context.found_worker_types) {
				err.fatal = true;
				err.accumulated_errors += "Unable to identify factory worker types from production_types.txt\n";
			}
		} else {
			err.fatal = true;
			err.accumulated_errors += "File common/production_types.txt could not be opened\n";
		}
	}
	// read pending rebel types
	{
		err.file_name = "rebel_types.txt";
		for(auto& r : context.map_of_rebeltypes) {
			parsers::read_pending_rebel_type(r.second.id, r.second.generator_state, err, context);
		}
	}
	// load decisions
	{
		auto decisions = open_directory(root, NATIVE("decisions"));
		for(auto decision_file : list_files(decisions, NATIVE(".txt"))) {
			auto opened_file = open_file(decision_file);
			if(opened_file) {
				err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_decision_file(gen, err, context);
			}
		}
	}
	// load events
	{
		auto events = open_directory(root, NATIVE("events"));
		std::vector<simple_fs::file> held_open_files;
		for(auto event_file : list_files(events, NATIVE(".txt"))) {
			auto opened_file = open_file(event_file);
			if(opened_file) {
				err.file_name = simple_fs::native_to_utf8(get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_event_file(gen, err, context);
				held_open_files.emplace_back(std::move(*opened_file));
			}
		}
		err.file_name = "pending events";
		parsers::commit_pending_events(err, context);
	}
	// load news
	{
		auto news_dir = open_directory(root, NATIVE("news"));
		for(auto news_file : list_files(news_dir, NATIVE(".txt"))) {
			auto opened_file = open_file(news_file);
			if(opened_file) {
				err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_news_file(gen, err, parsers::news_context{ context });
			}
		}
	}
	// load tutorial
	{
		auto tutorial_dir = open_directory(root, NATIVE("tutorial"));
		for(auto tutorial_file : list_files(tutorial_dir, NATIVE(".txt"))) {
			auto opened_file = open_file(tutorial_file);
			if(opened_file) {
				err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_tutorial_file(gen, err, context);
			}
		}
	}
	// load battleplan settings
	{
		auto bp_dir = open_directory(root, NATIVE("battleplans"));
		for(auto file : list_files(bp_dir, NATIVE(".txt"))) {
			if(auto f = open_file(file); f) {
				err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*f));
				auto content = view_contents(*f);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_battleplan_settings_file(gen, err, context);
			}
		}
	}

	// parse diplomacy history
	{
		auto diplomacy_dir = open_directory(history, NATIVE("diplomacy"));
		for(auto dip_file : list_files(diplomacy_dir, NATIVE(".txt"))) {
			auto opened_file = open_file(dip_file);
			if(opened_file) {
				auto content = view_contents(*opened_file);
				err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*opened_file));
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_diplomacy_file(gen, err, context);
			}
		}
	}

	// !!!! yes, I know
	world.nation_resize_flag_variables(uint32_t(national_definitions.num_allocated_national_flags));
	national_definitions.global_flag_variables.resize((national_definitions.num_allocated_global_flags + 7) / 8, dcon::bitfield_type{ 0 });
	world.nation_resize_accepted_cultures(world.culture_size());

	lua_alice_api::setup_nation_flag_enumeration(*this);

	std::vector<std::pair<dcon::nation_id, dcon::decision_id>> pending_decisions;
	// load country history
	{
		auto country_dir = open_directory(history, NATIVE("countries"));
		for(auto country_file : list_files(country_dir, NATIVE(".txt"))) {
			auto file_name = get_full_name(country_file);

			auto last = file_name.c_str() + file_name.length();
			auto first = file_name.c_str();
			auto start_of_name = last;
			for(; start_of_name >= first; --start_of_name) {
				if(*start_of_name == NATIVE('\\') || *start_of_name == NATIVE('/')) {
					++start_of_name;
					break;
				}
			}
			if(last - start_of_name >= 6) {
				auto utf8name = simple_fs::native_to_utf8(native_string_view(start_of_name, last - start_of_name));

				if(auto it = context.map_of_ident_names.find(nations::tag_to_int(utf8name[0], utf8name[1], utf8name[2]));
						it != context.map_of_ident_names.end()) {
					auto holder = context.state.world.national_identity_get_nation_from_identity_holder(it->second);

					if(!holder) {
						holder = world.create_nation();
						world.nation_set_diplomatic_points(holder, 1.0f);
						world.try_create_identity_holder(holder, it->second);
					}

					parsers::country_history_context new_context{ context, it->second, holder, pending_decisions };

					auto opened_file = open_file(country_file);
					if(opened_file) {
						err.file_name = utf8name;
						auto content = view_contents(*opened_file);
						parsers::token_generator gen(content.data, content.data + content.file_size);
						parsers::parse_country_history_file(gen, err, new_context);
					}

				} else {
					err.accumulated_warnings += "invalid tag " + utf8name.substr(0, 3) + " encountered while scanning country history files\n";
				}
			}
		}
	}

	// load war history
	{
		auto country_dir = open_directory(history, NATIVE("wars"));
		for(auto war_file : list_files(country_dir, NATIVE(".txt"))) {
			auto opened_file = open_file(war_file);
			if(opened_file) {
				parsers::war_history_context new_context{ context };

				err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*opened_file));
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_war_history_file(gen, err, new_context);
			}
		}
	}

	// misc touch ups
	nations::generate_initial_state_instances(*this);
	province::reset_all_state_capitals(*this);
	world.nation_resize_variables(uint32_t(national_definitions.num_allocated_national_variables));
	world.pop_resize_udemographics(pop_demographics::size(*this));
	national_definitions.global_flag_variables.resize((national_definitions.num_allocated_global_flags + 7) / 8, dcon::bitfield_type{ 0 });

	// add dummy nations for unheld tags
	world.for_each_national_identity([&](dcon::national_identity_id id) {
		if(!world.national_identity_get_nation_from_identity_holder(id)) {
			auto new_nation = world.create_nation();
			world.try_create_identity_holder(new_nation, id);
		}
	});
	
	// load oob files which are referenced in country history files
	{

		auto get_dirs_and_file_name = [&](std::string_view str) {
			auto last = str.data() + str.length();
			auto first = str.data();
			const char* current;
			const char* last_dir;
			if(*first == '/' && str.length() != 0) {
				last_dir = first + 1;
				current = first + 1;
			} else {
				last_dir = first;
				current = first;
			}
			std::vector<std::string_view> directories;
			std::string_view file_name;
			while(current < last) {
				if(*current == '/') {
					directories.push_back(std::string_view(last_dir, current - last_dir));
					last_dir = current + 1;
				}
				current++;
			}
			if(last_dir > last) {
				file_name = std::string_view{};
			} else {
				file_name = std::string_view(last_dir, last - last_dir);
			}
			return std::pair<std::vector<std::string_view>, std::string_view>(directories, file_name);
			};
		auto oob_dir = open_directory(history, NATIVE("units"));
		for(auto& oob_file : context.oob_files_to_read) {
			if(!oob_file.for_whom) {
				continue;
			}
			auto dirs_and_filename = get_dirs_and_file_name(oob_file.path);
			auto utf8_filename = dirs_and_filename.second;
			// walk subdirs to the dir which the file resides in
			auto subdir = oob_dir;
			for(auto dir_name : dirs_and_filename.first) {
				subdir = open_directory(subdir, simple_fs::utf8_to_native(dir_name));
			}
			auto native_filename = simple_fs::utf8_to_native(utf8_filename);
			auto opened_file = open_file(subdir, native_filename);
			parsers::oob_file_context new_context{ context, oob_file.for_whom };
			if(opened_file) {
				err.file_name = utf8_filename;
				auto content = view_contents(*opened_file);
				parsers::token_generator gen(content.data, content.data + content.file_size);
				parsers::parse_oob_file(gen, err, new_context);
			} else {
				err.accumulated_warnings += "oob file " + oob_file.path + " could not be read or was not found. Referenced in file ( " + oob_file.referenced_in + " )\n";
			}

		}
	}
	// load scripted gamerules
	{

		auto gamerule_file = open_file(common, NATIVE("gamerules.txt"));
		if(gamerule_file) {

			err.file_name = simple_fs::native_to_utf8(simple_fs::get_full_name(*gamerule_file));
			auto content = view_contents(*gamerule_file);
			parsers::token_generator gen(content.data, content.data + content.file_size);
			parsers::parse_gamerule_file(gen, err, context);
		}
	}


	// apply pops which are set to start in a rebel facion, and create those rebel factions if needed
	for(auto pop_reb : context.map_of_pop_rebel_affiliation) {
		auto pop_loc = context.state.world.pop_get_province_from_pop_location(pop_reb.first);
		auto pop_owner = context.state.world.province_get_nation_from_province_ownership(pop_loc);
		auto reb_fac = rebel::find_or_create_faction_for_pop(context.state, pop_owner, pop_reb.second, pop_reb.first);
		context.state.world.try_create_pop_rebellion_membership(pop_reb.first, reb_fac);
	}
	// apply provinces which are set to be under rebel control at start date. Does not create new rebel factions, but uses existing ones
	for(auto prov_reb : context.map_of_province_rebel_control) {
		auto prov = prov_reb.first;
		auto rebel_type = prov_reb.second;
		auto prov_owner = context.state.world.province_get_nation_from_province_ownership(prov);
		auto matching_reb_faction = rebel::find_faction_for_prov_occupation(context.state, prov_owner, rebel_type, prov);
		if(bool(matching_reb_faction)) {
			context.state.world.province_set_nation_from_province_control(prov, dcon::nation_id{ });
			context.state.world.province_set_rebel_faction_from_province_rebel_control(prov, matching_reb_faction);
		}
		else {
			err.accumulated_errors += "Could not find available rebel faction for revolt in province ID " + std::to_string(context.prov_id_to_original_id_map[prov].id) + ", has any compatible pops been assigned to the rebel type yet?";
		}

	}

	// apply regiments which are set to be under rebel control at start date. Does not create new rebel factions, but uses existing ones
	for(auto reg_prov : context.map_of_rebel_regiment_homes) {
		auto rebel_reg = reg_prov.first;
		auto prov = reg_prov.second.home_prov;
		auto reb_army = context.state.world.regiment_get_army_from_army_membership(rebel_reg);
		auto reb_army_fac = context.state.world.army_get_controller_from_army_rebel_control(reb_army);

		auto rebel_pop = military::find_available_soldier_parsing(context.state, prov, [&](sys::state& state, dcon::pop_id pop) {

			auto reb_fac = state.world.pop_get_rebel_faction_from_pop_rebellion_membership(pop);
			// if the army rebel faction is not set yet, or the pop rebel faction is the same as the army one, proceed and attempt to use this pop as pop source
			return bool(reb_fac) && (!bool(reb_army_fac) || reb_fac == reb_army_fac);
		});
		if(bool(rebel_pop)) {
			context.state.world.force_create_regiment_source(rebel_reg, rebel_pop);
			if(!bool(reb_army_fac)) {
				auto pop_rebel_faction = context.state.world.pop_get_rebel_faction_from_pop_rebellion_membership(rebel_pop);
				context.state.world.army_set_controller_from_army_rebel_control(reb_army, pop_rebel_faction);
			}
		}
		// no rebel pop available
		else {
			context.state.world.delete_regiment(rebel_reg);
			err.accumulated_warnings +=
				"Not enough available pops in province are a member of a rebel faction to spawn a rebel brigade (" + reg_prov.second.file_name + " line " + std::to_string(reg_prov.second.line_num) + ")\n";
		}

	}

	//cleanup regiments with no pop attached
	world.for_each_regiment([&](auto n) {
		if(!world.regiment_get_pop_from_regiment_source(n)) {
			world.delete_regiment(n);
		}
	});

	world.nation_resize_modifier_values(sys::national_mod_offsets::count);
	world.nation_resize_rgo_goods_output(world.commodity_size());
	world.nation_resize_factory_goods_output(world.commodity_size());
	world.nation_resize_factory_goods_throughput(world.commodity_size());
	world.nation_resize_rgo_size(world.commodity_size());
	world.nation_resize_unlocked_commodities(world.commodity_size());
	world.nation_resize_rebel_org_modifier(world.rebel_type_size());
	world.nation_resize_active_unit(uint32_t(military_definitions.unit_base_definitions.size()));
	world.nation_resize_active_crime(uint32_t(culture_definitions.crimes.size()));
	world.nation_resize_active_building(world.factory_type_size());
	world.nation_resize_unit_stats(uint32_t(military_definitions.unit_base_definitions.size()));
	world.nation_resize_max_building_level(economy::max_building_types);
	world.province_resize_modifier_values(provincial_mod_offsets::count);
	world.nation_resize_demographics(demographics::size(*this));
	world.state_instance_resize_demographics(demographics::size(*this));
	world.province_resize_demographics(demographics::size(*this));

	world.nation_resize_production_directive(production_directives::size(*this));
	world.state_instance_resize_production_directive(production_directives::size(*this));

	world.trade_route_resize_volume(world.commodity_size());

	world.nation_resize_factory_type_experience(world.factory_type_size());
	world.nation_resize_factory_type_experience_priority_national(world.factory_type_size());
	world.nation_resize_factory_type_experience_priority_private(world.factory_type_size());

	world.factory_resize_efficiency_level(economy::commodity_set::set_size);

	world.market_resize_price(world.commodity_size());
	world.market_resize_price_confidence(world.commodity_size());
	world.market_resize_supply(world.commodity_size());
	world.market_resize_demand(world.commodity_size());
	world.market_resize_stockpile(world.commodity_size());
	world.market_resize_stockpile_sales(world.commodity_size());
	world.market_resize_consumption(world.commodity_size());
	world.market_resize_intermediate_demand(world.commodity_size());
	world.market_resize_government_stockpile(world.commodity_size());
	world.market_resize_government_stockpile_demand_weights(world.commodity_size());

	world.market_resize_life_needs_costs(world.pop_type_size());
	world.market_resize_everyday_needs_costs(world.pop_type_size());
	world.market_resize_luxury_needs_costs(world.pop_type_size());
	world.market_resize_life_needs_scale(world.pop_type_size());
	world.market_resize_everyday_needs_scale(world.pop_type_size());
	world.market_resize_luxury_needs_scale(world.pop_type_size());
	world.market_resize_satisfied_ratio_of_max_life_needs(world.pop_type_size());
	world.market_resize_satisfied_ratio_of_max_everyday_needs(world.pop_type_size());
	world.market_resize_satisfied_ratio_of_max_luxury_needs(world.pop_type_size());
	world.market_resize_satisfied_ratio_of_demanded_life_needs(world.pop_type_size());
	world.market_resize_satisfied_ratio_of_demanded_everyday_needs(world.pop_type_size());
	world.market_resize_satisfied_ratio_of_demanded_luxury_needs(world.pop_type_size());
	world.market_resize_owned_ships(uint32_t(military_definitions.unit_base_definitions.size()));

	world.market_resize_import(world.commodity_size());
	world.market_resize_export(world.commodity_size());
	world.market_resize_army_demand(world.commodity_size());
	world.market_resize_navy_demand(world.commodity_size());
	world.market_resize_government_construction_demand(world.commodity_size());
	world.market_resize_government_stockpile_demand(world.commodity_size());
	world.market_resize_private_construction_demand(world.commodity_size());
	world.market_resize_actual_probability_to_buy(world.commodity_size());
	world.market_resize_actual_probability_to_sell(world.commodity_size());
	world.market_resize_expected_probability_to_buy(world.commodity_size());
	world.market_resize_expected_probability_to_sell(world.commodity_size());
	world.market_resize_aggregated_demand_history(world.commodity_size());
	world.market_resize_aggregated_supply_history(world.commodity_size());
	world.market_resize_life_needs_weights(world.commodity_size());
	world.market_resize_everyday_needs_weights(world.commodity_size());
	world.market_resize_luxury_needs_weights(world.commodity_size());

	world.market_resize_local_consumption_weights(world.commodity_size() * world.consumption_category_size());
	world.market_resize_demand_per_consumption_category(world.consumption_category_size());
	world.market_resize_cost_per_consumption_category(world.consumption_category_size());
	world.market_resize_satisfied_demand_ratio_per_consumption_category(world.consumption_category_size());

	world.province_resize_labor_price(economy::labor::total);
	world.province_resize_labor_supply(economy::labor::total);
	world.province_resize_labor_demand(economy::labor::total);
	world.province_resize_labor_actual_probability_to_buy(economy::labor::total);
	world.province_resize_labor_expected_probability_to_buy(economy::labor::total);
	world.province_resize_labor_actual_probability_to_sell(economy::labor::total);
	world.province_resize_labor_expected_probability_to_sell(economy::labor::total);
	world.province_resize_pop_labor_distribution(economy::pop_labor::total);

	services::initialize_size_of_dcon_arrays(*this);
	advanced_province_buildings::initialize_size_of_dcon_arrays(*this);

	world.nation_resize_stockpile_targets(world.commodity_size());
	world.nation_resize_total_stockpiles(world.commodity_size());
	world.nation_resize_yesterday_total_stockpiles(world.commodity_size());
	world.nation_resize_drawing_on_stockpiles(world.commodity_size());
	world.commodity_resize_price_record(economy::price_history_length);
	world.nation_resize_gdp_record(economy::gdp_history_length);

	world.army_supply_route_resize_buffered_reinforcement_goods(world.unit_build_commodity_size());
	world.army_supply_route_resize_buffered_supply_goods(world.unit_supply_commodity_size());
	world.navy_supply_route_resize_buffered_reinforcement_goods(world.unit_build_commodity_size());
	world.navy_supply_route_resize_buffered_supply_goods(world.unit_supply_commodity_size());

	nations_by_rank.resize(2000); // TODO: take this value directly from the data container: max number of nations
	nations_by_industrial_score.resize(2000);
	nations_by_military_score.resize(2000);
	nations_by_prestige_score.resize(2000);
	crisis_participants.resize(2000);
	crisis_attacker_wargoals.resize(2000);
	crisis_defender_wargoals.resize(2000);



	for(auto t : world.in_technology) {
		for(auto n : world.in_nation) {
			if(n.get_active_technologies(t))
				culture::apply_technology(*this, n, t);
		}
	}
	for(auto t : world.in_invention) {
		for(auto n : world.in_nation) {
			if(trigger::evaluate(*this, t.get_limit(), trigger::to_generic(n), trigger::to_generic(n), -1)
			&& trigger::evaluate_additive_modifier(*this, t.get_chance(), trigger::to_generic(n), trigger::to_generic(n), -1) > 0.f) {
				n.set_active_inventions(t, true);
			}
			if(n.get_active_inventions(t)) {
				culture::apply_invention(*this, n, t);
			}
		}
	}

	map_loader.join();

	// touch up adjacencies
	world.for_each_province_adjacency([&](dcon::province_adjacency_id id) {
		auto frel = fatten(world, id);
		auto prov_a = frel.get_connected_provinces(0);
		auto prov_b = frel.get_connected_provinces(1);
		if(prov_a.id.index() < province_definitions.first_sea_province.index() && prov_b.id.index() >= province_definitions.first_sea_province.index()) {
			frel.set_type(uint8_t(frel.get_type() | province::border::coastal_bit));
		} else if(prov_a.id.index() >= province_definitions.first_sea_province.index() && prov_b.id.index() < province_definitions.first_sea_province.index()) {
			frel.set_type(uint8_t(frel.get_type() | province::border::coastal_bit));
		}
		if(prov_a.get_state_from_abstract_state_membership() != prov_b.get_state_from_abstract_state_membership()) {
			frel.set_type(uint8_t(frel.get_type() | province::border::state_bit));
		}
		if(prov_a.get_nation_from_province_ownership() != prov_b.get_nation_from_province_ownership()) {
			frel.set_type(uint8_t(frel.get_type() | province::border::national_bit));
		}
	});

	// fill in the terrain type

	for(int32_t i = 0; i < province_definitions.first_sea_province.index(); ++i) {
		dcon::province_id id{ dcon::province_id::value_base_t(i) };
		if(!world.province_get_terrain(id)) { // don't overwrite if set by the history file
			auto terrain_type = map_state.map_data.median_terrain_type[province::to_map_id(id)];
			if(terrain_type < 64) {
				auto modifier = context.modifier_by_terrain_index[terrain_type];
				world.province_set_terrain(id, modifier);
			}
		}
	}
	for(int32_t i = province_definitions.first_sea_province.index(); i < int32_t(world.province_size()); ++i) {
		dcon::province_id id{ dcon::province_id::value_base_t(i) };
		world.province_set_terrain(id, context.ocean_terrain);
	}

	/*
	Lake removal
	-- this is basically using the connected region algorithm on the water provinces
	*/
	{
		world.for_each_province([&](dcon::province_id id) { world.province_set_connected_region_id(id, 0); });

		std::vector<dcon::province_id> to_fill_list;
		std::vector<int32_t> region_sizes;

		uint16_t current_fill_id = 0;
		province_definitions.connected_region_is_coastal.clear();

		to_fill_list.reserve(world.province_size());

		for(int32_t i = int32_t(world.province_size()); i-- > province_definitions.first_sea_province.index();) {
			dcon::province_id id{ dcon::province_id::value_base_t(i) };

			if(world.province_get_connected_region_id(id) == 0) {
				++current_fill_id;

				region_sizes.push_back(0);
				to_fill_list.push_back(id);

				while(!to_fill_list.empty()) {
					auto current_id = to_fill_list.back();
					to_fill_list.pop_back();
					region_sizes.back() += 1;

					world.province_set_connected_region_id(current_id, current_fill_id);
					for(auto rel : world.province_get_province_adjacency_as_connected_provinces(current_id)) {
						if((rel.get_type() & (province::border::coastal_bit | province::border::impassible_bit)) == 0) { // not leaving sea, not impassible
							if(rel.get_connected_provinces(0).get_connected_region_id() == 0)
								to_fill_list.push_back(rel.get_connected_provinces(0));
							if(rel.get_connected_provinces(1).get_connected_region_id() == 0)
								to_fill_list.push_back(rel.get_connected_provinces(1));
						}
					}
				}

				to_fill_list.clear();
			}
		}

		int32_t max = 0;
		for(int32_t i = 0; i < int32_t(region_sizes.size()); ++i) {
			if(region_sizes[max] < region_sizes[i])
				max = i;
		}

		if(!region_sizes.empty()) {
			for(auto k = uint32_t(context.state.province_definitions.first_sea_province.index()); k < context.state.world.province_size(); ++k) {
				dcon::province_id p{ dcon::province_id::value_base_t(k) };
				if(world.province_get_connected_region_id(p) != int16_t(max + 1)) {
					world.province_set_is_coast(p, false);
					world.province_set_port_to(p, dcon::province_id{});
					for(auto adj : context.state.world.province_get_province_adjacency_as_connected_provinces(p)) {
						auto other = adj.get_connected_provinces(0) != p ? adj.get_connected_provinces(0) : adj.get_connected_provinces(1);
						other.set_is_coast(false);
						other.set_port_to(dcon::province_id{});
						adj.set_type(uint8_t(adj.get_type() | province::border::impassible_bit));
					}
				}
			}
		}
	}

	for(auto ip : context.special_impassible) {
		for(auto adj : world.province_get_province_adjacency_as_connected_provinces(ip)) {
			adj.set_type(uint8_t(adj.get_type() | province::border::impassible_bit));
		}
	}

	// make ports
	province::for_each_land_province(*this, [&](dcon::province_id p) {
		auto best_port = dcon::province_id{ };
		auto best_border_length = 0;
		for(auto adj : world.province_get_province_adjacency_as_connected_provinces(p)) {
			auto& border = map_state.map_data.adj_index_to_border_edge[adj.id.index()];
			auto& edge = map_state.map_data.border_edges[border];
			auto other = adj.get_connected_provinces(0) != p ? adj.get_connected_provinces(0) : adj.get_connected_provinces(1);
			auto bits = adj.get_type();
			if(other && (bits & province::border::coastal_bit) != 0 && (bits & province::border::impassible_bit) == 0) {
				world.province_set_is_coast(p, true);
				if(best_border_length < edge.count) {
					best_port = other.id;
					best_border_length = edge.count;
				}
			}
		}
		if(best_port) {
			world.province_set_port_to(p, best_port);
		}
	});

	// fix worker types
	province::for_each_land_province(*this, [&](dcon::province_id p) {
		bool is_mine = world.commodity_get_is_mine(world.province_get_rgo(p));
		// fix pop types
		for(auto pop : world.province_get_pop_location(p)) {
			if(is_mine && pop.get_pop().get_poptype() == culture_definitions.farmers) {
				pop.get_pop().set_poptype(culture_definitions.laborers);
			}
			if(!is_mine && pop.get_pop().get_poptype() == culture_definitions.laborers) {
				pop.get_pop().set_poptype(culture_definitions.farmers);
			}
		}
	});

	bool gov_error = false;
	for(auto n : world.in_nation) {
		auto g = n.get_government_type();
		if(!g && n.get_owned_province_count() != 0) {
			auto name = nations::int_to_tag(n.get_identity_from_identity_holder().get_identifying_int());
			err.accumulated_errors += name + " exists but has no governmentnt (This will result in a crash)\n";
			gov_error = true;
		}
	}
	if(gov_error)
		return;

	//
	// make ui scripts
	//
	for(auto& s : context.gfx_context.nation_buttons_allow) {
		if(s.button_element) {
			err.file_name = s.original_file;
			parsers::trigger_building_context t_context{ context, trigger::slot_contents::nation, trigger::slot_contents::nation, trigger::slot_contents::nation };
			ui_defs.gui[s.button_element].data.button.scriptable_enable = make_trigger(s.generator_state, err, t_context);
			ui_defs.gui[s.button_element].data.button.flags |= uint16_t(ui::button_scripting::nation);
		}
	}
	for(auto& s : context.gfx_context.nation_buttons_effect) {
		if(s.button_element) {
			err.file_name = s.original_file;
			parsers::effect_building_context t_context{ context, trigger::slot_contents::nation, trigger::slot_contents::nation, trigger::slot_contents::nation };
			ui_defs.gui[s.button_element].data.button.scriptable_effect = make_effect(s.generator_state, err, t_context);
			ui_defs.gui[s.button_element].data.button.flags |= uint16_t(ui::button_scripting::nation);
		}
	}
	for(auto& s : context.gfx_context.province_buttons_allow) {
		if(s.button_element) {
			err.file_name = s.original_file;
			auto existing_scripting = ui_defs.gui[s.button_element].data.button.get_button_scripting();
			if(existing_scripting == ui::button_scripting::nation) {
				err.accumulated_errors += std::string("Button ") + std::string(to_string_view(ui_defs.gui[s.button_element].name)) + "in " + err.file_name + " has both province and nation scripting set\n";
			} else {
				parsers::trigger_building_context t_context{ context, trigger::slot_contents::province, trigger::slot_contents::province, trigger::slot_contents::nation };
				ui_defs.gui[s.button_element].data.button.scriptable_enable = make_trigger(s.generator_state, err, t_context);
				ui_defs.gui[s.button_element].data.button.flags |= uint16_t(ui::button_scripting::province);
			}
		}
	}
	for(auto& s : context.gfx_context.province_buttons_effect) {
		if(s.button_element) {
			err.file_name = s.original_file;
			auto existing_scripting = ui_defs.gui[s.button_element].data.button.get_button_scripting();
			if(existing_scripting == ui::button_scripting::nation) {
				err.accumulated_errors += std::string("Button ") + std::string(to_string_view(ui_defs.gui[s.button_element].name)) + "in " + err.file_name + " has both province and nation scripting set\n";
			} else {
				parsers::effect_building_context t_context{ context, trigger::slot_contents::province, trigger::slot_contents::province, trigger::slot_contents::nation };
				ui_defs.gui[s.button_element].data.button.scriptable_effect = make_effect(s.generator_state, err, t_context);
				ui_defs.gui[s.button_element].data.button.flags |= uint16_t(ui::button_scripting::province);
			}
		}
	}


	// Sanity checking navies & armies
	for(auto n : world.in_navy) {
		auto p = n.get_navy_location().get_location();
		if(p.id.index() >= province_definitions.first_sea_province.index()) {
			//...
		} else { //land province
			auto pp = world.province_get_port_to(p);
			auto adj = world.get_province_adjacency_by_province_pair(p, pp);
			if(!pp || !adj) {
				err.accumulated_errors += "Navy defined in " + text::produce_simple_string(*this, p.get_name()) + "; but said province isn't connected to a sea province\n";
			}
		}
	}

	for(auto a : world.in_army) {
		auto p = a.get_army_location().get_location();
		if(p.id.index() >= province_definitions.first_sea_province.index()) {
			err.accumulated_errors += "Army defined in " + text::produce_simple_string(*this, p.get_name()) + " which is a sea province\n";
		}
	}

	//sanity flags, but only as a warning
	{
		auto gfx_dir = open_directory(root, NATIVE("gfx"));
		auto flags_dir = open_directory(gfx_dir, NATIVE("flags"));
		for(auto nid : world.in_national_identity) {
			native_string tag_native = simple_fs::win1250_to_native(nations::int_to_tag(nid.get_identifying_int()));
			if(auto f = simple_fs::peek_file(flags_dir, tag_native + NATIVE(".tga")); !f) {
				err.accumulated_warnings += "Flag missing " + simple_fs::native_to_utf8(tag_native) + ".tga\n";
			}
			// TODO: handle max size better
			std::array<bool, 500> has_reported;
			std::fill(has_reported.begin(), has_reported.end(), false);
			for(auto g : world.in_government_type) {
				if(!has_reported[g.get_flag().id.value]) {
					native_string file_str = tag_native;
					file_str += ogl::flag_type_to_name(*this, g.get_flag());
					file_str += NATIVE(".tga");
					if(auto f = simple_fs::peek_file(flags_dir, file_str); !f) {
						err.accumulated_warnings += "Flag missing " + simple_fs::native_to_utf8(file_str) + "\n";
					}
					has_reported[g.get_flag().id.value] = true;
				}
			}
		}
	}

	nations::update_revanchism(*this);
	bool old_game_in_prog = current_scene.game_in_progress;
	current_scene.game_in_progress = true; // Many of the "can_perform_command" functions require the game to be in progress. To avoid any assert trips in presumulation, we set it to be in progress here and reset it later
	fill_unsaved_data(); // we need this to run triggers

	// Clean up and fixup armies and navies
	for(uint32_t i = world.navy_size(); i-- > 0; ) {
		dcon::navy_id n{ dcon::navy_id::value_base_t(i) };
		if(world.navy_is_valid(n)) {
			auto rng = world.navy_get_navy_membership(n);
			if(!world.navy_get_battle_from_navy_battle_participation(n)) {
				if(rng.begin() == rng.end() || !world.navy_get_controller_from_navy_control(n)) {
					world.delete_navy(n);
				}
			}
		}
	}
	for(uint32_t i = world.army_size(); i-- > 0; ) {
		dcon::army_id n{ dcon::army_id::value_base_t(i) };
		auto army_controller = world.army_get_controller_from_army_control(n);
		auto army_location = world.army_get_location_from_army_location(n);
		if(world.army_is_valid(n)) {
			auto rng = world.army_get_army_membership(n);
			if(!world.army_get_battle_from_army_battle_participation(n)) {
				if(rng.begin() == rng.end() || (!world.army_get_controller_from_army_rebel_control(n) && !world.army_get_controller_from_army_control(n))) {
					world.delete_army(n);
				}
				// if the defined army does not have access to its starting location, allow it to move with blackflag
				else if(!province::has_access_to_province(*this, army_controller, army_location)) {
					world.army_set_black_flag(n, true);
				}
				// if the army is defined inside enemy controlled territory, set siege to be in progress
				else if(military::are_enemies(*this, army_controller, world.province_get_nation_from_province_control(army_location))) {
					world.province_set_siege_progress(army_location, 0.01f);
				}
			}

		}
	}

	for(auto n : world.in_nation) {
		auto g = n.get_government_type();
		auto name = nations::int_to_tag(n.get_identity_from_identity_holder().get_identifying_int());
		if(!(n.get_owned_province_count() == 0 || world.government_type_is_valid(g))) {
			err.accumulated_errors += "Government for '" + text::produce_simple_string(*this, text::get_name(*this, n)) + "' (" + name + ") is not valid\n";
		}
	}
	for(auto g : world.in_government_type) {
		for(auto rt : world.in_rebel_type) {
			auto ng = rt.get_government_change(g);
			if(!(!ng || uint32_t(ng.id.index()) < world.government_type_size())) {
				err.accumulated_errors += "Government change for rebel type '" + text::produce_simple_string(*this, rt.get_name()) + "' with government '" + text::produce_simple_string(*this, g.get_name()) + "' is not valid\n";
			}
		}
	}

	// Sanity check for invalid factories in provinces
	for(auto f : context.state.world.in_factory) {
		if(!context.state.world.commodity_get_uses_potentials(f.get_building_type().get_output())) {
			continue;
		}
		auto p = f.get_province_from_factory_location();

		if(f.get_size() > p.get_factory_max_size(f.get_building_type().get_output())) {
			err.accumulated_warnings += "Province" + std::to_string(context.prov_id_to_original_id_map[p].id) + " has state_building of size exceeding its factory_max_size\n";
		}
	}


	demographics::regenerate_from_pop_data_full(*this);
	economy::initialize(*this);
	economy::sanity_check(*this);

	culture::create_initial_ideology_and_issues_distribution(*this);
	demographics::regenerate_from_pop_data_full(*this);

	economy::sanity_check(*this);

	demographics::fixup_state_only_pops<true>(*this);



	nations::update_national_administrative_efficiency(*this);
	nations::update_administrative_efficiency(*this);
	military::regenerate_land_unit_average(*this);
	military::regenerate_ship_scores(*this);
	nations::update_industrial_scores(*this);
	military::update_naval_supply_points(*this);
	economy::update_employment(*this, true, 1.f);
	nations::update_military_scores(*this); // depends on ship score, land unit average

	economy::sanity_check(*this);

	assert(great_nations.size() == 0);

	if(!lua_nation_ranking_function_is_missing) {
		nations::init_rankings_lua(*this);
	}
	if(lua_nation_ranking_function_is_missing) {
		nations::update_rankings(*this);		// depends on industrial score, military scores
		uint32_t greatpowersfound = 0;
		uint32_t i = 0;
		while(greatpowersfound < uint32_t(defines.great_nations_count)) {
			if(i >= nations_by_rank.size()) {
				break;
			}
			if(nations_by_rank[i] && world.overlord_get_ruler(world.nation_get_overlord_as_subject(nations_by_rank[i])) == dcon::nation_id()) {
				great_nations.push_back(great_nation{ sys::date{0}, nations_by_rank[i] });
				world.nation_set_is_great_power(nations_by_rank[i], true);
				greatpowersfound++;
			}
			i++;
		}
	}

	// fix slaves in non-slave owning nations
	for(auto p : world.in_province) {
		culture::fix_slaves_in_province(*this, p.get_nation_from_province_ownership(), p);
	}

	military::update_fastest_units(*this);

	economy::sanity_check(*this);

	economy::sanity_check(*this);

	trade_network::generate_initial_trade_routes(*this);

	economy::sanity_check(*this);
	// Give all existing nations 9 diplo points to start with
	world.execute_serial_over_nation([&](auto nations)
	{
		auto nations_exists = nations::exists(*this, nations);
		world.nation_set_diplomatic_points(nations, ve::select(nations_exists, ve::fp_vector{9.0f}, world.nation_get_diplomatic_points(nations)));
	});

	economy::presimulate(*this);

	ai::identify_focuses(*this);
	ai::initialize_ai_tech_weights(*this);
	// ai::update_ai_research(*this);
	ai::update_influence_priorities(*this);
	ai::update_focuses(*this);
	// Right now we dont need to do any military or logistics related updates on scenario creation, since it won't do anything anyway
	/*logistics::update_supply_routes_daily(*this);


	military::reinforce_regiments(*this);

	concurrency::parallel_invoke(
		[&]() {
			military::recover_land_org(*this);
		},
		[&]() {
			military::recover_naval_org(*this);
		},
		[&]() {
			military::repair_ships(*this);
		}
	);*/

	military::set_initial_leaders(*this);

	province::restore_distances(*this);

	// generate a road for every adjacency

	std::vector<int8_t> visited;
	visited.resize(map_state.map_data.size_x * map_state.map_data.size_y);

	int left_dirty = map_state.map_data.size_x * map_state.map_data.size_y;
	int right_dirty = 0;

	auto encode_ternary = [&](int8_t flag, int8_t dx, int8_t dy) -> int8_t {
		return flag * 9 + dx * 3 + dy;
	};

	auto set_visited = [&](int idx, int8_t movement) {
		visited[idx] = movement;
		left_dirty = std::min(left_dirty, idx);
		right_dirty = std::max(right_dirty, idx);
	};

	auto clear_visited = [&] () {
		memset(&visited[left_dirty], 0, right_dirty - left_dirty * (sizeof(uint8_t)));
	};

	std::vector<pixel_heap_member> pixel_queue{ };


	std::vector<float> terrain_cost{};
	terrain_cost.resize(256);
	terrain_cost[255] = 15.f;

	auto max_cost = 0.f;
	for(int terrain = 0; terrain < 64; terrain++) {
		auto modifier = context.modifier_by_terrain_index[terrain];
		if(modifier) {
			auto& modifier_data = world.modifier_get_province_values(modifier);
			auto move_cost_mod = 0.f;
			for(uint32_t mod_index = 0; mod_index < sys::provincial_modifier_definition::modifier_definition_size; ++mod_index) {
				if(!(modifier_data.offsets[mod_index]))
					break; // no more modifier values

				auto fixed_offset = modifier_data.offsets[mod_index];
				auto modifier_amount = modifier_data.values[mod_index];
				if(fixed_offset == sys::provincial_mod_offsets::movement_cost) {
					move_cost_mod += modifier_amount;
				}
			}
			terrain_cost[terrain] = move_cost_mod;
			if(move_cost_mod > max_cost) {
				max_cost = move_cost_mod;
			}
		} else {
			terrain_cost[terrain] = 1.f;
		}
	}

	// rescale so 1 remains the same while max turns into 10

	for(int terrain = 0; terrain < 64; terrain++) {
		terrain_cost[terrain] = std::max(0.05f, terrain_cost[terrain] + (terrain_cost[terrain] - 1.f) / (max_cost - 1.f) * 10.f);
	}

	auto step_count_hint = 10.f;

	world.for_each_province_adjacency([&](auto adj) {;
		dcon::province_id ignore_sea_land_province = world.province_adjacency_get_blocking_prov(adj);
		// Ignore land province connections if there is blocking prov defined for it (either strait crossing or canal)

		if(!ignore_sea_land_province) {
			if((world.province_adjacency_get_type(adj) & province::border::impassible_bit) == province::border::impassible_bit) {
				map_state.map_data.railroad_starts.push_back(GLint(map_state.map_data.railroad_vertices.size()));
				map_state.map_data.railroad_counts.push_back(0);
				return;
			}
		}

		auto p1 = world.province_adjacency_get_connected_provinces(adj, 0);
		auto p2 = world.province_adjacency_get_connected_provinces(adj, 1);

		//if (p1.index() >= province_definitions.first_sea_province.index()) {
		//	map_state.map_data.railroad_starts.push_back(GLint(map_state.map_data.railroad_vertices.size()));
		//	map_state.map_data.railroad_counts.push_back(0);
		//	return;
		//}
		//if (p2.index() >= province_definitions.first_sea_province.index()) {
		//	map_state.map_data.railroad_starts.push_back(GLint(map_state.map_data.railroad_vertices.size()));
		//	map_state.map_data.railroad_counts.push_back(0);
		//	return;
		//}
		bool sea_route = false;
		if(
			p2.index() >= province_definitions.first_sea_province.index()
			|| p1.index() >= province_definitions.first_sea_province.index()
		) {
			sea_route = true;
		}


		auto mid_point_1 = world.province_get_mid_point(p1);
		auto mid_point_2 = world.province_get_mid_point(p2);

		auto mid_point_1_b = world.province_get_mid_point_b(p1);
		auto mid_point_2_b = world.province_get_mid_point_b(p2);

		auto dist_y = abs(mid_point_2.y - mid_point_1.y);
		auto dist_x = std::min(
			abs(mid_point_2.x - mid_point_1.x),
			std::min(
				abs(mid_point_2.x - mid_point_1.x + map_state.map_data.size_x),
				abs(mid_point_2.x - mid_point_1.x - map_state.map_data.size_x)
			)
		);

		//auto base_step_x = 

		//auto base_step =

		uint8_t speed_direction = 0;
		uint8_t speed_value = 1;

		auto start_x = (int)mid_point_1.x;
		auto start_y = (int)mid_point_1.y;
		auto start_idx = start_x + start_y * map_state.map_data.size_x;

		auto end_x = (int)mid_point_2.x;
		auto end_y = (int)mid_point_2.y;
		auto end_idx = end_x + end_y * map_state.map_data.size_x;

		{
			pixel_queue.clear();
			pixel_heap_member pixel_start { start_x, start_y, 0.f, 0.f, 0, 0, 0  };
			pixel_queue.emplace_back(pixel_start);
		}

		visited[start_idx] = encode_ternary(1, 0, 0);


		auto handle_next = [&](int x, int y, int next_x, int next_y, float base_distance, int8_t direction, int8_t dx, int8_t dy, uint8_t speed, float prev_dist) {
			auto next_idx = next_x + next_y * map_state.map_data.size_x;
			auto local_idx = x + y * map_state.map_data.size_x;
			if(!visited[next_idx]) {
				for(int i = 1; i <= (int)speed; i++) {
					auto nx = x + dx * i;
					auto ny = y + dy * i;
					auto idx_to_set = nx + ny * map_state.map_data.size_x;
					set_visited(idx_to_set, direction);
				}

				set_visited(next_idx, direction);
				auto local_terrain = map_state.map_data.terrain_id_map[next_idx];
				auto modifier = context.modifier_by_terrain_index[local_terrain];
				auto& modifier_data = world.modifier_get_province_values(modifier);
				auto move_cost_mod = terrain_cost[local_terrain];
				dcon::province_id local_province = province::from_map_id(map_state.map_data.province_id_map[local_idx]);
				dcon::province_id next_province = province::from_map_id(map_state.map_data.province_id_map[next_idx]);
				bool apply_malus = true;
				if(ignore_sea_land_province) {
					apply_malus = (ignore_sea_land_province != local_province) && (ignore_sea_land_province != next_province);
				}

				if(sea_route) {
					if(local_terrain != 255 && apply_malus) {
						move_cost_mod = 100.f;
					} else {
						move_cost_mod = 1.f;
					}
				}
				if(apply_malus) {
					if(local_province != p1 && local_province != p2) {
						move_cost_mod = move_cost_mod * 2.f;
					}
					if(next_province != p1 && next_province != p2) {
						move_cost_mod = move_cost_mod * 2.f;
					}
				}

				auto next_distance = prev_dist + base_distance * std::max(0.05f, (move_cost_mod * 20.f));
				auto scaled_x = (float)next_x / (float)map_state.map_data.size_x;
				auto scaled_y = (float)next_y / (float)map_state.map_data.size_y;

				glm::vec3 new_world_pos;
				float angle_x = 2 * scaled_x * math::pi;
				new_world_pos.x = math::cos(angle_x);
				new_world_pos.y = math::sin(angle_x);

				float angle_y = scaled_y * math::pi;
				new_world_pos.x *= math::sin(angle_y);
				new_world_pos.y *= math::sin(angle_y);
				new_world_pos.z = math::cos(angle_y);

				auto local_heur = glm::distance(mid_point_2_b, new_world_pos) * 100.f;

				pixel_heap_member to_add { next_x, next_y, next_distance, local_heur, dx, dy, uint8_t(std::min((int)speed, 20)) };
				pixel_queue.push_back(to_add);
				std::push_heap(pixel_queue.begin(), pixel_queue.end(), std::greater<>{});
			}
		};

		while(true) {
			// eliminate hopeless pixels
			if(pixel_queue.size() >= 200) {
				auto best_heuristic = pixel_queue[0].heur;
				auto worst_heuristic = pixel_queue[0].heur;
				for(size_t i = 0; i < pixel_queue.size(); i++) {
					if(pixel_queue[i].heur > worst_heuristic) {
						worst_heuristic = pixel_queue[i].heur;
					}
					if(pixel_queue[i].heur < best_heuristic) {
						best_heuristic = pixel_queue[i].heur;
					}
				}
				auto cutout = 0.25f * worst_heuristic + 0.75f * best_heuristic;

				for(int i = (int)pixel_queue.size() - 1; i >= 0; i--) {
					if(pixel_queue[i].heur > cutout){
						pixel_queue.erase(pixel_queue.begin() + i);
					}
				}
				std::make_heap(pixel_queue.begin(), pixel_queue.end());
			}

			auto best = pixel_queue[0];
			std::pop_heap(pixel_queue.begin(), pixel_queue.end(), std::greater<>{});
			pixel_queue.pop_back();

			auto x = best.x;
			auto y = best.y;
			auto actual_distance = best.dist;
			auto idx = best.x + best.y * map_state.map_data.size_x;

			for(int8_t dx = -1; dx <= 1; dx++) {
				for(int8_t dy = -1; dy <= 1; dy++) {
					if(dx == 0 && dy == 0) {
						continue;
					}
					if(best.speed > 2 && dx * best.dx + dy * best.dy <= 0 && best.heur > 1.f) {
						continue;
					}
					auto dir = encode_ternary(0, dx, dy);
					// make additional "grid skipping" attempt which is supposedly faster
					/*
					if(best.dx == dx && best.dy == dy && best.heur > 1.f) {
						uint8_t next_speed = best.speed +1;
						if(next_speed > 10) {
							next_speed = 10;
						}
						auto next_x = x + dx * next_speed;
						auto next_y = y + dy * next_speed;
						if(next_y < 0 || next_y >= (int)map_state.map_data.size_y) {
							continue;
						}
						next_x = (next_x + (int)map_state.map_data.size_x) % (int)map_state.map_data.size_x;
						handle_next(x, y, next_x, next_y, math::sqrt((float)(dx * dx + dy * dy)) * next_speed, dir, dx, dy, next_speed, actual_distance);
					}
					*/
					{
						auto next_x = x + dx;
						auto next_y = y + dy;
						if(next_y < 0 || next_y >= (int)map_state.map_data.size_y) {
							continue;
						}
						next_x = (next_x + (int)map_state.map_data.size_x) % (int)map_state.map_data.size_x;
						handle_next(x, y, next_x, next_y, math::sqrt((float)(dx * dx + dy * dy)), dir, dx, dy, 1, actual_distance);
					}
				}
			}

			if(visited[end_idx]) {
				break;
			}
		}

		map_state.map_data.railroad_starts.push_back(GLint(map_state.map_data.railroad_vertices.size()));
		float distance = 0.f;
		float prev_distance = 0.f;

		int step = 0;

		glm::vec2 current_pos{ end_x, end_y };
		glm::vec2 temp_prev = current_pos;


		while(end_idx != start_idx && (int)(end_idx) >= 0) {

			auto y = end_idx / map_state.map_data.size_x;
			auto x = end_idx - y * map_state.map_data.size_x;

			auto encoded_shift = (int)(visited[end_idx]);

			auto dy = (encoded_shift + 9) % 3;
			if (dy == 2) dy = -1;
			auto dx = (encoded_shift - dy) / 3;

			auto next_x = x - dx;
			auto next_y = y - dy;

			auto next_idx = next_x + next_y * map_state.map_data.size_x;

			if(step % 3 != 0 && next_idx != end_idx && step != 0) {
				step++;
				end_idx = next_idx;
				continue;
			}
			step++;

			auto ny = next_idx / map_state.map_data.size_x;
			auto nx = next_idx - ny * map_state.map_data.size_x;
			glm::vec2 next_vec { nx, ny };
			glm::vec2 next_pos = put_in_local(next_vec, current_pos, float(map_state.map_data.size_x));
			glm::vec2 prev_perpendicular = glm::normalize(next_pos - current_pos);

			auto start_normal = glm::vec2(-prev_perpendicular.y, prev_perpendicular.x);
			auto norm_pos = current_pos / glm::vec2(map_state.map_data.size_x, map_state.map_data.size_y);
			auto norm_next = next_pos / glm::vec2(map_state.map_data.size_x, map_state.map_data.size_y);

			prev_distance = distance;
			distance += glm::length(next_pos - current_pos) / float(map_state.map_data.size_y);

			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_pos, +start_normal, 0.0f, prev_distance });//C
			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_pos, -start_normal, 1.0f, prev_distance });//D

			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_next, +start_normal, 0.0f, distance });
			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_next, -start_normal, 1.0f, distance });

			assert(norm_pos != norm_next);

			end_idx = next_idx;
			temp_prev = current_pos;
			current_pos = next_pos;
		}

		glm::vec2 next_pos = put_in_local(mid_point_1, current_pos, float(map_state.map_data.size_x));
		prev_distance = distance;
		distance += glm::length(next_pos - current_pos) / float(map_state.map_data.size_y);

		if(mid_point_1 != current_pos) {
			glm::vec2 prev_perpendicular = glm::normalize(mid_point_1 - current_pos);
			auto start_normal = glm::vec2(-prev_perpendicular.y, prev_perpendicular.x);
			auto norm_pos = current_pos / glm::vec2(map_state.map_data.size_x, map_state.map_data.size_y);
			auto norm_next = next_pos / glm::vec2(map_state.map_data.size_x, map_state.map_data.size_y);

			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_pos, +start_normal, 0.0f, prev_distance });//C
			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_pos, -start_normal, 1.0f, prev_distance });//D
			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_next, +start_normal, 0.0f, distance });
			map_state.map_data.railroad_vertices.emplace_back(map::textured_line_vertex{ norm_next, -start_normal, 1.0f, distance });
		}
		
		map_state.map_data.railroad_counts.push_back(GLsizei(map_state.map_data.railroad_vertices.size() - map_state.map_data.railroad_starts.back()));

		clear_visited();
	});


	// run pending triggers and effects
	for(auto pending_decision : pending_decisions) {
		dcon::nation_id n = pending_decision.first;
		dcon::decision_id d = pending_decision.second;
		if(auto e = world.decision_get_effect(d); e)
			effect::execute(*this, e, trigger::to_generic(n), trigger::to_generic(n), 0, uint32_t(current_date.value), uint32_t(n.index() << 4 ^ d.index()));
	}

	current_scene.game_in_progress = old_game_in_prog;
}

void state::clear_unsaved_data() {

	/*unit_names.clear();
	unit_names_indices.clear();
	local_player_nation = dcon::nation_id{ };
	current_date = sys::date();
	game_seed = 0;
	current_crisis_state = crisis_state::inactive;
	crisis_participants.clear();
	crisis_temperature = 0;
	primary_crisis_attacker = dcon::nation_id{ };
	primary_crisis_defender = dcon::nation_id{ };
	crisis_state_instance = dcon::state_instance_id{ };
	crisis_last_checked_gp = 0;
	crisis_war = dcon::war_id{ };
	last_crisis_end_date = sys::date();
	crisis_defender_wargoals.clear();
	crisis_attacker_wargoals.clear();
	inflation = 0;
	great_nations.clear();
	pending_n_event.clear();
	pending_f_n_event.clear();
	pending_p_event.clear();
	pending_f_p_event.clear();*/
	/*pending_messages.
	player_data_cache
	future_n_event
	future_p_event*/


	// Set flags to update stuff as we are about to flush most of the cached data
	adjacency_data_out_of_date = true;
	national_cached_values_out_of_date = true;
	diplomatic_cached_values_out_of_date = true;
	trade_route_cached_values_out_of_date = true;

	auto reload_protected_record = world.make_serialize_record_store_reload_protected_state();
	auto save_record = world.make_serialize_record_store_save();
	auto final_record = world.make_serialize_record_store_scenario();
	combine_load_records(final_record, save_record);
	combine_load_records(final_record, reload_protected_record);
	dcon::reset_data(world, final_record);

}

void state::push_log_message(std::string&& str) {
	pending_log_messages.try_enqueue(std::move(str));
}
void state::push_log_message(const std::string& str) {
	pending_log_messages.try_enqueue(str);
}
void state::flush_pending_log_messages() {
	std::string msg;
	while(pending_log_messages.try_dequeue(msg)) {
#ifdef _WIN32
		OutputDebugStringA(msg.c_str());
		OutputDebugStringA("\n");
#else
		std::clog << msg + "\n";
#endif

		auto folder = simple_fs::get_or_create_data_dumps_directory();
		msg += "\n";
		simple_fs::append_file(
				folder,
				NATIVE("console_log.txt"),
				msg.c_str(),
				uint32_t(msg.size())
		);
	}
}

void state::preload() {

	adjacency_data_out_of_date = true;
	for(auto si : world.in_state_instance) {
		si.set_naval_base_is_taken(false);
		//si.set_capital(dcon::province_id{});
	}
	for(auto n : world.in_nation) {
		n.set_combined_issue_rules(0);
		n.set_is_at_war(false);
		n.set_allies_count(0);
		n.set_vassals_count(0);
		n.set_substates_count(0);
		n.set_administrative_efficiency(0.0f);
		n.set_is_target_of_some_cb(false);
		n.set_in_sphere_of(dcon::nation_id{});
		n.set_is_player_controlled(false);
		n.set_is_great_power(false);
		n.set_is_colonial_nation(false);
		n.set_has_flash_point_state(false);
		n.set_ai_is_threatened(false);
		n.set_ai_home_port(dcon::province_id{});
	}
	for(auto p : world.in_pop) {
		pop_demographics::set_social_reform_desire(*this, p, 0.0f);
		pop_demographics::set_political_reform_desire(*this, p, 0.0f);
		p.set_is_primary_or_accepted_culture(false);
	}
	for(auto p : world.in_province) {
		p.set_state_membership(dcon::state_instance_id{});
		p.set_is_owner_core(false);
		p.set_is_blockaded(false);
	}
	for(auto m : world.in_movement) {
		m.set_pop_support(0.0f);
		m.set_radicalism(0.0f);
	}
}

void state::on_scenario_load() {

	// update map of gamerules. No gamerules or gamerule options should be added after scenario load, as they themselves are scenario data. The only thing that may change is the active gamerule option
	for(auto gamerule : world.in_gamerule) {
		if(gamerule.is_valid()) {
			gamerules_map.insert_or_assign(text::produce_simple_string(*this, gamerule.get_name()), gamerule.id);
			const auto& gamerule_options = world.gamerule_get_options(gamerule);
			auto gamerule_option_count = world.gamerule_get_settings_count(gamerule);
			for(uint8_t option_id = 0; option_id < gamerule_option_count; option_id++) {
				gamerule_options_map.insert_or_assign(text::produce_simple_string(*this, gamerule_options[option_id].name), option_id);

			}
		}
	}

	world.pop_type_resize_issues_fns(world.issue_option_size());
	world.pop_type_resize_ideology_fns(world.ideology_size());
	world.pop_type_resize_promotion_fns(world.pop_type_size());

	ui_state.rebel_flags.resize(world.ideology_size(), 0);

	// Lua init. Save lua ui environment for later when UI is available

	lua_alice_api::set_state(this);
	lua_alice_api::setup_gameloop_environment(*this);
	lua_alice_api::setup_trade_goods_enumeration(*this);
	lua_alice_api::setup_nation_flag_enumeration(*this);
	// populate the table with scripted functions from lua_combined_script (read during scenario generation). Do ui script later when UI is available
	{
		int status;
		status = luaL_dostring(lua_game_loop_environment, lua_combined_script.c_str());
		if(status) {
#ifdef _WIN32
			OutputDebugStringA(lua_tostring(lua_game_loop_environment, -1));
#endif
			lua_settop(lua_game_loop_environment, 0);
			std::abort();
		}
		status = luaL_dostring(lua_game_loop_environment, lua_game_loop_script.c_str());
		if(status) {
#ifdef _WIN32
			OutputDebugStringA(lua_tostring(lua_game_loop_environment, -1));
#endif
			lua_settop(lua_game_loop_environment, 0);
			std::abort();
		}
	}

	if(network_mode != network_mode_type::single_player)
		return;

	//
	// compile functions using llvm when available
	//
#ifdef USE_LLVM

	std::thread dispatch{ [&]() {
	jit_environment = std::make_unique<fif::environment>();

	int32_t error_count = 0;
	std::string error_list;
	jit_environment->report_error = [&](std::string_view s) {
		console_command_error += std::string("?R ERROR: ") + std::string(s) + "?W\\n";
		};
	fif::common_fif_environment(*this, *jit_environment);


	fif::interpreter_stack values{ };

	//AllocConsole();
	//freopen("CONOUT$", "w", stdout);
	//freopen("CONOUT$", "w", stderr);

	for(auto p : world.in_pop_type) {
		for(auto i : world.in_issue_option) {
			auto mkey = world.pop_type_get_issues(p, i);
			std::string base_name = "pi" + std::to_string(p.id.index()) + "_" + std::to_string(i.id.index());
			if(mkey) {
				std::string fn_str = ": " + base_name + "internal >pop_id dup " + fif_trigger::multiplicative_modifier(*this, mkey) + " drop drop r> ; ";
				fn_str += ":export " + base_name + "ext" + " i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			} else {
				std::string fn_str = ": " + base_name + "internal" + " drop 0.0 ; ";
				fn_str += ":export " + base_name + "ext" + " i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			}
		}

		for(auto id : world.in_ideology) {
			auto mkey = world.pop_type_get_ideology(p, id);
			std::string base_name = "pid" + std::to_string(p.id.index()) + "_" + std::to_string(id.id.index());
			if(mkey) {
				std::string fn_str = ": " + base_name + "internal >pop_id dup " + fif_trigger::multiplicative_modifier(*this, mkey) + " drop drop r> ; ";
				fn_str += ":export " + base_name + "ext" + " i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			} else {
				std::string fn_str = ": " + base_name + "internal" + " drop 0.0 ; ";
				fn_str += ":export " + base_name + "ext" + " i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			}
		}

		for(auto t : world.in_pop_type) {
			auto mkey = world.pop_type_get_promotion(p, t);
			std::string base_name = "pp" + std::to_string(p.id.index()) + "_" + std::to_string(t.id.index());
			if(mkey) {
				std::string fn_str = ": " + base_name + "internal >pop_id dup " + fif_trigger::additive_modifier(*this, mkey) + " drop drop r> ; ";
				fn_str += ":export " + base_name + "ext" + " i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			}
		}

		{
			auto mkey = world.pop_type_get_migration_target(p);
			std::string base_name = "pmt" + std::to_string(p.id.index());
			if(mkey) {
				std::string fn_str = ": " + base_name + "internal swap >pop_id swap >province_id " + fif_trigger::multiplicative_modifier(*this, mkey) + " drop drop r> ; ";
				fn_str += ":export " + base_name + "ext" + " i32 i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			}
		}
		{
			auto mkey = world.pop_type_get_country_migration_target(p);
			std::string base_name = "pcmt" + std::to_string(p.id.index());
			if(mkey) {
				std::string fn_str = ": " + base_name + "internal swap >pop_id swap >nation_id " + fif_trigger::multiplicative_modifier(*this, mkey) + " drop drop r> ; ";
				fn_str += ":export " + base_name + "ext" + " i32 i32 " + base_name + "internal ; ";
				fif::run_fif_interpreter(*jit_environment, fn_str, values);
			}
		}
	}
	{
		std::string fn_str = ": promote_internal >pop_id dup " + fif_trigger::additive_modifier(*this, culture_definitions.promotion_chance) + " drop drop r> ; ";
		fn_str += ":export promote_ext i32 promote_internal ; ";
		fif::run_fif_interpreter(*jit_environment, fn_str, values);
	}
	{
		std::string fn_str = ": demote_internal >pop_id dup " + fif_trigger::additive_modifier(*this, culture_definitions.demotion_chance) + " drop drop r> ; ";
		fn_str += ":export demote_ext i32 demote_internal ; ";
		fif::run_fif_interpreter(*jit_environment, fn_str, values);
	}

	fif::perform_jit(*jit_environment);

	//
	// load exported fns
	//
	for(auto p : world.in_pop_type) {
		for(auto i : world.in_issue_option) {
			std::string name = "pi" + std::to_string(p.id.index()) + "_" + std::to_string(i.id.index()) + "ext";

			LLVMOrcExecutorAddress bare_address = 0;
			auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, name.c_str());

			if(error) {
				auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
				OutputDebugStringA(msg);
				OutputDebugStringA("\n");
#endif
				LLVMDisposeErrorMessage(msg);
			} else {
				assert(bare_address != 0);
				world.pop_type_set_issues_fns(p, i, bare_address);
			}
		}
		for(auto id : world.in_ideology) {
			std::string name = "pid" + std::to_string(p.id.index()) + "_" + std::to_string(id.id.index()) + "ext";

			LLVMOrcExecutorAddress bare_address = 0;
			auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, name.c_str());

			if(error) {
				auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
				OutputDebugStringA(msg);
				OutputDebugStringA("\n");
#endif
				LLVMDisposeErrorMessage(msg);
			} else {
				assert(bare_address != 0);
				world.pop_type_set_ideology_fns(p, id, bare_address);
			}
		}
		for(auto t : world.in_pop_type) {
			if(world.pop_type_get_promotion(p, t)) {
				std::string name = "pp" + std::to_string(p.id.index()) + "_" + std::to_string(t.id.index()) + "ext";

				LLVMOrcExecutorAddress bare_address = 0;
				auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, name.c_str());

				if(error) {
					auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
					OutputDebugStringA(msg);
					OutputDebugStringA("\n");
#endif
					LLVMDisposeErrorMessage(msg);
				} else {
					assert(bare_address != 0);
					world.pop_type_set_promotion_fns(p, t, bare_address);
				}
			}
		}

		{
			auto mkey = world.pop_type_get_migration_target(p);
			if(mkey) {
				std::string base_name = "pmt" + std::to_string(p.id.index()) + "ext";
				LLVMOrcExecutorAddress bare_address = 0;
				auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, base_name.c_str());

				if(error) {
					auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
					OutputDebugStringA(msg);
					OutputDebugStringA("\n");
#endif
					LLVMDisposeErrorMessage(msg);
				} else {
					assert(bare_address != 0);
					world.pop_type_set_migration_target_fn(p, bare_address);
				}
			}
		}
		{
			auto mkey = world.pop_type_get_country_migration_target(p);
			if(mkey) {
				std::string base_name = "pcmt" + std::to_string(p.id.index()) + "ext";
				LLVMOrcExecutorAddress bare_address = 0;
				auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, base_name.c_str());

				if(error) {
					auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
					OutputDebugStringA(msg);
					OutputDebugStringA("\n");
#endif
					LLVMDisposeErrorMessage(msg);
				} else {
					assert(bare_address != 0);
					world.pop_type_set_country_migration_target_fn(p, bare_address);
				}
			}
		}
	}

	{
		LLVMOrcExecutorAddress bare_address = 0;
		auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, "promote_ext");

		if(error) {
			auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
			OutputDebugStringA(msg);
			OutputDebugStringA("\n");
#endif
			LLVMDisposeErrorMessage(msg);
		} else {
			assert(bare_address != 0);
			culture_definitions.promotion_chance_fn = bare_address;
		}
	}
	{
		LLVMOrcExecutorAddress bare_address = 0;
		auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, "demote_ext");

		if(error) {
			auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
			OutputDebugStringA(msg);
			OutputDebugStringA("\n");
#endif
			LLVMDisposeErrorMessage(msg);
		} else {
			assert(bare_address != 0);
			culture_definitions.demotion_chance_fn = bare_address;
		}
	}

	//
	// set global values
	//
	{
		LLVMOrcExecutorAddress bare_address = 0;
		auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, "set_container");

		if(error) {
			auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
			OutputDebugStringA(msg);
			OutputDebugStringA("\n");
#endif
			LLVMDisposeErrorMessage(msg);
		} else {
			assert(bare_address != 0);
			using ftype = void(*)(void*);
			ftype fn = (ftype)bare_address;
			fn(&world);
		}
	}
	{
		LLVMOrcExecutorAddress bare_address = 0;
		auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, "set_vector_storage");

		if(error) {
			auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
			OutputDebugStringA(msg);
			OutputDebugStringA("\n");
#endif
			LLVMDisposeErrorMessage(msg);
		} else {
			assert(bare_address != 0);
			using ftype = void(*)(void*);
			ftype fn = (ftype)bare_address;
			fn(dcon::shared_backing_storage.allocation);
		}
	}
	{
		LLVMOrcExecutorAddress bare_address = 0;
		auto error = LLVMOrcLLJITLookup(jit_environment->llvm_jit, &bare_address, "set_state");

		if(error) {
			auto msg = LLVMGetErrorMessage(error);
#ifdef _WIN32
			OutputDebugStringA(msg);
			OutputDebugStringA("\n");
#endif
			LLVMDisposeErrorMessage(msg);
		} else {
			assert(bare_address != 0);
			using ftype = void(*)(void*);
			ftype fn = (ftype)bare_address;
			fn(this);
		}
	}
	//
	// END set global values
	//
	} };

	dispatch.detach();
#endif

}

void state::fill_unsaved_data() { // reconstructs derived values that are not directly saved after a save has been loaded
	// reset ui gamerule settings to match the actual setting of the save
	gamerule::restore_gamerule_ui_settings(*this);
	great_nations.reserve(int32_t(defines.great_nations_count));


	world.nation_resize_modifier_values(sys::national_mod_offsets::count);
	world.nation_resize_rgo_goods_output(world.commodity_size());
	world.nation_resize_factory_goods_output(world.commodity_size());
	world.nation_resize_factory_goods_throughput(world.commodity_size());
	world.nation_resize_rgo_size(world.commodity_size());
	world.nation_resize_unlocked_commodities(world.commodity_size());
	world.nation_resize_rebel_org_modifier(world.rebel_type_size());
	world.nation_resize_active_unit(uint32_t(military_definitions.unit_base_definitions.size()));
	world.nation_resize_active_crime(uint32_t(culture_definitions.crimes.size()));
	world.nation_resize_active_building(world.factory_type_size());
	world.nation_resize_unit_stats(uint32_t(military_definitions.unit_base_definitions.size()));
	world.nation_resize_max_building_level(economy::max_building_types);

	world.province_resize_modifier_values(provincial_mod_offsets::count);

	world.nation_resize_demographics(demographics::size(*this));
	world.state_instance_resize_demographics(demographics::size(*this));
	world.province_resize_demographics(demographics::size(*this));
	world.nation_resize_demographics_alt(demographics::size(*this));
	world.state_instance_resize_demographics_alt(demographics::size(*this));
	world.province_resize_demographics_alt(demographics::size(*this));

	world.market_resize_commodity_float_buffer_1(world.commodity_size());

	world.nation_resize_commodity_float_buffer_1(world.commodity_size());
	world.nation_resize_commodity_float_buffer_2(world.commodity_size());
	world.nation_resize_commodity_float_buffer_3(world.commodity_size());
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_1(world.unit_supply_and_build_commodity_size());
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_2(world.unit_supply_and_build_commodity_size());
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_3(world.unit_supply_and_build_commodity_size());
	world.nation_resize_unit_supply_and_build_commodity_float_buffer_4(world.unit_supply_and_build_commodity_size());

	world.nation_resize_is_at_war_with(world.nation_size());
	world.nation_resize_has_military_access_from(world.nation_size());
	world.nation_resize_is_on_same_side_in_war_with(world.nation_size());
	world.nation_resize_is_in_common_war_with(world.nation_size());

	world.army_resize_unit_build_commodity_float_buffer_1(world.unit_build_commodity_size());
	world.army_resize_unit_build_commodity_float_buffer_2(world.unit_build_commodity_size());
	world.army_resize_unit_supply_commodity_float_buffer_1(world.unit_supply_commodity_size());
	world.army_resize_unit_supply_commodity_float_buffer_2(world.unit_supply_commodity_size());

	world.navy_resize_unit_build_commodity_float_buffer_1(world.unit_build_commodity_size());
	world.navy_resize_unit_build_commodity_float_buffer_2(world.unit_build_commodity_size());
	world.navy_resize_unit_supply_commodity_float_buffer_1(world.unit_supply_commodity_size());
	world.navy_resize_unit_supply_commodity_float_buffer_2(world.unit_supply_commodity_size());

	province::restore_distances(*this);

	world.for_each_nation([&](dcon::nation_id id) { politics::update_displayed_identity(*this, id); });

	nations_by_rank.resize(2000); // TODO: take this value directly from the data container: max number of nations
	nations_by_industrial_score.resize(2000);
	nations_by_military_score.resize(2000);
	crisis_attacker_wargoals.resize(2000);
	crisis_defender_wargoals.resize(2000);
	nations_by_prestige_score.resize(2000);
	crisis_participants.resize(2000);

	world.for_each_province([&](auto pid){
		map_state.map_data.province_to_edges[pid.value] = { };
		map_state.map_data.province_to_province_border[pid.value] = {};
	});

	for(size_t i = 0; i < map_state.map_data.border_edges.size(); i++) {
		auto& item = map_state.map_data.border_edges[i];
		map_state.map_data.province_to_edges[item.associated_province.value].push_back(i);
	}


	for(size_t i = 0; i < map_state.map_data.province_border_starts.size(); i++) {
		auto& start = map_state.map_data.province_border_starts[i];
		auto& item = map_state.map_data.province_border_vertices[start];
		auto prov = province::from_map_id(item.province_index);
		if(prov) {
			map_state.map_data.province_to_province_border[prov.value].push_back(i);
		}
	}

	world.for_each_issue([&](dcon::issue_id id) {
		for(auto& opt : world.issue_get_options(id)) {
			if(opt) {
				world.issue_option_set_parent_issue(opt, id);
			}
		}
	});
	world.for_each_reform([&](dcon::reform_id id) {
		for(auto& opt : world.reform_get_options(id)) {
			if(opt) {
				world.reform_option_set_parent_reform(opt, id);
			}
		}
	});
	for(auto i : culture_definitions.party_issues) {
		world.issue_set_issue_type(i, uint8_t(culture::issue_type::party));
	}
	for(auto i : culture_definitions.military_issues) {
		world.reform_set_reform_type(i, uint8_t(culture::issue_type::military));
	}
	for(auto i : culture_definitions.economic_issues) {
		world.reform_set_reform_type(i, uint8_t(culture::issue_type::economic));
	}
	for(auto i : culture_definitions.social_issues) {
		world.issue_set_issue_type(i, uint8_t(culture::issue_type::social));
	}
	for(auto i : culture_definitions.political_issues) {
		world.issue_set_issue_type(i, uint8_t(culture::issue_type::political));
	}



	military::reset_unit_stats(*this);
	culture::clear_existing_tech_effects(*this);
	culture::repopulate_technology_effects(*this);
	culture::repopulate_invention_effects(*this);
	military::apply_base_unit_stat_modifiers(*this);

	for(uint8_t idx = 0; idx < map::national_groups_count; idx++) {
		map_state.map_data.national_group_is_clean[idx] = false;
	}
	province::restore_unsaved_values(*this);
	province::update_connected_regions(*this);


	culture::update_all_nations_issue_rules(*this);
	culture::restore_unsaved_values(*this);
	nations::restore_state_instances(*this);
	demographics::regenerate_from_pop_data_full(*this);
	demographics::alt_regenerate_from_pop_data_full(*this);

	sys::repopulate_modifier_effects(*this);
	military::restore_unsaved_values(*this);
	nations::restore_unsaved_values(*this);

	pop_demographics::regenerate_is_primary_or_accepted(*this);

	nations::update_national_administrative_efficiency(*this);
	rebel::update_movement_values(*this);

	economy::regenerate_unsaved_values(*this);

	military::regenerate_land_unit_average(*this);
	military::regenerate_ship_scores(*this);
	nations::update_industrial_scores(*this);
	nations::update_military_scores(*this);
	if(!lua_nation_ranking_function_is_missing) {
		nations::update_rankings_lua(*this);
	}
	if(lua_nation_ranking_function_is_missing) {
		nations::update_rankings(*this);
	}
	nations::update_ui_rankings(*this);

	nations::monthly_flashpoint_update(*this);

	logistics::regenerate_unsaved_values(*this);

	//
	// clear any pending messages from previously loaded saves
	//

	new_n_event.~SPSCQueue();
	new (&new_n_event) rigtorp::SPSCQueue<event::pending_human_n_event>(1024);
	new_f_n_event.~SPSCQueue();
	new (&new_f_n_event) rigtorp::SPSCQueue<event::pending_human_f_n_event>(1024);
	new_p_event.~SPSCQueue();
	new (&new_p_event) rigtorp::SPSCQueue<event::pending_human_p_event>(1024);
	new_f_p_event.~SPSCQueue();
	new (&new_f_p_event) rigtorp::SPSCQueue<event::pending_human_f_p_event>(1024);

	new_requests.~SPSCQueue();
	new (&new_requests) rigtorp::SPSCQueue<diplomatic_message::message>(256);


	if(local_player_nation) {
		world.nation_set_is_player_controlled(local_player_nation, true);
		// reshow pending events, messages, etc
		for(auto const& e : pending_n_event) {
			if(e.n == local_player_nation) {
				auto auto_choice = world.national_event_get_auto_choice(e.e);
				if(auto_choice == 0)
					auto b = new_n_event.try_push(e);
				else
					command::make_event_choice(*this, e, uint8_t(auto_choice - 1));
			}
		}
		for(auto const& e : pending_f_n_event) {
			if(e.n == local_player_nation) {
				auto auto_choice = world.free_national_event_get_auto_choice(e.e);
				if(auto_choice == 0)
					auto b = new_f_n_event.try_push(e);
				else
					command::make_event_choice(*this, e, uint8_t(auto_choice - 1));
			}
		}
		for(auto const& e : pending_p_event) {
			if(world.province_get_nation_from_province_ownership(e.p) == local_player_nation) {
				auto auto_choice = world.provincial_event_get_auto_choice(e.e);
				if(auto_choice == 0)
					auto b = new_p_event.try_push(e);
				else
					command::make_event_choice(*this, e, uint8_t(auto_choice - 1));
			}
		}
		for(auto const& e : pending_f_p_event) {
			if(world.province_get_nation_from_province_ownership(e.p) == local_player_nation) {
				auto auto_choice = world.free_provincial_event_get_auto_choice(e.e);
				if(auto_choice == 0)
					auto b = new_f_p_event.try_push(e);
				else
					command::make_event_choice(*this, e, uint8_t(auto_choice - 1));
			}
		}
		for(auto const& m : pending_messages) {
			if(m.to == local_player_nation && m.type != diplomatic_message::type::none) {
				auto b = new_requests.try_push(m);
			}
		}
	}
	ui_date = current_date;

	//copy current day's data to the alt store


	province::update_cached_values(*this);
	nations::update_cached_values(*this);

	ai::identify_focuses(*this);
	ai::initialize_ai_tech_weights(*this);
	ai::update_ai_general_status(*this);
	ai::refresh_home_ports(*this);

#ifndef NDEBUG
	/*for(auto p : world.in_pop) {
		float total = 0.0f;
		for(auto i : world.in_ideology) {
			auto val = pop_demographics::get_demo(*this, p, pop_demographics::to_key(*this, i));
			if(0.0 <= val && val <= 1.0f) {
				total += val;
			} else {
				pop_demographics::set_demo(*this, p.id, pop_demographics::to_key(*this, i), 0.0f);
			}
		}
		if(total > 0.0f) {
			for(auto i : world.in_ideology) {
				auto val = pop_demographics::get_demo(*this, p, pop_demographics::to_key(*this, i));
				pop_demographics::set_demo(*this, p.id, pop_demographics::to_key(*this, i), val / total);
			}
		}
	}
	military::run_gc(*this);
	for(auto a : world.in_army) {
		if(a.get_arrival_time() && a.get_arrival_time() <= current_date) {
			a.set_arrival_time(current_date + 1);
		}
	}
	for(auto a : world.in_navy) {
		if(a.get_arrival_time() && a.get_arrival_time() <= current_date) {
			a.set_arrival_time(current_date + 1);
		}
	}
	for(auto shp : world.in_ship) {
		assert(shp.get_navy_from_navy_membership());
		assert(shp.get_type());
	}
	std::vector<dcon::ship_id> sin_battle;
	for(auto b : world.in_naval_battle) {
		for(auto slot : b.get_slots()) {
			if((slot.flags & military::ship_in_battle::mode_mask) != military::ship_in_battle::mode_retreated
				&& (slot.flags & military::ship_in_battle::mode_mask) != military::ship_in_battle::mode_sunk) {

				assert(world.ship_is_valid(slot.ship));
				auto it = std::find(sin_battle.begin(), sin_battle.end(), slot.ship);
				assert(it == sin_battle.end());
				sin_battle.push_back(slot.ship);
			}
		}
	}*/

#endif // ! NDEBUG

	game_state_updated.store(true, std::memory_order::release);
}

void state::single_game_tick() {
	// do update logic

	current_date += 1;
	tick_start_counter.fetch_add(1, std::memory_order::seq_cst);

	if(!is_playable_date(current_date, start_date, end_date)) {
		game_scene::switch_scene(*this, game_scene::scene_id::end_screen);
		game_state_updated.store(true, std::memory_order::release);
		return;
	}

	auto ymd_date = current_date.to_ymd(start_date);

	diplomatic_message::update_pending(*this);

	auto month_start = sys::year_month_day{ ymd_date.year, ymd_date.month, uint16_t(1) };
	auto next_month_start = ymd_date.month != 12 ? sys::year_month_day{ ymd_date.year, uint16_t(ymd_date.month + 1), uint16_t(1) } : sys::year_month_day{ ymd_date.year + 1, uint16_t(1), uint16_t(1) };
	auto const days_in_month = uint32_t(sys::days_difference(month_start, next_month_start));

	// pop update:
	static demographics::ideology_buffer idbuf(*this);
	static demographics::issues_buffer isbuf(*this);
	static demographics::promotion_buffer promotion_buf;
	static demographics::promotion_buffer demotion_buf;
	static demographics::assimilation_buffer abuf;
	static demographics::migration_buffer mbuf;
	static demographics::migration_buffer cmbuf;
	static demographics::migration_buffer imbuf;

	// calculate complex changes in parallel where we can, but don't actually apply the results
	// instead, the changes are saved to be applied only after all triggers have been evaluated
	concurrency::parallel_for(0, 7, [&](int32_t index) {
		switch(index) {
		case 0:
		{
			auto o = uint32_t(ymd_date.day);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_ideologies(*this, o, days_in_month, idbuf);
			break;
		}
		case 1:
		{
			auto o = uint32_t(ymd_date.day + 1);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_issues(*this, o, days_in_month, isbuf);
			break;
		}
		case 2:
		{
			auto o = uint32_t(ymd_date.day + 6);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_type_changes(*this, o, days_in_month, promotion_buf, demotion_buf);
			break;
		}
		case 3:
		{
			auto o = uint32_t(ymd_date.day + 7);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_assimilation(*this, o, days_in_month, abuf);
			break;
		}
		case 4:
		{
			auto o = uint32_t(ymd_date.day + 8);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_internal_migration(*this, o, days_in_month, mbuf);
			break;
		}
		case 5:
		{
			auto o = uint32_t(ymd_date.day + 9);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_colonial_migration(*this, o, days_in_month, cmbuf);
			break;
		}
		case 6:
		{
			auto o = uint32_t(ymd_date.day + 10);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_immigration(*this, o, days_in_month, imbuf);
			break;
		}
		default:
			break;
		}
	});

	// apply in parallel where we can
	concurrency::parallel_for(0, 7, [&](int32_t index) {
		switch(index) {
		case 0:
		{
			auto o = uint32_t(ymd_date.day + 0);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::apply_ideologies(*this, o, days_in_month, idbuf);
			break;
		}
		case 1:
		{
			auto o = uint32_t(ymd_date.day + 1);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::apply_issues(*this, o, days_in_month, isbuf);
			break;
		}
		case 2:
		{
			auto o = uint32_t(ymd_date.day + 2);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_militancy(*this, o, days_in_month);
			break;
		}
		case 3:
		{
			auto o = uint32_t(ymd_date.day + 3);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_consciousness(*this, o, days_in_month);
			break;
		}
		case 4:
		{
			auto o = uint32_t(ymd_date.day + 5);
			if(o >= days_in_month)
				o -= days_in_month;
			demographics::update_growth(*this, o, days_in_month);
			break;
		}
		case 5:
			province::ve_for_each_land_province(*this,
					[&](auto ids) { world.province_set_daily_net_migration(ids, ve::fp_vector{}); });
			break;
		case 6:
			province::ve_for_each_land_province(*this,
					[&](auto ids) { world.province_set_daily_net_immigration(ids, ve::fp_vector{}); });
			break;
		default:
			break;
		}
	});

	// because they may add pops, these changes must be applied sequentially
	{
		auto o = uint32_t(ymd_date.day + 6);
		if(o >= days_in_month)
			o -= days_in_month;
		demographics::apply_type_changes(*this, o, days_in_month, promotion_buf, demotion_buf);
	}
	{
		auto o = uint32_t(ymd_date.day + 7);
		if(o >= days_in_month)
			o -= days_in_month;
		demographics::apply_assimilation(*this, o, days_in_month, abuf);
	}
	{
		auto o = uint32_t(ymd_date.day + 8);
		if(o >= days_in_month)
			o -= days_in_month;
		demographics::apply_internal_migration(*this, o, days_in_month, mbuf);
	}
	{
		auto o = uint32_t(ymd_date.day + 9);
		if(o >= days_in_month)
			o -= days_in_month;
		demographics::apply_colonial_migration(*this, o, days_in_month, cmbuf);
	}
	{
		auto o = uint32_t(ymd_date.day + 10);
		if(o >= days_in_month)
			o -= days_in_month;
		demographics::apply_immigration(*this, o, days_in_month, imbuf);
	}

	demographics::fixup_state_only_pops<false>(*this);

	demographics::remove_size_zero_pops(*this);

	// basic repopulation of demographics derived values

	int64_t pc_difference = 0;

	if(network_mode != network_mode_type::single_player)
		demographics::regenerate_from_pop_data_daily(*this);

	//
	// ALTERNATE PAR DEMO START POINT A
	//

	concurrency::parallel_invoke([&]() {
		// values updates pass 1 (mostly trivial things, can be done in parallel)
		concurrency::parallel_for(0, 15, [&](int32_t index) {
			switch(index) {
			case 0:
				ai::refresh_home_ports(*this);
				break;
			case 1:
				// Instant research cheat
				for(auto n : this->cheat_data.instant_research_nations) {
					auto tech = this->world.nation_get_current_research(n);
					if(tech.is_valid()) {
						float points = culture::effective_technology_rp_cost(*this, this->current_date.to_ymd(this->start_date).year, n, tech);
						this->world.nation_set_research_points(n, points);
					}
				}
				nations::update_research_points(*this);
				break;
			case 2:
				military::regenerate_land_unit_average(*this);
				break;
			case 3:
				military::regenerate_ship_scores(*this);
				break;
			case 4:
				military::update_naval_supply_points(*this);
				break;
			case 5:
				military::update_all_recruitable_regiments(*this);
				break;
			case 6:
				military::regenerate_total_regiment_counts(*this);
				break;
			case 7:
				economy::update_employment(*this, false, 1.f);
				break;
			case 8:
				nations::update_national_administrative_efficiency(*this);
				nations::update_administrative_efficiency(*this);
				rebel::daily_update_rebel_organization(*this);
				break;
			case 9:
				military::daily_leaders_update(*this);
				break;
			case 10:
				politics::daily_party_loyalty_update(*this);
				break;
			case 11:
				nations::daily_update_flashpoint_tension(*this);
				break;
			case 12:
				military::update_ticking_war_score(*this);
				break;
			case 13:
				military::increase_dig_in(*this);
				break;
			case 14:
				military::update_blockade_status(*this);
				break;
			}
		});
		military::apply_daily_attrition(*this);
		// unit movement update should happen before supply routes update at minimum so routes can be immediately updated upon movement completion
		military::update_movement(*this);

		economy::daily_update(*this, false, 1.f, 0);

		//
		// ALTERNATE PAR DEMO START POINT B
		//


		logistics::update_supply_routes_daily(*this);

		economy::advance_constructions_progress(*this);

		economy::resolve_constructions(*this);

		// Ship repair happens daily now, and can be done in parallel with org calculations
		concurrency::parallel_invoke(
			[&]() {
				military::recover_land_org(*this);
			},
			[&]() {
				military::recover_naval_org(*this);
			},
			[&]() {
				military::repair_ships(*this);
			}
		);
		military::update_siege_progress(*this);
		military::update_naval_battles(*this);
		military::update_land_battles(*this);

		military::advance_mobilizations(*this);

		province::update_colonization(*this);
		military::update_cbs(*this); // may add/remove cbs to a nation

		culture::update_research(*this, uint32_t(ymd_date.year));

		nations::update_industrial_scores(*this);
		nations::update_military_scores(*this); // depends on ship score, land unit average
		if(!lua_nation_ranking_function_is_missing) {
			nations::update_rankings_lua(*this);
		}
		if(lua_nation_ranking_function_is_missing) {
			nations::update_rankings(*this);
		}
		//nations::update_rankings(*this);				// depends on industrial score, military scores
		nations::update_great_powers(*this);		// depends on rankings
		nations::update_influence(*this);				// depends on rankings, great powers

		nations::update_crisis(*this);
		politics::update_elections(*this);

		if(current_date.value % 4 == 0) {
			ai::update_ai_colonial_investment(*this);
		}

		if(defines.alice_eval_ai_mil_everyday != 0.0f) {
			ai::make_defense(*this);
			ai::make_attacks(*this);
			ai::update_ships(*this);
		}

		ai::take_ai_decisions(*this);

		event::update_events(*this);

		// weekly updates
		auto day_of_week = current_date.to_raw_value() % 7;
		switch(day_of_week) {
		case 6:
			sys::update_modifier_effects(*this);
			break;
		}

		// Once per month updates, spread out over the month
		switch(ymd_date.day) {
		case 1:
			nations::update_monthly_points(*this);
			economy::prune_factories(*this);
			break;
		case 2:
			concurrency::parallel_invoke(
			[&](){
				military::update_navies_outside_range(*this);
			},
			[&](){
				province::update_blockaded_cache(*this);
			}
			);
			break;
		case 3:
			military::monthly_leaders_update(*this);
			ai::add_wargoals(*this);
			break;
		case 4:
			military::reinforce_regiments(*this);
			if(!bool(defines.alice_eval_ai_mil_everyday)) {
				ai::make_defense(*this);
			}
			break;
		case 5:
			rebel::update_movements(*this);
			rebel::update_factions(*this);
			break;
		case 6:
			ai::form_alliances(*this);
			if(!bool(defines.alice_eval_ai_mil_everyday)) {
				ai::make_attacks(*this);
			}
			break;
		case 7:
			ai::update_ai_general_status(*this);
			break;
		case 8:
			military::apply_monthly_attrition(*this);
			break;
		case 9:
			military::update_fastest_units(*this);
			break;
		case 10:
			province::update_crimes(*this);
			economy::recreate_total_government_stockpiles(*this);
			break;
		case 11:
			concurrency::parallel_invoke(
			[&]() {
				ai::delete_bad_ships(*this);
			},
			[&]() {
				province::update_nationalism(*this);
			}
			);
			break;
		case 12:
			ai::update_ai_research(*this);
			rebel::update_armies(*this);
			rebel::rebel_hunting_check(*this);
			break;
		case 13:
			ai::perform_influence_actions(*this);
			break;
		case 14:
			ai::update_focuses(*this);
			break;
		case 15:
			culture::discover_inventions(*this);
			break;
		case 16:
			ai::build_ships(*this);
			break;
		case 17:
			ai::update_land_constructions(*this);
			break;
		case 18:
			ai::update_ai_econ_construction(*this);
			break;
		case 19:
			ai::update_budget(*this);
			ai::update_stockpile_targets(*this);
			break;
		case 20:
			nations::update_flashpoint_tags(*this);
			nations::monthly_flashpoint_update(*this);
			if(!bool(defines.alice_eval_ai_mil_everyday)) {
				ai::make_defense(*this);
			}
			break;
		case 21:
			ai::update_ai_colony_starting(*this);
			ai::update_ai_embargoes(*this);
			break;
		case 22:
			ai::take_reforms(*this);
			break;
		case 23:
			ai::civilize(*this);
			ai::make_war_decs(*this);
			break;
		case 24:
			rebel::execute_rebel_victories(*this);
			if(!bool(defines.alice_eval_ai_mil_everyday)) {
				ai::make_attacks(*this);
			}
			rebel::update_armies(*this);
			rebel::rebel_hunting_check(*this);
			break;
		case 25:
			rebel::execute_province_defections(*this);
			break;
		case 26:
			ai::make_peace_offers(*this);
			break;
		case 27:
			ai::update_crisis_leaders(*this);
			break;
		case 28:
			rebel::rebel_risings_check(*this);
			break;
		case 29:
			ai::update_war_intervention(*this);
			break;
		case 30:
			if(!bool(defines.alice_eval_ai_mil_everyday)) {
				ai::update_ships(*this);
			}
			rebel::update_armies(*this);
			rebel::rebel_hunting_check(*this);
			break;
		case 31:
			ai::update_cb_fabrication(*this);
			ai::update_ai_ruling_party(*this);
			break;
		default:
			break;
		}

		military::apply_regiment_damage(*this);

		if(ymd_date.day == 1) {
			if(ymd_date.month == 1) {
				sprawl_update_requested.store(true);

				// yearly update : redo the upper house
				for(auto n : world.in_nation) {
					if(n.get_owned_province_count() != 0)
						politics::recalculate_upper_house(*this, n);
				}

				ai::update_influence_priorities(*this);
				trade_network::generate_sea_trade_routes(*this);
				trade_network::recalculate_markets_distance(*this);
			}
			if(ymd_date.month == 2) {
				ai::upgrade_colonies(*this);
			}
			if(ymd_date.month == 3 && !national_definitions.on_quarterly_pulse.empty()) {
				for(auto n : world.in_nation) {
					if(n.get_owned_province_count() > 0) {
						event::fire_fixed_event(*this, national_definitions.on_quarterly_pulse, trigger::to_generic(n.id), event::slot_type::nation, n.id, -1, event::slot_type::none);
					}
				}
			}
			if(ymd_date.month == 4 && ymd_date.year % 2 == 0) { // the purge
				demographics::remove_small_pops(*this);
			}
			if(ymd_date.month == 5) {
				ai::prune_alliances(*this);
				ai::update_factory_types_priority(*this);
			}
			if(ymd_date.month == 6 && !national_definitions.on_quarterly_pulse.empty()) {
				for(auto n : world.in_nation) {
					if(n.get_owned_province_count() > 0) {
						event::fire_fixed_event(*this, national_definitions.on_quarterly_pulse, trigger::to_generic(n.id), event::slot_type::nation, n.id, -1, event::slot_type::none);
					}
				}
			}
			if(ymd_date.month == 7) {
				ai::update_influence_priorities(*this);
				trade_network::recalculate_markets_distance(*this);
			}
			if(ymd_date.month == 9 && !national_definitions.on_quarterly_pulse.empty()) {
				for(auto n : world.in_nation) {
					if(n.get_owned_province_count() > 0) {
						event::fire_fixed_event(*this, national_definitions.on_quarterly_pulse, trigger::to_generic(n.id), event::slot_type::nation, n.id, -1, event::slot_type::none);
					}
				}
			}
			if(ymd_date.month == 10 && !national_definitions.on_yearly_pulse.empty()) {
				for(auto n : world.in_nation) {
					if(n.get_owned_province_count() > 0) {
						event::fire_fixed_event(*this, national_definitions.on_yearly_pulse, trigger::to_generic(n.id), event::slot_type::nation, n.id, -1, event::slot_type::none);
					}
				}
			}
			if(ymd_date.month == 11) {
				ai::prune_alliances(*this);
			}
			if(ymd_date.month == 12 && !national_definitions.on_quarterly_pulse.empty()) {
				for(auto n : world.in_nation) {
					if(n.get_owned_province_count() > 0) {
						event::fire_fixed_event(*this, national_definitions.on_quarterly_pulse, trigger::to_generic(n.id), event::slot_type::nation, n.id, -1, event::slot_type::none);
					}
				}
			}
		}

		ai::general_ai_unit_tick(*this);
		ai::update_ai_campaign_strategy(*this);

		military::run_gc(*this);
		nations::run_gc(*this);
		military::update_blackflag_status(*this);
		ai::daily_cleanup(*this);

		province::update_connected_regions(*this);
		province::update_cached_values(*this);
		nations::update_cached_values(*this);

	},
	[&]() {
		if(network_mode == network_mode_type::single_player)
			demographics::alt_regenerate_from_pop_data_daily(*this);
	}
	);

	if(network_mode == network_mode_type::single_player) {
		world.nation_swap_demographics_demographics_alt();
		world.state_instance_swap_demographics_demographics_alt();
		world.province_swap_demographics_demographics_alt();

		demographics::alt_demographics_update_extras(*this);
	}

	// LUA

	for(auto& ref : lua_on_daily_tick) {
		lua_rawgeti(lua_game_loop_environment, LUA_REGISTRYINDEX, ref);
		auto result = lua_pcall(lua_game_loop_environment, 0, 0, 0);
		if(result) {
			lua_notification(lua_tostring(lua_ui_environment, -1));
			lua_settop(lua_game_loop_environment, 0);
		}
		assert(lua_gettop(lua_game_loop_environment) == 0);
	}

	/*
	* END OF DAY: update cached data
	*/

	for(auto n : world.in_nation) {
		if(!n.get_is_player_controlled())
			continue;

		if(!find_player_data_cache(n)) {
			auto cache = sys::player_data{};
			cache.nation = n;
			player_data_cache.push_back(cache);
		}
		if(auto* cache = find_player_data_cache(n)) {
			(*cache).treasury_record[current_date.value % 32] = nations::get_treasury(*this, n);
			(*cache).population_record[current_date.value % 32] = world.nation_get_demographics(n, demographics::total);
		}
	}


	

	ui_date = current_date;

	tick_end_counter.fetch_add(1, std::memory_order::seq_cst);

	game_state_updated.store(true, std::memory_order::release);
	ui_cached_data.request_update();

	switch(user_settings.autosaves) {
	case autosave_frequency::none:
		break;
	case autosave_frequency::daily:
		write_save_file(*this, sys::save_type::autosave);
		break;
	case autosave_frequency::monthly:
		if(ymd_date.day == 1)
			write_save_file(*this, sys::save_type::autosave);
		break;
	case autosave_frequency::yearly:
		if(ymd_date.month == 1 && ymd_date.day == 1)
			write_save_file(*this, sys::save_type::autosave);
		break;
	default:
		break;
	}
}

void state::console_log(std::string_view message) {
	current_scene.console_log(*this, message);
}

void state::lua_notification(const std::string message) {
	notification::post(*this, notification::message{
		.body = [=](sys::state& state, text::layout_base& layout) {
			auto box = text::open_layout_box(layout, 0);
			text::add_to_layout_box(state, layout, box, message);
		},
		.title = "LUA_ERROR",
		.source = dcon::nation_id{ },
		.target = dcon::nation_id{ },
		.third = dcon::nation_id{ },
		.type = sys::message_base_type::scripting_notification,
		.province_source = dcon::province_id{ },
	});
	console_log("LUA_ERROR: " + message);
}

sys::checksum_key state::get_save_checksum() {
	auto size = sizeof_save_section(*this, true);
	auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[size]);
	write_save_section(buffer.get(), *this, true);


	checksum_key key;
	blake2b(&key, sizeof(key), buffer.get(), size, nullptr, 0);
	return key;
}


sys::checksum_key state::get_scenario_checksum() {


	auto size = sizeof_scenario_section(*this, true);
	auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[size.total_size]);
	write_scenario_section(buffer.get(), *this, true);


	checksum_key key;
	blake2b(&key, sizeof(key), buffer.get(), size.total_size, nullptr, 0);
	return key;
}

sys::checksum_key state::get_mp_state_checksum() {

	auto size = sizeof_entire_mp_state(*this, true);
	auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[size]);
	write_entire_mp_state(buffer.get(), *this, true);


	checksum_key key;
	blake2b(&key, sizeof(key), buffer.get(), size, nullptr, 0);
	return key;
}

void state::debug_save_oos_dump() {
	auto sdir = simple_fs::get_or_create_oos_directory();
	auto saveprefix = simple_fs::utf8_to_native(network_state.nickname.to_string());
	auto dt = current_date.to_ymd(start_date);
	auto savename = NATIVE("save") + simple_fs::utf8_to_native(std::to_string(dt.year) + std::to_string(dt.month) + std::to_string(dt.day));
	auto savepostfix = NATIVE(".bin");
	{
		// save for further inspection
		dcon::load_record loaded = world.make_serialize_record_store_save();
		auto save_buffer = std::unique_ptr<uint8_t[]>(new uint8_t[world.serialize_size(loaded)]);
		auto buffer_position = reinterpret_cast<std::byte*>(save_buffer.get());
		world.serialize(buffer_position, loaded);
		size_t total_size_used = reinterpret_cast<uint8_t*>(buffer_position) - save_buffer.get();
		simple_fs::write_file(sdir, saveprefix + savename + savepostfix, reinterpret_cast<const char*>(save_buffer.get()), uint32_t(total_size_used));
	}
	{
		auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[sys::sizeof_save_section(*this)]);
		auto buffer_position = sys::write_save_section(buffer.get(), *this);
		size_t total_size_used = reinterpret_cast<uint8_t*>(buffer_position) - buffer.get();
		simple_fs::write_file(sdir, saveprefix + savename + savepostfix, reinterpret_cast<const char*>(buffer.get()), uint32_t(total_size_used));
	}

	/*console_log("Doing a report of OOS save");
	auto oos_file_1 = simple_fs::open_file(sdir, saveprefix + NATIVE("save.bin"));

	auto contents_1 = simple_fs::view_contents(*oos_file_1);
	auto const* start_1 = reinterpret_cast<uint8_t const*>(contents_1.data);
	auto end_1 = start_1 + contents_1.file_size;

	int i = 0;

	dcon::for_each_record(reinterpret_cast<const std::byte*>(start_1), reinterpret_cast<const std::byte*>(end_1), [&](dcon::record_header const& header_1, std::byte const* data_start_1, std::byte const* data_end_1) {
		i++;
		auto size1 = data_end_1 - data_start_1;
		console_log("" + std::string(header_1.object_name_start) + "|" + std::string(header_1.property_name_start) + "|"
			+ std::string(header_1.type_name_start) + "|" + std::to_string(static_cast<size_t>(size1)));
	});

	console_log("Total rows: " + std::to_string(i));*/
}

void state::debug_scenario_oos_dump() {
	auto sdir = simple_fs::get_or_create_oos_directory();
	{
		// save for further inspection
		dcon::load_record loaded = world.make_serialize_record_store_scenario();
		auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[world.serialize_size(loaded)]);
		auto buffer_position = reinterpret_cast<std::byte*>(buffer.get());
		world.serialize(buffer_position, loaded);
		size_t total_size_used = reinterpret_cast<uint8_t*>(buffer_position) - buffer.get();
		simple_fs::write_file(sdir, NATIVE("scen.bin"), reinterpret_cast<char*>(buffer.get()), uint32_t(total_size_used));
	}
	{
		auto buffer = std::unique_ptr<uint8_t[]>(new uint8_t[sys::sizeof_scenario_section(*this).total_size]);
		auto buffer_position = sys::write_scenario_section(buffer.get(), *this);
		size_t total_size_used = reinterpret_cast<uint8_t*>(buffer_position) - buffer.get();
		simple_fs::write_file(sdir, NATIVE("all_scen.bin"), reinterpret_cast<char*>(buffer.get()), uint32_t(total_size_used));
	}
}

std::thread state::start_logger_thread() {
	std::thread thread([this]() {
		while(quit_signaled.load(std::memory_order::acquire) == false) {
			this->flush_pending_log_messages();
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
		// Do one last flush to flush any remaining messages before exit
		this->flush_pending_log_messages();
	});
	return thread;
}

void state::game_loop() {
	static int32_t game_speed[] = {
		0,		// speed 0
		2000,	// speed 1 -- 2 seconds
		750,		// speed 2 -- 0.75 seconds
		250, 	// speed 3 -- 0.25 seconds
		125,		// speed 4 -- 0.125 seconds
	};
	game_speed[1] = int32_t(defines.alice_speed_1);
	game_speed[2] = int32_t(defines.alice_speed_2);
	game_speed[3] = int32_t(defines.alice_speed_3);
	game_speed[4] = int32_t(defines.alice_speed_4);

	while(quit_signaled.load(std::memory_order::acquire) == false) {
		if(network_mode == sys::network_mode_type::single_player) {
			std::lock_guard l{ ugly_ui_game_interaction_hack };
			command::execute_pending_commands(*this);
		}
		else {
			network::send_and_receive_commands(*this);
		}
		if(network_mode == sys::network_mode_type::client) {
			std::this_thread::sleep_for(std::chrono::milliseconds(15));
		} else {
			auto speed = actual_game_speed.load(std::memory_order::acquire);
			auto upause = ui_pause.load(std::memory_order::acquire);
			if(network_mode != sys::network_mode_type::host) { // prevent host from pausing the game with open event windows
				upause = upause || ui::events_pause_test(*this);
			}

			if(speed <= 0 || upause || internally_paused || current_scene.enforced_pause) {
				std::this_thread::sleep_for(std::chrono::milliseconds(15));
			} else {
				auto entry_time = std::chrono::steady_clock::now();
				auto ms_count = std::chrono::duration_cast<std::chrono::milliseconds>(entry_time - last_update).count();
				if(speed >= 5 || ms_count >= game_speed[speed]) { /*enough time has passed*/
					last_update = entry_time;
					if(network_mode == sys::network_mode_type::host) {
						command::advance_tick(*this, local_player_nation);
					} else {
						std::lock_guard l{ ugly_ui_game_interaction_hack };
						single_game_tick();
					}
				} else {
					std::this_thread::sleep_for(std::chrono::milliseconds(1));
				}
			}
		}
	}
}

void state::new_army_group(dcon::province_id hq) {
	bool invalid_province = false;
	world.for_each_automated_army_group(
		[&](dcon::automated_army_group_id item) {
			auto item_hq = world.automated_army_group_get_hq(item);
			if(item_hq == hq) {
				invalid_province = true;
			}
		}
	);
	if(invalid_province) {
		return;
	}
	auto new_group = world.create_automated_army_group();
	world.automated_army_group_set_hq(new_group, hq);
	world.automated_army_group_set_owner(new_group, local_player_nation);

	game_state_updated.store(true, std::memory_order_release);
}

void state::toggle_defensive_position(dcon::automated_army_group_id group, dcon::province_id position) {
	auto fat_group = fatten(world, group);

	if(fat_group.get_provinces_defend().contains(position)) {
		fat_group.get_provinces_defend().remove_unique(position);
	} else {
		fat_group.get_provinces_defend().push_back(position);
	}

	game_state_updated.store(true, std::memory_order_release);
	map_state.unhandled_province_selection = true;
}

void state::toggle_enforce_control_position(dcon::automated_army_group_id group, dcon::province_id position) {
	auto fat_group = fatten(world, group);

	if(fat_group.get_provinces_enforce_control().contains(position)) {
		fat_group.get_provinces_enforce_control().remove_unique(position);
	} else {
		fat_group.get_provinces_enforce_control().push_back(position);
	}

	game_state_updated.store(true, std::memory_order_release);
	map_state.unhandled_province_selection = true;
}

void state::toggle_designated_port(dcon::automated_army_group_id group, dcon::province_id position) {
	auto fat_group = fatten(world, group);

	if(!world.province_get_is_coast(position)) {
		return;
	}

	if(fat_group.get_provinces_ferry_origin().contains(position)) {
		fat_group.get_provinces_ferry_origin().remove_unique(position);
	} else {
		fat_group.get_provinces_ferry_origin().push_back(position);
	}

	game_state_updated.store(true, std::memory_order_release);
	map_state.unhandled_province_selection = true;
}

void state::army_group_add_regiment(dcon::automated_army_group_id group, dcon::regiment_id id) {

	auto automation_check = world.regiment_get_automation(id);
	if(automation_check) {
		return;
	}

	auto automation_data = world.create_regiment_automation_data();

	{
		std::lock_guard l{ ugly_ui_game_interaction_hack };
		world.try_create_automated_army_group_membership_regiment(automation_data, group);
		world.try_create_automation(automation_data, id);
	}

	auto fat_automation = fatten(world, automation_data);

	auto army = world.regiment_get_army_from_army_membership(id);
	auto location = world.army_get_location_from_army_location(army);

	fat_automation.set_status(army_group_regiment_status::standby);
	fat_automation.set_task(army_group_regiment_task::idle);
	fat_automation.set_target(location);
	fat_automation.set_ferry_origin({ });
	fat_automation.set_ferry_target({ });
	fat_automation.set_await_command_execution_flag(false);

	// split it right away
	command::split_army(*this, local_player_nation, army, std::span<const dcon::regiment_id>(&id, 1));

	game_state_updated.store(true, std::memory_order_release);
}

void state::remove_navy_from_army_group(dcon::automated_army_group_id selected_group, dcon::navy_id navy_to_delete) {
	std::lock_guard l{ ugly_ui_game_interaction_hack };

	auto membership = world.navy_get_automated_army_group_membership_navy(navy_to_delete);
	if(!membership) {
		return;
	}

	world.delete_automated_army_group_membership_navy(membership);
}

void state::remove_regiment_from_army_group(dcon::automated_army_group_id selected_group, dcon::regiment_id regiment_to_delete) {
	std::lock_guard l{ ugly_ui_game_interaction_hack };

	auto regiment_automation_relation = world.regiment_get_automation(regiment_to_delete);
	auto automation_data = world.automation_get_automation_data(regiment_automation_relation);

	if(!automation_data) {
		return;
	}

	world.delete_regiment_automation_data(automation_data);
}

void state::remove_regiment_from_all_army_groups(dcon::regiment_id regiment_to_delete) {
	world.for_each_automated_army_group([&](dcon::automated_army_group_id item) {
		remove_regiment_from_army_group(item, regiment_to_delete);
	});
}

void state::remove_army_army_group_clean(dcon::automated_army_group_id group, dcon::army_id army_to_delete) {
	for(auto regiment_membership : world.army_get_army_membership(army_to_delete)) {
		remove_regiment_from_army_group(group, regiment_membership.get_regiment().id);
	}
}

void state::add_army_to_army_group(dcon::automated_army_group_id selected_group, dcon::army_id selected_army) {
	for(auto item : world.army_get_army_membership(selected_army)) {
		army_group_add_regiment(selected_group, item.get_regiment());
	}
}

void state::add_navy_to_army_group(dcon::automated_army_group_id selected_group, dcon::navy_id selected_navy) {
	auto automation_link = world.navy_get_automated_army_group_membership_navy(selected_navy);
	auto current_group = world.automated_army_group_membership_navy_get_army(automation_link);

	if(current_group) {
		return;
	}

	{
		std::lock_guard l{ ugly_ui_game_interaction_hack };
		auto new_link = world.try_create_automated_army_group_membership_navy(selected_navy, selected_group);
	}

	game_state_updated.store(true, std::memory_order_release);
}

void state::delete_army_group(dcon::automated_army_group_id group) {
	static std::vector<dcon::regiment_automation_data_id> to_delete = {};
	to_delete.clear();

	world.automated_army_group_for_each_automated_army_group_membership_regiment(group, [&](dcon::automated_army_group_membership_regiment_id item) {
		auto regiment = world.automated_army_group_membership_regiment_get_regiment(item);
		to_delete.push_back(regiment);
	});

	std::lock_guard l{ ugly_ui_game_interaction_hack };

	if(!to_delete.empty()) {
		for(auto& regiment : to_delete) {
			world.delete_regiment_automation_data(regiment);
		}
	}

	world.delete_automated_army_group(group);
	game_state_updated.store(true, std::memory_order_release);
}

void state::update_armies_and_fleets(dcon::automated_army_group_id group) {
	auto owner = world.automated_army_group_get_owner(group);

	if(owner == local_player_nation) {
		// clear up dead regiments
		static std::vector<dcon::regiment_automation_data_id> to_delete = {};
		to_delete.clear();

		world.automated_army_group_for_each_automated_army_group_membership_regiment(group, [&](dcon::automated_army_group_membership_regiment_id item) {
			auto regiment = world.automated_army_group_membership_regiment_get_regiment(item);
			auto regiment_true = world.regiment_automation_data_get_regiment_from_automation(regiment);
			if(!regiment_true) {
				to_delete.push_back(regiment);
			}
		});

		if(!to_delete.empty()) {
			std::lock_guard l{ ugly_ui_game_interaction_hack };
			for(auto& regiment : to_delete) {
				world.delete_regiment_automation_data(regiment);
			}
		}
	} else {
		// clear up army groups you don't own
		delete_army_group(group);
	}
}

void state::smart_select_army_group(dcon::automated_army_group_id selected_group) {
	if(!selected_army_group) {
		select_army_group(selected_group);
		return;
	}

	if(selected_army_group == selected_group) {
		deselect_army_group();
		return;
	}

	select_army_group(selected_group);
}

void state::select_army_group(dcon::automated_army_group_id selected_group) {
	selected_army_group = selected_group;

	game_state_updated.store(true, std::memory_order_release);
}

void state::deselect_army_group() {
	selected_army_group = {};

	game_state_updated.store(true, std::memory_order_release);
}

dcon::regiment_automation_data_id state::fill_province_up_to_supply_limit(
	dcon::automated_army_group_id group_id,
	dcon::province_id target,
	std::vector<float>& regiments_distribution,
	float overestimate_supply_limit,
	bool ignore_enemy_regiments_in_supply_calculations
) {
	auto group = fatten(world, group_id);

	static std::vector<float> regiments_expectation_ideal;
	regiments_expectation_ideal.resize(military_definitions.unit_base_definitions.size() + 2);

	for(uint32_t i = 0; i < military_definitions.unit_base_definitions.size(); ++i) {
		regiments_expectation_ideal[i] = 0.f;
	}

	//count current available supply:
	float supply_limit = float(military::supply_limit_in_province(
		*this,
		local_player_nation,
		target
	)) * overestimate_supply_limit;

	float current_weight = military::local_army_weight_max(
		*this,
		target
	);

	if(ignore_enemy_regiments_in_supply_calculations) {
		current_weight -= military::local_enemy_army_weight_max(*this, target, local_player_nation);
	}

	//regiments moving there
	for(auto regiment_id : group.get_automated_army_group_membership_regiment()) {
		auto regiment = dcon::fatten(world, regiment_id).get_regiment();
		if(regiment.get_target() == target && regiment.get_status() == army_group_regiment_status::move_to_target) {
			current_weight += 3.f;
		} else if(regiment.get_ferry_target() == target && regiment.get_status() == army_group_regiment_status::move_to_port) {
			current_weight += 3.f;
		}
	}

	// calculate ideal regiment count
	float ideal = 0.f;
	for(uint32_t i = 0; i < military_definitions.unit_base_definitions.size(); ++i) {
		regiments_expectation_ideal[i] = floor(regiments_distribution[i] * floor(supply_limit / 3.f)) * 3.f;
		ideal += regiments_expectation_ideal[i];
	}

	if(current_weight + 3.f < ideal) {
		return fill_province(group, target, regiments_expectation_ideal);
	}

	return {};
}

float state::army_group_available_supply(dcon::automated_army_group_id group, dcon::province_id province) {
	float max_supply = float(military::supply_limit_in_province(*this, local_player_nation, province));
	float current_weight = 0.f;
	for(auto regiment_id : world.automated_army_group_get_automated_army_group_membership_regiment(group)) {
		auto regiment = dcon::fatten(world, regiment_id).get_regiment();
		if(regiment.get_target() == province) {
			current_weight += 3.f;
		} else if(
			regiment.get_ferry_target() == province
			&& (
				regiment.get_status() == army_group_regiment_status::move_to_port
				|| regiment.get_status() == army_group_regiment_status::await_transport
				|| regiment.get_status() == army_group_regiment_status::is_transported
				|| regiment.get_status() == army_group_regiment_status::disembark
				)
		) {
			current_weight += 3.f;
		} else if(
			regiment.get_ferry_origin() == province
			&& (
				regiment.get_status() == army_group_regiment_status::move_to_port
				|| regiment.get_status() == army_group_regiment_status::await_transport
				)
		) {
			current_weight += 3.f;
		}
	}

	return max_supply - current_weight;
}

void state::regiment_reset_order(dcon::regiment_automation_data_id regiment) {
	auto fat_data = fatten(world, regiment);

	fat_data.set_status(army_group_regiment_status::standby);
	fat_data.set_task(army_group_regiment_task::idle);
}

dcon::province_id state::find_available_ferry_origin(dcon::automated_army_group_id group, dcon::regiment_automation_data_id regiment) {
	auto fat_reg = fatten(world, regiment);
	auto army = fat_reg.get_regiment_from_automation().get_army_from_army_membership();
	auto fat_group = fatten(world, group);

	for(auto& item : fat_group.get_provinces_ferry_origin()) {
		// check available supply first:
		if(army_group_available_supply(group, item) < 3.f) {
			continue;
		}
		auto path = command::can_move_army(*this, local_player_nation, army, item);
		if(!path.empty()) {
			return item;
		}
	}

	if(world.province_get_is_coast(army.get_location_from_army_location())) {
		return army.get_location_from_army_location();
	}

	// flood fill until available port is found
	static std::vector<dcon::province_id> origin_port_candidates;
	origin_port_candidates.clear();
	size_t l = 0;
	size_t r = 1;
	origin_port_candidates.push_back(army.get_location_from_army_location());

	while(l < r && l < 30) {
		auto current_location = origin_port_candidates[l];

		if(world.province_get_is_coast(current_location)) {
			return current_location;
		}

		if(current_location.value >= province_definitions.first_sea_province.value) {
			l += 1;
			continue;
		}
		auto path = command::can_move_army(*this, local_player_nation, army, current_location);
		if(path.empty()) {
			l += 1;
			continue;
		}

		for(auto adj : world.province_get_province_adjacency_as_connected_provinces(current_location)) {
			auto other = adj.get_connected_provinces(adj.get_connected_provinces(0) == current_location ? 1 : 0);

			if(std::find(origin_port_candidates.begin(), origin_port_candidates.end(), other) == origin_port_candidates.end()) {
				origin_port_candidates.push_back(other);
				r += 1;
			}
		}

		l += 1;
	}


	dcon::province_id invalid_province{};
	return invalid_province;
}

bool state::move_to_available_port(dcon::automated_army_group_id group, dcon::regiment_automation_data_id regiment) {
	auto fat_reg = fatten(world, regiment);
	dcon::province_id target = find_available_ferry_origin(group, regiment);
	auto army = fat_reg.get_regiment_from_automation().get_army_from_army_membership();

	if(target) {
		if(army.get_location_from_army_location() != target) {
			command::move_army(*this, local_player_nation, army, target, false);
			fat_reg.set_await_command_execution_flag(true);
		}
		fat_reg.set_status(army_group_regiment_status::move_to_port);
		fat_reg.set_ferry_origin(target);
		return true;
	}

	return false;
}

bool state::army_group_recalculate_distribution(dcon::automated_army_group_id group, std::vector<float>& regiments_distribution) {
	for(uint32_t i = 0; i < military_definitions.unit_base_definitions.size(); ++i) {
		regiments_distribution[i] = 0.f;
	}

	//recalculate distribution
	float total = 0.f;
	for(auto regiment_id : world.automated_army_group_get_automated_army_group_membership_regiment(group)) {
		auto regiment = dcon::fatten(world, regiment_id).get_regiment();

		auto regiment_type = regiment.get_regiment_from_automation().get_type();

		if(!regiment_type) {
			continue;
		}

		auto task = regiment.get_task();
		auto status = regiment.get_status();
		if(
			task == army_group_regiment_task::idle ||
			task == army_group_regiment_task::gather_at_hq
		) {
			regiments_distribution[regiment_type.index()] += 1.f;
			total += 1.f;
		}
	}

	if(total > 0.5f) {
		for(uint32_t i = 0; i < military_definitions.unit_base_definitions.size(); ++i) {
			regiments_distribution[i] = regiments_distribution[i] / total;
		}
		return true;
	}
	return false;
}

void state::army_group_update_tasks(dcon::automated_army_group_id group) {
	// before update:

	// look for ferry targets:
	dcon::province_id potential_ferry_target{};
	float ferry_supply_budget = 0.f;

	auto fat_group = fatten(world, group);

	for(auto regiment_id : world.automated_army_group_get_automated_army_group_membership_regiment(group)) {
		auto regiment = dcon::fatten(world, regiment_id).get_regiment();

		auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();
		// do not update armies on the move, they are busy with current orders
		auto current_path = world.army_get_path(army);
		if(current_path.size() > 0) {
			continue;
		}

		auto province = world.army_get_location_from_army_location(army);
		auto controller = world.province_get_nation_from_province_control(province);

		if(regiment.get_status() != army_group_regiment_status::standby) {
			continue;
		}

		switch(regiment.get_task()) {
		case army_group_regiment_task::idle:
			break;
		case army_group_regiment_task::gather_at_hq:
			break;
		case army_group_regiment_task::defend_position:
			if(!fat_group.get_provinces_defend().contains(regiment.get_target())) {
				regiment_reset_order(regiment);
			}
			break;
		case army_group_regiment_task::siege:
			if(regiment.get_target() != province) {
				continue;
			}
			if(military::siege_potential(*this, local_player_nation, controller)) {
				continue;
			}
			regiment_reset_order(regiment);
			break;
		default:
			break;
		}
	}
}

dcon::province_id state::get_port_for_landing(dcon::automated_army_group_id group, dcon::province_id target) {
	auto fat_group = fatten(world, group);

	if(world.province_get_is_coast(target)) {
		return target;
	}

	dcon::province_id potential_target_port{};
	for(auto& target_port : fat_group.get_provinces_ferry_origin()) {
		auto path = province::make_safe_land_path(*this, target_port, target, local_player_nation);
		if(path.size() > 0) {
			potential_target_port = target_port;
		}
	}

	return potential_target_port;
}

void state::army_group_distribute_tasks(dcon::automated_army_group_id group) {
	static std::vector<dcon::province_id> province_queue;
	static std::vector<dcon::province_id> provinces_to_reduce_weight;
	static std::vector<dcon::province_id> provinces_to_maintain;
	static std::vector<float> regiments_distribution;
	regiments_distribution.resize(military_definitions.unit_base_definitions.size() + 2);

	auto fat_group = fatten(world, group);


	// handle "defence line" orders
	{
		if(army_group_recalculate_distribution(group, regiments_distribution)) {
			// find empty defensive position
			dcon::province_id candidate{};
			float supply_limit = 0.f;
			for(dcon::province_id defensive_position : fat_group.get_provinces_defend()) {
				auto regiment = fill_province_up_to_supply_limit(
					group,
					defensive_position,
					regiments_distribution,
					1.f, true
				);

				if(regiment) {
					world.regiment_automation_data_set_task(regiment, army_group_regiment_task::defend_position);
					break;
				}
			}
		}
	}

	// siege whatever you can siege
	{
		if(army_group_recalculate_distribution(group, regiments_distribution)) {
			for(dcon::province_id province_to_siege : fat_group.get_provinces_enforce_control()) {
				auto controller = world.province_get_nation_from_province_control(province_to_siege);

				if(!military::siege_potential(*this, local_player_nation, controller)) {
					continue;
				}
				auto regiment = fill_province_up_to_supply_limit(
					group,
					province_to_siege,
					regiments_distribution,
					3.f, true
				);

				if(regiment) {
					world.regiment_automation_data_set_task(regiment, army_group_regiment_task::siege);
					break;
				}
			}
		}
	}

	// handle naval travels

	// send orders to fleets:

	for(auto fleet_membership : fat_group.get_automated_army_group_membership_navy()) {
		auto fleet = fleet_membership.get_navy();
		auto location = fleet.get_location_from_navy_location();

		auto path = fleet.get_path();
		//fleet is moving, no need to send commands
		if(path.size() > 0) {
			continue;
		}

		auto transported_armies = fleet.get_army_transport();
		bool wait_for_disembark = false;
		for(auto item : transported_armies) {
			auto army = item.get_army();
			auto path_army = world.army_get_path(army);
			//transported army is busy, so it attempts to disembark
			if(path_army.size() > 0) {
				wait_for_disembark = true;
				continue;
			}
		}
		if(wait_for_disembark) {
			continue;
		}

		// we are not waiting

		if(military::free_transport_capacity(*this, fleet) < military::transport_capacity(*this, fleet)) {
			// if we have some passengers, move to one of their targets:
			for(auto regiment_automation_link : fat_group.get_automated_army_group_membership_regiment()) {
				auto regiment = regiment_automation_link.get_regiment();
				auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();
				auto target = regiment.get_ferry_target();
				auto port_to = world.province_get_port_to(target);
				auto transport = world.army_get_army_transport(army);
				auto regiment_fleet = world.army_transport_get_navy(transport);
				auto fleet_location = world.navy_get_location_from_navy_location(fleet);

				if(regiment_fleet == fleet) {
					// allow regiment to disembark
					if(port_to == fleet_location) {
						break;
					}

					if(command::can_move_navy(*this, local_player_nation, fleet, port_to).size() > 0) {
						command::move_navy(*this, local_player_nation, fleet, port_to, false);
						break;
					}
				}
			}
		} else {
			// try to get new passengers:
			for(auto regiment_automation_link : fat_group.get_automated_army_group_membership_regiment()) {
				auto regiment = regiment_automation_link.get_regiment();

				if(
					regiment.get_status() != army_group_regiment_status::await_transport
					&& regiment.get_status() != army_group_regiment_status::embark
				)
					continue;

				auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();
				auto regiment_location = army.get_location_from_army_location();
				auto port_to = regiment_location.get_port_to();

				if(port_to == fleet.get_location_from_navy_location()) {
					// it means that someone could embark: WAIT
					break;
				}

				if(command::can_move_navy(*this, local_player_nation, fleet, port_to).size() > 0) {
					command::move_navy(*this, local_player_nation, fleet, port_to, false);
					break;
				}
			}
		}
	}

	// update vacant HQ location
	province_queue.clear();
	provinces_to_reduce_weight.clear();
	provinces_to_maintain.clear();

	province_queue.push_back(fat_group.get_hq());

	size_t l = 0;
	size_t r = 1;

	while(l < r) {
		auto current_location = province_queue[l];

		for(auto regiment_automation_link : fat_group.get_automated_army_group_membership_regiment()) {

			auto regiment = regiment_automation_link.get_regiment();
			auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();
			auto army_location = army.get_location_from_army_location();
			auto current_path = army.get_path();
			auto status = regiment.get_task();
			if(status != army_group_regiment_task::idle) {
				continue;
			}
			if(current_path.size() > 0) {
				continue;
			}
			if(current_location == army_location) {
				regiment.set_task(army_group_regiment_task::gather_at_hq);
				regiment.set_status(army_group_regiment_status::standby);
				continue;
			}
		}

		if(current_location.value >= province_definitions.first_sea_province.value) {
			l += 1;
			continue;
		}

		auto ownership = world.province_get_province_ownership_as_province(current_location);
		auto owner = world.province_ownership_get_nation(ownership);
		if(owner != local_player_nation && !military::are_at_war(*this, owner, local_player_nation)) {
			l += 1;
			continue;
		}

		if(fat_group.get_provinces_defend().contains(current_location)) {
			l += 1;
			continue;
		}

		float supply_limit = float(military::supply_limit_in_province(
			*this,
			local_player_nation,
			current_location
		));

		auto current_weight = military::local_army_weight_max(
			*this, current_location
		);

		auto supply_left = army_group_available_supply(group, current_location);

		if(4.f < supply_left) {
			break;
		} else if(current_weight > supply_limit) {
			provinces_to_reduce_weight.push_back(current_location);
		} else {
			provinces_to_maintain.push_back(current_location);
		}
		l += 1;

		for(auto adj : world.province_get_province_adjacency_as_connected_provinces(current_location)) {
			auto other = adj.get_connected_provinces(adj.get_connected_provinces(0) == current_location ? 1 : 0);

			if(std::find(province_queue.begin(), province_queue.end(), other) == province_queue.end()) {
				province_queue.push_back(other);
				r += 1;
			}
		}
	}

	// if l < r then there is a vacant province and we had stopped early
	// so try to fill the vacant location
	if(l < r) {
		auto target_location = province_queue[l];
		dcon::province_id potential_target_port = get_port_for_landing(group, fat_group.get_hq());

		for(auto regiment_automation_link : fat_group.get_automated_army_group_membership_regiment()) {
			auto regiment = regiment_automation_link.get_regiment();
			auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();
			auto army_location = army.get_location_from_army_location();
			auto army_path = army.get_path();

			if(regiment.get_task() != army_group_regiment_task::idle) {
				continue;
			}
			if(army_path.size() > 0) {
				continue;
			}
			if(army_location == target_location) {
				regiment.set_task(army_group_regiment_task::gather_at_hq);
				regiment.set_status(army_group_regiment_status::standby);
				continue;
			}

			auto path = command::can_move_army(*this, local_player_nation, army, target_location);
			if(path.empty()) {
				// handle the case when there is no land path
				if(potential_target_port) {
					if(move_to_available_port(group, regiment)) {
						regiment.set_task(army_group_regiment_task::gather_at_hq);
						regiment.set_target(target_location);
						regiment.set_ferry_target(potential_target_port);
						break;
					}
				}
			} else {
				regiment.set_task(army_group_regiment_task::gather_at_hq);
				regiment.set_status(army_group_regiment_status::move_to_target);
				regiment.set_target(path[0]);
				break;
			}
		}
	}
}

void state::army_group_update_regiment_status(dcon::automated_army_group_id group) {
	auto fat_group = fatten(world, group);

	for(auto regiment_link : fat_group.get_automated_army_group_membership_regiment()) {
		auto regiment = regiment_link.get_regiment();
		auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();


		// do not update armies on the move ... for now
		// mostly to avoid commands spam
		auto current_path = army.get_path();
		if(current_path.size() > 0) {
			regiment.set_await_command_execution_flag(false);
			continue;
		}

		if(regiment.get_await_command_execution_flag()) {
			continue;
		}

		auto location = world.army_get_location_from_army_location(army);
		auto target = regiment.get_target();

		//handle case by case

		switch(regiment.get_status()) {
		case army_group_regiment_status::move_to_target:
			if(location == target) {
				regiment.set_status(army_group_regiment_status::standby);
			} else {
				auto path = command::can_move_army(*this, local_player_nation, army, target, false);
				if(!path.empty()) {
					command::move_army(*this, local_player_nation, army, target, false);
					regiment.set_await_command_execution_flag(true);
				} else {
					regiment_reset_order(regiment);
				}
			}
			break;
		case army_group_regiment_status::move_to_port:
		{
			if(regiment.get_ferry_origin() == location) {
				regiment.set_status(army_group_regiment_status::await_transport);
			} else {
				command::move_army(*this, local_player_nation, army, regiment.get_ferry_origin(), false);
			}
			break;
		}
		case army_group_regiment_status::standby:
			if(location != target) {
				regiment.set_status(army_group_regiment_status::move_to_target);
			}
			break;
		case army_group_regiment_status::await_transport:
		{
			if(location.value >= province_definitions.first_sea_province.value) {
				// we somehow got to the ship? good for us
				regiment.set_status(army_group_regiment_status::is_transported);
				break;
			}

			// check that we are still at port
			bool at_ferry_origin = location == regiment.get_ferry_origin();
			if(!at_ferry_origin) {
				regiment_reset_order(regiment);
			} else {
				//check if there are available transports at the port
				dcon::province_id port_to = world.province_get_port_to(location);

				for(auto fleet_membership : fat_group.get_automated_army_group_membership_navy()) {
					auto fleet = fleet_membership.get_navy();
					//ignore moving fleets
					auto path = fleet.get_path();
					if(path.size() > 0) {
						continue;
					}

					auto fleet_location = world.navy_get_location_from_navy_location(fleet);
					if(fleet_location == port_to) {
						// try to fit the regiment there
						auto path_army = command::can_move_army(*this, local_player_nation, army, fleet_location, false);
						if(path_army.size() > 0) {
							command::move_army(*this, local_player_nation, army, fleet_location, false);
							regiment.set_status(army_group_regiment_status::embark);
							regiment.set_await_command_execution_flag(true);
							break;
						}
					}
				}
			}
		}
		break;
		case army_group_regiment_status::is_transported:
			if(location.value >= province_definitions.first_sea_province.value) {
				// handle disembarking:
				auto ferry_target = regiment.get_ferry_target();
				auto port_to = world.province_get_port_to(ferry_target);
				auto transport = world.army_get_army_transport(army);
				auto fleet = world.army_transport_get_navy(transport);
				auto fleet_location = world.navy_get_location_from_navy_location(fleet);

				//if we are at port, then we can try to disembark
				if(fleet_location == port_to) {
					// try to disembark the regiment here
					auto path_army = command::can_move_army(*this, local_player_nation, army, ferry_target, false);
					if(path_army.size() > 0) {
						command::move_army(*this, local_player_nation, army, ferry_target, false);
						regiment.set_await_command_execution_flag(true);
						regiment.set_status(army_group_regiment_status::disembark);
						break;
					}
				}
				break;
			}
			// we are transported but but our location is not a sea location?
			regiment_reset_order(regiment);
			break;
		case army_group_regiment_status::disembark:
			if(location == regiment.get_ferry_target()) {
				regiment.set_status(army_group_regiment_status::move_to_target);
				break;
			}
			// we were trying to disembark at our ferry target but we are not there?
			regiment.set_status(army_group_regiment_status::is_transported);
			break;
		case army_group_regiment_status::embark:
			if(location.value >= province_definitions.first_sea_province.value) {
				regiment.set_status(army_group_regiment_status::is_transported);
				break;
			}
			// we are not moving AND we are at land? ship had sailed without us: wait for the next one
			regiment.set_status(army_group_regiment_status::await_transport);
			break;
		default:
			break;
		}
	}
}

dcon::regiment_automation_data_id state::fill_province(
	dcon::automated_army_group_id group_id,
	dcon::province_id target,
	std::vector<float>& regiments_expectation_ideal
) {
	static std::vector<float> regiments_expectation_current;
	static std::vector<float> regiments_in_candidate_army;

	regiments_expectation_current.resize(military_definitions.unit_base_definitions.size() + 2);
	regiments_in_candidate_army.resize(military_definitions.unit_base_definitions.size() + 2);

	for(uint32_t i = 0; i < military_definitions.unit_base_definitions.size(); ++i) {
		regiments_expectation_current[i] = 0.f;
		regiments_in_candidate_army[i] = 0.f;
	}

	auto fat_group = fatten(world, group_id);

	bool success = false;
	// calculate current regiment expectation

	//regiments with this province as a target
	for(auto regiment_membership : fat_group.get_automated_army_group_membership_regiment()) {
		auto regiment = regiment_membership.get_regiment();
		if(regiment.get_target() == target) {
			auto regiment_type = regiment.get_regiment_from_automation().get_type();
			if(regiment_type) {
				regiments_expectation_current[regiment_type.index()] += 3.f;
			}
		}
	}

	dcon::regiment_automation_data_id final_regiment{};

	// now find a unit to move there
	auto target_port = get_port_for_landing(group_id, target);
	for(auto regiment_membership : fat_group.get_automated_army_group_membership_regiment()) {
		auto regiment = regiment_membership.get_regiment();

		auto current_task = regiment.get_task();

		if(current_task != army_group_regiment_task::idle && current_task != army_group_regiment_task::gather_at_hq) {
			continue;
		}

		auto regiment_type = regiment.get_regiment_from_automation().get_type();

		if(!regiment_type) {
			continue;
		}

		float required =
			regiments_expectation_ideal[regiment_type.index()]
			- regiments_expectation_current[regiment_type.index()];

		if(required >= 2.9f) {
			auto army = regiment.get_regiment_from_automation().get_army_from_army_membership();
			auto path = command::can_move_army(*this, local_player_nation, army, target);
			if(path.empty() && target != army.get_location_from_army_location()) {
				//naval route
				if(target_port && move_to_available_port(group_id, regiment)) {
					regiment.set_ferry_target(target_port);
					regiment.set_target(target);
					return regiment;
				}
			} else {
				//land route
				regiment.set_status(army_group_regiment_status::move_to_target);
				regiment.set_target(target);
				return regiment;
			}
		}
	}

	return {};
}

void state::fill_vector_of_connected_provinces(dcon::province_id p1, bool is_land, std::vector<dcon::province_id>& provinces) {
	provinces.clear();
	if(world.province_get_nation_from_province_ownership(p1) == local_player_nation) {
		if(is_land) {
			auto rid = world.province_get_connected_region_id(p1);
			for(const auto pc : world.nation_get_province_ownership_as_nation(local_player_nation)) {
				if(pc.get_province().get_connected_region_id() == rid
				&& pc.get_province().get_province_control().get_nation() == local_player_nation) {
					provinces.push_back(pc.get_province());
				}
			}
		} else {
			for(const auto pc : world.nation_get_province_ownership_as_nation(local_player_nation)) {
				if(pc.get_province().get_province_control().get_nation() == local_player_nation
				&& pc.get_province().get_is_coast()) {
					provinces.push_back(pc.get_province());
				}
			}
		}
	}
}

struct build_queue_data {
	dcon::province_id p;
	dcon::culture_id c;
	dcon::unit_type_id u;
};

void state::build_up_to_template_land(
	macro_builder_template const& target_template,
	dcon::province_id target_province,
	std::vector<dcon::province_id>& available_provinces,
	std::array<uint8_t, sys::macro_builder_template::max_types>& current_distribution
) {
	// Have to queue commands [temporarily on UI side] or it may mess calculations up
	std::vector<build_queue_data> build_queue;
	auto upper_limit = sys::macro_builder_template::max_types;

	// here we store how many units we need to build
	uint8_t remaining_to_build[sys::macro_builder_template::max_types];
	std::memcpy(remaining_to_build, target_template.amounts, sizeof(remaining_to_build));

	// subtract current amount
	for(dcon::unit_type_id::value_base_t i = 0; i < upper_limit; i++) {
		dcon::unit_type_id utid = dcon::unit_type_id(i);
		if(remaining_to_build[i] < current_distribution[i]) {
			remaining_to_build[i] = 0;
		} else {
			remaining_to_build[i] -= current_distribution[i];
		}
	}

	for(const auto prov : available_provinces) {
		for(const auto p : world.province_get_pop_location_as_province(prov)) {
			auto pop = p.get_pop();
			if(pop.get_poptype() != culture_definitions.soldiers)
				continue;
			int32_t possible = military::regiments_possible_from_pop(*this, p.get_pop());

			auto source = pop.get_regiment_source();
			int32_t used = int32_t(source.end() - source.begin());

			auto constructions = pop.get_province_land_construction_as_pop();
			used += int32_t(constructions.end() - constructions.begin());

			int32_t avail = possible - used;

			if(possible <= 0) {
				continue;
			}
			if(avail <= 0) {
				continue;
			}

			auto unit_types = military_definitions.unit_base_definitions.size();

			for(dcon::unit_type_id::value_base_t i = 0; i < unit_types; i++) {
				dcon::unit_type_id utid = dcon::unit_type_id(i);

				if(!military_definitions.unit_base_definitions[utid].is_land) {
					continue;
				}

				if(remaining_to_build[i] == 0) {
					continue;
				}

				bool can_build = command::can_start_land_unit_construction<false>(
					*this,
					local_player_nation,
					prov,
					pop.get_culture(),
					utid,
					target_province
				);

				if(!can_build) {
					continue;
				}

				for(int32_t j = 0; j < int32_t(remaining_to_build[i]) && j < avail; j++) {
					build_queue.push_back(build_queue_data{ prov, pop.get_culture(), utid });
					remaining_to_build[i]--;
					avail--;
					if(remaining_to_build[i] == 0)
						break;
				}
			}
		}
	}
	// Then flush them all!
	for(const auto& build : build_queue) {
		command::start_land_unit_construction(
			*this,
			local_player_nation,
			build.p,
			build.c,
			build.u,
			target_province
		);
	}
}

// When selecting a province, clear selected armies
void sys::state::set_selected_province(dcon::province_id prov_id) {
	// US31AC3 If a valid province has been selected, reset selection of armies as well
	if(prov_id && map_state.selected_province != prov_id) {
		map_state.unhandled_province_selection = true;
		map_state.selected_province = prov_id;
		game_scene::deselect_units(*this);
		selected_regiments_clear(*this);
		selected_ships_clear(*this);
		game_state_updated.store(true, std::memory_order_release);
	}
	else {
		// Otherwise - just hide the province window and province selection w/o deselecting armies
		map_state.unhandled_province_selection = true;
		map_state.selected_province = prov_id;
		if(ui_state.province_window) {
			ui_state.province_window->set_visible(*this, false);
		}
	}
	current_scene.on_province_selected(*this);
}


void sys::state::set_local_player_nation(dcon::nation_id value) {
	local_player_nation = value;
	map_state.unhandled_province_selection = true;
	game_state_updated.store(true, std::memory_order_release);
}
void selected_regiments_remove(sys::state& state, dcon::regiment_id reg) {
	auto iterator = std::find(state.selected_regiments.begin(), state.selected_regiments.end(), reg);
	if(iterator != state.selected_regiments.end()) {
		state.selected_regiments.erase(iterator);
	}
	state.game_state_updated.store(true, std::memory_order_release);
}

void selected_regiments_add(sys::state& state, dcon::regiment_id reg) {
	auto iterator = std::find(state.selected_regiments.begin(), state.selected_regiments.end(), reg);
	if(iterator == state.selected_regiments.end()) {
		state.selected_regiments.push_back(reg); // only add if not present already
	}
	state.game_state_updated.store(true, std::memory_order_release);
}
// Clear state.selected_regiments of data, maintaining fixed vector size
void selected_regiments_clear(sys::state& state) {
	state.selected_regiments.clear();
	state.game_state_updated.store(true, std::memory_order_release);
}

void selected_ships_remove(sys::state& state, dcon::ship_id ship) {
	auto iterator = std::find(state.selected_ships.begin(), state.selected_ships.end(), ship);
	if(iterator != state.selected_ships.end()) {
		state.selected_ships.erase(iterator);
	}
	state.game_state_updated.store(true, std::memory_order_release);
}

// Clear state.selected_ships of data, maintaining fixed vector size
void selected_ships_add(sys::state& state, dcon::ship_id sh) {
	auto iterator = std::find(state.selected_ships.begin(), state.selected_ships.end(), sh);
	if(iterator == state.selected_ships.end()) {
		state.selected_ships.push_back(sh);
	}
	state.game_state_updated.store(true, std::memory_order_release);
}
void selected_ships_clear(sys::state& state) {
	state.selected_ships.clear();
	state.game_state_updated.store(true, std::memory_order_release);
}

} // namespace sys
