#include "commands.hpp"
#include "demographics.hpp"
#include "economy_templates.hpp"
#include "effects.hpp"
#include "gui_event.hpp"
#include "serialization.hpp"
#include "system_state.hpp"
#include "nations.hpp"
#include "nations_templates.hpp"
#include "politics.hpp"
#include "province_templates.hpp"
#include "rebels.hpp"
#include "triggers.hpp"
#include "ai.hpp"
#include "gui_console.hpp"

#include "base64encode.hpp"

namespace command {

bool is_console_command(command_type t) {
	return uint8_t(t) == 255;
}

void add_to_command_queue(sys::state& state, payload& p) {
	assert(command::can_perform_command(state, p));

	switch(p.type) {
	case command_type::notify_player_joins:
	case command_type::notify_player_leaves:
	case command_type::notify_player_picks_nation:
	case command_type::notify_player_ban:
	case command_type::notify_player_kick:
	case command_type::notify_save_loaded:
	case command_type::notify_reload:
	case command_type::notify_start_game:
	case command_type::notify_stop_game:
	case command_type::notify_player_oos:
	case command_type::notify_pause_game:
	case command_type::chat_message:
		// Notifications can be sent because it's an-always do thing
		break;
	default:
		// Normal commands are discarded iff we are not in the game
		if(!state.current_scene.game_in_progress)
			return;
		state.network_state.is_new_game = false;
		break;
	}

	switch(state.network_mode) {
	case sys::network_mode_type::single_player:
	{
		bool b = state.incoming_commands.try_push(p);
		break;
	}
	case sys::network_mode_type::client:
	case sys::network_mode_type::host:
	{
		if(is_console_command(p.type))
			break;
		state.network_state.outgoing_commands.push(p);
		break;
	}
	default:
		break;
	}
}

void set_rally_point(sys::state& state, dcon::nation_id source, dcon::province_id location, bool naval, bool enable) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::set_rally_point;
	p.source = source;
	p.data.rally_point.location = location;
	p.data.rally_point.naval = naval;
	p.data.rally_point.enable = enable;
	add_to_command_queue(state, p);
}

void execute_set_rally_point(sys::state& state, dcon::nation_id source, dcon::province_id location, bool naval, bool enable) {
	if(state.world.province_get_nation_from_province_ownership(location) != source)
		return;
	if(naval) {
		if(state.world.province_get_is_coast(location))
			state.world.province_set_naval_rally_point(location, enable);
	} else {
		state.world.province_set_land_rally_point(location, enable);
	}
}

void save_game(sys::state& state, dcon::nation_id source, bool and_quit) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::save_game;
	p.source = source;
	p.data.save_game.and_quit = and_quit;
	add_to_command_queue(state, p);
}

void execute_save_game(sys::state& state, dcon::nation_id source, bool and_quit) {
	sys::write_save_file(state);

	if(and_quit) {
		window::close_window(state);
	}
}

void set_national_focus(sys::state& state, dcon::nation_id source, dcon::state_instance_id target_state,
		dcon::national_focus_id focus) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_nat_focus;
	p.source = source;
	p.data.nat_focus.focus = focus;
	p.data.nat_focus.target_state = target_state;
	add_to_command_queue(state, p);
}

bool can_set_national_focus(sys::state& state, dcon::nation_id source, dcon::state_instance_id target_state,
		dcon::national_focus_id focus) {
	if(!focus) {
		return true;
	} else {
		auto num_focuses_set = nations::national_focuses_in_use(state, source);
		auto num_focuses_total = nations::max_national_focuses(state, source);
		auto state_owner = state.world.state_instance_get_nation_from_state_ownership(target_state);

		if(state_owner == source) {
			if(focus == state.national_definitions.flashpoint_focus)
				return false;
			if(auto ideo = state.world.national_focus_get_ideology(focus); ideo) {
				if(state.world.ideology_get_enabled(ideo) == false ||
						(state.world.ideology_get_is_civilized_only(ideo) && !state.world.nation_get_is_civilized(source))) {
					return false;
				}
			}
			auto prov = state.world.state_instance_get_capital(target_state);
			auto k = state.world.national_focus_get_limit(focus);
			if(k && !trigger::evaluate(state, k, trigger::to_generic(prov), trigger::to_generic(state_owner), -1))
				return false;
			return num_focuses_set < num_focuses_total || bool(state.world.state_instance_get_owner_focus(target_state));
		} else {
			auto pc = state.world.nation_get_primary_culture(source);
			if(nations::nation_accepts_culture(state, state_owner, pc))
				return false;

			auto ident = state.world.nation_get_identity_from_identity_holder(source);
			if(state.world.national_identity_get_is_not_releasable(ident))
				return false;

			bool state_contains_core = false;
			province::for_each_province_in_state_instance(state, target_state, [&](dcon::province_id p) {
				state_contains_core = state_contains_core || bool(state.world.get_core_by_prov_tag_key(p, ident));
			});
			bool rank_high = state.world.nation_get_rank(source) > uint16_t(state.defines.colonial_rank);
			bool is_tension_focus = focus == state.national_definitions.flashpoint_focus;
			return state_contains_core && rank_high && is_tension_focus &&
				(num_focuses_set < num_focuses_total || bool(state.world.nation_get_state_from_flashpoint_focus(source))) &&
				bool(state.world.state_instance_get_nation_from_flashpoint_focus(target_state)) == false;
		}
	}
}

void execute_set_national_focus(sys::state& state, dcon::nation_id source, dcon::state_instance_id target_state, dcon::national_focus_id focus) {
	if(state.world.state_instance_get_nation_from_state_ownership(target_state) == source) {
		state.world.state_instance_set_owner_focus(target_state, focus);
	} else {
		if(focus)
			state.world.nation_set_state_from_flashpoint_focus(source, target_state);
		else
			state.world.nation_set_state_from_flashpoint_focus(source, dcon::state_instance_id{});
	}
}

void start_research(sys::state& state, dcon::nation_id source, dcon::technology_id tech) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::start_research;
	p.source = source;
	p.data.start_research.tech = tech;
	add_to_command_queue(state, p);
}

bool can_start_research(sys::state& state, dcon::nation_id source, dcon::technology_id tech) {
	/* Nations can only start researching technologies if, they are not uncivilized, the tech
		 activation date is past by, and all the previous techs (if any) of the same folder index
		 are already researched fully. And they are not already researched. */
	if(!tech)
		return false;
	if(state.world.nation_get_active_technologies(source, tech))
		return false; // Already researched
	if(nations::current_research(state, source) == tech)
		return false; // Already being researched
	if(!state.world.nation_get_is_civilized(source))
		return false; // Must be civilized
	if(state.current_date.to_ymd(state.start_date).year >= state.world.technology_get_year(tech)) {
		// Find previous technology before this one
		dcon::technology_id prev_tech = dcon::technology_id(dcon::technology_id::value_base_t(tech.index() - 1));
		// Previous technology is from the same folder so we have to check that we have researched it beforehand
		if(tech.index() != 0 && state.world.technology_get_folder_index(prev_tech) == state.world.technology_get_folder_index(tech)) {
			// Only allow if all previously researched techs are researched
			return state.world.nation_get_active_technologies(source, prev_tech);
		}
		return true; // First technology on folder can always be researched
	}
	return false;
}

void execute_start_research(sys::state& state, dcon::nation_id source, dcon::technology_id tech) {
	if(state.world.nation_get_current_research(source))
		state.world.nation_set_research_points(source, 0.0f);
	state.world.nation_set_current_research(source, tech);
}

void make_leader(sys::state& state, dcon::nation_id source, bool general) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::make_leader;
	p.source = source;
	p.data.make_leader.is_general = general;
	add_to_command_queue(state, p);
}
bool can_make_leader(sys::state& state, dcon::nation_id source, bool general) {
	return state.world.nation_get_leadership_points(source) >= state.defines.leader_recruit_cost;
}
void execute_make_leader(sys::state& state, dcon::nation_id source, bool general) {
	military::make_new_leader(state, source, general);
}


void give_war_subsidies(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::war_subsidies;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_give_war_subsidies(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	/* Can only perform if, the nations are not at war, the nation isn't already being given war subsidies, and there is
	 * defines:WARSUBSIDY_DIPLOMATIC_COST diplomatic points available. And the target isn't equal to the sender. */
	if(source == target)
		return false; // Can't negotiate with self
	if(military::are_at_war(state, source, target))
		return false; // Can't be at war
	//if(!state.world.nation_get_is_at_war(target))
	//	return false; // target must be at war
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, source);
	if(rel && state.world.unilateral_relationship_get_war_subsidies(rel))
		return false; // Can't already be giving war subsidies

	if(state.world.nation_get_is_player_controlled(source))
		return state.world.nation_get_diplomatic_points(source) >= state.defines.warsubsidy_diplomatic_cost; // Enough diplomatic points
	return true;
}

void execute_add_wargoal_to_crisis(sys::state& state, dcon::nation_id source, new_war_goal_data const& data) {
	if(!can_add_wargoal_to_crisis(state, source, data.target, data.cb_type, data.cb_state, data.cb_tag, data.cb_secondary_nation))
		return;

	bool supports_attacker = source == state.primary_crisis_attacker;
	if(source != state.primary_crisis_attacker && source != state.primary_crisis_defender) {
		for(auto const& participant : state.crisis_participants) {
			if(!participant.id)
				break;
			if(participant.id == source) {
				supports_attacker = participant.supports_attacker;
				break;
			}
		}
	}
	auto& goals = supports_attacker ? state.crisis_attacker_wargoals : state.crisis_defender_wargoals;
	nations::crisis_add_wargoal(goals, military::full_wg{
		source, data.target, data.cb_secondary_nation, data.cb_tag, data.cb_state, data.cb_type
	});

	auto infamy = military::crisis_cb_addition_infamy_cost(state, data.cb_type, source, data.target);
	state.world.nation_get_infamy(source) += infamy * state.defines.crisis_wargoal_infamy_mult;
	state.world.nation_get_diplomatic_points(source) -= 1.0f;
}
void execute_give_war_subsidies(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	nations::adjust_relationship(state, source, target, state.defines.warsubsidy_relation_on_accept);
	state.world.nation_get_diplomatic_points(source) -= state.defines.warsubsidy_diplomatic_cost;
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, source);
	if(!rel)
		rel = state.world.force_create_unilateral_relationship(target, source);

	state.world.unilateral_relationship_set_war_subsidies(rel, true);

	notification::post(state, notification::message{
		[source, target](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_wsub_start_1", text::variable_type::x, source, text::variable_type::y, target);
		},
		"msg_wsub_start_title",
		source, target, dcon::nation_id{},
		sys::message_base_type::war_subsidies_start
	});
}


void cancel_war_subsidies(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_war_subsidies;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_cancel_war_subsidies(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	/* Can only perform if, the nations are not at war, the nation is already being given war subsidies, and there is
	 * defines:CANCELWARSUBSIDY_DIPLOMATIC_COST diplomatic points available. And the target isn't equal to the sender. */
	if(source == target)
		return false; // Can't negotiate with self
	if(military::are_at_war(state, source, target))
		return false; // Can't be at war
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, source);
	if(rel && !state.world.unilateral_relationship_get_war_subsidies(rel))
		return false; // Must already be giving war subsidies
	if(state.world.nation_get_is_player_controlled(source))
		return state.world.nation_get_diplomatic_points(source) >= state.defines.cancelwarsubsidy_diplomatic_cost; // Enough diplomatic points
	return true;
}
void execute_cancel_war_subsidies(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	nations::adjust_relationship(state, source, target, state.defines.cancelwarsubsidy_relation_on_accept);
	state.world.nation_get_diplomatic_points(source) -= state.defines.cancelwarsubsidy_diplomatic_cost;
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, source);
	if(rel)
		state.world.unilateral_relationship_set_war_subsidies(rel, false);

	if(source != state.local_player_nation) {
		notification::post(state, notification::message{
			[source, target](sys::state& state, text::layout_base& contents) {
				text::add_line(state, contents, "msg_wsub_end_1", text::variable_type::x, source, text::variable_type::y, target);
			},
			"msg_wsub_end_title",
			source, target, dcon::nation_id{},
			sys::message_base_type::war_subsidies_end
		});
	}
}


void increase_relations(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::increase_relations;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_increase_relations(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	/* Can only perform if, the nations are not at war, the relation value isn't maxed out at 200, and has
	 * defines:INCREASERELATION_DIPLOMATIC_COST diplomatic points. And the target can't be the same as the sender. */

	if(source == target)
		return false; // Can't negotiate with self

	if(military::are_at_war(state, source, target))
		return false; // Can't be at war

	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(source, target);
	if(state.world.diplomatic_relation_get_value(rel) >= 200.f)
		return false; // Maxed out

	if(state.world.nation_get_is_player_controlled(source))
		return state.world.nation_get_diplomatic_points(source) >= state.defines.increaserelation_diplomatic_cost; // Enough diplomatic points
	return true;
}
void execute_increase_relations(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	nations::adjust_relationship(state, source, target, state.defines.increaserelation_relation_on_accept);
	state.world.nation_get_diplomatic_points(source) -= state.defines.increaserelation_diplomatic_cost;

	notification::post(state, notification::message{
		[source, target](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_inc_rel_1", text::variable_type::x, source, text::variable_type::y, target);
		},
		"msg_inc_rel_title",
		source, target, dcon::nation_id{},
		sys::message_base_type::increase_relation
	});
}

void decrease_relations(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::decrease_relations;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_decrease_relations(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	/* Can only perform if, the nations are not at war, the relation value isn't maxxed out at -200, and has
	 * defines:DECREASERELATION_DIPLOMATIC_COST diplomatic points. And not done to self. */
	if(source == target)
		return false; // Can't negotiate with self
	if(military::are_at_war(state, source, target))
		return false; // Can't be at war
	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(source, target);
	if(rel && state.world.diplomatic_relation_get_value(rel) <= -200.f)
		return false; // Maxxed out
	if(state.world.nation_get_is_player_controlled(source))
		return state.world.nation_get_diplomatic_points(source) >= state.defines.decreaserelation_diplomatic_cost; // Enough diplomatic points
	return true;
}
void execute_decrease_relations(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	nations::adjust_relationship(state, source, target, state.defines.decreaserelation_relation_on_accept);
	state.world.nation_get_diplomatic_points(source) -= state.defines.decreaserelation_diplomatic_cost;

	notification::post(state, notification::message{
		[source, target](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_dec_rel_1", text::variable_type::x, source, text::variable_type::y, target);
		},
		"msg_dec_rel_title",
		source, target, dcon::nation_id{},
		sys::message_base_type::decrease_relation
	});
}

void begin_province_building_construction(sys::state& state, dcon::nation_id source, dcon::province_id prov, economy::province_building_type type) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::begin_province_building_construction;
	p.source = source;
	p.data.start_province_building.location = prov;
	p.data.start_province_building.type = type;
	add_to_command_queue(state, p);
}
bool can_begin_province_building_construction(sys::state& state, dcon::nation_id source, dcon::province_id p, economy::province_building_type type) {

	switch(type) {
	case economy::province_building_type::railroad:
		return province::can_build_railroads(state, p, source);
	case economy::province_building_type::fort:
		return province::can_build_fort(state, p, source);
	case economy::province_building_type::naval_base:
		return province::can_build_naval_base(state, p, source);
	case economy::province_building_type::bank:
	case economy::province_building_type::university:
		return province::can_build_province_building(state, p, source, type);
	default:
		return false;
	}
}
void execute_begin_province_building_construction(sys::state& state, dcon::nation_id source, dcon::province_id p, economy::province_building_type type) {
	if(type == economy::province_building_type::naval_base) {
		auto si = state.world.province_get_state_membership(p);
		if(si)
			si.set_naval_base_is_taken(true);
	}

	if(type != economy::province_building_type::fort && type != economy::province_building_type::naval_base && source != state.world.province_get_nation_from_province_ownership(p)) {
		float amount = 0.0f;
		auto& base_cost = state.economy_definitions.building_definitions[int32_t(type)].cost;
		for(uint32_t j = 0; j < economy::commodity_set::set_size; ++j) {
			if(base_cost.commodity_type[j]) {
				amount += base_cost.commodity_amounts[j] * state.world.commodity_get_cost(base_cost.commodity_type[j]); //base cost
			} else {
				break;
			}
		}
		nations::adjust_foreign_investment(state, source, state.world.province_get_nation_from_province_ownership(p), amount);
	}

	auto new_rr = fatten(state.world, state.world.force_create_province_building_construction(p, source));
	new_rr.set_is_pop_project(false);
	new_rr.set_type(uint8_t(type));
}


void cancel_factory_building_construction(sys::state& state, dcon::nation_id source, dcon::state_instance_id location, dcon::factory_type_id type) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_factory_building_construction;
	p.source = source;
	p.data.start_factory_building.location = location;
	p.data.start_factory_building.type = type;
	add_to_command_queue(state, p);
}
bool can_cancel_factory_building_construction(sys::state& state, dcon::nation_id source, dcon::state_instance_id location, dcon::factory_type_id type) {
	auto owner = state.world.state_instance_get_nation_from_state_ownership(location);
	for(auto c : state.world.state_instance_get_state_building_construction(location)) {
		if(c.get_type() == type) {
			if(c.get_is_pop_project())
				return false;
			if(c.get_nation() != source)
				return false;
			return true;
		}
	}
	return false;
}
void execute_cancel_factory_building_construction(sys::state& state, dcon::nation_id source, dcon::state_instance_id location, dcon::factory_type_id type) {
	auto owner = state.world.state_instance_get_nation_from_state_ownership(location);
	for(auto c : state.world.state_instance_get_state_building_construction(location)) {
		if(c.get_type() == type) {
			if(c.get_is_pop_project())
				return;
			if(c.get_nation() != source)
				return;

			state.world.delete_state_building_construction(c);
			return;
		}
	}
}
void begin_factory_building_construction(sys::state& state, dcon::nation_id source, dcon::state_instance_id location, dcon::factory_type_id type, bool is_upgrade) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::begin_factory_building_construction;
	p.source = source;
	p.data.start_factory_building.location = location;
	p.data.start_factory_building.type = type;
	p.data.start_factory_building.is_upgrade = is_upgrade;
	add_to_command_queue(state, p);
}

bool can_begin_factory_building_construction(sys::state& state, dcon::nation_id source, dcon::state_instance_id location, dcon::factory_type_id type, bool is_upgrade) {

	auto owner = state.world.state_instance_get_nation_from_state_ownership(location);

	/*
	The factory building must be unlocked by the nation.
	Factories cannot be built in a colonial state.
	*/

	if(state.world.nation_get_active_building(source, type) == false && !state.world.factory_type_get_is_available_from_start(type))
		return false;
	if(state.world.province_get_is_colonial(state.world.state_instance_get_capital(location)))
		return false;

	/* There can't be duplicate factories... */
	if(!is_upgrade) {
		// Check factories being built
		bool has_dup = false;
		economy::for_each_new_factory(state, location, [&](economy::new_factory const& nf) { has_dup = has_dup || nf.type == type; });
		if(has_dup)
			return false;

		// Check actual factories
		auto d = state.world.state_instance_get_definition(location);
		for(auto p : state.world.state_definition_get_abstract_state_membership(d))
			if(p.get_province().get_nation_from_province_ownership() == owner)
				for(auto f : p.get_province().get_factory_location())
					if(f.get_factory().get_building_type() == type)
						return false;
	}

	if(state.world.nation_get_is_civilized(source) == false)
		return false;

	if(owner != source) {
		/*
		For foreign investment: the target nation must allow foreign investment, the nation doing the investing must be a great
		power while the target is not a great power, and the nation doing the investing must not be at war with the target nation.
		The nation being invested in must be civilized.
		*/
		if(state.world.nation_get_is_great_power(source) == false || state.world.nation_get_is_great_power(owner) == true)
			return false;
		if(state.world.nation_get_is_civilized(owner) == false)
			return false;

		auto rules = state.world.nation_get_combined_issue_rules(owner);
		if((rules & issue_rule::allow_foreign_investment) == 0)
			return false;

		if(military::are_at_war(state, source, owner))
			return false;
	} else {
		/*
		The nation must have the rule set to allow building / upgrading if this is a domestic target.
		*/

		auto rules = state.world.nation_get_combined_issue_rules(owner);
		if(is_upgrade) {
			if((rules & issue_rule::expand_factory) == 0)
				return false;
		} else {
			if((rules & issue_rule::build_factory) == 0)
				return false;
		}
	}

	if(is_upgrade) {
		// no double upgrade
		for(auto p : state.world.state_instance_get_state_building_construction(location)) {
			if(p.get_type() == type)
				return false;
		}

		// must already exist as a factory
		// For upgrades: no upgrading past max level.
		auto d = state.world.state_instance_get_definition(location);
		for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
			if(p.get_province().get_nation_from_province_ownership() == owner) {
				for(auto f : p.get_province().get_factory_location()) {
					if(f.get_factory().get_building_type() == type && f.get_factory().get_level() < uint8_t(255)) {
						return true;
					}
				}
			}
		}
		return false;
	} else {
		// coastal factories must be built on coast
		if(state.world.factory_type_get_is_coastal(type)) {
			if(!province::state_is_coastal(state, location))
				return false;
		}

		int32_t num_factories = economy::state_factory_count(state, location, owner);
		return num_factories < int32_t(state.defines.factories_per_state);
	}
}

void execute_begin_factory_building_construction(sys::state& state, dcon::nation_id source, dcon::state_instance_id location, dcon::factory_type_id type, bool is_upgrade) {
	auto new_up = fatten(state.world, state.world.force_create_state_building_construction(location, source));
	new_up.set_is_pop_project(false);
	new_up.set_is_upgrade(is_upgrade);
	new_up.set_type(type);

	if(source != state.world.state_instance_get_nation_from_state_ownership(location)) {
		float amount = 0.0f;
		auto& base_cost = state.world.factory_type_get_construction_costs(type);
		for(uint32_t j = 0; j < economy::commodity_set::set_size; ++j) {
			if(base_cost.commodity_type[j]) {
				amount += base_cost.commodity_amounts[j] * state.world.commodity_get_cost(base_cost.commodity_type[j]); //base cost
			} else {
				break;
			}
		}
		nations::adjust_foreign_investment(state, source, state.world.state_instance_get_nation_from_state_ownership(location), amount);
	}
}

void start_naval_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::unit_type_id type, dcon::province_id template_province) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::begin_naval_unit_construction;
	p.source = source;
	p.data.naval_unit_construction.location = location;
	p.data.naval_unit_construction.type = type;
	p.data.naval_unit_construction.template_province = template_province;
	add_to_command_queue(state, p);
}

bool can_start_naval_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::unit_type_id type, dcon::province_id template_province) {
	/*
	The province must be owned and controlled by the building nation, without an ongoing siege.
	The unit type must be available from start / unlocked by the nation
	*/

	if(state.world.province_get_nation_from_province_ownership(location) != source)
		return false;
	if(state.world.province_get_nation_from_province_control(location) != source)
		return false;
	if(state.world.nation_get_active_unit(source, type) == false &&
			state.military_definitions.unit_base_definitions[type].active == false)
		return false;
	auto disarm = state.world.nation_get_disarmed_until(source);
	if(disarm && state.current_date < disarm)
		return false;

	if(state.military_definitions.unit_base_definitions[type].is_land) {
		return false;
	} else {
		/*
		The province must be coastal
		The province must have a naval base of sufficient level, depending on the unit type
		The province may not be overseas for some unit types
		Some units have a maximum number per port where they can built that must be respected
		*/
		if(!state.world.province_get_is_coast(location))
			return false;

		auto overseas_allowed = state.military_definitions.unit_base_definitions[type].can_build_overseas;
		auto level_req = state.military_definitions.unit_base_definitions[type].min_port_level;

		if(state.world.province_get_building_level(location, uint8_t(economy::province_building_type::naval_base)) < level_req)
			return false;

		if(!overseas_allowed && province::is_overseas(state, location))
			return false;

		return true;
	}
}

void execute_start_naval_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::unit_type_id type, dcon::province_id template_province) {
	auto c = fatten(state.world, state.world.try_create_province_naval_construction(location, source));
	c.set_type(type);
	c.set_template_province(template_province);
}

void start_land_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::culture_id soldier_culture, dcon::unit_type_id type, dcon::province_id template_province) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::begin_land_unit_construction;
	p.source = source;
	p.data.land_unit_construction.location = location;
	p.data.land_unit_construction.type = type;
	p.data.land_unit_construction.pop_culture = soldier_culture;
	p.data.land_unit_construction.template_province = template_province;
	add_to_command_queue(state, p);
}
bool can_start_land_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::culture_id soldier_culture, dcon::unit_type_id type, dcon::province_id template_province) {
	/*
	The province must be owned and controlled by the building nation, without an ongoing siege.
	The unit type must be available from start / unlocked by the nation
	*/

	if(state.world.province_get_nation_from_province_ownership(location) != source)
		return false;
	if(state.world.province_get_nation_from_province_control(location) != source)
		return false;
	if(state.world.nation_get_active_unit(source, type) == false &&
			state.military_definitions.unit_base_definitions[type].active == false)
		return false;
	if(state.military_definitions.unit_base_definitions[type].primary_culture && soldier_culture != state.world.nation_get_primary_culture(source) && state.world.nation_get_accepted_cultures(source, soldier_culture) == false) {
		return false;
	}
	auto disarm = state.world.nation_get_disarmed_until(source);
	if(disarm && state.current_date < disarm)
		return false;

	if(state.military_definitions.unit_base_definitions[type].is_land) {
		/*
		Each soldier pop can only support so many regiments (including under construction and rebel regiments)
		If the unit is culturally restricted, there must be an available primary culture/accepted culture soldier pop with space
		*/
		auto soldier = military::find_available_soldier(state, location, soldier_culture);
		return bool(soldier);
	} else {
		return false;
	}
}
void execute_start_land_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::culture_id soldier_culture, dcon::unit_type_id type, dcon::province_id template_province) {
	auto soldier = military::find_available_soldier(state, location, soldier_culture);

	auto c = fatten(state.world, state.world.try_create_province_land_construction(soldier, source));
	c.set_type(type);
	c.set_template_province(template_province);
}

void cancel_naval_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::unit_type_id type) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_naval_unit_construction;
	p.source = source;
	p.data.naval_unit_construction.location = location;
	p.data.naval_unit_construction.type = type;
	add_to_command_queue(state, p);
}

bool can_cancel_naval_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::unit_type_id type) {
	return state.world.province_get_nation_from_province_ownership(location) == source;
}

void execute_cancel_naval_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::unit_type_id type) {
	dcon::province_naval_construction_id c;
	for(auto lc : state.world.province_get_province_naval_construction(location)) {
		if(lc.get_type() == type) {
			c = lc.id;
		}
	}
	state.world.delete_province_naval_construction(c);
}

void cancel_land_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::culture_id soldier_culture, dcon::unit_type_id type) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_land_unit_construction;
	p.source = source;
	p.data.land_unit_construction.location = location;
	p.data.land_unit_construction.type = type;
	p.data.land_unit_construction.pop_culture = soldier_culture;
	add_to_command_queue(state, p);
}
bool can_cancel_land_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::culture_id soldier_culture, dcon::unit_type_id type) {
	return state.world.province_get_nation_from_province_ownership(location) == source;
}
void execute_cancel_land_unit_construction(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::culture_id soldier_culture, dcon::unit_type_id type) {
	dcon::province_land_construction_id c;
	for(auto pop : state.world.province_get_pop_location(location)) {
		for(auto lc : pop.get_pop().get_province_land_construction()) {
			if(lc.get_type() == type) {
				c = lc.id;
			}
		}
	}
	state.world.delete_province_land_construction(c);
}

void delete_factory(sys::state& state, dcon::nation_id source, dcon::factory_id f) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::delete_factory;
	p.source = source;
	p.data.factory.location = state.world.factory_get_province_from_factory_location(f);
	p.data.factory.type = state.world.factory_get_building_type(f);
	add_to_command_queue(state, p);
}
bool can_delete_factory(sys::state& state, dcon::nation_id source, dcon::factory_id f) {
	auto loc = state.world.factory_get_province_from_factory_location(f);
	if(state.world.province_get_nation_from_province_ownership(loc) != source)
		return false;
	auto rules = state.world.nation_get_combined_issue_rules(source);
	if((rules & issue_rule::destroy_factory) == 0)
		return false;
	return true;
}
void execute_delete_factory(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::factory_type_id type) {
	if(state.world.province_get_nation_from_province_ownership(location) != source)
		return;

	auto rules = state.world.nation_get_combined_issue_rules(source);
	if((rules & issue_rule::destroy_factory) == 0)
		return;

	for(auto sc : state.world.state_instance_get_state_building_construction(state.world.province_get_state_membership(location))) {
		if(sc.get_type() == type) {
			state.world.delete_state_building_construction(sc);
			break;
		}
	}

	for(auto f : state.world.province_get_factory_location(location)) {
		if(f.get_factory().get_building_type() == type) {
			state.world.delete_factory(f.get_factory());
			return;
		}
	}
}

void change_factory_settings(sys::state& state, dcon::nation_id source, dcon::factory_id f, uint8_t priority, bool subsidized) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_factory_settings;
	p.source = source;
	p.data.factory.location = state.world.factory_get_province_from_factory_location(f);
	p.data.factory.type = state.world.factory_get_building_type(f);
	p.data.factory.priority = priority;
	p.data.factory.subsidize = subsidized;
	add_to_command_queue(state, p);
}
bool can_change_factory_settings(sys::state& state, dcon::nation_id source, dcon::factory_id f, uint8_t priority, bool subsidized) {
	auto loc = state.world.factory_get_province_from_factory_location(f);
	if(state.world.province_get_nation_from_province_ownership(loc) != source)
		return false;

	auto rules = state.world.nation_get_combined_issue_rules(source);

	auto current_priority = economy::factory_priority(state, f);
	if(priority >= 4)
		return false;

	if(current_priority != priority) {
		if((rules & issue_rule::factory_priority) == 0)
			return false;
	}

	if(subsidized && (rules & issue_rule::can_subsidise) == 0) {
		return false;
	}

	return true;
}
void execute_change_factory_settings(sys::state& state, dcon::nation_id source, dcon::province_id location, dcon::factory_type_id type, uint8_t priority, bool subsidized) {

	if(state.world.province_get_nation_from_province_ownership(location) != source)
		return;

	auto rules = state.world.nation_get_combined_issue_rules(source);

	if(subsidized && (rules & issue_rule::can_subsidise) == 0) {
		return;
	}

	for(auto f : state.world.province_get_factory_location(location)) {
		if(f.get_factory().get_building_type() == type) {
			auto current_priority = economy::factory_priority(state, f.get_factory());
			if(current_priority != priority) {
				if((rules & issue_rule::factory_priority) == 0)
					return;
				economy::set_factory_priority(state, f.get_factory(), priority);
			}
			if(subsidized && !f.get_factory().get_subsidized()) {
				auto& scale = f.get_factory().get_production_scale();
				scale = std::max(scale, 0.5f);
			}
			f.get_factory().set_subsidized(subsidized);
			return;
		}
	}
}

void make_vassal(sys::state& state, dcon::nation_id source, dcon::national_identity_id t) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::make_vassal;
	p.source = source;
	p.data.tag_target.ident = t;
	add_to_command_queue(state, p);
}
bool can_make_vassal(sys::state& state, dcon::nation_id source, dcon::national_identity_id t) {
	return nations::can_release_as_vassal(state, source, t);
}
void execute_make_vassal(sys::state& state, dcon::nation_id source, dcon::national_identity_id t) {
	nations::liberate_nation_from(state, t, source);
	auto holder = state.world.national_identity_get_nation_from_identity_holder(t);
	state.world.force_create_overlord(holder, source);
	if(state.world.nation_get_is_great_power(source)) {
		auto sr = state.world.force_create_gp_relationship(holder, source);
		auto& flags = state.world.gp_relationship_get_status(sr);
		flags = uint8_t((flags & ~nations::influence::level_mask) | nations::influence::level_in_sphere);
		state.world.nation_set_in_sphere_of(holder, source);
	}
	nations::remove_cores_from_owned(state, holder, state.world.nation_get_identity_from_identity_holder(source));
	auto& inf = state.world.nation_get_infamy(source);
	inf = std::max(0.0f, inf + state.defines.release_nation_infamy);
	nations::adjust_prestige(state, source, state.defines.release_nation_prestige);
}

void release_and_play_as(sys::state& state, dcon::nation_id source, dcon::national_identity_id t) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::release_and_play_nation;
	p.source = source;
	p.data.tag_target.ident = t;
	add_to_command_queue(state, p);
}
bool can_release_and_play_as(sys::state& state, dcon::nation_id source, dcon::national_identity_id t) {
	return nations::can_release_as_vassal(state, source, t);
}
void execute_release_and_play_as(sys::state& state, dcon::nation_id source, dcon::national_identity_id t) {
	nations::liberate_nation_from(state, t, source);
	auto holder = state.world.national_identity_get_nation_from_identity_holder(t);
	nations::remove_cores_from_owned(state, holder, state.world.nation_get_identity_from_identity_holder(source));

	if(state.world.nation_get_is_player_controlled(source)) {
		network::switch_player(state, holder, source);
	} else if(state.world.nation_get_is_player_controlled(holder)) {
		network::switch_player(state, source, holder);
	}

	auto old_controller = state.world.nation_get_is_player_controlled(holder);
	state.world.nation_set_is_player_controlled(holder, state.world.nation_get_is_player_controlled(source));
	state.world.nation_set_is_player_controlled(source, old_controller);

	if(state.world.nation_get_is_player_controlled(holder))
		ai::remove_ai_data(state, holder);
	if(state.world.nation_get_is_player_controlled(source))
		ai::remove_ai_data(state, source);

	if(state.local_player_nation == source) {
		state.local_player_nation = holder;
	} else if(state.local_player_nation == holder) {
		state.local_player_nation = source;
	}


	for(auto p : state.world.nation_get_province_ownership(holder)) {
		auto pid = p.get_province();
		state.world.province_set_is_colonial(pid, false);
	}
}

inline bool can_change_budget_settings(sys::state& state, dcon::nation_id source, budget_settings_data const& values) {
	return true;
}

void change_budget_settings(sys::state& state, dcon::nation_id source, budget_settings_data const& values) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_budget;
	p.source = source;
	p.data.budget_data = values;
	add_to_command_queue(state, p);
}
void execute_change_budget_settings(sys::state& state, dcon::nation_id source, budget_settings_data const& values) {
	if(values.administrative_spending != int8_t(-127)) {
		state.world.nation_set_administrative_spending(source, std::clamp(values.administrative_spending, int8_t(0), int8_t(100)));
	}
	if(values.construction_spending != int8_t(-127)) {
		state.world.nation_set_construction_spending(source, std::clamp(values.construction_spending, int8_t(0), int8_t(100)));
	}
	if(values.education_spending != int8_t(-127)) {
		state.world.nation_set_education_spending(source, std::clamp(values.education_spending, int8_t(0), int8_t(100)));
	}
	if(values.land_spending != int8_t(-127)) {
		state.world.nation_set_land_spending(source, std::clamp(values.land_spending, int8_t(0), int8_t(100)));
	}
	if(values.middle_tax != int8_t(-127)) {
		state.world.nation_set_middle_tax(source, std::clamp(values.middle_tax, int8_t(0), int8_t(100)));
	}
	if(values.poor_tax != int8_t(-127)) {
		state.world.nation_set_poor_tax(source, std::clamp(values.poor_tax, int8_t(0), int8_t(100)));
	}
	if(values.rich_tax != int8_t(-127)) {
		state.world.nation_set_rich_tax(source, std::clamp(values.rich_tax, int8_t(0), int8_t(100)));
	}
	if(values.military_spending != int8_t(-127)) {
		state.world.nation_set_military_spending(source, std::clamp(values.military_spending, int8_t(0), int8_t(100)));
	}
	if(values.naval_spending != int8_t(-127)) {
		state.world.nation_set_naval_spending(source, std::clamp(values.naval_spending, int8_t(0), int8_t(100)));
	}
	if(values.social_spending != int8_t(-127)) {
		state.world.nation_set_social_spending(source, std::clamp(values.social_spending, int8_t(0), int8_t(100)));
	}
	if(values.tariffs != int8_t(-127)) {
		state.world.nation_set_tariffs(source, std::clamp(values.tariffs, int8_t(-100), int8_t(100)));
	}
	if(values.domestic_investment != int8_t(-127)) {
		state.world.nation_set_domestic_investment_spending(source, std::clamp(values.domestic_investment, int8_t(0), int8_t(100)));
	}
	if(values.overseas != int8_t(-127)) {
		state.world.nation_set_overseas_spending(source, std::clamp(values.overseas, int8_t(0), int8_t(100)));
	}
	economy::bound_budget_settings(state, source);
}

void start_election(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::start_election;
	p.source = source;
	add_to_command_queue(state, p);
}
bool can_start_election(sys::state& state, dcon::nation_id source) {
	auto type = state.world.nation_get_government_type(source);
	return state.world.government_type_get_has_elections(type) && !politics::is_election_ongoing(state, source);
}
void execute_start_election(sys::state& state, dcon::nation_id source) {
	politics::start_election(state, source);
}

void change_influence_priority(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, uint8_t priority) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_influence_priority;
	p.source = source;
	p.data.influence_priority.influence_target = influence_target;
	p.data.influence_priority.priority = priority;
	add_to_command_queue(state, p);
}
bool can_change_influence_priority(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, uint8_t priority) {
	// The source must be a great power, while the target must not be a great power.
	return state.world.nation_get_is_great_power(source) && !state.world.nation_get_is_great_power(influence_target);
}
void execute_change_influence_priority(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, uint8_t priority) {
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel) {
		rel = state.world.force_create_gp_relationship(influence_target, source);
	}
	auto& flags = state.world.gp_relationship_get_status(rel);
	switch(priority) {
	case 0:
		flags = (flags & ~nations::influence::priority_mask) | nations::influence::priority_zero;
		break;
	case 1:
		flags = (flags & ~nations::influence::priority_mask) | nations::influence::priority_one;
		break;
	case 2:
		flags = (flags & ~nations::influence::priority_mask) | nations::influence::priority_two;
		break;
	case 3:
		flags = (flags & ~nations::influence::priority_mask) | nations::influence::priority_three;
		break;
	default:
		break;
	}
}

void discredit_advisors(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::discredit_advisors;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	p.data.influence_action.gp_target = affected_gp;
	add_to_command_queue(state, p);
}
bool can_discredit_advisors(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	The source must be a great power. The source must have define:DISCREDIT_INFLUENCE_COST influence points. The source may not be
	currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power can be a
	secondary target for this action. To discredit a nation, you must have an opinion of at least "opposed" with the influenced
	nation and you must have a an equal or better opinion level with the influenced nation than the nation you are discrediting
	does.
	*/
	if(!state.world.nation_get_is_great_power(source) || !state.world.nation_get_is_great_power(affected_gp) ||
			state.world.nation_get_is_great_power(influence_target))
		return false;

	if(source == affected_gp)
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(state.world.gp_relationship_get_influence(rel) < state.defines.discredit_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel == nations::influence::level_hostile)
		return false;

	auto orel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, affected_gp);
	if((state.world.gp_relationship_get_status(orel) & nations::influence::is_banned) != 0)
		return false;

	return nations::influence::is_influence_level_greater_or_equal(clevel,
			nations::influence::get_level(state, affected_gp, influence_target));
}
void execute_discredit_advisors(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	A nation is discredited for define:DISCREDIT_DAYS. Being discredited twice does not add these durations together; it just
	resets the timer from the current day. Discrediting a nation "increases" your relationship with them by
	define:DISCREDIT_RELATION_ON_ACCEPT. Discrediting costs define:DISCREDIT_INFLUENCE_COST influence points.
	*/
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	auto orel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, affected_gp);
	if(!orel)
		orel = state.world.force_create_gp_relationship(influence_target, affected_gp);

	state.world.gp_relationship_get_influence(rel) -= state.defines.discredit_influence_cost;
	nations::adjust_relationship(state, source, affected_gp, state.defines.discredit_relation_on_accept);
	state.world.gp_relationship_get_status(orel) |= nations::influence::is_discredited;
	state.world.gp_relationship_set_penalty_expires_date(orel, state.current_date + int32_t(state.defines.discredit_days));

	notification::post(state, notification::message{
		[source, influence_target, affected_gp, enddate = state.current_date + int32_t(state.defines.discredit_days)](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_discredit_1", text::variable_type::x, source, text::variable_type::y, influence_target, text::variable_type::val, affected_gp);
			text::add_line(state, contents, "msg_discredit_2", text::variable_type::x, enddate);
		},
		"msg_discredit_title",
		source, affected_gp, influence_target,
		sys::message_base_type::discredit
	});
}

void expel_advisors(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::expel_advisors;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	p.data.influence_action.gp_target = affected_gp;
	add_to_command_queue(state, p);
}
bool can_expel_advisors(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	The source must be a great power. The source must have define:EXPELADVISORS_INFLUENCE_COST influence points. The source may
	not be currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power
	can be a secondary target for this action. To expel advisors you must have at least neutral opinion with the influenced nation
	and an equal or better opinion level than that of the nation you are expelling.
	*/
	if(!state.world.nation_get_is_great_power(source) || !state.world.nation_get_is_great_power(affected_gp) ||
			state.world.nation_get_is_great_power(influence_target))
		return false;

	if(source == affected_gp)
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(state.world.gp_relationship_get_influence(rel) < state.defines.expeladvisors_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel == nations::influence::level_hostile || clevel == nations::influence::level_opposed)
		return false;

	return nations::influence::is_influence_level_greater_or_equal(clevel,
			nations::influence::get_level(state, affected_gp, influence_target));
}
void execute_expel_advisors(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	Expelling a nation's advisors "increases" your relationship with them by define:EXPELADVISORS_RELATION_ON_ACCEPT. This action
	costs define:EXPELADVISORS_INFLUENCE_COST influence points. Being expelled cancels any ongoing discredit effect. Being
	expelled reduces your influence to zero.
	*/
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	auto orel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, affected_gp);

	state.world.gp_relationship_get_influence(rel) -= state.defines.expeladvisors_influence_cost;
	nations::adjust_relationship(state, source, affected_gp, state.defines.expeladvisors_relation_on_accept);

	if(orel) {
		state.world.gp_relationship_set_influence(orel, 0.0f);
		state.world.gp_relationship_get_status(orel) &= ~nations::influence::is_discredited;
	}

	notification::post(state, notification::message{
		[source, influence_target, affected_gp](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_expel_1", text::variable_type::x, source, text::variable_type::y, influence_target, text::variable_type::val, affected_gp);
		},
		"msg_expel_title",
		source, affected_gp, influence_target,
		sys::message_base_type::expell
	});
}

void ban_embassy(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::ban_embassy;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	p.data.influence_action.gp_target = affected_gp;
	add_to_command_queue(state, p);
}
bool can_ban_embassy(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	The source must be a great power. The source must have define:BANEMBASSY_INFLUENCE_COST influence points. The source may not
	be currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power can
	be a secondary target for this action. To ban a nation you must be at least friendly with the influenced nation and have an
	equal or better opinion level than that of the nation you are expelling.
	*/

	if(!state.world.nation_get_is_great_power(source) || !state.world.nation_get_is_great_power(affected_gp) ||
			state.world.nation_get_is_great_power(influence_target))
		return false;

	if(source == affected_gp)
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(state.world.gp_relationship_get_influence(rel) < state.defines.banembassy_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel != nations::influence::level_friendly && clevel != nations::influence::level_in_sphere)
		return false;

	return nations::influence::is_influence_level_greater_or_equal(clevel,
			nations::influence::get_level(state, affected_gp, influence_target));
}
void execute_ban_embassy(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	Banning a nation's embassy "increases" your relationship with them by define:BANEMBASSY_RELATION_ON_ACCEPT. This action costs
	define:BANEMBASSY_INFLUENCE_COST influence points. The ban embassy effect lasts for define:BANEMBASSY_DAYS. If you are already
	banned, being banned again simply restarts the timer. Being banned cancels out any ongoing discredit effect.
	*/
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	auto orel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, affected_gp);
	if(!orel)
		orel = state.world.force_create_gp_relationship(influence_target, affected_gp);

	state.world.gp_relationship_get_influence(rel) -= state.defines.banembassy_influence_cost;
	nations::adjust_relationship(state, source, affected_gp, state.defines.banembassy_relation_on_accept);
	state.world.gp_relationship_get_status(orel) |= nations::influence::is_banned;
	state.world.gp_relationship_set_influence(orel, 0.0f);
	state.world.gp_relationship_set_penalty_expires_date(orel, state.current_date + int32_t(state.defines.banembassy_days));

	notification::post(state, notification::message{
		[source, influence_target, affected_gp, enddate = state.current_date + int32_t(state.defines.banembassy_days)](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_ban_1", text::variable_type::x, source, text::variable_type::y, influence_target, text::variable_type::val, affected_gp);
			text::add_line(state, contents, "msg_ban_2", text::variable_type::x, enddate);
		},
		"msg_ban_title",
		source, affected_gp, influence_target,
		sys::message_base_type::ban
	});
}

void increase_opinion(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::increase_opinion;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	add_to_command_queue(state, p);
}
bool can_increase_opinion(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target) {
	/*
	The source must be a great power. The source must have define:INCREASEOPINION_INFLUENCE_COST influence points. The source may
	not be currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power
	can be a secondary target for this action. Your current opinion must be less than friendly
	*/
	if(!state.world.nation_get_is_great_power(source) || state.world.nation_get_is_great_power(influence_target))
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(state.world.gp_relationship_get_influence(rel) < state.defines.increaseopinion_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel == nations::influence::level_friendly || clevel == nations::influence::level_in_sphere)
		return false;

	return true;
}
void execute_increase_opinion(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target) {
	/*
	Increasing the opinion of a nation costs define:INCREASEOPINION_INFLUENCE_COST influence points. Opinion can be increased to a
	maximum of friendly.
	*/
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);

	state.world.gp_relationship_get_influence(rel) -= state.defines.increaseopinion_influence_cost;
	auto& l = state.world.gp_relationship_get_status(rel);
	l = nations::influence::increase_level(l);

	notification::post(state, notification::message{
		[source, influence_target](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_op_inc_1", text::variable_type::x, source, text::variable_type::y, influence_target);
		},
		"msg_op_inc_title",
		source, influence_target, dcon::nation_id{},
		sys::message_base_type::increase_opinion
	});
}

void decrease_opinion(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::decrease_opinion;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	p.data.influence_action.gp_target = affected_gp;
	add_to_command_queue(state, p);
}
bool can_decrease_opinion(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	The source must be a great power. The source must have define:DECREASEOPINION_INFLUENCE_COST influence points. The source may
	not be currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power
	can be a secondary target for this action. Decreasing the opinion of another nation requires that you have an opinion of at
	least "opposed" with the influenced nation and you must have a an equal or better opinion level with the influenced nation
	than the nation you are lowering their opinion of does. The secondary target must neither have the influenced nation in sphere
	nor may it already be at hostile opinion with them.
	*/
	if(!state.world.nation_get_is_great_power(source) || !state.world.nation_get_is_great_power(affected_gp) ||
			state.world.nation_get_is_great_power(influence_target))
		return false;

	if(source == affected_gp)
		return false;

	if(state.world.nation_get_in_sphere_of(influence_target) == affected_gp)
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(state.world.gp_relationship_get_influence(rel) < state.defines.decreaseopinion_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel == nations::influence::level_hostile)
		return false;

	if((nations::influence::level_mask &
		state.world.gp_relationship_get_status(state.world.get_gp_relationship_by_gp_influence_pair(influence_target,
			affected_gp))) == nations::influence::level_hostile)
		return false;

	return nations::influence::is_influence_level_greater_or_equal(clevel,
			nations::influence::get_level(state, affected_gp, influence_target));
}
void execute_decrease_opinion(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	Decreasing the opinion of a nation "increases" your relationship with them by define:DECREASEOPINION_RELATION_ON_ACCEPT. This
	actions costs define:DECREASEOPINION_INFLUENCE_COST influence points. Opinion of the influenced nation of the secondary target
	decreases by one step.
	*/
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	auto orel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, affected_gp);
	if(!orel)
		orel = state.world.force_create_gp_relationship(influence_target, affected_gp);

	state.world.gp_relationship_get_influence(rel) -= state.defines.decreaseopinion_influence_cost;
	nations::adjust_relationship(state, source, affected_gp, state.defines.decreaseopinion_relation_on_accept);

	auto& l = state.world.gp_relationship_get_status(orel);
	l = nations::influence::decrease_level(l);

	notification::post(state, notification::message{
		[source, influence_target, affected_gp](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_op_dec_1", text::variable_type::x, source, text::variable_type::y, influence_target, text::variable_type::val, affected_gp);
		},
		"msg_op_dec_title",
		source, affected_gp, influence_target,
		sys::message_base_type::decrease_opinion
	});
}

void add_to_sphere(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::add_to_sphere;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	add_to_command_queue(state, p);
}
bool can_add_to_sphere(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target) {
	/*
	The source must be a great power. The source must have define:ADDTOSPHERE_INFLUENCE_COST influence points. The source may not
	be currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power can
	be a secondary target for this action. The nation must have a friendly opinion of you and my not be in the sphere of another
	nation.
	*/
	if(!state.world.nation_get_is_great_power(source) || state.world.nation_get_is_great_power(influence_target))
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(state.world.gp_relationship_get_influence(rel) < state.defines.addtosphere_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel != nations::influence::level_friendly)
		return false;

	if(state.world.nation_get_in_sphere_of(influence_target))
		return false;

	return true;
}
void execute_add_to_sphere(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target) {
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);

	state.world.gp_relationship_get_influence(rel) -= state.defines.addtosphere_influence_cost;
	auto& l = state.world.gp_relationship_get_status(rel);
	l = nations::influence::increase_level(l);

	state.world.nation_set_in_sphere_of(influence_target, source);

	notification::post(state, notification::message{
		[source, influence_target](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_add_sphere_1", text::variable_type::x, source, text::variable_type::y, influence_target);
		},
		"msg_add_sphere_title",
		source, influence_target, dcon::nation_id{},
		sys::message_base_type::add_to_sphere
	});
}

void remove_from_sphere(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::remove_from_sphere;
	p.source = source;
	p.data.influence_action.influence_target = influence_target;
	p.data.influence_action.gp_target = affected_gp;
	add_to_command_queue(state, p);
}
bool can_remove_from_sphere(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	The source must be a great power. The source must have define:REMOVEFROMSPHERE_INFLUENCE_COST influence points. The source may
	not be currently banned with the direct target or currently on the opposite side of a war involving them. Only a great power
	can be a secondary target for this action. To preform this action you must have an opinion level of friendly with the nation
	you are removing from a sphere.
	*/
	if(!state.world.nation_get_is_great_power(source) || !state.world.nation_get_is_great_power(affected_gp) ||
			state.world.nation_get_is_great_power(influence_target))
		return false;

	if(state.world.nation_get_in_sphere_of(influence_target) != affected_gp)
		return false;

	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);
	if(!rel)
		return false;

	if(source != affected_gp && state.world.gp_relationship_get_influence(rel) < state.defines.removefromsphere_influence_cost)
		return false;

	if((state.world.gp_relationship_get_status(rel) & nations::influence::is_banned) != 0)
		return false;

	if(military::are_at_war(state, source, influence_target))
		return false;

	auto clevel = (nations::influence::level_mask & state.world.gp_relationship_get_status(rel));
	if(clevel != nations::influence::level_friendly && clevel != nations::influence::level_in_sphere)
		return false;

	return true;
}
void execute_remove_from_sphere(sys::state& state, dcon::nation_id source, dcon::nation_id influence_target, dcon::nation_id affected_gp) {
	/*
	Removing a nation from a sphere costs define:REMOVEFROMSPHERE_INFLUENCE_COST influence points. If you remove a nation from
	your own sphere you lose define:REMOVEFROMSPHERE_PRESTIGE_COST prestige and gain define:REMOVEFROMSPHERE_INFAMY_COST infamy.
	Removing a nation from the sphere of another nation "increases" your relationship with the former sphere leader by
	define:REMOVEFROMSPHERE_RELATION_ON_ACCEPT points. The removed nation then becomes friendly with its former sphere leader.
	*/
	auto rel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, source);

	state.world.nation_set_in_sphere_of(influence_target, dcon::nation_id{});

	auto orel = state.world.get_gp_relationship_by_gp_influence_pair(influence_target, affected_gp);
	auto& l = state.world.gp_relationship_get_status(orel);
	l = nations::influence::decrease_level(l);

	if(source != affected_gp) {
		state.world.gp_relationship_get_influence(rel) -= state.defines.removefromsphere_influence_cost;
		nations::adjust_relationship(state, source, affected_gp, state.defines.removefromsphere_relation_on_accept);
	} else {
		state.world.nation_get_infamy(source) += state.defines.removefromsphere_infamy_cost;
		nations::adjust_prestige(state, source, -state.defines.removefromsphere_prestige_cost);
	}

	notification::post(state, notification::message{
		[source, influence_target, affected_gp](sys::state& state, text::layout_base& contents) {
			if(source == affected_gp)
				text::add_line(state, contents, "msg_rem_sphere_1", text::variable_type::x, source, text::variable_type::y, influence_target);
			else
				text::add_line(state, contents, "msg_rem_sphere_2", text::variable_type::x, source, text::variable_type::y, influence_target, text::variable_type::val, affected_gp);
		},
		"msg_rem_sphere_title",
		source, affected_gp, influence_target,
		sys::message_base_type::rem_sphere
	});
}

void upgrade_colony_to_state(sys::state& state, dcon::nation_id source, dcon::state_instance_id si) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::upgrade_colony_to_state;
	p.source = source;
	p.data.generic_location.prov = state.world.state_instance_get_capital(si);
	add_to_command_queue(state, p);
}
bool can_upgrade_colony_to_state(sys::state& state, dcon::nation_id source, dcon::state_instance_id si) {
	return state.world.state_instance_get_nation_from_state_ownership(si) == source && province::can_integrate_colony(state, si);
}
void execute_upgrade_colony_to_state(sys::state& state, dcon::nation_id source, dcon::state_instance_id si) {
	province::upgrade_colonial_state(state, source, si);
}

void invest_in_colony(sys::state& state, dcon::nation_id source, dcon::province_id pr) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::invest_in_colony;
	p.source = source;
	p.data.generic_location.prov = pr;
	add_to_command_queue(state, p);
}
bool can_invest_in_colony(sys::state& state, dcon::nation_id source, dcon::province_id p) {
	auto state_def = state.world.province_get_state_from_abstract_state_membership(p);
	if(!province::is_colonizing(state, source, state_def))
		return province::can_start_colony(state, source, state_def);
	else
		return province::can_invest_in_colony(state, source, state_def);
}
void execute_invest_in_colony(sys::state& state, dcon::nation_id source, dcon::province_id pr) {
	auto state_def = state.world.province_get_state_from_abstract_state_membership(pr);
	if(province::is_colonizing(state, source, state_def)) {
		province::increase_colonial_investment(state, source, state_def);
	} else {
		bool adjacent = [&]() {
			for(auto p : state.world.state_definition_get_abstract_state_membership(state_def)) {
				if(!p.get_province().get_nation_from_province_ownership()) {
					for(auto adj : p.get_province().get_province_adjacency()) {
						auto indx = adj.get_connected_provinces(0) != p.get_province() ? 0 : 1;
						auto o = adj.get_connected_provinces(indx).get_nation_from_province_ownership();
						if(o == source)
							return true;
						if(o.get_overlord_as_subject().get_ruler() == source)
							return true;
					}
				}
			}
			return false;
			}();

			auto new_rel = fatten(state.world, state.world.force_create_colonization(state_def, source));
			new_rel.set_level(uint8_t(1));
			new_rel.set_last_investment(state.current_date);
			new_rel.set_points_invested(uint16_t(state.defines.colonization_interest_cost_initial + (adjacent ? state.defines.colonization_interest_cost_neighbor_modifier : 0.0f)));

			state.world.state_definition_set_colonization_stage(state_def, uint8_t(1));
	}
}

void abandon_colony(sys::state& state, dcon::nation_id source, dcon::province_id pr) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::abandon_colony;
	p.source = source;
	p.data.generic_location.prov = pr;
	add_to_command_queue(state, p);
}

bool can_abandon_colony(sys::state& state, dcon::nation_id source, dcon::province_id pr) {
	auto state_def = state.world.province_get_state_from_abstract_state_membership(pr);
	return province::is_colonizing(state, source, state_def);
}

void execute_abandon_colony(sys::state& state, dcon::nation_id source, dcon::province_id p) {
	auto state_def = state.world.province_get_state_from_abstract_state_membership(p);

	for(auto rel : state.world.state_definition_get_colonization(state_def)) {
		if(rel.get_colonizer() == source) {
			state.world.delete_colonization(rel);
		}
	}
}

void finish_colonization(sys::state& state, dcon::nation_id source, dcon::province_id pr) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::finish_colonization;
	p.source = source;
	p.data.generic_location.prov = pr;
	add_to_command_queue(state, p);
}
bool can_finish_colonization(sys::state& state, dcon::nation_id source, dcon::province_id p) {
	auto state_def = state.world.province_get_state_from_abstract_state_membership(p);
	if(state.world.state_definition_get_colonization_stage(state_def) != 3)
		return false;
	auto rng = state.world.state_definition_get_colonization(state_def);
	if(rng.begin() == rng.end())
		return false;
	return (*rng.begin()).get_colonizer() == source;
}
void execute_finish_colonization(sys::state& state, dcon::nation_id source, dcon::province_id p) {
	auto state_def = state.world.province_get_state_from_abstract_state_membership(p);

	for(auto pr : state.world.state_definition_get_abstract_state_membership(state_def)) {
		if(!pr.get_province().get_nation_from_province_ownership()) {
			province::change_province_owner(state, pr.get_province(), source);
		}
	}

	state.world.state_definition_set_colonization_temperature(state_def, 0.0f);
	state.world.state_definition_set_colonization_stage(state_def, uint8_t(0));

	auto rng = state.world.state_definition_get_colonization(state_def);

	while(rng.begin() != rng.end()) {
		state.world.delete_colonization(*rng.begin());
	}
}

void intervene_in_war(sys::state& state, dcon::nation_id source, dcon::war_id w, bool for_attacker) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::intervene_in_war;
	p.source = source;
	p.data.war_target.war = w;
	p.data.war_target.for_attacker = for_attacker;
	add_to_command_queue(state, p);
}
bool can_intervene_in_war(sys::state& state, dcon::nation_id source, dcon::war_id w, bool for_attacker) {
	/*
	Must be a great power. Must not be involved in or interested in a crisis. Must be at least define:MIN_MONTHS_TO_INTERVENE
	since the war started.
	*/
	if(!nations::is_great_power(state, source))
		return false;
	if(nations::is_involved_in_crisis(state, source))
		return false;
	if(state.current_date < state.world.war_get_start_date(w) + int32_t(30.0f * state.defines.min_months_to_intervene))
		return false;

	/*
	Standard war-joining conditions: can't join if you are already at war against any attacker or defender. Can't join a war
	against your sphere leader or overlord (doesn't apply here obviously). Can't join a crisis war prior to great wars being
	invented (i.e. you have to be in the crisis). Can't join as an attacker against someone you have a truce with.
	*/
	if(!military::joining_war_does_not_violate_constraints(state, source, w, for_attacker))
		return false;
	if(state.world.war_get_is_crisis_war(w) && !state.world.war_get_is_great(w))
		return false;
	if(for_attacker && military::joining_as_attacker_would_break_truce(state, source, w))
		return false;
	if(!for_attacker && military::has_truce_with(state, source, state.world.war_get_primary_attacker(w)))
		return false;

	if(!state.world.war_get_is_great(w)) {
		/*
		If it is not a great war:
		Must be at least friendly with the primary defender. May only join on the defender's side. Defenders must either have no
		wargoals or only status quo. Primary defender must be at defines:MIN_WARSCORE_TO_INTERVENE or less.
		*/

		if(for_attacker)
			return false;
		if(military::defenders_have_non_status_quo_wargoal(state, w))
			return false;

		auto defender = state.world.war_get_primary_defender(w);
		auto rel_w_defender = state.world.get_gp_relationship_by_gp_influence_pair(defender, source);
		auto inf = state.world.gp_relationship_get_status(rel_w_defender) & nations::influence::level_mask;
		if(inf != nations::influence::level_friendly && inf != nations::influence::level_in_sphere)
			return false;

		if(military::primary_warscore(state, w) < -state.defines.min_warscore_to_intervene)
			return false;
	} else {
		/*
		If the war is a great war:
		It is then possible to join the attacking side as well.
		Must have define:GW_INTERVENE_MIN_RELATIONS with the primary defender/attacker to intervene, must have at most
		define:GW_INTERVENE_MAX_EXHAUSTION war exhaustion. Can't join if any nation in your sphere is on the other side Can't join
		if you are allied to any allied to any nation on the other side Can't join if you have units within a nation on the other
		side
		*/
		if(state.world.nation_get_war_exhaustion(source) >= state.defines.gw_intervene_max_exhaustion)
			return false;

		auto primary_on_side = for_attacker ? state.world.war_get_primary_attacker(w) : state.world.war_get_primary_defender(w);
		auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(primary_on_side, source);
		if(state.world.diplomatic_relation_get_value(rel) < state.defines.gw_intervene_min_relations)
			return false;

		for(auto p : state.world.war_get_war_participant(w)) {
			if(p.get_is_attacker() != for_attacker) { // scan nations on other side
				if(p.get_nation().get_in_sphere_of() == source)
					return false;

				auto irel = state.world.get_diplomatic_relation_by_diplomatic_pair(p.get_nation(), source);
				if(state.world.diplomatic_relation_get_are_allied(irel))
					return false;

				for(auto prov : p.get_nation().get_province_ownership()) {
					for(auto arm : prov.get_province().get_army_location()) {
						if(arm.get_army().get_controller_from_army_control() == source)
							return false;
					}
				}
			}
		}
	}
	return true;
}
void execute_intervene_in_war(sys::state& state, dcon::nation_id source, dcon::war_id w, bool for_attacker) {
	if(!state.world.war_get_is_great(w)) {
		bool status_quo_added = false;
		for(auto wg : state.world.war_get_wargoals_attached(w)) {
			if(military::is_defender_wargoal(state, w, wg.get_wargoal()) &&
					(wg.get_wargoal().get_type().get_type_bits() & military::cb_flag::po_status_quo) != 0) {
				status_quo_added = true;
				break;
			}
		}
		if(!status_quo_added) {
			military::add_wargoal(state, w, source, state.world.war_get_primary_attacker(w), state.military_definitions.standard_status_quo, dcon::state_definition_id{},
					dcon::national_identity_id{}, dcon::nation_id{});
		}
	}

	military::add_to_war(state, w, source, for_attacker);
}

void suppress_movement(sys::state& state, dcon::nation_id source, dcon::movement_id m) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::suppress_movement;
	p.source = source;
	p.data.movement.iopt = state.world.movement_get_associated_issue_option(m);
	p.data.movement.tag = state.world.movement_get_associated_independence(m);
	add_to_command_queue(state, p);
}
bool can_suppress_movement(sys::state& state, dcon::nation_id source, dcon::movement_id m) {
	if(state.world.movement_get_nation_from_movement_within(m) != source)
		return false;
	if(state.world.movement_get_pop_movement_membership(m).begin() == state.world.movement_get_pop_movement_membership(m).end())
		return false;
	return state.world.nation_get_suppression_points(source) >= rebel::get_suppression_point_cost(state, m);
}
void execute_suppress_movement(sys::state& state, dcon::nation_id source, dcon::issue_option_id iopt,
		dcon::national_identity_id tag) {
	dcon::movement_id m;
	if(iopt) {
		m = rebel::get_movement_by_position(state, source, iopt);
	} else if(tag) {
		m = rebel::get_movement_by_independence(state, source, tag);
	}
	if(!m)
		return;
	state.world.nation_get_suppression_points(source) -= rebel::get_suppression_point_cost(state, m);
	rebel::suppress_movement(state, source, m);
}

void civilize_nation(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::civilize_nation;
	p.source = source;
	add_to_command_queue(state, p);
}
bool can_civilize_nation(sys::state& state, dcon::nation_id source) {
	return state.world.nation_get_modifier_values(source, sys::national_mod_offsets::civilization_progress_modifier) >= 1.0f && !state.world.nation_get_is_civilized(source);
}
void execute_civilize_nation(sys::state& state, dcon::nation_id source) {
	nations::make_civilized(state, source);
}

void appoint_ruling_party(sys::state& state, dcon::nation_id source, dcon::political_party_id pa) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::appoint_ruling_party;
	p.source = source;
	p.data.political_party.p = pa;
	add_to_command_queue(state, p);
}
bool can_appoint_ruling_party(sys::state& state, dcon::nation_id source, dcon::political_party_id p) {
	/*
	The ideology of the ruling party must be permitted by the government form. There can't be an ongoing election. It can't be the
	current ruling party. The government must allow the player to set the ruling party. The ruling party can manually be changed
	at most once per year.
	*/
	if(state.world.nation_get_ruling_party(source) == p)
		return false;
	if(!politics::political_party_is_active(state, source, p))
		return false;
	if(!politics::can_appoint_ruling_party(state, source))
		return false;

	auto last_change = state.world.nation_get_ruling_party_last_appointed(source);
	if(last_change && state.current_date < last_change + 365)
		return false;

	if(politics::is_election_ongoing(state, source))
		return false;

	auto gov = state.world.nation_get_government_type(source);
	auto new_ideology = state.world.political_party_get_ideology(p);
	if((state.world.government_type_get_ideologies_allowed(gov) & ::culture::to_bits(new_ideology)) == 0) {
		return false;
	}

	return true;
}
void execute_appoint_ruling_party(sys::state& state, dcon::nation_id source, dcon::political_party_id p) {
	politics::appoint_ruling_party(state, source, p);
}

void enact_reform(sys::state& state, dcon::nation_id source, dcon::reform_option_id r) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_reform_option;
	p.source = source;
	p.data.reform_selection.r = r;
	add_to_command_queue(state, p);
}
bool can_enact_reform(sys::state& state, dcon::nation_id source, dcon::reform_option_id r) {
	if(source == state.local_player_nation && state.cheat_data.always_allow_reforms)
		return true;

	bool is_military = state.world.reform_get_reform_type(state.world.reform_option_get_parent_reform(r)) ==
		uint8_t(culture::issue_category::military);
	if(is_military)
		return politics::can_enact_military_reform(state, source, r);
	else
		return politics::can_enact_economic_reform(state, source, r);
}
void execute_enact_reform(sys::state& state, dcon::nation_id source, dcon::reform_option_id r) {
	nations::enact_reform(state, source, r);
	event::update_future_events(state);
}

void enact_issue(sys::state& state, dcon::nation_id source, dcon::issue_option_id i) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_issue_option;
	p.source = source;
	p.data.issue_selection.r = i;
	add_to_command_queue(state, p);
}
bool can_enact_issue(sys::state& state, dcon::nation_id source, dcon::issue_option_id i) {
	if(source == state.local_player_nation && state.cheat_data.always_allow_reforms)
		return true;

	auto type = state.world.issue_get_issue_type(state.world.issue_option_get_parent_issue(i));
	if(type == uint8_t(culture::issue_type::political))
		return politics::can_enact_political_reform(state, source, i);
	else if(type == uint8_t(culture::issue_type::social))
		return politics::can_enact_social_reform(state, source, i);
	else
		return false;
}
void execute_enact_issue(sys::state& state, dcon::nation_id source, dcon::issue_option_id i) {
	nations::enact_issue(state, source, i);
	event::update_future_events(state);
}

void become_interested_in_crisis(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::become_interested_in_crisis;
	p.source = source;
	add_to_command_queue(state, p);
}
bool can_become_interested_in_crisis(sys::state& state, dcon::nation_id source) {
	/*
	Not already interested in the crisis. Is a great power. Not at war. The crisis must have already gotten its initial backers.
	*/
	if(!nations::is_great_power(state, source))
		return false;

	if(state.world.nation_get_is_at_war(source))
		return false;

	if(state.world.nation_get_disarmed_until(source) && state.current_date < state.world.nation_get_disarmed_until(source))
		return false;

	if(state.current_crisis_mode != sys::crisis_mode::heating_up)
		return false;

	for(auto& i : state.crisis_participants) {
		if(i.id == source)
			return false;
		if(!i.id)
			return true;
	}

	return true;
}
void execute_become_interested_in_crisis(sys::state& state, dcon::nation_id source) {
	for(auto& i : state.crisis_participants) {
		if(!i.id) {
			i.id = source;
			i.merely_interested = true;
			return;
		}
	}
}

void take_sides_in_crisis(sys::state& state, dcon::nation_id source, bool join_attacker) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::take_sides_in_crisis;
	p.source = source;
	p.data.crisis_join.join_attackers = join_attacker;
	add_to_command_queue(state, p);
}
bool can_take_sides_in_crisis(sys::state& state, dcon::nation_id source, bool join_attacker) {
	/*
	Must not be involved in the crisis already. Must be interested in the crisis. Must be a great power. Must not be disarmed. The
	crisis must have already gotten its initial backers.
	*/

	if(state.current_crisis_mode != sys::crisis_mode::heating_up)
		return false;

	for(auto& i : state.crisis_participants) {
		if(i.id == source)
			return i.merely_interested == true;
		if(!i.id)
			return false;
	}
	return false;
}
void execute_take_sides_in_crisis(sys::state& state, dcon::nation_id source, bool join_attacker) {
	for(auto& i : state.crisis_participants) {
		if(i.id == source) {
			i.merely_interested = false;
			i.supports_attacker = join_attacker;

			notification::post(state, notification::message{
				[source, join_attacker](sys::state& state, text::layout_base& contents) {
					text::add_line(state, contents, join_attacker ? "msg_crisis_vol_join_1" : "msg_crisis_vol_join_2", text::variable_type::x, source);
				},
				"msg_crisis_vol_join_title",
				source, dcon::nation_id{}, dcon::nation_id{},
				sys::message_base_type::crisis_voluntary_join
			});

			return;
		}
		if(!i.id)
			return;
	}
}

bool can_change_stockpile_settings(sys::state& state, dcon::nation_id source, dcon::commodity_id c, float target_amount,
		bool draw_on_stockpiles) {
	return true;
}

void change_stockpile_settings(sys::state& state, dcon::nation_id source, dcon::commodity_id c, float target_amount,
		bool draw_on_stockpiles) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_stockpile_settings;
	p.source = source;
	p.data.stockpile_settings.amount = target_amount;
	p.data.stockpile_settings.c = c;
	p.data.stockpile_settings.draw_on_stockpiles = draw_on_stockpiles;
	add_to_command_queue(state, p);
}

void execute_change_stockpile_settings(sys::state& state, dcon::nation_id source, dcon::commodity_id c, float target_amount,
		bool draw_on_stockpiles) {
	state.world.nation_set_stockpile_targets(source, c, target_amount);
	state.world.nation_set_drawing_on_stockpiles(source, c, draw_on_stockpiles);
}

void take_decision(sys::state& state, dcon::nation_id source, dcon::decision_id d) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::take_decision;
	p.source = source;
	p.data.decision.d = d;
	add_to_command_queue(state, p);
}
bool can_take_decision(sys::state& state, dcon::nation_id source, dcon::decision_id d) {
	if(!(state.world.nation_get_is_player_controlled(source) && state.cheat_data.always_potential_decisions)) {
		auto condition = state.world.decision_get_potential(d);
		if(condition && !trigger::evaluate(state, condition, trigger::to_generic(source), trigger::to_generic(source), 0))
			return false;
	}
	if(!(state.world.nation_get_is_player_controlled(source) && state.cheat_data.always_allow_decisions)) {
		auto condition = state.world.decision_get_allow(d);
		if(condition && !trigger::evaluate(state, condition, trigger::to_generic(source), trigger::to_generic(source), 0))
			return false;
	}
	return true;
}
void execute_take_decision(sys::state& state, dcon::nation_id source, dcon::decision_id d) {
	if(auto e = state.world.decision_get_effect(d); e) {
		effect::execute(state, e, trigger::to_generic(source), trigger::to_generic(source), 0, uint32_t(state.current_date.value),
				uint32_t(source.index() << 4 ^ d.index()));
		event::update_future_events(state);
	}

	notification::post(state, notification::message{
		[source, d, when = state.current_date](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_decision_1", text::variable_type::x, source, text::variable_type::y, state.world.decision_get_name(d));
			if(auto e = state.world.decision_get_effect(d); e) {
				text::add_line(state, contents, "msg_decision_2");
				ui::effect_description(state, contents, e, trigger::to_generic(source), trigger::to_generic(source), 0, uint32_t(when.value),
					uint32_t(source.index() << 4 ^ d.index()));
			}
		},
		"msg_decision_title",
		source, dcon::nation_id{}, dcon::nation_id{},
		sys::message_base_type::decision
	});
}

void make_event_choice(sys::state& state, event::pending_human_n_event const& e, uint8_t option_id) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::make_n_event_choice;
	p.source = e.n;
	p.data.pending_human_n_event.date = e.date;
	p.data.pending_human_n_event.e = e.e;
	p.data.pending_human_n_event.from_slot = e.from_slot;
	p.data.pending_human_n_event.ft = e.ft;
	p.data.pending_human_n_event.opt_choice = option_id;
	p.data.pending_human_n_event.primary_slot = e.primary_slot;
	p.data.pending_human_n_event.pt = e.pt;
	p.data.pending_human_n_event.r_hi = e.r_hi;
	p.data.pending_human_n_event.r_lo = e.r_lo;
	add_to_command_queue(state, p);
}
void make_event_choice(sys::state& state, event::pending_human_f_n_event const& e, uint8_t option_id) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::make_f_n_event_choice;
	p.source = e.n;
	p.data.pending_human_f_n_event.date = e.date;
	p.data.pending_human_f_n_event.e = e.e;
	p.data.pending_human_f_n_event.opt_choice = option_id;
	p.data.pending_human_f_n_event.r_hi = e.r_hi;
	p.data.pending_human_f_n_event.r_lo = e.r_lo;
	add_to_command_queue(state, p);
}
void make_event_choice(sys::state& state, event::pending_human_p_event const& e, uint8_t option_id) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::make_p_event_choice;
	p.source = state.world.province_get_nation_from_province_ownership(e.p);
	p.data.pending_human_p_event.date = e.date;
	p.data.pending_human_p_event.e = e.e;
	p.data.pending_human_p_event.p = e.p;
	p.data.pending_human_p_event.from_slot = e.from_slot;
	p.data.pending_human_p_event.ft = e.ft;
	p.data.pending_human_p_event.opt_choice = option_id;
	p.data.pending_human_p_event.r_hi = e.r_hi;
	p.data.pending_human_p_event.r_lo = e.r_lo;
	add_to_command_queue(state, p);
}
void make_event_choice(sys::state& state, event::pending_human_f_p_event const& e, uint8_t option_id) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::make_f_p_event_choice;
	p.source = state.world.province_get_nation_from_province_ownership(e.p);
	p.data.pending_human_f_p_event.date = e.date;
	p.data.pending_human_f_p_event.e = e.e;
	p.data.pending_human_f_p_event.p = e.p;
	p.data.pending_human_f_p_event.opt_choice = option_id;
	p.data.pending_human_f_p_event.r_hi = e.r_hi;
	p.data.pending_human_f_p_event.r_lo = e.r_lo;
	add_to_command_queue(state, p);
}
void execute_make_event_choice(sys::state& state, dcon::nation_id source, pending_human_n_event_data const& e) {
	event::take_option(state,
			event::pending_human_n_event {e.r_lo, e.r_hi, e.primary_slot, e.from_slot, e.date, e.e, source, e.pt, e.ft}, e.opt_choice);
	event::update_future_events(state);
}
void execute_make_event_choice(sys::state& state, dcon::nation_id source, pending_human_f_n_event_data const& e) {
	event::take_option(state, event::pending_human_f_n_event {e.r_lo, e.r_hi, e.date, e.e, source}, e.opt_choice);
	event::update_future_events(state);
}
void execute_make_event_choice(sys::state& state, dcon::nation_id source, pending_human_p_event_data const& e) {
	if(source != state.world.province_get_nation_from_province_ownership(e.p))
		return;

	event::take_option(state, event::pending_human_p_event {e.r_lo, e.r_hi, e.from_slot, e.date, e.e, e.p, e.ft}, e.opt_choice);
	event::update_future_events(state);
}
void execute_make_event_choice(sys::state& state, dcon::nation_id source, pending_human_f_p_event_data const& e) {
	if(source != state.world.province_get_nation_from_province_ownership(e.p))
		return;

	event::take_option(state, event::pending_human_f_p_event {e.r_lo, e.r_hi, e.date, e.e, e.p}, e.opt_choice);
	event::update_future_events(state);
}

void fabricate_cb(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id type) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::fabricate_cb;
	p.source = source;
	p.data.cb_fabrication.target = target;
	p.data.cb_fabrication.type = type;
	add_to_command_queue(state, p);
}
bool can_fabricate_cb(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id type) {
	if(source == target)
		return false;

	if(state.world.nation_get_constructing_cb_type(source))
		return false;

	/*
	Can't fabricate on someone you are at war with. Requires
	defines:MAKE_CB_DIPLOMATIC_COST diplomatic points. Can't fabricate on your sphere members
	*/

	// Allow subjects to declare wars if can_use of CB definition allows for that as per Vanilla logic.
	auto ol = state.world.nation_get_overlord_as_subject(source);
	if(state.defines.alice_allow_subjects_declare_wars < 1 && state.world.overlord_get_ruler(ol) && state.world.overlord_get_ruler(ol) != target)
		return false;

	if(state.world.nation_get_in_sphere_of(target) == source)
		return false;

	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.make_cb_diplomatic_cost)
		return false;

	if(military::are_at_war(state, target, source))
		return false;

	if(military::has_truce_with(state, source, target))
		return false;

	/*
	must be able to fabricate cb
	*/

	auto bits = state.world.cb_type_get_type_bits(type);
	if((bits & (military::cb_flag::always | military::cb_flag::is_not_constructing_cb)) != 0)
		return false;

	if(!military::cb_conditions_satisfied(state, source, target, type))
		return false;

	return true;
}

void execute_fabricate_cb(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id type) {
	state.world.nation_set_constructing_cb_target(source, target);
	state.world.nation_set_constructing_cb_type(source, type);
	state.world.nation_get_diplomatic_points(source) -= state.defines.make_cb_diplomatic_cost;
}

bool can_cancel_cb_fabrication(sys::state& state, dcon::nation_id source) {
	return true;
}

void cancel_cb_fabrication(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_cb_fabrication;
	p.source = source;
	add_to_command_queue(state, p);
}
void execute_cancel_cb_fabrication(sys::state& state, dcon::nation_id source) {
	state.world.nation_set_constructing_cb_target(source, dcon::nation_id{});
	state.world.nation_set_constructing_cb_is_discovered(source, false);
	state.world.nation_set_constructing_cb_progress(source, 0.0f);
	state.world.nation_set_constructing_cb_type(source, dcon::cb_type_id{});
}

void ask_for_military_access(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::ask_for_military_access;
	p.source = asker;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_ask_for_access(sys::state& state, dcon::nation_id asker, dcon::nation_id target, bool ignore_cost) {
	/*
	Must have defines:ASKMILACCESS_DIPLOMATIC_COST diplomatic points. Must not be at war against each other. Must not already have
	military access.
	*/
	if(asker == target)
		return false;

	if(!ignore_cost && state.world.nation_get_is_player_controlled(asker) && state.world.nation_get_diplomatic_points(asker) < state.defines.askmilaccess_diplomatic_cost)
		return false;

	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
	if(state.world.unilateral_relationship_get_military_access(rel))
		return false;

	if(military::are_at_war(state, asker, target))
		return false;

	return true;
}
void execute_ask_for_access(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	state.world.nation_get_diplomatic_points(asker) -= state.defines.askmilaccess_diplomatic_cost;

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = target;
	m.from = asker;
	m.type = diplomatic_message::type::access_request;

	diplomatic_message::post(state, m);
}

void give_military_access(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::give_military_access;
	p.source = asker;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_give_military_access(sys::state& state, dcon::nation_id asker, dcon::nation_id target, bool ignore_cost) {
	if(asker == target)
		return false;

	if(!ignore_cost && state.world.nation_get_is_player_controlled(asker) && state.world.nation_get_diplomatic_points(asker) < state.defines.givemilaccess_diplomatic_cost)
		return false;

	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(asker, target);
	if(state.world.unilateral_relationship_get_military_access(rel))
		return false;

	if(military::are_at_war(state, asker, target))
		return false;

	return true;
}
void execute_give_military_access(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	state.world.nation_get_diplomatic_points(asker) -= state.defines.givemilaccess_diplomatic_cost;

	auto urel = state.world.get_unilateral_relationship_by_unilateral_pair(asker, target);
	if(!urel) {
		urel = state.world.force_create_unilateral_relationship(asker, target);
	}
	state.world.unilateral_relationship_set_military_access(urel, true);
	nations::adjust_relationship(state, asker, target, state.defines.givemilaccess_relation_on_accept);
}

void ask_for_alliance(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::ask_for_alliance;
	p.source = asker;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_ask_for_alliance(sys::state& state, dcon::nation_id asker, dcon::nation_id target, bool ignore_cost) {
	/*
	Must not have an alliance. Must not be in a war against each other. Costs defines:ALLIANCE_DIPLOMATIC_COST diplomatic points.
	Great powers may not form an alliance while there is an active crisis. Vassals and substates may only form an alliance with
	their overlords.
	*/
	if(asker == target)
		return false;

	if(!ignore_cost && state.world.nation_get_is_player_controlled(asker) && state.world.nation_get_diplomatic_points(asker) < state.defines.alliance_diplomatic_cost)
		return false;

	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(target, asker);
	if(state.world.diplomatic_relation_get_are_allied(rel))
		return false;

	if(state.world.nation_get_is_great_power(asker) && state.world.nation_get_is_great_power(target) &&
			state.current_crisis != sys::crisis_type::none) {
		return false;
	}

	auto ol = state.world.nation_get_overlord_as_subject(asker);
	if(state.world.overlord_get_ruler(ol) && state.defines.alice_allow_subjects_declare_wars == 0)
		return false;
	auto ol2 = state.world.nation_get_overlord_as_subject(target);
	if(state.world.overlord_get_ruler(ol2) && state.defines.alice_allow_subjects_declare_wars == 0)
		return false;

	if(military::are_at_war(state, asker, target))
		return false;
	return true;
}
void execute_ask_for_alliance(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!can_ask_for_alliance(state, asker, target))
		return;

	state.world.nation_get_diplomatic_points(asker) -= state.defines.alliance_diplomatic_cost;

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = target;
	m.from = asker;
	m.type = diplomatic_message::type::alliance_request;

	diplomatic_message::post(state, m);
}

void toggle_interested_in_alliance(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_interested_in_alliance;
	p.source = asker;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_toggle_interested_in_alliance(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(asker == target)
		return false;
	return true;
}
void execute_toggle_interested_in_alliance(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!can_toggle_interested_in_alliance(state, asker, target))
		return;
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
	if(!rel)
		rel = state.world.force_create_unilateral_relationship(target, asker);
	state.world.unilateral_relationship_set_interested_in_alliance(rel, !state.world.unilateral_relationship_get_interested_in_alliance(rel));
}

void state_transfer(sys::state& state, dcon::nation_id asker, dcon::nation_id target, dcon::state_definition_id sid) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::state_transfer;
	p.source = asker;
	p.data.state_transfer.target = target;
	p.data.state_transfer.state = sid;
	add_to_command_queue(state, p);
}
bool can_state_transfer(sys::state& state, dcon::nation_id asker, dcon::nation_id target, dcon::state_definition_id sid) {
	/* (No state specified) To state transfer: Can't be same asker into target, both must be players. If any are great powers,
	they can't state transfer when a crisis occurs. They can't be subjects. They can't be in a state of war */
	if(asker == target)
		return false;
	if(!state.world.nation_get_is_player_controlled(asker) || !state.world.nation_get_is_player_controlled(target))
		return false;
	if(state.current_crisis != sys::crisis_type::none)
		return false;
	auto ol = state.world.nation_get_overlord_as_subject(asker);
	if(state.world.overlord_get_ruler(ol))
		return false;
	auto ol2 = state.world.nation_get_overlord_as_subject(target);
	if(state.world.overlord_get_ruler(ol2))
		return false;
	if(state.world.nation_get_is_at_war(asker) || state.world.nation_get_is_at_war(target))
		return false;
	//Redundant, if we're at war already, we will return false:
	//if(military::are_at_war(state, asker, target))
	//	return false;
	// "Asker gives to target"
	for(const auto ab : state.world.state_definition_get_abstract_state_membership(sid)) {
		if(ab.get_province().get_province_ownership().get_nation() == asker) {
			// Must be controlled by us (if not, it means there are rebels, and we don't allow
			// state transfers on states with rebels)
			if(ab.get_province().get_province_control().get_nation() != asker)
				return false;
		}
	}
	if(state.world.nation_get_owned_state_count(asker) == 1)
		return false;
	return true;
}
void execute_state_transfer(sys::state& state, dcon::nation_id asker, dcon::nation_id target, dcon::state_definition_id sid) {
	if(!can_state_transfer(state, asker, target, sid))
		return;

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = target;
	m.from = asker;
	m.type = diplomatic_message::type::state_transfer;
	m.data.state = sid;
	diplomatic_message::post(state, m);
}

void call_to_arms(sys::state& state, dcon::nation_id asker, dcon::nation_id target, dcon::war_id w) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::call_to_arms;
	p.source = asker;
	p.data.call_to_arms.target = target;
	p.data.call_to_arms.war = w;
	add_to_command_queue(state, p);
}
bool can_call_to_arms(sys::state& state, dcon::nation_id asker, dcon::nation_id target, dcon::war_id w, bool ignore_cost) {
	if(asker == target)
		return false;

	if(!ignore_cost && state.world.nation_get_is_player_controlled(asker) && state.world.nation_get_diplomatic_points(asker) < state.defines.callally_diplomatic_cost)
		return false;

	if(!nations::are_allied(state, asker, target) && !(state.world.war_get_primary_defender(w) == asker && state.world.nation_get_in_sphere_of(asker) == target))
		return false;

	if(military::is_civil_war(state, w))
		return false;

	if(!military::standard_war_joining_is_possible(state, w, target, military::is_attacker(state, w, asker)))
		return false;

	if(state.world.war_get_is_crisis_war(w) && !state.military_definitions.great_wars_enabled)
		return false;

	return true;
}
void execute_call_to_arms(sys::state& state, dcon::nation_id asker, dcon::nation_id target, dcon::war_id w) {
	state.world.nation_get_diplomatic_points(asker) -= state.defines.callally_diplomatic_cost;

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = target;
	m.from = asker;
	m.data.war = w;
	m.type = diplomatic_message::type::call_ally_request;

	diplomatic_message::post(state, m);
}

void respond_to_diplomatic_message(sys::state& state, dcon::nation_id source, dcon::nation_id from, diplomatic_message::type type,
		bool accept) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::respond_to_diplomatic_message;
	p.source = source;
	p.data.message.accept = accept;
	p.data.message.from = from;
	p.data.message.type = type;
	add_to_command_queue(state, p);
}
void execute_respond_to_diplomatic_message(sys::state& state, dcon::nation_id source, dcon::nation_id from,
		diplomatic_message::type type, bool accept) {
	for(auto& m : state.pending_messages) {
		if(m.type == type && m.from == from && m.to == source) {

			if(accept)
				diplomatic_message::accept(state, m);
			else
				diplomatic_message::decline(state, m);

			m.type = diplomatic_message::type::none;

			return;
		}
	}
}

void cancel_military_access(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_military_access;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_cancel_military_access(sys::state& state, dcon::nation_id source, dcon::nation_id target, bool ignore_cost) {
	if(source == target)
		return false;

	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, source);
	if(!ignore_cost && state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.cancelaskmilaccess_diplomatic_cost)
		return false;

	if(state.world.unilateral_relationship_get_military_access(rel))
		return true;
	else
		return false;
}
void execute_cancel_military_access(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, source);
	if(rel)
		state.world.unilateral_relationship_set_military_access(rel, false);

	state.world.nation_get_diplomatic_points(source) -= state.defines.cancelaskmilaccess_diplomatic_cost;
	nations::adjust_relationship(state, source, target, state.defines.cancelaskmilaccess_relation_on_accept);

	notification::post(state, notification::message{
		[source, target](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_access_canceled_a_1", text::variable_type::x, source, text::variable_type::y, target);
		},
		"msg_access_canceled_a_title",
		source, target, dcon::nation_id{},
		sys::message_base_type::mil_access_end
	});
}

void cancel_given_military_access(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_given_military_access;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_cancel_given_military_access(sys::state& state, dcon::nation_id source, dcon::nation_id target, bool ignore_cost) {
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(source, target);

	if(!ignore_cost && state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.cancelgivemilaccess_diplomatic_cost)
		return false;

	if(state.world.unilateral_relationship_get_military_access(rel))
		return true;
	else
		return false;
}
void execute_cancel_given_military_access(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(source, target);
	if(rel)
		state.world.unilateral_relationship_set_military_access(rel, false);

	state.world.nation_get_diplomatic_points(source) -= state.defines.cancelgivemilaccess_diplomatic_cost;
	nations::adjust_relationship(state, source, target, state.defines.cancelgivemilaccess_relation_on_accept);

	if(source != state.local_player_nation) {
		notification::post(state, notification::message{
			[source, target](sys::state& state, text::layout_base& contents) {
				text::add_line(state, contents, "msg_access_canceled_b_1", text::variable_type::x, source, text::variable_type::y, target);
			},
			"msg_access_canceled_b_title",
			source, target, dcon::nation_id{},
			sys::message_base_type::mil_access_end
		});
	}
}

void cancel_alliance(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_alliance;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_cancel_alliance(sys::state& state, dcon::nation_id source, dcon::nation_id target, bool ignore_cost) {
	if(source == target)
		return false;

	if(!ignore_cost && state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.cancelalliance_diplomatic_cost)
		return false;

	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(target, source);
	if(!state.world.diplomatic_relation_get_are_allied(rel))
		return false;

	//if(military::are_allied_in_war(state, source, target))
	//	return false;

	auto ol = state.world.nation_get_overlord_as_subject(source);
	if(state.world.overlord_get_ruler(ol) == target)
		return false;

	return true;
}
void execute_cancel_alliance(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	state.world.nation_get_diplomatic_points(source) -= state.defines.cancelalliance_diplomatic_cost;
	nations::adjust_relationship(state, source, target, state.defines.cancelalliance_relation_on_accept);

	nations::break_alliance(state, source, target);
}

void declare_war(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id primary_cb,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation, bool call_attacker_allies, bool run_conference) {

	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::declare_war;
	p.source = source;
	p.data.new_war.target = target;
	p.data.new_war.primary_cb = primary_cb;
	p.data.new_war.cb_state = cb_state;
	p.data.new_war.cb_tag = cb_tag;
	p.data.new_war.cb_secondary_nation = cb_secondary_nation;
	p.data.new_war.call_attacker_allies = call_attacker_allies;
	p.data.new_war.run_conference = run_conference;
	add_to_command_queue(state, p);
}

bool can_declare_war(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id primary_cb,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation, bool run_conference) {
	if(run_conference && state.current_crisis_mode != sys::crisis_mode::inactive)
		return false;
	if(run_conference && state.great_nations.size() < 2)
		return false;

	dcon::nation_id real_target = target;

	auto target_ol_rel = state.world.nation_get_overlord_as_subject(target);
	if(state.world.overlord_get_ruler(target_ol_rel) && state.world.overlord_get_ruler(target_ol_rel) != source)
		real_target = state.world.overlord_get_ruler(target_ol_rel);

	if(source == target || source == real_target)
		return false;

	if(state.world.nation_get_owned_province_count(target) == 0 || state.world.nation_get_owned_province_count(real_target) == 0)
		return false;

	if(military::are_allied_in_war(state, source, real_target) || military::are_at_war(state, source, real_target))
		return false;

	if(nations::are_allied(state, real_target, source))
		return false;

	auto source_ol_rel = state.world.nation_get_overlord_as_subject(source);
	if(state.world.overlord_get_ruler(source_ol_rel) && state.world.overlord_get_ruler(source_ol_rel) != real_target)
		return false;

	if(state.world.nation_get_in_sphere_of(real_target) == source)
		return false;

	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.declarewar_diplomatic_cost)
		return false;

	// check CB validity
	if(!military::cb_instance_conditions_satisfied(state, source, target, primary_cb, cb_state, cb_tag, cb_secondary_nation))
		return false;

	return true;
}

void execute_declare_war(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id primary_cb,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation, bool call_attacker_allies, bool run_conference) {
	if(run_conference && (state.current_crisis_mode != sys::crisis_mode::inactive || state.great_nations.size() < 2))
		return;

	state.world.nation_get_diplomatic_points(source) -= state.defines.declarewar_diplomatic_cost;
	nations::adjust_relationship(state, source, target, state.defines.declarewar_relation_on_accept);

	dcon::nation_id real_target = target;

	auto target_ol_rel = state.world.nation_get_overlord_as_subject(target);
	if(state.world.overlord_get_ruler(target_ol_rel) && state.world.overlord_get_ruler(target_ol_rel) != source)
		real_target = state.world.overlord_get_ruler(target_ol_rel);

	if(military::has_truce_with(state, source, real_target)) {
		auto cb_infamy = military::truce_break_cb_infamy(state, primary_cb);
		auto cb_militancy = military::truce_break_cb_militancy(state, primary_cb);
		auto cb_prestige_loss = military::truce_break_cb_prestige_cost(state, primary_cb);

		state.world.nation_get_infamy(source) += cb_infamy;
		nations::adjust_prestige(state, source, cb_prestige_loss);

		for(auto prov : state.world.nation_get_province_ownership(source)) {
			for(auto pop : prov.get_province().get_pop_location()) {
				auto mil = pop_demographics::get_militancy(state, pop.get_pop());
				pop_demographics::set_militancy(state, pop.get_pop().id, std::min(mil + cb_militancy, 10.0f));
			}
		}
	} else if((state.world.cb_type_get_type_bits(primary_cb) &
			(military::cb_flag::always | military::cb_flag::is_not_constructing_cb)) == 0) {
		state.world.nation_get_infamy(source) += military::war_declaration_infamy_cost(state, primary_cb, source, target);
	}

	// remove used cb
	auto current_cbs = state.world.nation_get_available_cbs(source);
	for(uint32_t i = current_cbs.size(); i-- > 0;) {
		if(current_cbs[i].cb_type == primary_cb && current_cbs[i].target == target) {
			current_cbs.remove_at(i);
			break;
		}
	}

	if(run_conference) {
		nations::cleanup_crisis(state);
		state.current_crisis = sys::crisis_type::wargoals;
		nations::crisis_add_wargoal(state.crisis_attacker_wargoals, military::full_wg{
			source, target, cb_secondary_nation, cb_tag, cb_state, primary_cb
		});
		state.crisis_temperature = 0.0f;
		if(state.world.nation_get_is_great_power(target))
			state.primary_crisis_defender = target;
		if(state.world.nation_get_is_great_power(source))
			state.primary_crisis_attacker = source;

		notification::post(state, notification::message{
			[st = cb_state](sys::state& state, text::layout_base& contents) {
				text::add_line(state, contents, "msg_new_crisis_1", text::variable_type::x, st);
			},
			"msg_new_crisis_title",
			state.local_player_nation, dcon::nation_id{}, dcon::nation_id{},
			sys::message_base_type::crisis_starts
		});

		state.last_crisis_end_date = state.current_date;
		if(!state.primary_crisis_attacker) {
			state.current_crisis_mode = sys::crisis_mode::finding_attacker;
			state.crisis_last_checked_gp = state.great_nations[0].nation != state.primary_crisis_defender ? 0 : 1;
			nations::ask_to_attack_in_crisis(state, state.great_nations[state.crisis_last_checked_gp].nation);
		} else if(!state.primary_crisis_defender) {
			state.current_crisis_mode = sys::crisis_mode::finding_defender;
			state.crisis_last_checked_gp = state.great_nations[0].nation != state.primary_crisis_attacker ? 0 : 1;
			nations::ask_to_defend_in_crisis(state, state.great_nations[state.crisis_last_checked_gp].nation);
		} else {
			state.current_crisis_mode = sys::crisis_mode::finding_defender;
		}
	} else {
		auto war = military::create_war(state, source, target, primary_cb, cb_state, cb_tag, cb_secondary_nation);
		military::call_defender_allies(state, war);
		if(call_attacker_allies) {
			military::call_attacker_allies(state, war);
		}
	}
}

void add_war_goal(sys::state& state, dcon::nation_id source, dcon::war_id w, dcon::nation_id target, dcon::cb_type_id cb_type,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::add_war_goal;
	p.source = source;
	p.data.new_war_goal.target = target;
	p.data.new_war_goal.cb_type = cb_type;
	p.data.new_war_goal.cb_state = cb_state;
	p.data.new_war_goal.cb_tag = cb_tag;
	p.data.new_war_goal.cb_secondary_nation = cb_secondary_nation;
	p.data.new_war_goal.war = w;
	add_to_command_queue(state, p);
}
bool can_add_war_goal(sys::state& state, dcon::nation_id source, dcon::war_id w, dcon::nation_id target, dcon::cb_type_id cb_type,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation) {
	/*
	The nation adding the war goal must have positive war score against the target of the war goal (see below). And the nation
	must be already able to use the CB in question (e.g. it as fabricated previously) or it must be a constructible CB and the
	nation adding the war goal must have overall jingoism support >= defines:WARGOAL_JINGOISM_REQUIREMENT (x
	defines:GW_JINGOISM_REQUIREMENT_MOD in a great war).
	*/
	if(source == target)
		return false;

	if(state.world.nation_get_is_player_controlled(source) && state.cheat_data.always_allow_wargoals)
		return true;

	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.addwargoal_diplomatic_cost)
		return false;

	bool is_attacker = military::is_attacker(state, w, source);
	bool target_in_war = false;

	for(auto par : state.world.war_get_war_participant(w)) {
		if(par.get_nation() == target) {
			if(par.get_is_attacker() == is_attacker)
				return false;
			target_in_war = true;
			break;
		}
	}

	if(!is_attacker && military::defenders_have_status_quo_wargoal(state, w))
		return false;

	if(!target_in_war)
		return false;

	// prevent duplicate war goals
	if(military::war_goal_would_be_duplicate(state, source, w, target, cb_type, cb_state, cb_tag, cb_secondary_nation))
		return false;

	if((state.world.cb_type_get_type_bits(cb_type) & military::cb_flag::always) == 0) {
		bool cb_fabbed = false;
		for(auto& fab_cb : state.world.nation_get_available_cbs(source)) {
			if(fab_cb.cb_type == cb_type && fab_cb.target == target) {
				cb_fabbed = true;
				break;
			}
		}
		if(!cb_fabbed) {
			if((state.world.cb_type_get_type_bits(cb_type) & military::cb_flag::is_not_constructing_cb) != 0)
				return false; // can only add a constructable cb this way

			auto totalpop = state.world.nation_get_demographics(source, demographics::total);
			auto jingoism_perc = totalpop > 0 ? state.world.nation_get_demographics(source, demographics::to_key(state, state.culture_definitions.jingoism)) / totalpop : 0.0f;

			if(state.world.war_get_is_great(w)) {
				if(jingoism_perc < state.defines.wargoal_jingoism_requirement * state.defines.gw_wargoal_jingoism_requirement_mod)
					return false;
			} else {
				if(jingoism_perc < state.defines.wargoal_jingoism_requirement)
					return false;
			}
		}
	}
	if(!military::cb_instance_conditions_satisfied(state, source, target, cb_type, cb_state, cb_tag, cb_secondary_nation))
		return false;

	return true;
}
void execute_add_war_goal(sys::state& state, dcon::nation_id source, dcon::war_id w, dcon::nation_id target,
		dcon::cb_type_id cb_type, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag,
		dcon::nation_id cb_secondary_nation) {

	if(!can_add_war_goal(state, source, w, target, cb_type, cb_state, cb_tag, cb_secondary_nation))
		return;

	state.world.nation_get_diplomatic_points(source) -= state.defines.addwargoal_diplomatic_cost;
	nations::adjust_relationship(state, source, target, state.defines.addwargoal_relation_on_accept);

	float infamy = military::cb_addition_infamy_cost(state, w, cb_type, source, target);
	state.world.nation_get_infamy(source) += infamy;

	military::add_wargoal(state, w, source, target, cb_type, cb_state, cb_tag, cb_secondary_nation);
}

void start_peace_offer(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::war_id war, bool is_concession) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::start_peace_offer;
	p.source = source;
	p.data.new_offer.target = target;
	p.data.new_offer.war = war;
	p.data.new_offer.is_concession = is_concession;
	add_to_command_queue(state, p);
}
bool can_start_peace_offer(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::war_id war, bool is_concession) {
	assert(source);
	assert(target);
	{
		auto ol = state.world.nation_get_overlord_as_subject(source);
		if(state.world.overlord_get_ruler(ol) && !(state.world.war_get_primary_attacker(war) == source || state.world.war_get_primary_defender(war) == source))
			return false;
	}
	{
		auto ol = state.world.nation_get_overlord_as_subject(target);
		if(state.world.overlord_get_ruler(ol) && !(state.world.war_get_primary_attacker(war) == target || state.world.war_get_primary_defender(war) == target))
			return false;
	}

	if(state.world.war_get_primary_attacker(war) == source) {
		if(military::get_role(state, war, target) != military::war_role::defender)
			return false;
	} else if(state.world.war_get_primary_defender(war) == source) {
		if(military::get_role(state, war, target) != military::war_role::attacker)
			return false;
	} else if(state.world.war_get_primary_attacker(war) == target) {
		if(military::get_role(state, war, source) != military::war_role::defender)
			return false;
	} else if(state.world.war_get_primary_defender(war) == target) {
		if(military::get_role(state, war, source) != military::war_role::attacker)
			return false;
	} else {
		return false;
	}

	if(state.world.war_get_is_crisis_war(war)) {
		if((state.world.war_get_primary_attacker(war) != source || state.world.war_get_primary_defender(war) != target) &&
				(state.world.war_get_primary_attacker(war) != target || state.world.war_get_primary_defender(war) != source)) {

			return false; // no separate peace
		}
	}

	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	return !pending;
}
void execute_start_peace_offer(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::war_id war, bool is_concession) {
	auto offer = fatten(state.world, state.world.create_peace_offer());
	offer.set_target(target);
	offer.set_war_from_war_settlement(war);
	offer.set_is_concession(is_concession);
	offer.set_nation_from_pending_peace_offer(source);
}

void start_crisis_peace_offer(sys::state& state, dcon::nation_id source, bool is_concession) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::start_crisis_peace_offer;
	p.source = source;
	p.data.new_offer.is_concession = is_concession;
	add_to_command_queue(state, p);
}
bool can_start_crisis_peace_offer(sys::state& state, dcon::nation_id source, bool is_concession) {
	if(source != state.primary_crisis_attacker && source != state.primary_crisis_defender)
		return false;
	if(state.current_crisis_mode != sys::crisis_mode::heating_up)
		return false;

	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	return !pending;
}
void execute_start_crisis_peace_offer(sys::state& state, dcon::nation_id source, bool is_concession) {
	auto offer = fatten(state.world, state.world.create_peace_offer());
	offer.set_is_concession(is_concession);
	offer.set_nation_from_pending_peace_offer(source);
	offer.set_is_crisis_offer(true);

	if(state.current_crisis == sys::crisis_type::liberation) {
		if((source == state.primary_crisis_attacker && !is_concession) ||
				(source != state.primary_crisis_attacker && is_concession)) {
			auto new_wg = fatten(state.world, state.world.create_wargoal());
			new_wg.set_added_by(state.primary_crisis_attacker);
			new_wg.set_associated_state(state.world.state_instance_get_definition(state.crisis_state));
			new_wg.set_associated_tag(state.crisis_liberation_tag);
			new_wg.set_peace_offer_from_peace_offer_item(offer);
			new_wg.set_target_nation(state.world.state_instance_get_nation_from_state_ownership(state.crisis_state));
			new_wg.set_type(state.military_definitions.crisis_liberate);
		}
	} else if(state.current_crisis == sys::crisis_type::colonial) {
		auto colonizers = state.world.state_definition_get_colonization(state.crisis_colony);

		if((colonizers.end() - colonizers.begin()) >= 2) {
			auto attacking_colonizer = (*colonizers.begin()).get_colonizer();
			auto defending_colonizer = (*(colonizers.begin() + 1)).get_colonizer();

			if((source == state.primary_crisis_attacker && !is_concession) ||
					(source != state.primary_crisis_attacker && is_concession)) {
				auto new_wg = fatten(state.world, state.world.create_wargoal());
				new_wg.set_added_by(attacking_colonizer);
				new_wg.set_associated_state(state.crisis_colony);
				new_wg.set_peace_offer_from_peace_offer_item(offer);
				new_wg.set_target_nation(defending_colonizer);
				new_wg.set_type(state.military_definitions.crisis_colony);
			} else {
				auto new_wg = fatten(state.world, state.world.create_wargoal());
				new_wg.set_added_by(defending_colonizer);
				new_wg.set_associated_state(state.crisis_colony);
				new_wg.set_peace_offer_from_peace_offer_item(offer);
				new_wg.set_target_nation(attacking_colonizer);
				new_wg.set_type(state.military_definitions.crisis_colony);
			}
		}
	}
}

void add_to_peace_offer(sys::state& state, dcon::nation_id source, dcon::wargoal_id goal) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::add_peace_offer_term;
	p.source = source;
	p.data.offer_wargoal.wg = goal;
	add_to_command_queue(state, p);
}
bool can_add_to_peace_offer(sys::state& state, dcon::nation_id source, dcon::wargoal_id goal) {
	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	if(!pending)
		return false;

	auto war = state.world.peace_offer_get_war_from_war_settlement(pending);
	auto wg = fatten(state.world, goal);
	auto target = state.world.peace_offer_get_target(pending);

	if(!war)
		return false;

	if(wg.get_war_from_wargoals_attached() != war)
		return false;

	//int32_t total = military::cost_of_peace_offer(state, pending);
	//int32_t new_wg_cost = military::peace_cost(state, war, wg.get_type(), wg.get_added_by(), wg.get_target_nation(), wg.get_secondary_nation(), wg.get_associated_state(), wg.get_associated_tag());

	//if(total + new_wg_cost > 100)
	//	return false;

	if(state.world.war_get_primary_attacker(war) == source && state.world.war_get_primary_defender(war) == target) {
		return true;
	}
	if(state.world.war_get_primary_attacker(war) == target && state.world.war_get_primary_defender(war) == source) {
		return true;
	}

	if(state.world.peace_offer_get_is_concession(pending)) {
		if(state.world.war_get_primary_attacker(war) == source || state.world.war_get_primary_defender(war) == source) {
			if(wg.get_added_by() == target)
				return true;
			if(wg.get_added_by().get_overlord_as_subject().get_ruler() == target)
				return true;
			return false;
		} else {
			if(wg.get_target_nation() == source)
				return true;
			if(wg.get_target_nation().get_overlord_as_subject().get_ruler() == source)
				return true;
			return false;
		}
	} else {
		if(state.world.war_get_primary_attacker(war) == source || state.world.war_get_primary_defender(war) == source) {
			if(wg.get_target_nation() == target)
				return true;
			if(wg.get_target_nation().get_overlord_as_subject().get_ruler() == target)
				return true;
			return false;
		} else {
			if(wg.get_added_by() == target)
				return true;
			if(wg.get_added_by().get_overlord_as_subject().get_ruler() == target)
				return true;
			return false;
		}
	}
}
void execute_add_to_peace_offer(sys::state& state, dcon::nation_id source, dcon::wargoal_id goal) {
	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	state.world.force_create_peace_offer_item(pending, goal);
}

void add_to_crisis_peace_offer(sys::state& state, dcon::nation_id source, dcon::nation_id wargoal_from, dcon::nation_id target,
		dcon::cb_type_id primary_cb, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag,
		dcon::nation_id cb_secondary_nation) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::add_wargoal_to_crisis_offer;
	p.source = source;
	p.data.crisis_invitation.invited = wargoal_from;
	p.data.crisis_invitation.target = target;
	p.data.crisis_invitation.cb_type = primary_cb;
	p.data.crisis_invitation.cb_state = cb_state;
	p.data.crisis_invitation.cb_tag = cb_tag;
	p.data.crisis_invitation.cb_secondary_nation = cb_secondary_nation;
	add_to_command_queue(state, p);
}
bool can_add_to_crisis_peace_offer(sys::state& state, dcon::nation_id source, dcon::nation_id wargoal_from,
		dcon::nation_id target, dcon::cb_type_id primary_cb, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag,
		dcon::nation_id cb_secondary_nation) {

	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	if(!pending)
		return false;

	auto war = state.world.peace_offer_get_war_from_war_settlement(pending);
	if(war)
		return false;

	bool found = false;
	if(state.current_crisis == sys::crisis_type::wargoals) {
		bool include_attacker_goals = (source == state.primary_crisis_attacker) != state.world.peace_offer_get_is_concession(pending);
		auto const& goals = include_attacker_goals ? state.crisis_attacker_wargoals : state.crisis_defender_wargoals;
		auto matches = [&](std::vector<military::full_wg> const& goals) {
			for(auto const& goal : goals) {
				if(!goal.cb)
					break;
				if(goal.added_by == wargoal_from && goal.target_nation == target && goal.cb == primary_cb && goal.state == cb_state &&
						goal.wg_tag == cb_tag && goal.secondary_nation == cb_secondary_nation)
					return true;
			}
			return false;
		};
		found = matches(goals);
	} else {
		found = [&]() {
			for(auto& par : state.crisis_participants) {
				if(!par.id)
					return false;
				if(par.id == wargoal_from)
					return cb_state == par.joined_with_offer.wargoal_state && cb_tag == par.joined_with_offer.wargoal_tag &&
							cb_secondary_nation == par.joined_with_offer.wargoal_secondary_nation && target == par.joined_with_offer.target &&
							primary_cb == par.joined_with_offer.wargoal_type;
			}
			return false;
		}();
	}

		if(!found)
			return false;

		// no duplicates
		for(auto wg : state.world.peace_offer_get_peace_offer_item(pending)) {
			if(wg.get_wargoal().get_added_by() == wargoal_from &&
					(state.current_crisis != sys::crisis_type::wargoals ||
							(wg.get_wargoal().get_target_nation() == target && wg.get_wargoal().get_type() == primary_cb &&
							wg.get_wargoal().get_associated_state() == cb_state && wg.get_wargoal().get_associated_tag() == cb_tag &&
							wg.get_wargoal().get_secondary_nation() == cb_secondary_nation)))
				return false;
		}

		return true;
}
void execute_add_to_crisis_peace_offer(sys::state& state, dcon::nation_id source, crisis_invitation_data const& data) {
	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);

	auto wg = fatten(state.world, state.world.create_wargoal());
	wg.set_peace_offer_from_peace_offer_item(pending);
	wg.set_added_by(data.invited);
	wg.set_associated_state(data.cb_state);
	wg.set_associated_tag(data.cb_tag);
	wg.set_secondary_nation(data.cb_secondary_nation);
	wg.set_target_nation(data.target);
	wg.set_type(data.cb_type);
}

void send_peace_offer(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::send_peace_offer;
	p.source = source;
	add_to_command_queue(state, p);
}
bool can_send_peace_offer(sys::state& state, dcon::nation_id source) {
	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	if(!pending || !state.world.peace_offer_get_war_from_war_settlement(pending))
		return false;
	return true;
}
void execute_send_peace_offer(sys::state& state, dcon::nation_id source) {
	auto pending_offer = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	auto in_war = state.world.peace_offer_get_war_from_war_settlement(pending_offer);

	if(!in_war) {
		return;
	}

	auto target = state.world.peace_offer_get_target(pending_offer);

	// A concession offer must be accepted when target concedes all wargoals
	if(military::directed_warscore(state, in_war, source, target) < 0.0f && state.world.peace_offer_get_is_concession(pending_offer)) {
		if(military::cost_of_peace_offer(state, pending_offer) >= 100) {
			military::implement_peace_offer(state, pending_offer);
			return;
		}

		auto containseverywargoal = true;
		for(auto poi : state.world.peace_offer_get_peace_offer_item(pending_offer)) {

			auto foundmatch = false;
			for(auto wg : state.world.war_get_wargoals_attached(in_war)) {
				if(wg.get_wargoal().id == poi.get_wargoal().id) {
					foundmatch = true;
					break;
				}
			}

			if(!foundmatch) {
				containseverywargoal = false;
				break;
			}
		}

		if(containseverywargoal) {
			military::implement_peace_offer(state, pending_offer);
		}
	}

	// A peace offer must be accepted when war score reaches 100.
	if(military::directed_warscore(state, in_war, source, target) >= 100.0f && (!target.get_is_player_controlled() || !state.world.peace_offer_get_is_concession(pending_offer)) && military::cost_of_peace_offer(state, pending_offer) <= 100) {

		military::implement_peace_offer(state, pending_offer);
	}
	else {
		diplomatic_message::message m;
		memset(&m, 0, sizeof(diplomatic_message::message));
		m.to = target;
		m.from = source;
		m.data.peace = pending_offer;
		m.type = diplomatic_message::type::peace_offer;

		diplomatic_message::post(state, m);
	}
}

void add_wargoal_to_crisis(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id cb_type,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::add_wargoal_to_crisis;
	p.source = source;
	p.data.new_war_goal.target = target;
	p.data.new_war_goal.cb_type = cb_type;
	p.data.new_war_goal.cb_state = cb_state;
	p.data.new_war_goal.cb_tag = cb_tag;
	p.data.new_war_goal.cb_secondary_nation = cb_secondary_nation;
	add_to_command_queue(state, p);
}

bool can_add_wargoal_to_crisis(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::cb_type_id cb_type,
		dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation) {
	if(state.current_crisis != sys::crisis_type::wargoals || state.current_crisis_mode != sys::crisis_mode::heating_up ||
			!source || !target || source == target)
		return false;
	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < 1.0f)
		return false;

	bool source_supports_attacker = false;
	bool source_is_committed = source == state.primary_crisis_attacker || source == state.primary_crisis_defender;
	if(source == state.primary_crisis_attacker) {
		source_supports_attacker = true;
	} else if(source != state.primary_crisis_defender) {
		for(auto const& participant : state.crisis_participants) {
			if(!participant.id)
				break;
			if(participant.id == source && !participant.merely_interested) {
				source_supports_attacker = participant.supports_attacker;
				source_is_committed = true;
				break;
			}
		}
	}
	if(!source_is_committed)
		return false;

	bool target_is_committed = target == state.primary_crisis_attacker || target == state.primary_crisis_defender;
	if(target == state.primary_crisis_attacker || target == state.primary_crisis_defender) {
		if((target == state.primary_crisis_attacker) == source_supports_attacker)
			return false;
	} else {
		for(auto const& participant : state.crisis_participants) {
			if(!participant.id)
				break;
			if(participant.id == target && !participant.merely_interested) {
				target_is_committed = true;
				if(participant.supports_attacker == source_supports_attacker)
					return false;
				break;
			}
		}
	}
	if(!target_is_committed)
		return false;

	auto cb_bits = state.world.cb_type_get_type_bits(cb_type);
	if((cb_bits & military::cb_flag::always) == 0 && (cb_bits & military::cb_flag::is_not_constructing_cb) != 0)
		return false;
	if(!military::cb_instance_conditions_satisfied(state, source, target, cb_type, cb_state, cb_tag, cb_secondary_nation))
		return false;

	auto const& goals = source_supports_attacker ? state.crisis_attacker_wargoals : state.crisis_defender_wargoals;
	bool has_empty_slot = false;
	for(auto const& goal : goals) {
		if(!goal.cb) {
			has_empty_slot = true;
			break;
		}
		if(goal.added_by == source && goal.target_nation == target && goal.secondary_nation == cb_secondary_nation &&
				goal.wg_tag == cb_tag && goal.state == cb_state && goal.cb == cb_type)
			return false;
	}
	return has_empty_slot;
}

void send_crisis_peace_offer(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::send_crisis_peace_offer;
	p.source = source;
	add_to_command_queue(state, p);
}
bool can_send_crisis_peace_offer(sys::state& state, dcon::nation_id source) {
	auto pending = state.world.nation_get_peace_offer_from_pending_peace_offer(source);
	if(!pending || state.world.peace_offer_get_war_from_war_settlement(pending))
		return false;
	if(source != state.primary_crisis_attacker && source != state.primary_crisis_defender)
		return false;
	if(state.current_crisis_mode != sys::crisis_mode::heating_up)
		return false;

	return true;
}
void execute_send_crisis_peace_offer(sys::state& state, dcon::nation_id source) {
	auto pending_offer = state.world.nation_get_peace_offer_from_pending_peace_offer(source);

	if(!can_send_crisis_peace_offer(state, source)) {
		if(pending_offer) {
			if(!state.world.peace_offer_get_war_from_war_settlement(pending_offer))
				nations::cleanup_crisis_peace_offer(state, pending_offer);
			else
				state.world.delete_peace_offer(pending_offer);
		}
		return;
	}

	auto target = state.primary_crisis_attacker == source ? state.primary_crisis_defender : state.primary_crisis_attacker;

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = target;
	m.from = source;
	m.data.peace = pending_offer;
	m.type = diplomatic_message::type::crisis_peace_offer;

	diplomatic_message::post(state, m);
}

void move_army(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::province_id dest, bool reset) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::move_army;
	p.source = source;
	p.data.army_movement.a = a;
	p.data.army_movement.dest = dest;
	p.data.army_movement.reset = reset;
	add_to_command_queue(state, p);
}

bool can_partial_retreat_from(sys::state& state, dcon::land_battle_id b) {
	if(!b)
		return true;
	if(!military::can_retreat_from_battle(state, b))
		return false;
	return state.network_mode != sys::network_mode_type::single_player;
}
bool can_partial_retreat_from(sys::state& state, dcon::naval_battle_id b) {
	if(!b)
		return true;
	if(!military::can_retreat_from_battle(state, b))
		return false;
	return state.network_mode != sys::network_mode_type::single_player;
}

std::vector<dcon::province_id> can_move_army(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::province_id dest) {
	if(source != state.world.army_get_controller_from_army_control(a))
		return std::vector<dcon::province_id>{};
	if(state.world.army_get_is_retreating(a))
		return std::vector<dcon::province_id>{};
	if(!dest)
		return std::vector<dcon::province_id>{}; // stop movement

	// Behavior for shift+click movement. Otherwise - path is cleared beforehand
	auto last_province = state.world.army_get_location_from_army_location(a);
	auto movement = state.world.army_get_path(a);
	if(movement.size() > 0) {
		last_province = movement.at(0);
	}

	return calculate_army_path(state, source, a, last_province, dest);
}


std::vector<dcon::province_id> calculate_army_path(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::province_id last_province, dcon::province_id dest) {
	if(last_province == dest)
		return std::vector<dcon::province_id>{};

	if(!can_partial_retreat_from(state, state.world.army_get_battle_from_army_battle_participation(a)))
		return std::vector<dcon::province_id>{};

	if(dest.index() < state.province_definitions.first_sea_province.index()) {
		if(state.network_mode != sys::network_mode_type::single_player) {
			if(state.world.army_get_battle_from_army_battle_participation(a)) {
				// MP special ruleset (basically applies to most MP games)
				// Being able to withdraw:
				// extern - YOUR own territory
				// extern - Allied territory (this is in a state of war)
				// extern - Territory that you have military access to (this is regulated in MP)
				// handled 1.0 - Enemy territory that does not have troops at the time of withdrawal (regulated in mp)
				// handled 1.1 - Allied/your territory that is being occupied in a war
				// extern - To ships (including when a naval battle is in progress)
				// Not being able to withdraw:
				// handled 1.2 - When all provinces adjacent to a battle are surrounded by enemies
				// handled 1.3 - No more than 1 province, to avoid multiprovince
				// handled 1.4 - Where there are enemy troops (your territory / ally or enemy, it doesn't matter)
				bool b_10 = false; // Also handles 1-1, occupied territory of allies or yours
				// 1.0/1.1 - Enemy territory
				if(military::are_at_war(state, state.world.province_get_nation_from_province_control(dest), source)) {
					auto units = state.world.province_get_army_location_as_location(dest);
					b_10 = true;  // Enemy territory with no enemy units -- can retreat
					for(const auto unit : units) {
						if(unit.get_army().get_controller_from_army_control() == source)
							continue;
						if(unit.get_army().get_controller_from_army_rebel_control()
						|| military::are_at_war(state, unit.get_army().get_controller_from_army_control(), source)) {
							b_10 = false;  // Enemy territory with enemy units -- CAN'T retreat
							break;
						}
					}
				}
				// 1.2 - Sorrounding/encirclement of land units
				bool b_12 = false;
				for(const auto adj : state.world.province_get_province_adjacency(dest)) {
					auto other = adj.get_connected_provinces(adj.get_connected_provinces(0) == dest ? 1 : 0);
					if(other.id.index() < state.province_definitions.first_sea_province.index()) {
						auto units = state.world.province_get_army_location_as_location(dest);
						bool has_enemy_units = false;
						for(const auto unit : units) {
							if(unit.get_army().get_controller_from_army_rebel_control()
							|| military::are_at_war(state, unit.get_army().get_controller_from_army_control(), source)) {
								has_enemy_units = true;
								break;
							}
						}
						if(!has_enemy_units) { //Not a full encirclement -- can retreat
							b_12 = true;
							break;
						}
					}
				}
				// 1.3 - Not more than 1 province
				bool b_13 = true; /*
				for(const auto adj : state.world.province_get_province_adjacency(dest)) {
					auto other = adj.get_connected_provinces(adj.get_connected_provinces(0) == dest ? 1 : 0);
					if(last_province == other) {
						b_13 = true; //Is adjacent to destination, hence a single province retreat!?
						break;
					}
				}*/

				if(state.world.army_get_black_flag(a)) {
					return province::make_unowned_land_path(state, last_province, dest);
				} else if(province::has_access_to_province(state, source, dest) && b_12 && b_13) {
					return province::make_land_path(state, last_province, dest, source, a);
				} else if(b_10) {
					return province::make_unowned_land_path(state, last_province, dest);
				} else {
					return std::vector<dcon::province_id>{};
				}
			} else {
				if(state.world.army_get_black_flag(a)) {
					return province::make_unowned_land_path(state, last_province, dest);
				} else if(province::has_access_to_province(state, source, dest)) {
					return province::make_land_path(state, last_province, dest, source, a);
				} else {
					return std::vector<dcon::province_id>{};
				}
			}
		} else {
			if(state.world.army_get_black_flag(a)) {
				return province::make_unowned_land_path(state, last_province, dest);
			} else if(province::has_access_to_province(state, source, dest)) {
				return province::make_land_path(state, last_province, dest, source, a);
			} else {
				return std::vector<dcon::province_id>{};
			}
		}
	} else {
		if(!military::can_embark_onto_sea_tile(state, source, dest, a))
			return std::vector<dcon::province_id>{};

		if(state.world.army_get_black_flag(a)) {
			return province::make_unowned_land_path(state, last_province, dest);
		} else {
			return province::make_land_path(state, last_province, dest, source, a);
		}
	}
}

void execute_move_army(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::province_id dest, bool reset) {
	if(source != state.world.army_get_controller_from_army_control(a))
		return;
	if(state.world.army_get_is_retreating(a))
		return;

	auto battle = state.world.army_get_battle_from_army_battle_participation(a);
	if(dest.index() < state.province_definitions.first_sea_province.index()) {
		/* Case for land destinations */
		if(battle && !province::has_naval_access_to_province(state, source, dest)) {
			return;
		}
	} else {
		/* Case for naval destinations, we check the land province adjacent henceforth */
		if(battle && !military::can_embark_onto_sea_tile(state, source, dest, a)) {
			return;
		}
	}

	auto existing_path = state.world.army_get_path(a);

	if(!dest) {
		existing_path.clear();
		state.world.army_set_arrival_time(a, sys::date{});
		return;
	}

	auto old_first_prov = existing_path.size() > 0 ? existing_path.at(existing_path.size() - 1) : dcon::province_id{};
	if(reset) {
		existing_path.clear();
	}

	auto path = can_move_army(state, source, a, dest);

	if(path.size() > 0) {
		auto append_size = uint32_t(path.size());
		auto old_size = existing_path.size();
		auto new_size = old_size + append_size;
		existing_path.resize(new_size);

		for(uint32_t i = old_size; i-- > 0; ) {
			existing_path.at(append_size + i) = existing_path.at(i);
		}
		for(uint32_t i = 0; i < append_size; ++i) {
			existing_path.at(i) = path[i];
		}

		if(existing_path.at(new_size - 1) != old_first_prov) {
			state.world.army_set_arrival_time(a, military::arrival_time_to(state, a, path.back()));
		}
		state.world.army_set_dig_in(a, 0);
		state.world.army_set_is_rebel_hunter(a, false);
	} else if(reset) {
		state.world.army_set_arrival_time(a, sys::date{});
	}
	state.world.army_set_moving_to_merge(a, false);

	if(battle) {
		state.world.army_set_is_retreating(a, true);
		state.world.army_set_battle_from_army_battle_participation(a, dcon::land_battle_id{});
		for(auto reg : state.world.army_get_army_membership(a)) {
			{
				auto& line = state.world.land_battle_get_attacker_front_line(battle);
				for(auto& lr : line) {
					if(lr == reg.get_regiment())
						lr = dcon::regiment_id{};
				}
			}
			{
				auto& line = state.world.land_battle_get_attacker_back_line(battle);
				for(auto& lr : line) {
					if(lr == reg.get_regiment())
						lr = dcon::regiment_id{};
				}
			}
			{
				auto& line = state.world.land_battle_get_defender_front_line(battle);
				for(auto& lr : line) {
					if(lr == reg.get_regiment())
						lr = dcon::regiment_id{};
				}
			}
			{
				auto& line = state.world.land_battle_get_defender_back_line(battle);
				for(auto& lr : line) {
					if(lr == reg.get_regiment())
						lr = dcon::regiment_id{};
				}
			}
			auto res = state.world.land_battle_get_reserves(battle);
			for(uint32_t i = res.size(); i-- > 0;) {
				if(res[i].regiment == reg.get_regiment()) {
					res[i] = res[res.size() - 1];
					res.pop_back();
				}
			}
		}

		//update leaders
		military::update_battle_leaders(state, battle);
	}
}

void move_navy(sys::state& state, dcon::nation_id source, dcon::navy_id n, dcon::province_id dest, bool reset) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::move_navy;
	p.source = source;
	p.data.navy_movement.n = n;
	p.data.navy_movement.dest = dest;
	p.data.navy_movement.reset = reset;
	add_to_command_queue(state, p);
}
std::vector<dcon::province_id> can_move_navy(sys::state& state, dcon::nation_id source, dcon::navy_id n, dcon::province_id dest) {
	if(source != state.world.navy_get_controller_from_navy_control(n))
		return std::vector<dcon::province_id>{};
	if(state.world.navy_get_is_retreating(n))
		return std::vector<dcon::province_id>{};
	if(!dest)
		return std::vector<dcon::province_id>{}; // stop movement

	// Behavior for shift+click movement. Otherwise - path is cleared beforehand
	auto last_province = state.world.navy_get_location_from_navy_location(n);
	auto movement = state.world.navy_get_path(n);
	if(movement.size() > 0) {
		last_province = movement.at(0);
	}

	return calculate_navy_path(state, source, n, last_province, dest);
}


std::vector<dcon::province_id> calculate_navy_path(sys::state & state, dcon::nation_id source, dcon::navy_id n, dcon::province_id last_province, dcon::province_id dest) {

	if(last_province == dest)
		return std::vector<dcon::province_id>{};

	if(!can_partial_retreat_from(state, state.world.navy_get_battle_from_navy_battle_participation(n)))
		return std::vector<dcon::province_id>{};

	if(dest.index() >= state.province_definitions.first_sea_province.index()) {
		return province::make_naval_path(state, last_province, dest);
	} else {
		if(!state.world.province_get_is_coast(dest))
			return std::vector<dcon::province_id>{};

		if(!province::has_naval_access_to_province(state, source, dest))
			return std::vector<dcon::province_id>{};

		return province::make_naval_path(state, last_province, dest);
	}
}
void execute_move_navy(sys::state& state, dcon::nation_id source, dcon::navy_id n, dcon::province_id dest, bool reset) {
	if(source != state.world.navy_get_controller_from_navy_control(n))
		return;
	if(state.world.navy_get_is_retreating(n))
		return;

	auto battle = state.world.navy_get_battle_from_navy_battle_participation(n);
	if(battle && dest.index() < state.province_definitions.first_sea_province.index() && !province::has_naval_access_to_province(state, source, dest)) {
		return;
	}

	auto existing_path = state.world.navy_get_path(n);

	if(!dest) {
		existing_path.clear();
		state.world.navy_set_arrival_time(n, sys::date{});
		return;
	}

	auto old_first_prov = existing_path.size() > 0 ? existing_path.at(existing_path.size() - 1) : dcon::province_id{};
	if(reset) {
		existing_path.clear();
	}

	auto path = can_move_navy(state, source, n, dest);
	if(path.size() > 0) {
		auto append_size = uint32_t(path.size());
		auto old_size = existing_path.size();
		auto new_size = old_size + append_size;
		existing_path.resize(new_size);

		for(uint32_t i = old_size; i-- > 0; ) {
			existing_path.at(append_size + i) = existing_path.at(i);
		}
		for(uint32_t i = 0; i < append_size; ++i) {
			existing_path.at(i) = path[i];
		}

		if(existing_path.at(new_size - 1) != old_first_prov) {
			state.world.navy_set_arrival_time(n, military::arrival_time_to(state, n, path.back()));
		}
	} else if(reset) {
		state.world.navy_set_arrival_time(n, sys::date{});
	}
	state.world.navy_set_moving_to_merge(n, false);

	if(battle) {
		state.world.navy_set_is_retreating(n, true);
		state.world.navy_set_battle_from_navy_battle_participation(n, dcon::naval_battle_id{});
		for(auto shp : state.world.navy_get_navy_membership(n)) {
			for(auto& s : state.world.naval_battle_get_slots(battle)) {
				if(s.ship == shp.get_ship()) {
					s.ship = dcon::ship_id{};
					s.flags &= ~s.mode_mask;
					s.flags |= s.mode_retreated;
				}
			}
		}
		//update leaders
		military::update_battle_leaders(state, battle);
	}
}

void embark_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::embark_army;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}

bool can_embark_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	if(source != state.world.army_get_controller_from_army_control(a))
		return false;
	if(state.world.army_get_is_retreating(a))
		return false;

	auto location = state.world.army_get_location_from_army_location(a);
	if(location.index() >= state.province_definitions.first_sea_province.index())
		return false;

	if(state.world.army_get_battle_from_army_battle_participation(a))
		return false;

	if(state.world.army_get_navy_from_army_transport(a)) {
		return true;
	} else {
		return military::can_embark_onto_sea_tile(state, source, location, a);
	}
}

void execute_embark_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	if(source != state.world.army_get_controller_from_army_control(a))
		return;
	if(state.world.army_get_is_retreating(a))
		return;

	if(state.world.army_get_battle_from_army_battle_participation(a))
		return;

	auto location = state.world.army_get_location_from_army_location(a);
	if(location.index() >= state.province_definitions.first_sea_province.index())
		return;

	if(state.world.army_get_navy_from_army_transport(a)) {
		state.world.army_set_navy_from_army_transport(a, dcon::navy_id{});
		military::army_arrives_in_province(state, a, location, military::crossing_type::none);
	} else {
		auto to_navy = military::find_embark_target(state, source, location, a);
		if(to_navy) {
			state.world.army_set_navy_from_army_transport(a, to_navy);
			state.world.army_set_black_flag(a, false);
		}
	}
	state.world.army_set_is_rebel_hunter(a, false);
	state.world.army_set_dig_in(a, 0);
}

void merge_armies(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::army_id b) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::merge_armies;
	p.source = source;
	p.data.merge_army.a = a;
	p.data.merge_army.b = b;
	add_to_command_queue(state, p);
}
bool can_merge_armies(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::army_id b) {
	if(state.world.army_get_controller_from_army_control(a) != source)
		return false;
	if(state.world.army_get_controller_from_army_control(b) != source)
		return false;
	if(state.world.army_get_is_retreating(a) || state.world.army_get_is_retreating(b))
		return false;
	if(state.world.army_get_navy_from_army_transport(a))
		return false;
	if(state.world.army_get_navy_from_army_transport(b))
		return false;

	if(state.world.army_get_location_from_army_location(a) != state.world.army_get_location_from_army_location(b))
		return false;

	if(state.world.army_get_battle_from_army_battle_participation(a) ||
			state.world.army_get_battle_from_army_battle_participation(b))
		return false;

	return true;
}

void execute_merge_armies(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::army_id b) {
	// take leader
	auto a_leader = state.world.army_get_general_from_army_leadership(a);
	auto b_leader = state.world.army_get_general_from_army_leadership(b);
	if(!a_leader && b_leader) {
		state.world.army_set_general_from_army_leadership(a, b_leader);
	}

	// stop movement
	state.world.army_get_path(a).clear();
	state.world.army_set_arrival_time(a, sys::date{});

	auto regs = state.world.army_get_army_membership(b);
	while(regs.begin() != regs.end()) {
		auto reg = (*regs.begin()).get_regiment();
		reg.set_army_from_army_membership(a);
	}

	if(source == state.local_player_nation) {
		state.deselect(b);
	}
	military::cleanup_army(state, b);
}

void merge_navies(sys::state& state, dcon::nation_id source, dcon::navy_id a, dcon::navy_id b) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::merge_navies;
	p.source = source;
	p.data.merge_navy.a = a;
	p.data.merge_navy.b = b;
	add_to_command_queue(state, p);
}
bool can_merge_navies(sys::state& state, dcon::nation_id source, dcon::navy_id a, dcon::navy_id b) {
	if(state.world.navy_get_controller_from_navy_control(a) != source)
		return false;
	if(state.world.navy_get_controller_from_navy_control(b) != source)
		return false;
	if(state.world.navy_get_is_retreating(a) || state.world.navy_get_is_retreating(b))
		return false;

	if(state.world.navy_get_location_from_navy_location(a) != state.world.navy_get_location_from_navy_location(b))
		return false;

	if(state.world.navy_get_battle_from_navy_battle_participation(a) ||
			state.world.navy_get_battle_from_navy_battle_participation(b))
		return false;

	return true;
}
void execute_merge_navies(sys::state& state, dcon::nation_id source, dcon::navy_id a, dcon::navy_id b) {
	// take leader
	auto a_leader = state.world.navy_get_admiral_from_navy_leadership(a);
	auto b_leader = state.world.navy_get_admiral_from_navy_leadership(b);
	if(!a_leader && b_leader) {
		state.world.navy_set_admiral_from_navy_leadership(a, b_leader);
	}

	// stop movement
	state.world.navy_get_path(a).clear();
	state.world.navy_set_arrival_time(a, sys::date{});

	auto regs = state.world.navy_get_navy_membership(b);
	while(regs.begin() != regs.end()) {
		auto reg = (*regs.begin()).get_ship();
		reg.set_navy_from_navy_membership(a);
	}

	auto transported = state.world.navy_get_army_transport(b);
	while(transported.begin() != transported.end()) {
		auto arm = (*transported.begin()).get_army();
		arm.set_navy_from_army_transport(a);
	}

	if(source == state.local_player_nation) {
		state.deselect(b);
	}
	military::cleanup_navy(state, b);
}

void disband_undermanned_regiments(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::disband_undermanned;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}
bool can_disband_undermanned_regiments(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	return state.world.army_get_controller_from_army_control(a) == source && !state.world.army_get_is_retreating(a) &&
		!bool(state.world.army_get_battle_from_army_battle_participation(a));
}
void execute_disband_undermanned_regiments(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	std::vector<dcon::regiment_id> regs;
	for(auto r : state.world.army_get_army_membership(a)) {
		auto pop = r.get_regiment().get_pop_from_regiment_source();
		if(!pop || pop.get_size() < state.defines.pop_min_size_for_regiment)
			regs.push_back(r.get_regiment());
	}
	for(auto r : regs)
		state.world.delete_regiment(r);
}

void toggle_rebel_hunting(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_hunt_rebels;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}
void execute_toggle_rebel_hunting(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	auto owner = state.world.army_get_controller_from_army_control(a);
	if(owner != source)
		return;

	auto current_state = state.world.army_get_is_rebel_hunter(a);
	if(current_state) {
		state.world.army_set_is_rebel_hunter(a, false);
	} else {
		auto path = state.world.army_get_path(a);
		if(path.size() > 0) {
			state.world.army_set_ai_province(a, path.at(0));
		} else {
			state.world.army_set_ai_province(a, state.world.army_get_location_from_army_location(a));
			if(!state.world.army_get_battle_from_army_battle_participation(a)
				&& !state.world.army_get_navy_from_army_transport(a)) {

				military::send_rebel_hunter_to_next_province(state, a, state.world.army_get_location_from_army_location(a));
			}
		}
		state.world.army_set_is_rebel_hunter(a, true);
	}
}

void toggle_unit_ai_control(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_unit_ai_control;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}
void execute_toggle_unit_ai_control(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	auto owner = state.world.army_get_controller_from_army_control(a);
	if(owner != source)
		return;
	auto current_state = state.world.army_get_is_ai_controlled(a);
	if(current_state) {
		state.world.army_set_ai_activity(a, 0);
		state.world.army_set_is_ai_controlled(a, false);
	} else {
		//turn off rebel control
		state.world.army_set_is_rebel_hunter(a, false);
		auto path = state.world.army_get_path(a);
		if(path.size() > 0) {
			state.world.army_set_ai_province(a, path.at(0));
		} else {
			state.world.army_set_ai_province(a, state.world.army_get_location_from_army_location(a));
			if(!state.world.army_get_battle_from_army_battle_participation(a)
				&& !state.world.army_get_navy_from_army_transport(a)) {

				military::send_rebel_hunter_to_next_province(state, a, state.world.army_get_location_from_army_location(a));
			}
		}
		state.world.army_set_ai_activity(a, 0);
		state.world.army_set_is_ai_controlled(a, true);
	}
}

void toggle_mobilized_is_ai_controlled(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_mobilized_is_ai_controlled;
	p.source = source;
	add_to_command_queue(state, p);
}
void execute_toggle_mobilized_is_ai_controlled(sys::state& state, dcon::nation_id source) {
	state.world.nation_set_mobilized_is_ai_controlled(source, !state.world.nation_get_mobilized_is_ai_controlled(source));
}

void toggle_select_province(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_select_province;
	p.source = source;
	p.data.generic_location.prov = prov;
	add_to_command_queue(state, p);
}
bool can_toggle_select_province(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	if(state.world.province_get_nation_from_province_control(prov) != source)
		return false;
	if(state.world.province_get_nation_from_province_ownership(prov) != source)
		return false;
	return true;
}
void execute_toggle_select_province(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	sys::toggle_modifier_from_province(state, prov, state.economy_definitions.selector_modifier, sys::date{});
}

void toggle_immigrator_province(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_immigrator_province;
	p.source = source;
	p.data.generic_location.prov = prov;
	add_to_command_queue(state, p);
}
bool can_toggle_immigrator_province(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	if(state.world.province_get_nation_from_province_control(prov) != source)
		return false;
	if(state.world.province_get_nation_from_province_ownership(prov) != source)
		return false;
	return true;
}
void execute_toggle_immigrator_province(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	sys::toggle_modifier_from_province(state, prov, state.economy_definitions.immigrator_modifier, sys::date{});
}

void set_direct_migration_in(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::set_direct_migration_in;
	p.source = source;
	p.data.generic_location.prov = prov;
	add_to_command_queue(state, p);
}
bool can_set_direct_migration_in(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	return dcon::is_valid_index(source) && dcon::is_valid_index(prov)
		&& uint32_t(source.index()) < state.world.nation_size() && uint32_t(prov.index()) < state.world.province_size()
		&& state.world.nation_get_is_player_controlled(source)
		&& state.world.province_get_nation_from_province_ownership(prov) == source
		&& state.world.province_get_nation_from_province_control(prov) == source;
}
void execute_set_direct_migration_in(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	if(!can_set_direct_migration_in(state, source, prov))
		return;
	auto index = size_t(source.index());
	if(state.direct_migration_in_province.size() <= index)
		state.direct_migration_in_province.resize(index + 1);
	auto& current = state.direct_migration_in_province[index];
	current = current == prov ? dcon::province_id{} : prov;
}

namespace {
bool is_direct_player_domain(sys::state& state, dcon::nation_id player, dcon::nation_id owner) {
	if(!player || !owner || !state.world.nation_get_is_player_controlled(player))
		return false;
	if(owner == player)
		return true;
	auto relationship = state.world.nation_get_overlord_as_subject(owner);
	return relationship && state.world.overlord_get_ruler(relationship) == player;
}
}

void transfer_pop(sys::state& state, dcon::nation_id source, dcon::pop_id pop, dcon::province_id destination, int32_t amount) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::transfer_pop_people;
	p.source = source;
	p.data.pop_transfer.source_pop = pop;
	p.data.pop_transfer.destination = destination;
	p.data.pop_transfer.amount = amount;
	add_to_command_queue(state, p);
}
bool can_transfer_pop(sys::state& state, dcon::nation_id source, dcon::pop_id pop, dcon::province_id destination, int32_t amount) {
	if(!dcon::is_valid_index(source) || !dcon::is_valid_index(pop) || !dcon::is_valid_index(destination) || amount <= 0)
		return false;
	if(uint32_t(source.index()) >= state.world.nation_size() || uint32_t(pop.index()) >= state.world.pop_size()
			|| uint32_t(destination.index()) >= state.world.province_size())
		return false;
	auto origin = state.world.pop_get_province_from_pop_location(pop);
	if(!origin || origin == destination || state.world.pop_get_size(pop) < float(amount))
		return false;
	if(demographics::movement_exit_factor(state, pop, origin) <= 0.0f || demographics::movement_entry_blocked(state, destination))
		return false;
	return is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(origin))
		&& is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(destination));
}
void execute_transfer_pop(sys::state& state, dcon::nation_id source, dcon::pop_id pop, dcon::province_id destination, int32_t amount) {
	if(can_transfer_pop(state, source, pop, destination, amount)) {
		auto origin = state.world.pop_get_province_from_pop_location(pop);
		int32_t allowed = int32_t(std::floor(float(amount) * demographics::movement_exit_factor(state, pop, origin)));
		if(allowed > 0)
			demographics::transfer_pop_people(state, pop, destination, allowed);
	}
}

namespace {
sys::deportation_campaign* find_deportation_campaign(sys::state& state, dcon::nation_id owner, dcon::state_definition_id source_state) {
	auto it = std::find_if(state.deportation_campaigns.begin(), state.deportation_campaigns.end(), [&](auto const& campaign) {
		return campaign.owner == owner && campaign.source_state == source_state;
	});
	return it == state.deportation_campaigns.end() ? nullptr : &*it;
}
}

void configure_deportation_campaign(sys::state& state, dcon::nation_id source, dcon::state_definition_id source_state,
		deportation_config_action action, dcon::province_id province, dcon::culture_id culture, int32_t value) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::configure_deportation_campaign;
	p.source = source;
	p.data.deportation_config.source_state = source_state;
	p.data.deportation_config.action = action;
	p.data.deportation_config.province = province;
	p.data.deportation_config.culture = culture;
	p.data.deportation_config.value = value;
	add_to_command_queue(state, p);
}
void stop_deportation_campaigns(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::configure_deportation_campaign;
	p.source = source;
	p.data.deportation_config.action = deportation_config_action::stop_all;
	add_to_command_queue(state, p);
}
void start_deportation_campaign(sys::state& state, dcon::nation_id source, dcon::state_definition_id source_state, dcon::province_id source_province,
		std::vector<dcon::province_id> destinations, dcon::culture_id culture, int32_t daily_rate, int32_t total_people) {
	if(destinations.empty() || destinations.size() > 64) return;
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::start_deportation_campaign;
	p.source = source;
	auto& d = p.data.deportation_start;
	d.source_state = source_state; d.source_province = source_province; d.destination_count = uint8_t(destinations.size());
	std::copy(destinations.begin(), destinations.end(), d.destinations.begin());
	d.culture = culture; d.daily_rate = daily_rate; d.total_people = total_people;
	add_to_command_queue(state, p);
}
bool can_configure_deportation_campaign(sys::state& state, dcon::nation_id source, dcon::state_definition_id source_state,
		deportation_config_action action, dcon::province_id province, dcon::culture_id culture, int32_t value) {
	if(!dcon::is_valid_index(source) || uint32_t(source.index()) >= state.world.nation_size()
			|| !state.world.nation_get_is_player_controlled(source))
		return false;
	if(action == deportation_config_action::stop_all)
		return true;
	if(!dcon::is_valid_index(source_state) || uint32_t(source_state.index()) >= state.world.state_definition_size())
		return false;
	auto campaign = find_deportation_campaign(state, source, source_state);
	if(action == deportation_config_action::toggle_source || action == deportation_config_action::toggle_destination) {
		if(!dcon::is_valid_index(province) || uint32_t(province.index()) >= state.world.province_size())
			return false;
		auto owner = state.world.province_get_nation_from_province_ownership(province);
		if(!is_direct_player_domain(state, source, owner))
			return false;
		if(action == deportation_config_action::toggle_source
				&& state.world.province_get_state_from_abstract_state_membership(province) != source_state)
			return false;
		return true;
	}
	if(!campaign && (action == deportation_config_action::set_daily_rate || action == deportation_config_action::set_total
			|| action == deportation_config_action::set_culture || action == deportation_config_action::set_pop_type
			|| action == deportation_config_action::set_religion || action == deportation_config_action::set_min_militancy
			|| action == deportation_config_action::set_only_nationalist || action == deportation_config_action::set_only_rebel))
		return false;
	if(action == deportation_config_action::set_min_militancy)
		return value >= 0 && value <= 9;
	if(action == deportation_config_action::set_only_nationalist || action == deportation_config_action::set_only_rebel)
		return value == 0 || value == 1;
	if(action == deportation_config_action::set_daily_rate || action == deportation_config_action::set_total)
		return value >= 0;
	if(action == deportation_config_action::set_pop_type) {
		if(value < 0)
			return true; // -1 means "All pop types"
		if(uint32_t(value) >= state.world.pop_type_size())
			return false;
		dcon::pop_type_id pt{ dcon::pop_type_id::value_base_t(value) };
		for(auto source_province : campaign->source_provinces) {
			if(!dcon::is_valid_index(source_province) || uint32_t(source_province.index()) >= state.world.province_size()
					|| state.world.province_get_state_from_abstract_state_membership(source_province) != source_state
					|| !is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(source_province)))
				continue;
			for(auto pop : state.world.province_get_pop_location(source_province)) {
				if(pop.get_pop().get_poptype() == pt && (!campaign->culture || pop.get_pop().get_culture() == campaign->culture))
					return true;
			}
		}
		return false;
	}
	if(action == deportation_config_action::set_religion) {
		if(value < 0)
			return true; // -1 means "All religions"
		if(uint32_t(value) >= state.world.religion_size())
			return false;
		dcon::religion_id rel{ dcon::religion_id::value_base_t(value) };
		for(auto source_province : campaign->source_provinces) {
			if(!dcon::is_valid_index(source_province) || uint32_t(source_province.index()) >= state.world.province_size()
					|| state.world.province_get_state_from_abstract_state_membership(source_province) != source_state
					|| !is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(source_province)))
				continue;
			for(auto pop : state.world.province_get_pop_location(source_province)) {
				if(pop.get_pop().get_religion() == rel && (!campaign->culture || pop.get_pop().get_culture() == campaign->culture))
					return true;
			}
		}
		return false;
	}
	if(action == deportation_config_action::set_culture) {
		if(!dcon::is_valid_index(culture) || uint32_t(culture.index()) >= state.world.culture_size())
			return false;
		for(auto source_province : campaign->source_provinces) {
			if(!dcon::is_valid_index(source_province) || uint32_t(source_province.index()) >= state.world.province_size()
					|| state.world.province_get_state_from_abstract_state_membership(source_province) != source_state
					|| !is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(source_province)))
				continue;
			for(auto pop : state.world.province_get_pop_location(source_province)) {
				if(pop.get_pop().get_culture() == culture)
					return true;
			}
		}
	}
	return false;
}
void execute_configure_deportation_campaign(sys::state& state, dcon::nation_id source, dcon::state_definition_id source_state,
		deportation_config_action action, dcon::province_id province, dcon::culture_id culture, int32_t value) {
	if(!can_configure_deportation_campaign(state, source, source_state, action, province, culture, value))
		return;
	if(action == deportation_config_action::stop_all) {
		state.deportation_campaigns.erase(std::remove_if(state.deportation_campaigns.begin(), state.deportation_campaigns.end(), [&](auto const& c) { return c.owner == source; }), state.deportation_campaigns.end());
		state.deportation_received_by_province.clear();
		return;
	}
	auto campaign = find_deportation_campaign(state, source, source_state);
	if(!campaign) {
		state.deportation_campaigns.push_back(sys::deportation_campaign{});
		campaign = &state.deportation_campaigns.back();
		campaign->owner = source;
		campaign->source_state = source_state;
		campaign->daily_rate = 100;
		campaign->total_people = 1000;
		campaign->remaining_people = 1000;
	}
	if(action == deportation_config_action::toggle_source || action == deportation_config_action::toggle_destination) {
		auto& list = action == deportation_config_action::toggle_source ? campaign->source_provinces : campaign->destination_provinces;
		auto it = std::find(list.begin(), list.end(), province);
		if(it == list.end())
			list.push_back(province);
		else
			list.erase(it);
		if(action == deportation_config_action::toggle_source && !campaign->culture && !campaign->source_provinces.empty()) {
			auto primary = state.world.nation_get_primary_culture(source);
			dcon::culture_id preferred{};
			dcon::culture_id fallback{};
			for(auto source_province : campaign->source_provinces) {
				if(!dcon::is_valid_index(source_province) || uint32_t(source_province.index()) >= state.world.province_size())
					continue;
				for(auto pop : state.world.province_get_pop_location(source_province)) {
					auto c = pop.get_pop().get_culture().id;
					if(!c)
						continue;
					if(!fallback || c.index() < fallback.index())
						fallback = c;
					bool is_primary = c == primary;
					bool is_accepted = state.world.nation_get_accepted_cultures(source, c);
					bool matches_cat = (value == 0 && is_primary)
						|| (value == 1 && is_accepted && !is_primary)
						|| (value == 2 && !is_primary && !is_accepted);
					if(matches_cat && (!preferred || c.index() < preferred.index()))
						preferred = c;
				}
			}
			campaign->culture = preferred ? preferred : fallback;
		}
	} else if(action == deportation_config_action::set_culture) {
		campaign->culture = culture;
		bool pt_valid = !campaign->pop_type;
		bool rel_valid = !campaign->religion;
		for(auto source_province : campaign->source_provinces) {
			if(!dcon::is_valid_index(source_province) || uint32_t(source_province.index()) >= state.world.province_size())
				continue;
			for(auto pop : state.world.province_get_pop_location(source_province)) {
				if(pop.get_pop().get_culture() != culture)
					continue;
				if(campaign->pop_type && pop.get_pop().get_poptype() == campaign->pop_type)
					pt_valid = true;
				if(campaign->religion && pop.get_pop().get_religion() == campaign->religion)
					rel_valid = true;
			}
		}
		if(!pt_valid)
			campaign->pop_type = dcon::pop_type_id{};
		if(!rel_valid)
			campaign->religion = dcon::religion_id{};
	} else if(action == deportation_config_action::set_pop_type) {
		campaign->pop_type = value < 0 ? dcon::pop_type_id{} : dcon::pop_type_id(dcon::pop_type_id::value_base_t(value));
	} else if(action == deportation_config_action::set_religion) {
		campaign->religion = value < 0 ? dcon::religion_id{} : dcon::religion_id(dcon::religion_id::value_base_t(value));
	} else if(action == deportation_config_action::set_min_militancy) {
		campaign->min_militancy = uint8_t(std::clamp(value, 0, 9));
	} else if(action == deportation_config_action::set_only_nationalist) {
		campaign->only_nationalist_members = value != 0;
	} else if(action == deportation_config_action::set_only_rebel) {
		campaign->only_rebel_members = value != 0;
	} else if(action == deportation_config_action::set_daily_rate) {
		auto max_daily = campaign->remaining_people > 0 ? std::max(1, campaign->remaining_people / 10) : 0;
		campaign->daily_rate = std::clamp(value, 0, max_daily);
	} else if(action == deportation_config_action::set_total) {
		campaign->total_people = value;
		campaign->remaining_people = value;
		auto max_daily = value > 0 ? std::max(1, value / 10) : 0;
		campaign->daily_rate = std::min(campaign->daily_rate, max_daily);
	}
	campaign->active = !campaign->source_provinces.empty() && campaign->remaining_people > 0 && campaign->daily_rate > 0;
}

void configure_movement_control(sys::state& state, dcon::nation_id source, dcon::province_id province, movement_control_action action, int32_t value) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::configure_movement_control;
	p.source = source;
	p.data.movement_control.province = province;
	p.data.movement_control.action = action;
	p.data.movement_control.value = value;
	add_to_command_queue(state, p);
}

bool can_configure_movement_control(sys::state& state, dcon::nation_id source, dcon::province_id province, movement_control_action action, int32_t value) {
	if(!dcon::is_valid_index(source) || uint32_t(source.index()) >= state.world.nation_size()
			|| !state.world.nation_get_is_player_controlled(source))
		return false;
	if(!dcon::is_valid_index(province) || uint32_t(province.index()) >= state.world.province_size())
		return false;
	auto owner = state.world.province_get_nation_from_province_ownership(province);
	if(!is_direct_player_domain(state, source, owner))
		return false;
	if(state.world.province_get_rebel_faction_from_province_rebel_control(province))
		return false;
	if(action == movement_control_action::set_policy)
		return value >= 0 && value <= 3;
	if(action == movement_control_action::set_exempt_militancy)
		return value >= 0 && value <= 9;
	if(action == movement_control_action::set_exempt_culture)
		return value == -1 || (value >= 0 && uint32_t(value) < state.world.culture_size());
	if(action == movement_control_action::set_exempt_religion)
		return value == -1 || (value >= 0 && uint32_t(value) < state.world.religion_size());
	if(action == movement_control_action::toggle_exempt_nationalist || action == movement_control_action::toggle_exempt_rebel
			|| action == movement_control_action::clear_control)
		return true;
	return false;
}

void execute_configure_movement_control(sys::state& state, dcon::nation_id source, dcon::province_id province, movement_control_action action, int32_t value) {
	if(!can_configure_movement_control(state, source, province, action, value))
		return;
	auto idx = size_t(province.index());
	if(state.province_movement_controls.size() <= idx)
		state.province_movement_controls.resize(idx + 1);
	auto& c = state.province_movement_controls[idx];
	if(action == movement_control_action::clear_control || (action == movement_control_action::set_policy && value == 0)) {
		c = sys::province_movement_control{};
		return;
	}
	if(action == movement_control_action::set_policy) {
		c.authority = source;
		c.policy = uint8_t(value);
		return;
	}
	if(c.policy == uint8_t(sys::movement_policy::none))
		return;
	if(action == movement_control_action::set_exempt_militancy) {
		c.exempt_militancy = uint8_t(std::clamp(value, 0, 9));
	} else if(action == movement_control_action::set_exempt_culture) {
		c.exempt_culture = value < 0 ? dcon::culture_id{} : dcon::culture_id(dcon::culture_id::value_base_t(value));
	} else if(action == movement_control_action::set_exempt_religion) {
		c.exempt_religion = value < 0 ? dcon::religion_id{} : dcon::religion_id(dcon::religion_id::value_base_t(value));
	} else if(action == movement_control_action::toggle_exempt_nationalist) {
		c.exempt_nationalist = value != 0;
	} else if(action == movement_control_action::toggle_exempt_rebel) {
		c.exempt_rebel = value != 0;
	}
}

void perform_public_safety_action(sys::state& state, dcon::nation_id source, dcon::province_id province, public_safety_action action, dcon::rebel_faction_id rebel) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::perform_public_safety_action;
	p.source = source;
	p.data.public_safety.province = province;
	p.data.public_safety.action = action;
	p.data.public_safety.rebel = rebel;
	add_to_command_queue(state, p);
}

bool can_perform_public_safety_action(sys::state& state, dcon::nation_id source, dcon::province_id province, public_safety_action action, dcon::rebel_faction_id rebel) {
	if(!dcon::is_valid_index(source) || uint32_t(source.index()) >= state.world.nation_size()
			|| !state.world.nation_get_is_player_controlled(source))
		return false;
	if(!dcon::is_valid_index(province) || uint32_t(province.index()) >= state.world.province_size())
		return false;
	auto owner = state.world.province_get_nation_from_province_ownership(province);
	if(!is_direct_player_domain(state, source, owner))
		return false;
	if(state.world.province_get_rebel_faction_from_province_rebel_control(province))
		return false;
	auto treasury = state.world.nation_get_stockpiles(source, economy::money);
	if(action == public_safety_action::invest_admin) {
		auto const* entry = demographics::find_crime_control(state, province);
		int32_t lvl = entry ? entry->admin_level : 0;
		if(lvl >= sys::public_safety_balance::admin_level_max)
			return false;
		float cost = sys::public_safety_balance::admin_cost_base * float(lvl + 1);
		return treasury >= cost;
	}
	if(action == public_safety_action::run_crime_operation) {
		if(auto const* entry = demographics::find_crime_control(state, province)) {
			if(entry->operation_cooldown_days > 0)
				return false;
		}
		if(demographics::province_bureaucrat_share(state, province) < sys::public_safety_balance::bureaucrat_share_required)
			return false;
		return treasury >= sys::public_safety_balance::crime_operation_cost;
	}
	if(action == public_safety_action::run_rebel_infiltration || action == public_safety_action::run_rebel_arrests) {
		if(!rebel || !dcon::is_valid_index(rebel) || uint32_t(rebel.index()) >= state.world.rebel_faction_size())
			return false;
		if(state.world.rebel_faction_get_ruler_from_rebellion_within(rebel) != owner)
			return false;
		if(demographics::province_bureaucrat_share(state, province) < sys::public_safety_balance::bureaucrat_share_required)
			return false;
		auto factions = demographics::rebel_factions_in_province(state, province);
		if(std::find(factions.begin(), factions.end(), rebel) == factions.end())
			return false;
		uint8_t kind = (action == public_safety_action::run_rebel_infiltration) ? 0 : 1;
		if(auto const* cd = demographics::find_rebel_cooldown(state, province, rebel, kind)) {
			if(cd->cooldown_days > 0)
				return false;
		}
		float cost = (kind == 0) ? sys::public_safety_balance::rebel_infiltration_cost : sys::public_safety_balance::rebel_arrests_cost;
		return treasury >= cost;
	}
	return false;
}

void execute_perform_public_safety_action(sys::state& state, dcon::nation_id source, dcon::province_id province, public_safety_action action, dcon::rebel_faction_id rebel) {
	if(!can_perform_public_safety_action(state, source, province, action, rebel))
		return;
	auto treasury = state.world.nation_get_stockpiles(source, economy::money);
	if(action == public_safety_action::invest_admin) {
		auto& entry = demographics::ensure_crime_control(state, province);
		float cost = sys::public_safety_balance::admin_cost_base * float(entry.admin_level + 1);
		state.world.nation_set_stockpiles(source, economy::money, std::max(0.0f, treasury - cost));
		++entry.admin_level;
		return;
	}
	if(action == public_safety_action::run_crime_operation) {
		auto& entry = demographics::ensure_crime_control(state, province);
		state.world.nation_set_stockpiles(source, economy::money, std::max(0.0f, treasury - sys::public_safety_balance::crime_operation_cost));
		province::clear_province_crime(state, province);
		entry.operation_bonus_days = int16_t(sys::public_safety_balance::crime_operation_duration_days);
		entry.operation_cooldown_days = int16_t(sys::public_safety_balance::crime_operation_cooldown_days);
		return;
	}
	if(action == public_safety_action::run_rebel_infiltration) {
		state.world.nation_set_stockpiles(source, economy::money, std::max(0.0f, treasury - sys::public_safety_balance::rebel_infiltration_cost));
		auto org = state.world.rebel_faction_get_organization(rebel);
		state.world.rebel_faction_set_organization(rebel, std::max(0.0f, org - sys::public_safety_balance::rebel_infiltration_org_reduction));
		for(auto pl : state.world.province_get_pop_location(province)) {
			auto pop = pl.get_pop();
			if(state.world.pop_get_rebel_faction_from_pop_rebellion_membership(pop.id) == rebel) {
				auto mil = pop_demographics::get_militancy(state, pop.id);
				pop_demographics::set_militancy(state, pop.id, std::clamp(mil - sys::public_safety_balance::rebel_infiltration_mil_reduction, 0.0f, 10.0f));
			}
		}
		auto& cd = demographics::ensure_rebel_cooldown(state, province, rebel, 0);
		cd.cooldown_days = int16_t(sys::public_safety_balance::rebel_infiltration_cooldown_days);
		return;
	}
	if(action == public_safety_action::run_rebel_arrests) {
		state.world.nation_set_stockpiles(source, economy::money, std::max(0.0f, treasury - sys::public_safety_balance::rebel_arrests_cost));
		auto org = state.world.rebel_faction_get_organization(rebel);
		state.world.rebel_faction_set_organization(rebel, std::max(0.0f, org - sys::public_safety_balance::rebel_arrests_org_reduction));
		std::vector<dcon::pop_id> members;
		float total_members = 0.0f;
		for(auto pl : state.world.province_get_pop_location(province)) {
			auto pop = pl.get_pop();
			if(state.world.pop_get_rebel_faction_from_pop_rebellion_membership(pop.id) == rebel) {
				members.push_back(pop.id);
				total_members += pop.get_size();
			}
		}
		std::sort(members.begin(), members.end(), [&](dcon::pop_id a, dcon::pop_id b) {
			return state.world.pop_get_size(a) < state.world.pop_get_size(b);
		});
		float target = total_members * sys::public_safety_balance::rebel_arrests_member_fraction;
		float removed = 0.0f;
		for(auto pop_id : members) {
			if(removed >= target && removed > 0.0f)
				break;
			removed += state.world.pop_get_size(pop_id);
			rebel::remove_pop_from_rebel_faction(state, pop_id);
		}
		auto& cd = demographics::ensure_rebel_cooldown(state, province, rebel, 1);
		cd.cooldown_days = int16_t(sys::public_safety_balance::rebel_arrests_cooldown_days);
		return;
	}
}

bool can_start_deportation_campaign(sys::state& state, dcon::nation_id source, deportation_start_data const& d) {
	if(!source || uint32_t(source.index()) >= state.world.nation_size() || !state.world.nation_get_is_player_controlled(source)
			|| !d.source_state || uint32_t(d.source_state.index()) >= state.world.state_definition_size()
			|| !d.source_province || uint32_t(d.source_province.index()) >= state.world.province_size()
			|| state.world.province_get_state_from_abstract_state_membership(d.source_province) != d.source_state
			|| d.destination_count == 0 || !d.culture || d.daily_rate <= 0 || d.total_people <= 0
			|| !is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(d.source_province))) return false;
	bool found_culture = false;
	for(auto pop : state.world.province_get_pop_location(d.source_province)) if(pop.get_pop().get_culture() == d.culture) found_culture = true;
	if(!found_culture) return false;
	for(uint8_t i = 0; i < d.destination_count; ++i) {
		auto p = d.destinations[i];
		if(!p || uint32_t(p.index()) >= state.world.province_size() || !is_direct_player_domain(state, source, state.world.province_get_nation_from_province_ownership(p))) return false;
	}
	return true;
}
void execute_start_deportation_campaign(sys::state& state, dcon::nation_id source, deportation_start_data const& d) {
	if(!can_start_deportation_campaign(state, source, d)) return;
	auto campaign = find_deportation_campaign(state, source, d.source_state);
	if(!campaign) { state.deportation_campaigns.emplace_back(); campaign = &state.deportation_campaigns.back(); campaign->owner = source; campaign->source_state = d.source_state; }
	campaign->source_provinces = { d.source_province };
	campaign->destination_provinces.assign(d.destinations.begin(), d.destinations.begin() + d.destination_count);
	campaign->culture = d.culture; campaign->daily_rate = d.daily_rate;
	campaign->total_people = d.total_people; campaign->remaining_people = d.total_people; campaign->active = true;
}

namespace {
sys::province_transfer_selection* find_transfer_selection(sys::state& state, dcon::nation_id source) {
	auto it = std::find_if(state.province_transfer_selections.begin(), state.province_transfer_selections.end(),
		[&](auto const& selection) { return selection.source == source; });
	return it == state.province_transfer_selections.end() ? nullptr : &*it;
}
}

void select_transfer_province(sys::state& state, dcon::nation_id source, dcon::province_id province, bool select_state, bool clear_selection) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::select_transfer_province;
	p.source = source;
	p.data.province_transfer.province = province;
	p.data.province_transfer.select_state = select_state;
	p.data.province_transfer.clear_selection = clear_selection;
	add_to_command_queue(state, p);
}
bool can_select_transfer_province(sys::state& state, dcon::nation_id source, dcon::province_id province, bool select_state, bool clear_selection) {
	if(!dcon::is_valid_index(source) || uint32_t(source.index()) >= state.world.nation_size() || !state.world.nation_get_is_player_controlled(source))
		return false;
	if(clear_selection)
		return true;
	if(!dcon::is_valid_index(province) || uint32_t(province.index()) >= state.world.province_size())
		return false;
	if(select_state) {
		auto state_def = state.world.province_get_state_from_abstract_state_membership(province);
		if(!state_def)
			return false;
		bool found_owned = false;
		for(auto member : state.world.state_definition_get_abstract_state_membership(state_def)) {
			auto p = member.get_province();
			auto owner = p.get_province_ownership().get_nation();
			if(is_direct_player_domain(state, source, owner)) {
				found_owned = true;
				if(p.get_province_control().get_nation() != owner)
					return false;
			}
		}
		return found_owned;
	}
	auto owner = state.world.province_get_nation_from_province_ownership(province);
	return is_direct_player_domain(state, source, owner)
		&& state.world.province_get_nation_from_province_control(province) == owner;
}
void execute_select_transfer_province(sys::state& state, dcon::nation_id source, dcon::province_id province, bool select_state, bool clear_selection) {
	if(!can_select_transfer_province(state, source, province, select_state, clear_selection))
		return;
	auto selection = find_transfer_selection(state, source);
	if(!selection) {
		state.province_transfer_selections.push_back(sys::province_transfer_selection{});
		selection = &state.province_transfer_selections.back();
		selection->source = source;
	}
	if(clear_selection) {
		selection->provinces.clear();
		return;
	}
	std::vector<dcon::province_id> provinces;
	if(select_state) {
		auto state_def = state.world.province_get_state_from_abstract_state_membership(province);
		for(auto member : state.world.state_definition_get_abstract_state_membership(state_def)) {
			auto p = member.get_province().id;
			auto owner = state.world.province_get_nation_from_province_ownership(p);
			if(is_direct_player_domain(state, source, owner))
				provinces.push_back(p);
		}
	} else {
		provinces.push_back(province);
	}
	if(select_state) {
		bool all_selected = std::all_of(provinces.begin(), provinces.end(), [&](auto p) {
			return std::find(selection->provinces.begin(), selection->provinces.end(), p) != selection->provinces.end();
		});
		if(all_selected) {
			for(auto p : provinces)
				std::erase(selection->provinces, p);
		} else {
			for(auto p : provinces)
				if(std::find(selection->provinces.begin(), selection->provinces.end(), p) == selection->provinces.end())
					selection->provinces.push_back(p);
		}
	} else {
		auto it = std::find(selection->provinces.begin(), selection->provinces.end(), province);
		if(it == selection->provinces.end())
			selection->provinces.push_back(province);
		else
			selection->provinces.erase(it);
	}
}
void transfer_selected_provinces(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::transfer_selected_provinces;
	p.source = source;
	p.data.province_transfer.target = target;
	add_to_command_queue(state, p);
}
void set_transfer_recipient(sys::state& state, dcon::nation_id source, dcon::province_id province) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::set_transfer_recipient;
	p.source = source;
	p.data.province_transfer.province = province;
	add_to_command_queue(state, p);
}
bool can_set_transfer_recipient(sys::state& state, dcon::nation_id source, dcon::province_id province) {
	return dcon::is_valid_index(source) && uint32_t(source.index()) < state.world.nation_size()
		&& state.world.nation_get_is_player_controlled(source) && dcon::is_valid_index(province)
		&& uint32_t(province.index()) < state.world.province_size()
		&& dcon::is_valid_index(state.world.province_get_nation_from_province_ownership(province));
}
void execute_set_transfer_recipient(sys::state& state, dcon::nation_id source, dcon::province_id province) {
	if(!can_set_transfer_recipient(state, source, province))
		return;
	auto selection = find_transfer_selection(state, source);
	if(!selection) {
		state.province_transfer_selections.push_back(sys::province_transfer_selection{});
		selection = &state.province_transfer_selections.back();
		selection->source = source;
	}
	selection->recipient = state.world.province_get_nation_from_province_ownership(province);
}
bool can_transfer_selected_provinces(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(!dcon::is_valid_index(source) || uint32_t(source.index()) >= state.world.nation_size() || !state.world.nation_get_is_player_controlled(source))
		return false;
	auto selection = find_transfer_selection(state, source);
	auto recipient = target ? target : (selection ? selection->recipient : dcon::nation_id{});
	if(!selection || selection->provinces.empty() || !recipient || !dcon::is_valid_index(recipient)
			|| uint32_t(recipient.index()) >= state.world.nation_size())
		return false;
	bool any_change = false;
	for(auto p : selection->provinces) {
		if(!dcon::is_valid_index(p) || uint32_t(p.index()) >= state.world.province_size())
			return false;
		auto owner = state.world.province_get_nation_from_province_ownership(p);
		if(!is_direct_player_domain(state, source, owner) || state.world.province_get_nation_from_province_control(p) != owner)
			return false;
		if(owner != recipient)
			any_change = true;
	}
	return any_change;
}
void execute_transfer_selected_provinces(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(!can_transfer_selected_provinces(state, source, target))
		return;
	auto selection = find_transfer_selection(state, source);
	if(!target)
		target = selection->recipient;
	auto provinces = selection->provinces;
	for(auto p : provinces) {
		if(state.world.province_get_nation_from_province_ownership(p) != target)
			province::change_province_owner(state, p, target);
	}
	selection->provinces.clear();
}

void release_subject(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::release_subject;
	p.source = source;
	p.data.diplo_action.target = target;
	add_to_command_queue(state, p);
}
bool can_release_subject(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	return state.world.overlord_get_ruler(state.world.nation_get_overlord_as_subject(target)) == source;
}
void execute_release_subject(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(!can_release_subject(state, source, target))
		return;
	nations::release_vassal(state, state.world.nation_get_overlord_as_subject(target));
}

void notify_console_command(sys::state& state) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::console_command;
	p.source = state.local_player_nation;
	add_to_command_queue(state, p);
}

void execute_console_command(sys::state& state) {
	std::string command;
	{
		std::lock_guard lg{ state.lock_console_strings };
		command = state.console_command_pending;
		state.console_command_pending.clear();
	}
	if(command.length() > 0) {
		ui::initialize_console_fif_environment(state);
		fif::interpreter_stack stack;
		fif::run_fif_interpreter(*state.fif_environment, command, stack);
		if(state.fif_environment->mode == fif::fif_mode::error) {
			state.fif_environment->mode = fif::fif_mode::interpreting;
			std::lock_guard lg{ state.lock_console_strings };
			state.console_command_result += state.console_command_error;
			state.console_command_error.clear();
		} else {
			std::string temp_result;
			for(uint32_t i = 0; i < stack.main_size(); ++i) {
				temp_result += ui::format_fif_value(state, stack.main_data(i), stack.main_type(i));
				temp_result += " ";
			}
			if(stack.main_size() > 0) {
				state.fif_environment->source_stack.push_back("drop");
				state.fif_environment->compiler_stack.emplace_back(std::make_unique<fif::outer_interpreter>(*state.fif_environment));
				fif::outer_interpreter* o = static_cast<fif::outer_interpreter*>(state.fif_environment->compiler_stack.back().get());
				static_cast<fif::interpreter_stack*>(o->interpreter_state.get())->move_into(std::move(stack));

				switch_compiler_stack_mode(*state.fif_environment, fif::fif_mode::interpreting);
				fif::mode_switch_scope* m = static_cast<fif::mode_switch_scope*>(state.fif_environment->compiler_stack.back().get());
				m->interpreted_link = o;

				while(o->interpreter_state->main_size() > 0) {
					fif::execute_fif_word(fif::parse_result{ "drop", false }, *state.fif_environment, false);
				}

				state.fif_environment->source_stack.pop_back();
				restore_compiler_stack_mode(*state.fif_environment);

				state.fif_environment->compiler_stack.pop_back();
			}
			temp_result += "?Gok.?W\\n";
			{
				std::lock_guard lg{ state.lock_console_strings };
				state.console_command_result += temp_result;
			}
			state.fif_environment->mode = fif::fif_mode::interpreting;
		}
	}
}

void evenly_split_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::even_split_army;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}
bool can_evenly_split_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	return can_split_army(state, source, a);
}
void execute_evenly_split_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	bool inf_split = false;
	bool cav_split = false;
	bool art_split = false;

	static std::vector<dcon::regiment_id> to_transfer;
	to_transfer.clear();

	for(auto t : state.world.army_get_army_membership(a)) {
		auto type = state.military_definitions.unit_base_definitions[t.get_regiment().get_type()].type;
		if(type == military::unit_type::infantry) {
			if(inf_split) {
				to_transfer.push_back(t.get_regiment());
			}
			inf_split = !inf_split;
		} else if(type == military::unit_type::cavalry) {
			if(cav_split) {
				to_transfer.push_back(t.get_regiment());
			}
			cav_split = !cav_split;
		} else if(type == military::unit_type::support || type == military::unit_type::special) {
			if(art_split) {
				to_transfer.push_back(t.get_regiment());
			}
			art_split = !art_split;
		}
	}

	if(to_transfer.size() > 0) {
		auto new_u = fatten(state.world, state.world.create_army());
		new_u.set_owner_from_army_ownership(military::get_owner_of_unit(state, a));
		new_u.set_controller_from_army_control(source);
		new_u.set_location_from_army_location(state.world.army_get_location_from_army_location(a));
		new_u.set_black_flag(state.world.army_get_black_flag(a));

		for(auto t : to_transfer) {
			state.world.regiment_set_army_from_army_membership(t, new_u);
		}

		if(source == state.local_player_nation && state.is_selected(a)) {
			state.deselect(a);
			state.select(new_u);
		}
	}
}

void evenly_split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::even_split_navy;
	p.source = source;
	p.data.navy_movement.n = a;
	add_to_command_queue(state, p);
}
bool can_evenly_split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	return can_split_navy(state, source, a);
}
void execute_evenly_split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	static std::vector<dcon::ship_id> to_transfer;
	to_transfer.clear();

	bool big_split = false;
	bool sm_split = false;
	bool tra_split = false;

	for(auto t : state.world.navy_get_navy_membership(a)) {
		auto type = state.military_definitions.unit_base_definitions[t.get_ship().get_type()].type;
		if(type == military::unit_type::big_ship) {
			if(big_split) {
				to_transfer.push_back(t.get_ship());
			}
			big_split = !big_split;
		} else if(type == military::unit_type::light_ship) {
			if(sm_split) {
				to_transfer.push_back(t.get_ship());
			}
			sm_split = !sm_split;
		} else if(type == military::unit_type::transport) {
			if(tra_split) {
				to_transfer.push_back(t.get_ship());
			}
			tra_split = !tra_split;
		}
	}

	if(to_transfer.size() > 0) {
		auto new_u = fatten(state.world, state.world.create_navy());
		new_u.set_owner_from_navy_ownership(military::get_owner_of_unit(state, a));
		new_u.set_controller_from_navy_control(source);
		new_u.set_location_from_navy_location(state.world.navy_get_location_from_navy_location(a));

		for(auto t : to_transfer) {
			state.world.ship_set_navy_from_navy_membership(t, new_u);
		}

		if(source == state.local_player_nation && state.is_selected(a)) {
			state.deselect(a);
			state.select(new_u);
		}
	}
}

void split_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::split_army;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}
bool can_split_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	return state.world.army_get_controller_from_army_control(a) == source && !state.world.army_get_is_retreating(a) && !state.world.army_get_navy_from_army_transport(a) &&
		!bool(state.world.army_get_battle_from_army_battle_participation(a));
}
void execute_split_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	static std::vector<dcon::regiment_id> to_transfer;
	to_transfer.clear();

	for(auto t : state.world.army_get_army_membership(a)) {
		if(t.get_regiment().get_pending_split()) {
			t.get_regiment().set_pending_split(false);
			to_transfer.push_back(t.get_regiment().id);
		}
	}

	if(to_transfer.size() > 0) {
		auto new_u = fatten(state.world, state.world.create_army());
		new_u.set_owner_from_army_ownership(military::get_owner_of_unit(state, a));
		new_u.set_controller_from_army_control(source);
		new_u.set_location_from_army_location(state.world.army_get_location_from_army_location(a));
		new_u.set_black_flag(state.world.army_get_black_flag(a));

		for(auto t : to_transfer) {
			state.world.regiment_set_army_from_army_membership(t, new_u);
		}

		if(source == state.local_player_nation && state.is_selected(a))
			state.select(new_u);

		auto old_regs = state.world.army_get_army_membership(a);
		if(old_regs.begin() == old_regs.end()) {
			state.world.leader_set_army_from_army_leadership(state.world.army_get_general_from_army_leadership(a), new_u);

			if(source == state.local_player_nation) {
				state.deselect(a);
			}
			military::cleanup_army(state, a);
		}
	}
}

void split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::split_navy;
	p.source = source;
	p.data.navy_movement.n = a;
	add_to_command_queue(state, p);
}
bool can_split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	auto embarked = state.world.navy_get_army_transport(a);
	return state.world.navy_get_controller_from_navy_control(a) == source && !state.world.navy_get_is_retreating(a) &&
		!bool(state.world.navy_get_battle_from_navy_battle_participation(a)) && embarked.begin() == embarked.end();
}
void execute_split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	static std::vector<dcon::ship_id> to_transfer;
	to_transfer.clear();

	for(auto t : state.world.navy_get_navy_membership(a)) {
		if(t.get_ship().get_pending_split()) {
			t.get_ship().set_pending_split(false);
			to_transfer.push_back(t.get_ship().id);
		}
	}

	if(to_transfer.size() > 0) {
		auto new_u = fatten(state.world, state.world.create_navy());
		new_u.set_owner_from_navy_ownership(military::get_owner_of_unit(state, a));
		new_u.set_controller_from_navy_control(source);
		new_u.set_location_from_navy_location(state.world.navy_get_location_from_navy_location(a));

		for(auto t : to_transfer) {
			state.world.ship_set_navy_from_navy_membership(t, new_u);
		}

		if(source == state.local_player_nation && state.is_selected(a))
			state.select(new_u);

		auto old_regs = state.world.navy_get_navy_membership(a);
		if(old_regs.begin() == old_regs.end()) {
			state.world.leader_set_navy_from_navy_leadership(state.world.navy_get_admiral_from_navy_leadership(a), new_u);
			if(source == state.local_player_nation) {
				state.deselect(a);
			}
			military::cleanup_navy(state, a);
		}
	}
}

void delete_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::delete_army;
	p.source = source;
	p.data.army_movement.a = a;
	add_to_command_queue(state, p);
}
bool can_delete_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	return state.world.army_get_controller_from_army_control(a) == source && !state.world.army_get_is_retreating(a) &&
		!bool(state.world.army_get_battle_from_army_battle_participation(a)) &&
		province::has_naval_access_to_province(state, source, state.world.army_get_location_from_army_location(a));
}
void execute_delete_army(sys::state& state, dcon::nation_id source, dcon::army_id a) {
	if(source == state.local_player_nation) {
		state.deselect(a);
	}
	military::cleanup_army(state, a);
}

void delete_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::delete_navy;
	p.source = source;
	p.data.navy_movement.n = a;
	add_to_command_queue(state, p);
}

bool can_delete_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	auto embarked = state.world.navy_get_army_transport(a);
	return state.world.navy_get_controller_from_navy_control(a) == source && !state.world.navy_get_is_retreating(a) &&
		embarked.begin() == embarked.end() && !bool(state.world.navy_get_battle_from_navy_battle_participation(a)) &&
		province::has_naval_access_to_province(state, source, state.world.navy_get_location_from_navy_location(a));
}
void execute_delete_navy(sys::state& state, dcon::nation_id source, dcon::navy_id a) {
	if(source == state.local_player_nation) {
		state.deselect(a);
	}
	military::cleanup_navy(state, a);
}

void change_general(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::leader_id l) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_general;
	p.source = source;
	p.data.new_general.a = a;
	p.data.new_general.l = l;
	add_to_command_queue(state, p);
}
bool can_change_general(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::leader_id l) {
	return state.world.army_get_controller_from_army_control(a) == source && !state.world.army_get_is_retreating(a) &&
		!bool(state.world.army_get_battle_from_army_battle_participation(a)) &&
		province::has_naval_access_to_province(state, source, state.world.army_get_location_from_army_location(a)) &&
		(!l || state.world.leader_get_nation_from_leader_loyalty(l) == source);
}
void execute_change_general(sys::state& state, dcon::nation_id source, dcon::army_id a, dcon::leader_id l) {
	state.world.army_set_general_from_army_leadership(a, l);
}

void change_admiral(sys::state& state, dcon::nation_id source, dcon::navy_id a, dcon::leader_id l) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_admiral;
	p.source = source;
	p.data.new_admiral.a = a;
	p.data.new_admiral.l = l;
	add_to_command_queue(state, p);
}
bool can_change_admiral(sys::state& state, dcon::nation_id source, dcon::navy_id a, dcon::leader_id l) {
	return state.world.navy_get_controller_from_navy_control(a) == source && !state.world.navy_get_is_retreating(a) &&
		!bool(state.world.navy_get_battle_from_navy_battle_participation(a)) &&
		province::has_naval_access_to_province(state, source, state.world.navy_get_location_from_navy_location(a)) &&
		(!l || state.world.leader_get_nation_from_leader_loyalty(l) == source);
}
void execute_change_admiral(sys::state& state, dcon::nation_id source, dcon::navy_id a, dcon::leader_id l) {
	state.world.navy_set_admiral_from_navy_leadership(a, l);
}

void mark_regiments_to_split(sys::state& state, dcon::nation_id source,
		std::array<dcon::regiment_id, num_packed_units> const& list) {

	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::designate_split_regiments;
	p.source = source;
	std::copy_n(list.data(), num_packed_units, p.data.split_regiments.regs);
	add_to_command_queue(state, p);
}
void execute_mark_regiments_to_split(sys::state& state, dcon::nation_id source, dcon::regiment_id const* regs) {
	for(uint32_t i = 0; i < num_packed_units; ++i) {
		if(regs[i]) {
			if(source ==
					state.world.army_get_controller_from_army_control(state.world.regiment_get_army_from_army_membership(regs[i]))) {
				state.world.regiment_set_pending_split(regs[i], !state.world.regiment_get_pending_split(regs[i]));
			}
		}
	}
}

void mark_ships_to_split(sys::state& state, dcon::nation_id source, std::array<dcon::ship_id, num_packed_units> const& list) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::designate_split_ships;
	p.source = source;
	std::copy_n(list.data(), num_packed_units, p.data.split_ships.ships);
	add_to_command_queue(state, p);

}
void execute_mark_ships_to_split(sys::state& state, dcon::nation_id source, dcon::ship_id const* regs) {
	for(uint32_t i = 0; i < num_packed_units; ++i) {
		if(regs[i]) {
			if(source == state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(regs[i]))) {
				state.world.ship_set_pending_split(regs[i], !state.world.ship_get_pending_split(regs[i]));
			}
		}
	}
}

void retreat_from_naval_battle(sys::state& state, dcon::nation_id source, dcon::naval_battle_id b) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::naval_retreat;
	p.source = source;
	p.data.naval_battle.b = b;
	add_to_command_queue(state, p);
}
bool can_retreat_from_naval_battle(sys::state& state, dcon::nation_id source, dcon::naval_battle_id b) {
	if(!military::can_retreat_from_battle(state, b))
		return false;
	if(source != military::get_naval_battle_lead_attacker(state, b) && source != military::get_naval_battle_lead_defender(state, b))
		return false;

	return true;
}
void execute_retreat_from_naval_battle(sys::state& state, dcon::nation_id source, dcon::naval_battle_id b) {
	if(!military::can_retreat_from_battle(state, b))
		return;

	if(source == military::get_naval_battle_lead_attacker(state, b)) {
		military::end_battle(state, b, military::battle_result::defender_won);
	} else if(source == military::get_naval_battle_lead_defender(state, b)) {
		military::end_battle(state, b, military::battle_result::attacker_won);
	}
}

void retreat_from_land_battle(sys::state& state, dcon::nation_id source, dcon::land_battle_id b) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::land_retreat;
	p.source = source;
	p.data.land_battle.b = b;
	add_to_command_queue(state, p);
}

bool can_retreat_from_land_battle(sys::state& state, dcon::nation_id source, dcon::land_battle_id b) {
	if(!military::can_retreat_from_battle(state, b))
		return false;
	if(source != military::get_land_battle_lead_attacker(state, b) && source != military::get_land_battle_lead_defender(state, b))
		return false;

	return true;
}
void execute_retreat_from_land_battle(sys::state& state, dcon::nation_id source, dcon::land_battle_id b) {
	if(!military::can_retreat_from_battle(state, b))
		return;

	if(source == military::get_land_battle_lead_attacker(state, b)) {
		military::end_battle(state, b, military::battle_result::defender_won);
	} else if(source == military::get_land_battle_lead_defender(state, b)) {
		military::end_battle(state, b, military::battle_result::attacker_won);
	}
}

void invite_to_crisis(sys::state& state, dcon::nation_id source, dcon::nation_id invitation_to, dcon::nation_id target,
		dcon::cb_type_id primary_cb, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag,
		dcon::nation_id cb_secondary_nation) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::invite_to_crisis;
	p.source = source;
	p.data.crisis_invitation.invited = invitation_to;
	p.data.crisis_invitation.target = target;
	p.data.crisis_invitation.cb_type = primary_cb;
	p.data.crisis_invitation.cb_state = cb_state;
	p.data.crisis_invitation.cb_tag = cb_tag;
	p.data.crisis_invitation.cb_secondary_nation = cb_secondary_nation;
	add_to_command_queue(state, p);
}
bool can_invite_to_crisis(sys::state& state, dcon::nation_id source, dcon::nation_id invitation_to, dcon::nation_id target,
		dcon::cb_type_id primary_cb, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag,
		dcon::nation_id cb_secondary_nation) {

	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < 1.0f)
		return false;

	if(state.current_crisis_mode != sys::crisis_mode::heating_up)
		return false;
	if(source != state.primary_crisis_attacker && source != state.primary_crisis_defender)
		return false;

	if(invitation_to == target || source == target)
		return false;

	// to must be merely interested participant
	for(auto& par : state.crisis_participants) {
		if(!par.id) {
			return false; // not in crisis
		}
		if(par.id == invitation_to) {
			if(par.merely_interested == false)
				return false; // already in crisis
			break;
		}
	}

	// target must be in crisis
	for(auto& par : state.crisis_participants) {
		if(!par.id) {
			return false; // not in crisis
		}
		if(par.id == target) {
			if(par.merely_interested)
				return false;
			if(par.supports_attacker && source == state.primary_crisis_attacker)
				return false;
			if(!par.supports_attacker && source == state.primary_crisis_defender)
				return false;

			break;
		}
	}

	if(state.current_crisis == sys::crisis_type::wargoals) {
		auto const& goals = source == state.primary_crisis_attacker ? state.crisis_attacker_wargoals : state.crisis_defender_wargoals;
		bool has_empty_slot = false;
		for(auto const& goal : goals) {
			if(!goal.cb) {
				has_empty_slot = true;
				break;
			}
			if(goal.state == cb_state && goal.wg_tag == cb_tag && goal.secondary_nation == cb_secondary_nation &&
					goal.target_nation == target)
				return false;
		}
		if(!has_empty_slot)
			return false;
	}

	auto cb_type = state.world.cb_type_get_type_bits(primary_cb);
	if((cb_type & military::cb_flag::always) == 0 && (cb_type & military::cb_flag::is_not_constructing_cb) != 0)
		return false;

	if(!military::cb_instance_conditions_satisfied(state, invitation_to, target, primary_cb, cb_state, cb_tag, cb_secondary_nation)) {
		return false;
	}

	return true;
}
void execute_invite_to_crisis(sys::state& state, dcon::nation_id source, crisis_invitation_data const& data) {
	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < 1.0f)
		return;

	state.world.nation_get_diplomatic_points(source) -= 1.0f;

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = data.invited;
	m.from = source;
	m.data.crisis_offer.target = data.target;
	m.data.crisis_offer.wargoal_secondary_nation = data.cb_secondary_nation;
	m.data.crisis_offer.wargoal_state = data.cb_state;
	m.data.crisis_offer.wargoal_tag = data.cb_tag;
	m.data.crisis_offer.wargoal_type = data.cb_type;

	m.type = diplomatic_message::type::take_crisis_side_offer;

	diplomatic_message::post(state, m);
}

void toggle_mobilization(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::toggle_mobilization;
	p.source = source;
	add_to_command_queue(state, p);
}

void execute_toggle_mobilization(sys::state& state, dcon::nation_id source) {
	if(state.world.nation_get_is_mobilized(source)) {
		military::end_mobilization(state, source);
	} else {
		military::start_mobilization(state, source);
	}
}

void enable_debt(sys::state& state, dcon::nation_id source, bool debt_is_enabled) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::enable_debt;
	p.source = source;
	p.data.make_leader.is_general = debt_is_enabled;
	add_to_command_queue(state, p);
}

void execute_enable_debt(sys::state& state, dcon::nation_id source, bool debt_is_enabled) {
	state.world.nation_set_is_debt_spending(source, debt_is_enabled);
}

void move_capital(sys::state& state, dcon::nation_id source, dcon::province_id prov) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::move_capital;
	p.source = source;
	p.data.generic_location.prov = prov;
	add_to_command_queue(state, p);
}

bool can_move_capital(sys::state& state, dcon::nation_id source, dcon::province_id p) {
	if(state.current_crisis != sys::crisis_type::none)
		return false;
	if(state.world.nation_get_is_at_war(source))
		return false;
	if(state.world.nation_get_capital(source) == p)
		return false;
	if(state.world.province_get_is_colonial(p))
		return false;
	if(state.world.province_get_continent(state.world.nation_get_capital(source)) != state.world.province_get_continent(p))
		return false;
	if(nations::nation_accepts_culture(state, source, state.world.province_get_dominant_culture(p)) == false)
		return false;
	if(state.world.province_get_siege_progress(p) > 0.f)
		return false;
	if(state.world.province_get_siege_progress(state.world.nation_get_capital(source)) > 0.f)
		return false;
	if(state.world.province_get_nation_from_province_ownership(p) != source)
		return false;
	if(state.world.province_get_nation_from_province_control(p) != source)
		return false;
	if(state.world.province_get_is_owner_core(p) == false)
		return false;
	return true;
}

void execute_move_capital(sys::state& state, dcon::nation_id source, dcon::province_id p) {
	state.world.nation_set_capital(source, p);
}

void use_province_button(sys::state& state, dcon::nation_id source, dcon::gui_def_id d, dcon::province_id i) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::pbutton_script;
	p.source = source;
	p.data.pbutton.button = d;
	p.data.pbutton.id = i;
	add_to_command_queue(state, p);
}
bool can_use_province_button(sys::state& state, dcon::nation_id source, dcon::gui_def_id d, dcon::province_id p) {
	auto& def = state.ui_defs.gui[d];
	if(def.get_element_type() != ui::element_type::button)
		return false;
	if(def.data.button.get_button_scripting() != ui::button_scripting::province)
		return false;
	if(!def.data.button.scriptable_enable)
		return true;
	return trigger::evaluate(state, def.data.button.scriptable_enable, trigger::to_generic(p), trigger::to_generic(p), trigger::to_generic(source));
}
void execute_use_province_button(sys::state& state, dcon::nation_id source, dcon::gui_def_id d, dcon::province_id p) {
	auto & def = state.ui_defs.gui[d];
	if(def.data.button.scriptable_effect)
		effect::execute(state, def.data.button.scriptable_effect, trigger::to_generic(p), trigger::to_generic(p), trigger::to_generic(source), uint32_t(state.current_date.value), uint32_t(p.index() ^ (d.index() << 4)));
}

void use_nation_button(sys::state& state, dcon::nation_id source, dcon::gui_def_id d, dcon::nation_id n) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::nbutton_script;
	p.source = source;
	p.data.nbutton.button = d;
	p.data.nbutton.id = n;
	add_to_command_queue(state, p);
}
bool can_use_nation_button(sys::state& state, dcon::nation_id source, dcon::gui_def_id d, dcon::nation_id n) {
	auto& def = state.ui_defs.gui[d];
	if(def.get_element_type() != ui::element_type::button)
		return false;
	if(def.data.button.get_button_scripting() != ui::button_scripting::nation)
		return false;
	if(!def.data.button.scriptable_enable)
		return true;
	return trigger::evaluate(state, def.data.button.scriptable_enable, trigger::to_generic(n), trigger::to_generic(n), trigger::to_generic(source));
}
void execute_use_nation_button(sys::state& state, dcon::nation_id source, dcon::gui_def_id d, dcon::nation_id n) {
	auto& def = state.ui_defs.gui[d];
	if(def.data.button.scriptable_effect)
		effect::execute(state, def.data.button.scriptable_effect, trigger::to_generic(n), trigger::to_generic(n), trigger::to_generic(source), uint32_t(state.current_date.value), uint32_t(n.index() ^ (d.index() << 4)));
}

static void post_chat_message(sys::state& state, ui::chat_message& m) {
	// Private message
	bool can_see = true;
	if(bool(m.target)) {
		can_see = state.local_player_nation == m.source || state.local_player_nation == m.target;
	}
	if(can_see) {
		state.ui_state.chat_messages[state.ui_state.chat_messages_index++] = m;
		if(state.ui_state.chat_messages_index >= state.ui_state.chat_messages.size())
			state.ui_state.chat_messages_index = 0;
		notification::post(state, notification::message{
			[m](sys::state& state, text::layout_base& contents) {
				text::add_line(state, contents, "msg_chat_message_1", text::variable_type::x, m.source);
				text::add_line(state, contents, "msg_chat_message_2", text::variable_type::x, m.body);
			},
			"msg_chat_message_title",
			m.source, dcon::nation_id{}, dcon::nation_id{},
			sys::message_base_type::chat_message
		});
	}
}

void chat_message(sys::state& state, dcon::nation_id source, std::string_view body, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::chat_message;
	p.source = source;
	p.data.chat_message.target = target;
	memcpy(p.data.chat_message.body, std::string(body).c_str(), std::min<size_t>(body.length() + 1, size_t(ui::max_chat_message_len)));
	p.data.chat_message.body[ui::max_chat_message_len - 1] = '\0';
	add_to_command_queue(state, p);
}
bool can_chat_message(sys::state& state, dcon::nation_id source, std::string_view body, dcon::nation_id target) {
	// TODO: bans, kicks, mutes?
	return true;
}
void execute_chat_message(sys::state& state, dcon::nation_id source, std::string_view body, dcon::nation_id target) {
	ui::chat_message m{};
	m.source = source;
	m.target = target;
	m.body = std::string(body);
	post_chat_message(state, m);
}

void notify_player_joins(sys::state& state, dcon::nation_id source, sys::player_name& name) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::notify_player_joins;
	p.source = source;
	p.data.player_name = name;
	add_to_command_queue(state, p);
}
bool can_notify_player_joins(sys::state& state, dcon::nation_id source, sys::player_name& name) {
	// TODO: bans, kicks, mutes?
	return true;
}
void execute_notify_player_joins(sys::state& state, dcon::nation_id source, sys::player_name& name) {
#ifndef NDEBUG
	state.console_log("client:receive:cmd | type:notify_player_joins | nation: " + std::to_string(source.index()) + " | name: " + name.to_string());
#endif

	auto p = network::find_mp_player(state, name);
	if(p) {
		auto oldnation = state.world.mp_player_get_nation_from_player_nation(p);

		if (oldnation != source)
			state.world.nation_set_is_player_controlled(oldnation, false);
	}
	else {
		p = state.world.create_mp_player();
		state.world.mp_player_set_nickname(p, name.data);
	}
 	state.world.nation_set_is_player_controlled(source, true);
	state.world.force_create_player_nation(source, p);

	ui::chat_message m{};
	m.source = source;
	text::substitution_map sub{};
	text::add_to_substitution_map(sub, text::variable_type::playername, name.to_string_view());
	m.body = text::resolve_string_substitution(state, "chat_player_joins", sub);
	post_chat_message(state, m);

	/* Hotjoin */
	if(state.current_scene.game_in_progress)
		ai::remove_ai_data(state, source);

	network::log_player_nations(state);
}

void notify_player_leaves(sys::state& state, dcon::nation_id source, bool make_ai) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::notify_player_leaves;
	p.source = source;
	p.data.notify_leave.make_ai = make_ai;
	add_to_command_queue(state, p);
}
bool can_notify_player_leaves(sys::state& state, dcon::nation_id source, bool make_ai) {
	return state.world.nation_get_is_player_controlled(source);
}
void execute_notify_player_leaves(sys::state& state, dcon::nation_id source, bool make_ai) {
	if(make_ai) {
		state.world.nation_set_is_player_controlled(source, false);
	}

	if(state.network_mode == sys::network_mode_type::host) {
		for(auto& client : state.network_state.clients) {
			if(client.is_active() && client.playing_as == source) {
				network::clear_socket(state, client);
			}
		}
	}

	ui::chat_message m{};
	m.source = source;
	text::substitution_map sub{};
	auto p = network::find_country_player(state, source);
	auto nickname = state.world.mp_player_get_nickname(p);
	text::add_to_substitution_map(sub, text::variable_type::playername, sys::player_name{nickname }.to_string_view());
	m.body = text::resolve_string_substitution(state, "chat_player_leaves", sub);
	post_chat_message(state, m);
}

void notify_player_ban(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::notify_player_ban;
	p.source = source;
	p.data.nation_pick.target = target;
	add_to_command_queue(state, p);
}
bool can_notify_player_ban(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(source == target) // can't perform on self
		return false;
	return true;
}
void execute_notify_player_ban(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(state.network_mode == sys::network_mode_type::host) {
		for(auto& client : state.network_state.clients) {
			if(client.is_active() && client.playing_as == target) {
				network::ban_player(state, client);
			}
		}
	}
	state.world.nation_set_is_player_controlled(target, false);

	auto p = network::find_country_player(state, target);
	auto nickname = state.world.mp_player_get_nickname(p);

	ui::chat_message m{};
	m.source = source;
	text::substitution_map sub{};
	text::add_to_substitution_map(sub, text::variable_type::playername, sys::player_name{nickname }.to_string_view());
	m.body = text::resolve_string_substitution(state, "chat_player_ban", sub);
	post_chat_message(state, m);
}

void notify_player_kick(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::notify_player_kick;
	p.source = source;
	p.data.nation_pick.target = target;
	add_to_command_queue(state, p);
}
bool can_notify_player_kick(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(source == target) // can't perform on self
		return false;
	return true;
}
void execute_notify_player_kick(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(state.network_mode == sys::network_mode_type::host) {
		for(auto& client : state.network_state.clients) {
			if(client.is_active() && client.playing_as == target) {
				network::kick_player(state, client);
			}
		}
	}
	state.world.nation_set_is_player_controlled(target, false);

	ui::chat_message m{};
	m.source = source;
	text::substitution_map sub{};

	auto p = network::find_country_player(state, target);
	auto nickname = state.world.mp_player_get_nickname(p);
	text::add_to_substitution_map(sub, text::variable_type::playername, sys::player_name{nickname }.to_string_view());
	m.body = text::resolve_string_substitution(state, "chat_player_kick", sub);
	post_chat_message(state, m);
}

void notify_player_picks_nation(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::notify_player_picks_nation;
	p.source = source;
	p.data.nation_pick.target = target;
	add_to_command_queue(state, p);
}
bool can_notify_player_picks_nation(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(source == target) //redundant
		return false;
	if(!bool(target) || target == state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id)) //Invalid OR rebel nation
		return false;
	// TODO: Support Co-op (one day)
	return state.world.nation_get_is_player_controlled(target) == false;
}
void execute_notify_player_picks_nation(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	assert(source && source != state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id));
	network::switch_player(state, target, source);
	state.world.nation_set_is_player_controlled(source, false);
	state.world.nation_set_is_player_controlled(target, true);

	if(state.local_player_nation == source) {
		state.local_player_nation = target;
	}
	// We will also re-assign all chat messages from this nation to the new one
	for(auto& msg : state.ui_state.chat_messages)
		if(bool(msg.source) && msg.source == source)
			msg.source = target;
}

void notify_player_oos(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::notify_player_oos;
	p.source = source;
	add_to_command_queue(state, p);

	network::log_player_nations(state);
}
void execute_notify_player_oos(sys::state& state, dcon::nation_id source) {
	state.actual_game_speed = 0; //pause host immediately
	state.debug_save_oos_dump();

	network::log_player_nations(state);

	ui::chat_message m{};
	m.source = source;
	text::substitution_map sub{};
	auto p = network::find_country_player(state, source);
	auto nickname = state.world.mp_player_get_nickname(p);
	text::add_to_substitution_map(sub, text::variable_type::playername, sys::player_name{nickname }.to_string_view());
	m.body = text::resolve_string_substitution(state, "chat_player_oos", sub);
	post_chat_message(state, m);

#ifndef NDEBUG
	state.console_log("client:rcv:cmd | type=notify_player_oos from:" + std::to_string(source.index()));
#endif

	if(state.network_mode == sys::network_mode_type::host) {
		// Send new save to all clients
		notify_player_oos(state, source);
		network::full_reset_after_oos(state);
	}
}

void advance_tick(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command::command_type::advance_tick;
	p.source = source;
	// Postponed until it is sent!
	//p.data.advance_tick.checksum = state.get_save_checksum();
	p.data.advance_tick.speed = state.actual_game_speed.load(std::memory_order::acquire);
	add_to_command_queue(state, p);
}

void execute_advance_tick(sys::state& state, dcon::nation_id source, sys::checksum_key& k, int32_t speed) {
	if(state.network_mode == sys::network_mode_type::client) {
		if(!state.network_state.out_of_sync) {
			if(state.current_date.to_ymd(state.start_date).day == 1 || state.cheat_data.daily_oos_check) {
				sys::checksum_key current = state.get_save_checksum();
				if(!current.is_equal(k)) {
					state.network_state.out_of_sync = true;
					state.debug_save_oos_dump();
				}
			}
		}
		state.actual_game_speed = speed;
	}
	state.single_game_tick();
}

void notify_save_loaded(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command::command_type::notify_save_loaded;
	p.source = source;
	p.data.notify_save_loaded.target = dcon::nation_id{};
	add_to_command_queue(state, p);
}
void execute_notify_save_loaded(sys::state& state, dcon::nation_id source, sys::checksum_key& k) {
	state.session_host_checksum = k;
	/* Reset OOS state, and for host, advise new clients with a save stream so they can hotjoin!
	   Additionally we will clear the new client sending queue, since the state is no longer
	   "replayable" without heavy bandwidth costs */
	state.network_state.is_new_game = false;
	state.network_state.out_of_sync = false;
	state.network_state.reported_oos = false;
}

void notify_reload(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command::command_type::notify_reload;
	p.source = source;
	add_to_command_queue(state, p);
}
void execute_notify_reload(sys::state& state, dcon::nation_id source, sys::checksum_key& k) {
	state.session_host_checksum = k;
	/* Reset OOS state, and for host, advise new clients with a save stream so they can hotjoin!
	   Additionally we will clear the new client sending queue, since the state is no longer
	   "replayable" without heavy bandwidth costs */
	state.network_state.is_new_game = false;
	state.network_state.out_of_sync = false;
	state.network_state.reported_oos = false;

	std::vector<dcon::nation_id> players;
	for(const auto n : state.world.in_nation)
		if(state.world.nation_get_is_player_controlled(n))
			players.push_back(n);
	dcon::nation_id old_local_player_nation = state.local_player_nation;
	/* Save the buffer before we fill the unsaved data */
	size_t length = sizeof_save_section(state);
	auto save_buffer = std::unique_ptr<uint8_t[]>(new uint8_t[length]);
	sys::write_save_section(save_buffer.get(), state);
	/* Then reload as if we loaded the save data */
	state.preload();
	sys::read_save_section(save_buffer.get(), save_buffer.get() + length, state);
	state.local_player_nation = dcon::nation_id{ };
	for(const auto n : players)
		state.world.nation_set_is_player_controlled(n, true);
	state.local_player_nation = old_local_player_nation;
	assert(state.world.nation_get_is_player_controlled(state.local_player_nation));
	state.fill_unsaved_data();
	assert(state.session_host_checksum.is_equal(state.get_save_checksum()));

#ifndef NDEBUG
	auto encodedchecksum = base64_encode(state.session_host_checksum.to_char(), state.session_host_checksum.key_size);
	state.console_log("client:exec:cmd | type=notify_reload from:" + std::to_string(source.index()) + "| checksum: " + encodedchecksum);
#endif
	 
	ui::chat_message m{};
	m.source = source;
	text::substitution_map sub{};

	auto p = network::find_country_player(state, source);
	auto nickname = state.world.mp_player_get_nickname(p);
	text::add_to_substitution_map(sub, text::variable_type::playername, sys::player_name{nickname }.to_string_view());
	m.body = text::resolve_string_substitution(state, "chat_player_reload", sub);
	post_chat_message(state, m);
}

void execute_notify_start_game(sys::state& state, dcon::nation_id source) {
	assert(state.world.nation_get_is_player_controlled(state.local_player_nation));
	state.selected_armies.clear();
	state.selected_navies.clear();
	for(auto& v : state.ctrl_armies) v.clear();
	for(auto& v : state.ctrl_navies) v.clear();
	/* And clear the save stuff */
	state.network_state.current_save_buffer.reset();
	state.network_state.current_save_length = 0;
	/* Clear AI data */
	for(const auto n : state.world.in_nation)
		if(state.world.nation_get_is_player_controlled(n))
			ai::remove_ai_data(state, n);
	game_scene::switch_scene(state, game_scene::scene_id::in_game_basic);
	state.map_state.set_selected_province(dcon::province_id{});
	state.map_state.unhandled_province_selection = true;
}

void notify_start_game(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command::command_type::notify_start_game;
	p.source = source;
	add_to_command_queue(state, p);
}

void execute_notify_stop_game(sys::state& state, dcon::nation_id source) {
	game_scene::switch_scene(state, game_scene::scene_id::pick_nation);
	state.map_state.set_selected_province(dcon::province_id{});
	state.map_state.unhandled_province_selection = true;
}

void notify_stop_game(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command::command_type::notify_stop_game;
	p.source = source;
	add_to_command_queue(state, p);
}

void execute_notify_pause_game(sys::state& state, dcon::nation_id source) {
	state.actual_game_speed = 0;
}

void notify_pause_game(sys::state& state, dcon::nation_id source) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command::command_type::notify_pause_game;
	p.source = source;
	add_to_command_queue(state, p);
}

bool can_perform_command(sys::state& state, payload& c) {
	switch(c.type) {
	case command_type::invalid:
		std::abort(); // invalid command
		break;

	case command_type::change_nat_focus:
		return can_set_national_focus(state, c.source, c.data.nat_focus.target_state, c.data.nat_focus.focus);

	case command_type::start_research:
		return can_start_research(state, c.source, c.data.start_research.tech);

	case command_type::make_leader:
		return can_make_leader(state, c.source, c.data.make_leader.is_general);

	case command_type::begin_province_building_construction:
		return can_begin_province_building_construction(state, c.source, c.data.start_province_building.location,
				c.data.start_province_building.type);

	case command_type::war_subsidies:
		return can_give_war_subsidies(state, c.source, c.data.diplo_action.target);

	case command_type::cancel_war_subsidies:
		return can_cancel_war_subsidies(state, c.source, c.data.diplo_action.target);

	case command_type::increase_relations:
		return can_increase_relations(state, c.source, c.data.diplo_action.target);

	case command_type::decrease_relations:
		return can_decrease_relations(state, c.source, c.data.diplo_action.target);

	case command_type::begin_factory_building_construction:
		return can_begin_factory_building_construction(state, c.source, c.data.start_factory_building.location,
				c.data.start_factory_building.type, c.data.start_factory_building.is_upgrade);

	case command_type::begin_naval_unit_construction:
		return can_start_naval_unit_construction(state, c.source, c.data.naval_unit_construction.location,
				c.data.naval_unit_construction.type, c.data.naval_unit_construction.template_province);

	case command_type::cancel_naval_unit_construction:
		return can_cancel_naval_unit_construction(state, c.source, c.data.naval_unit_construction.location,
				c.data.naval_unit_construction.type);

	case command_type::begin_land_unit_construction:
		return can_start_land_unit_construction(state, c.source, c.data.land_unit_construction.location,
				c.data.land_unit_construction.pop_culture, c.data.land_unit_construction.type, c.data.land_unit_construction.template_province);

	case command_type::cancel_land_unit_construction:
		return can_cancel_land_unit_construction(state, c.source, c.data.land_unit_construction.location,
				c.data.land_unit_construction.pop_culture, c.data.land_unit_construction.type);

	case command_type::delete_factory:
		return true; //can_delete_factory(state, c.source, c.data.factory.location, c.data.factory.type);

	case command_type::change_factory_settings:
		return true; //can_change_factory_settings(state, c.source, c.data.factory.location, c.data.factory.type, c.data.factory.priority, c.data.factory.subsidize);

	case command_type::make_vassal:
		return can_make_vassal(state, c.source, c.data.tag_target.ident);

	case command_type::release_and_play_nation:
		return can_release_and_play_as(state, c.source, c.data.tag_target.ident);

	case command_type::change_budget:
		return can_change_budget_settings(state, c.source, c.data.budget_data);

	case command_type::start_election:
		return can_start_election(state, c.source);

	case command_type::change_influence_priority:
		return can_change_influence_priority(state, c.source, c.data.influence_priority.influence_target,
				c.data.influence_priority.priority);

	case command_type::expel_advisors:
		return can_expel_advisors(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);

	case command_type::ban_embassy:
		return can_ban_embassy(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);

	case command_type::discredit_advisors:
		return can_discredit_advisors(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);

	case command_type::decrease_opinion:
		return can_decrease_opinion(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);

	case command_type::remove_from_sphere:
		return can_remove_from_sphere(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);

	case command_type::increase_opinion:
		return can_increase_opinion(state, c.source, c.data.influence_action.influence_target);

	case command_type::add_to_sphere:
		return can_add_to_sphere(state, c.source, c.data.influence_action.influence_target);

	case command_type::upgrade_colony_to_state:
		return can_upgrade_colony_to_state(state, c.source, state.world.province_get_state_membership(c.data.generic_location.prov));

	case command_type::invest_in_colony:
		return can_invest_in_colony(state, c.source, c.data.generic_location.prov);

	case command_type::abandon_colony:
		return can_abandon_colony(state, c.source, c.data.generic_location.prov);

	case command_type::finish_colonization:
		return can_finish_colonization(state, c.source, c.data.generic_location.prov);

	case command_type::intervene_in_war:
		return can_intervene_in_war(state, c.source, c.data.war_target.war, c.data.war_target.for_attacker);

	case command_type::suppress_movement:
		return true; //can_suppress_movement(state, c.source, c.data.movement.iopt);

	case command_type::civilize_nation:
		return can_civilize_nation(state, c.source);

	case command_type::appoint_ruling_party:
		return can_appoint_ruling_party(state, c.source, c.data.political_party.p);

	case command_type::change_issue_option:
		return can_enact_issue(state, c.source, c.data.issue_selection.r);

	case command_type::change_reform_option:
		return can_enact_reform(state, c.source, c.data.reform_selection.r);

	case command_type::become_interested_in_crisis:
		return can_become_interested_in_crisis(state, c.source);

	case command_type::take_sides_in_crisis:
		return can_take_sides_in_crisis(state, c.source, c.data.crisis_join.join_attackers);

	case command_type::change_stockpile_settings:
		return can_change_stockpile_settings(state, c.source, c.data.stockpile_settings.c, c.data.stockpile_settings.amount,
				c.data.stockpile_settings.draw_on_stockpiles);

	case command_type::take_decision:
		return can_take_decision(state, c.source, c.data.decision.d);

	case command_type::make_n_event_choice:
		return true; //can_make_event_choice(state, c.source, c.data.pending_human_n_event);

	case command_type::make_f_n_event_choice:
		return true; // can_make_event_choice(state, c.source, c.data.pending_human_f_n_event);

	case command_type::make_p_event_choice:
		return true; // can_make_event_choice(state, c.source, c.data.pending_human_p_event);

	case command_type::make_f_p_event_choice:
		return true; // can_make_event_choice(state, c.source, c.data.pending_human_f_p_event);

	case command_type::cancel_cb_fabrication:
		return can_cancel_cb_fabrication(state, c.source);

	case command_type::fabricate_cb:
		return can_fabricate_cb(state, c.source, c.data.cb_fabrication.target, c.data.cb_fabrication.type);

	case command_type::ask_for_military_access:
		return can_ask_for_access(state, c.source, c.data.diplo_action.target);

	case command_type::ask_for_alliance:
		return can_ask_for_alliance(state, c.source, c.data.diplo_action.target);

	case command_type::call_to_arms:
		return can_call_to_arms(state, c.source, c.data.call_to_arms.target, c.data.call_to_arms.war);

	case command_type::respond_to_diplomatic_message:
		return true; //can_respond_to_diplomatic_message(state, c.source, c.data.message.from, c.data.message.type, c.data.message.accept);

	case command_type::cancel_military_access:
		return can_cancel_military_access(state, c.source, c.data.diplo_action.target);

	case command_type::cancel_alliance:
		return can_cancel_alliance(state, c.source, c.data.diplo_action.target);

	case command_type::cancel_given_military_access:
		return can_cancel_given_military_access(state, c.source, c.data.diplo_action.target);

	case command_type::declare_war:
		return can_declare_war(state, c.source, c.data.new_war.target, c.data.new_war.primary_cb, c.data.new_war.cb_state,
				c.data.new_war.cb_tag, c.data.new_war.cb_secondary_nation, c.data.new_war.run_conference);

	case command_type::add_wargoal_to_crisis:
		return can_add_wargoal_to_crisis(state, c.source, c.data.new_war_goal.target, c.data.new_war_goal.cb_type,
				c.data.new_war_goal.cb_state, c.data.new_war_goal.cb_tag, c.data.new_war_goal.cb_secondary_nation);

	case command_type::add_war_goal:
		return can_add_war_goal(state, c.source, c.data.new_war_goal.war, c.data.new_war_goal.target, c.data.new_war_goal.cb_type,
				c.data.new_war_goal.cb_state, c.data.new_war_goal.cb_tag, c.data.new_war_goal.cb_secondary_nation);

	case command_type::start_peace_offer:
		return can_start_peace_offer(state, c.source, c.data.new_offer.target, c.data.new_offer.war,
				c.data.new_offer.is_concession);

	case command_type::add_peace_offer_term:
		return can_add_to_peace_offer(state, c.source, c.data.offer_wargoal.wg);

	case command_type::send_peace_offer:
		return can_send_peace_offer(state, c.source);

	case command_type::move_army:
		return can_move_army(state, c.source, c.data.army_movement.a, c.data.army_movement.dest).size() != 0;

	case command_type::move_navy:
		return can_move_navy(state, c.source, c.data.navy_movement.n, c.data.navy_movement.dest).size() != 0;

	case command_type::embark_army:
		return can_embark_army(state, c.source, c.data.army_movement.a);

	case command_type::merge_armies:
		return can_merge_armies(state, c.source, c.data.merge_army.a, c.data.merge_army.b);

	case command_type::merge_navies:
		return can_merge_navies(state, c.source, c.data.merge_navy.a, c.data.merge_navy.b);

	case command_type::split_army:
		return can_split_army(state, c.source, c.data.army_movement.a);

	case command_type::split_navy:
		return can_split_navy(state, c.source, c.data.navy_movement.n);

	case command_type::delete_army:
		return can_delete_army(state, c.source, c.data.army_movement.a);

	case command_type::delete_navy:
		return can_delete_navy(state, c.source, c.data.navy_movement.n);

	case command_type::designate_split_regiments:
		return true; //can_mark_regiments_to_split(state, c.source, c.data.split_regiments.regs);

	case command_type::designate_split_ships:
		return true; //can_mark_ships_to_split(state, c.source, c.data.split_ships.ships);

	case command_type::naval_retreat:
		return can_retreat_from_naval_battle(state, c.source, c.data.naval_battle.b);

	case command_type::land_retreat:
		return can_retreat_from_land_battle(state, c.source, c.data.land_battle.b);

	case command_type::start_crisis_peace_offer:
		return can_start_crisis_peace_offer(state, c.source, c.data.new_offer.is_concession);

	case command_type::invite_to_crisis:
		return true; // can_invite_to_crisis(state, c.source, c.data.crisis_invitation);

	case command_type::add_wargoal_to_crisis_offer:
		return true; // can_add_to_crisis_peace_offer(state, c.source, c.data.crisis_invitation);

	case command_type::send_crisis_peace_offer:
		return can_send_crisis_peace_offer(state, c.source);

	case command_type::change_admiral:
		return can_change_admiral(state, c.source, c.data.new_admiral.a, c.data.new_admiral.l);

	case command_type::change_general:
		return can_change_general(state, c.source, c.data.new_general.a, c.data.new_general.l);

	case command_type::toggle_mobilization:
		return true; //can_toggle_mobilization(state, c.source);

	case command_type::give_military_access:
		return can_give_military_access(state, c.source, c.data.diplo_action.target);

	case command_type::set_rally_point:
		return true; //can_set_rally_point(state, c.source, c.data.rally_point.location, c.data.rally_point.naval, c.data.rally_point.enable);

	case command_type::save_game:
		return true; //can_save_game(state, c.source, c.data.save_game.and_quit);

	case command_type::cancel_factory_building_construction:
		return can_cancel_factory_building_construction(state, c.source, c.data.start_factory_building.location, c.data.start_factory_building.type);

	case command_type::disband_undermanned:
		return can_disband_undermanned_regiments(state, c.source, c.data.army_movement.a);

	case command_type::even_split_army:
		return can_evenly_split_army(state, c.source, c.data.army_movement.a);

	case command_type::even_split_navy:
		return can_evenly_split_navy(state, c.source, c.data.navy_movement.n);

	case command_type::toggle_hunt_rebels:
		return true; //can_toggle_rebel_hunting(state, c.source, c.data.army_movement.a);

	case command_type::toggle_select_province:
		return can_toggle_select_province(state, c.source, c.data.generic_location.prov);

	case command_type::toggle_immigrator_province:
		return can_toggle_immigrator_province(state, c.source, c.data.generic_location.prov);
	case command_type::set_direct_migration_in:
		return can_set_direct_migration_in(state, c.source, c.data.generic_location.prov);
	case command_type::transfer_pop_people:
		return can_transfer_pop(state, c.source, c.data.pop_transfer.source_pop, c.data.pop_transfer.destination, c.data.pop_transfer.amount);
	case command_type::configure_deportation_campaign:
		return can_configure_deportation_campaign(state, c.source, c.data.deportation_config.source_state, c.data.deportation_config.action,
			c.data.deportation_config.province, c.data.deportation_config.culture, c.data.deportation_config.value);
	case command_type::configure_movement_control:
		return can_configure_movement_control(state, c.source, c.data.movement_control.province, c.data.movement_control.action, c.data.movement_control.value);
	case command_type::perform_public_safety_action:
		return can_perform_public_safety_action(state, c.source, c.data.public_safety.province, c.data.public_safety.action, c.data.public_safety.rebel);
	case command_type::start_deportation_campaign:
		return can_start_deportation_campaign(state, c.source, c.data.deportation_start);
	case command_type::select_transfer_province:
		return can_select_transfer_province(state, c.source, c.data.province_transfer.province,
			c.data.province_transfer.select_state, c.data.province_transfer.clear_selection);
	case command_type::transfer_selected_provinces:
		return can_transfer_selected_provinces(state, c.source, c.data.province_transfer.target);
	case command_type::set_transfer_recipient:
		return can_set_transfer_recipient(state, c.source, c.data.province_transfer.province);

	case command_type::state_transfer:
		return can_state_transfer(state, c.source, c.data.state_transfer.target, c.data.state_transfer.state);

	case command_type::command_units:
		return can_command_units(state, c.source, c.data.command_units.target);
	case command_type::cancel_command_units:
		return can_cancel_command_units(state, c.source, c.data.command_units.target);
	case command_type::set_unit_control:
		return can_set_unit_control(state, c.source, c.data.unit_control.army, c.data.unit_control.navy, c.data.unit_control.take_control);
	case command_type::change_unit_type: {
		std::array<dcon::regiment_id, num_packed_units> regs{};
		std::array<dcon::ship_id, num_packed_units> ships{};
		for(size_t i = 0; i < num_packed_units; ++i) {
			regs[i] = c.data.change_unit_type.regs[i];
			ships[i] = c.data.change_unit_type.ships[i];
		}
		return can_change_unit_type(state, c.source, c.data.change_unit_type.new_type, regs, ships);
	}
	case command_type::ask_for_free_trade_agreement:
		return can_ask_free_trade_agreement(state, c.source, c.data.free_trade_agreement.target);
	case command_type::switch_embargo_status:
		return can_embargo(state, c.source, c.data.embargo.target);

	case command_type::enable_debt:
		return true;

	case command_type::move_capital:
		return can_move_capital(state, c.source, c.data.generic_location.prov);

	case command_type::toggle_unit_ai_control:
		return true;
	case command_type::toggle_mobilized_is_ai_controlled:
		return true;
	case command_type::toggle_interested_in_alliance:
		return can_toggle_interested_in_alliance(state, c.source, c.data.diplo_action.target);
	case command_type::pbutton_script:
		return can_use_province_button(state, c.source, c.data.pbutton.button, c.data.pbutton.id);
	case command_type::nbutton_script:
		return can_use_nation_button(state, c.source, c.data.nbutton.button, c.data.nbutton.id);

		// common mp commands
	case command_type::chat_message:
	{
		size_t count = 0;
		for(count = 0; count < sizeof(c.data.chat_message.body); count++)
			if(c.data.chat_message.body[count] == '\0')

				std::string_view sv(c.data.chat_message.body, c.data.chat_message.body + count);
		return can_chat_message(state, c.source, c.data.chat_message.body, c.data.chat_message.target);

	}
	case command_type::notify_player_ban:
		return can_notify_player_ban(state, c.source, c.data.nation_pick.target);

	case command_type::notify_player_kick:
		return can_notify_player_kick(state, c.source, c.data.nation_pick.target);

	case command_type::notify_player_joins:
		return can_notify_player_joins(state, c.source, c.data.player_name);

	case command_type::notify_player_leaves:
		return can_notify_player_leaves(state, c.source, c.data.notify_leave.make_ai);

	case command_type::notify_player_picks_nation:
		return can_notify_player_picks_nation(state, c.source, c.data.nation_pick.target);

	case command_type::notify_player_oos:
		return true; //return can_notify_player_oos(state, c.source);
	case command_type::advance_tick:
		return true; //return can_advance_tick(state, c.source, c.data.advance_tick.checksum, c.data.advance_tick.speed);
	case command_type::notify_save_loaded:
		return true; //return can_notify_save_loaded(state, c.source, c.data.notify_save_loaded.seed, c.data.notify_save_loaded.checksum);
	case command_type::notify_reload:
		return true;
	case command_type::notify_start_game:
		return true; //return can_notify_start_game(state, c.source);
	case command_type::notify_stop_game:
		return true; //return can_notify_stop_game(state, c.source);
	case command_type::notify_pause_game:
		return true; //return can_notify_pause_game(state, c.source);
	case command_type::release_subject:
		return can_release_subject(state, c.source, c.data.diplo_action.target);
	case command_type::console_command:
		return true;
	}
	return false;
}

void execute_command(sys::state& state, payload& c) {
	if(!can_perform_command(state, c))
		return;
	switch(c.type) {
	case command_type::invalid:
		std::abort(); // invalid command
		break;
	case command_type::change_nat_focus:
		execute_set_national_focus(state, c.source, c.data.nat_focus.target_state, c.data.nat_focus.focus);
		break;
	case command_type::start_research:
		execute_start_research(state, c.source, c.data.start_research.tech);
		break;
	case command_type::make_leader:
		execute_make_leader(state, c.source, c.data.make_leader.is_general);
		break;
	case command_type::begin_province_building_construction:
		execute_begin_province_building_construction(state, c.source, c.data.start_province_building.location,
				c.data.start_province_building.type);
		break;
	case command_type::war_subsidies:
		execute_give_war_subsidies(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::cancel_war_subsidies:
		execute_cancel_war_subsidies(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::increase_relations:
		execute_increase_relations(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::decrease_relations:
		execute_decrease_relations(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::begin_factory_building_construction:
		execute_begin_factory_building_construction(state, c.source, c.data.start_factory_building.location,
				c.data.start_factory_building.type, c.data.start_factory_building.is_upgrade);
		break;
	case command_type::begin_naval_unit_construction:
		execute_start_naval_unit_construction(state, c.source, c.data.naval_unit_construction.location,
				c.data.naval_unit_construction.type, c.data.naval_unit_construction.template_province);
		break;
	case command_type::cancel_naval_unit_construction:
		execute_cancel_naval_unit_construction(state, c.source, c.data.naval_unit_construction.location,
				c.data.naval_unit_construction.type);
		break;
	case command_type::begin_land_unit_construction:
		execute_start_land_unit_construction(state, c.source, c.data.land_unit_construction.location,
				c.data.land_unit_construction.pop_culture, c.data.land_unit_construction.type, c.data.land_unit_construction.template_province);
		break;
	case command_type::cancel_land_unit_construction:
		execute_cancel_land_unit_construction(state, c.source, c.data.land_unit_construction.location,
				c.data.land_unit_construction.pop_culture, c.data.land_unit_construction.type);
		break;
	case command_type::delete_factory:
		execute_delete_factory(state, c.source, c.data.factory.location, c.data.factory.type);
		break;
	case command_type::change_factory_settings:
		execute_change_factory_settings(state, c.source, c.data.factory.location, c.data.factory.type, c.data.factory.priority,
				c.data.factory.subsidize);
		break;
	case command_type::make_vassal:
		execute_make_vassal(state, c.source, c.data.tag_target.ident);
		break;
	case command_type::release_and_play_nation:
		execute_release_and_play_as(state, c.source, c.data.tag_target.ident);
		break;
	case command_type::change_budget:
		execute_change_budget_settings(state, c.source, c.data.budget_data);
		break;
	case command_type::start_election:
		execute_start_election(state, c.source);
		break;
	case command_type::change_influence_priority:
		execute_change_influence_priority(state, c.source, c.data.influence_priority.influence_target,
				c.data.influence_priority.priority);
		break;
	case command_type::expel_advisors:
		execute_expel_advisors(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);
		break;
	case command_type::ban_embassy:
		execute_ban_embassy(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);
		break;
	case command_type::discredit_advisors:
		execute_discredit_advisors(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);
		break;
	case command_type::decrease_opinion:
		execute_decrease_opinion(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);
		break;
	case command_type::remove_from_sphere:
		execute_remove_from_sphere(state, c.source, c.data.influence_action.influence_target, c.data.influence_action.gp_target);
		break;
	case command_type::increase_opinion:
		execute_increase_opinion(state, c.source, c.data.influence_action.influence_target);
		break;
	case command_type::add_to_sphere:
		execute_add_to_sphere(state, c.source, c.data.influence_action.influence_target);
		break;
	case command_type::upgrade_colony_to_state:
		execute_upgrade_colony_to_state(state, c.source, state.world.province_get_state_membership(c.data.generic_location.prov));
		break;
	case command_type::invest_in_colony:
		execute_invest_in_colony(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::abandon_colony:
		execute_abandon_colony(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::finish_colonization:
		execute_finish_colonization(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::intervene_in_war:
		execute_intervene_in_war(state, c.source, c.data.war_target.war, c.data.war_target.for_attacker);
		break;
	case command_type::suppress_movement:
		execute_suppress_movement(state, c.source, c.data.movement.iopt, c.data.movement.tag);
		break;
	case command_type::civilize_nation:
		execute_civilize_nation(state, c.source);
		break;
	case command_type::appoint_ruling_party:
		execute_appoint_ruling_party(state, c.source, c.data.political_party.p);
		break;
	case command_type::change_issue_option:
		execute_enact_issue(state, c.source, c.data.issue_selection.r);
		break;
	case command_type::change_reform_option:
		execute_enact_reform(state, c.source, c.data.reform_selection.r);
		break;
	case command_type::become_interested_in_crisis:
		execute_become_interested_in_crisis(state, c.source);
		break;
	case command_type::take_sides_in_crisis:
		execute_take_sides_in_crisis(state, c.source, c.data.crisis_join.join_attackers);
		break;
	case command_type::change_stockpile_settings:
		execute_change_stockpile_settings(state, c.source, c.data.stockpile_settings.c, c.data.stockpile_settings.amount,
				c.data.stockpile_settings.draw_on_stockpiles);
		break;
	case command_type::take_decision:
		execute_take_decision(state, c.source, c.data.decision.d);
		break;
	case command_type::make_n_event_choice:
		execute_make_event_choice(state, c.source, c.data.pending_human_n_event);
		break;
	case command_type::make_f_n_event_choice:
		execute_make_event_choice(state, c.source, c.data.pending_human_f_n_event);
		break;
	case command_type::make_p_event_choice:
		execute_make_event_choice(state, c.source, c.data.pending_human_p_event);
		break;
	case command_type::make_f_p_event_choice:
		execute_make_event_choice(state, c.source, c.data.pending_human_f_p_event);
		break;
	case command_type::cancel_cb_fabrication:
		execute_cancel_cb_fabrication(state, c.source);
		break;
	case command_type::fabricate_cb:
		execute_fabricate_cb(state, c.source, c.data.cb_fabrication.target, c.data.cb_fabrication.type);
		break;
	case command_type::ask_for_military_access:
		execute_ask_for_access(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::ask_for_alliance:
		execute_ask_for_alliance(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::call_to_arms:
		execute_call_to_arms(state, c.source, c.data.call_to_arms.target, c.data.call_to_arms.war);
		break;
	case command_type::respond_to_diplomatic_message:
		execute_respond_to_diplomatic_message(state, c.source, c.data.message.from, c.data.message.type, c.data.message.accept);
		break;
	case command_type::cancel_military_access:
		execute_cancel_military_access(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::cancel_alliance:
		execute_cancel_alliance(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::cancel_given_military_access:
		execute_cancel_given_military_access(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::declare_war:
		execute_declare_war(state, c.source, c.data.new_war.target, c.data.new_war.primary_cb, c.data.new_war.cb_state,
				c.data.new_war.cb_tag, c.data.new_war.cb_secondary_nation, c.data.new_war.call_attacker_allies, c.data.new_war.run_conference);
		break;
	case command_type::add_wargoal_to_crisis:
		execute_add_wargoal_to_crisis(state, c.source, c.data.new_war_goal);
		break;
	case command_type::add_war_goal:
		execute_add_war_goal(state, c.source, c.data.new_war_goal.war, c.data.new_war_goal.target, c.data.new_war_goal.cb_type,
				c.data.new_war_goal.cb_state, c.data.new_war_goal.cb_tag, c.data.new_war_goal.cb_secondary_nation);
		break;
	case command_type::start_peace_offer:
		execute_start_peace_offer(state, c.source, c.data.new_offer.target, c.data.new_offer.war,
				c.data.new_offer.is_concession);
		break;
	case command_type::add_peace_offer_term:
		execute_add_to_peace_offer(state, c.source, c.data.offer_wargoal.wg);
		break;
	case command_type::send_peace_offer:
		execute_send_peace_offer(state, c.source);
		break;
	case command_type::move_army:
		execute_move_army(state, c.source, c.data.army_movement.a, c.data.army_movement.dest, c.data.army_movement.reset);
		break;
	case command_type::move_navy:
		execute_move_navy(state, c.source, c.data.navy_movement.n, c.data.navy_movement.dest, c.data.navy_movement.reset);
		break;
	case command_type::embark_army:
		execute_embark_army(state, c.source, c.data.army_movement.a);
		break;
	case command_type::merge_armies:
		execute_merge_armies(state, c.source, c.data.merge_army.a, c.data.merge_army.b);
		break;
	case command_type::merge_navies:
		execute_merge_navies(state, c.source, c.data.merge_navy.a, c.data.merge_navy.b);
		break;
	case command_type::split_army:
		execute_split_army(state, c.source, c.data.army_movement.a);
		break;
	case command_type::split_navy:
		execute_split_navy(state, c.source, c.data.navy_movement.n);
		break;
	case command_type::delete_army:
		execute_delete_army(state, c.source, c.data.army_movement.a);
		break;
	case command_type::delete_navy:
		execute_delete_navy(state, c.source, c.data.navy_movement.n);
		break;
	case command_type::designate_split_regiments:
		execute_mark_regiments_to_split(state, c.source, c.data.split_regiments.regs);
		break;
	case command_type::designate_split_ships:
		execute_mark_ships_to_split(state, c.source, c.data.split_ships.ships);
		break;
	case command_type::naval_retreat:
		execute_retreat_from_naval_battle(state, c.source, c.data.naval_battle.b);
		break;
	case command_type::land_retreat:
		execute_retreat_from_land_battle(state, c.source, c.data.land_battle.b);
		break;
	case command_type::start_crisis_peace_offer:
		execute_start_crisis_peace_offer(state, c.source, c.data.new_offer.is_concession);
		break;
	case command_type::invite_to_crisis:
		execute_invite_to_crisis(state, c.source, c.data.crisis_invitation);
		break;
	case command_type::add_wargoal_to_crisis_offer:
		execute_add_to_crisis_peace_offer(state, c.source, c.data.crisis_invitation);
		break;
	case command_type::send_crisis_peace_offer:
		execute_send_crisis_peace_offer(state, c.source);
		break;
	case command_type::change_admiral:
		execute_change_admiral(state, c.source, c.data.new_admiral.a, c.data.new_admiral.l);
		break;
	case command_type::change_general:
		execute_change_general(state, c.source, c.data.new_general.a, c.data.new_general.l);
		break;
	case command_type::toggle_mobilization:
		execute_toggle_mobilization(state, c.source);
		break;
	case command_type::give_military_access:
		execute_give_military_access(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::set_rally_point:
		execute_set_rally_point(state, c.source, c.data.rally_point.location, c.data.rally_point.naval, c.data.rally_point.enable);
		break;
	case command_type::save_game:
		execute_save_game(state, c.source, c.data.save_game.and_quit);
		break;
	case command_type::cancel_factory_building_construction:
		execute_cancel_factory_building_construction(state, c.source, c.data.start_factory_building.location, c.data.start_factory_building.type);
		break;
	case command_type::disband_undermanned:
		execute_disband_undermanned_regiments(state, c.source, c.data.army_movement.a);
		break;
	case command_type::even_split_army:
		execute_evenly_split_army(state, c.source, c.data.army_movement.a);
		break;
	case command_type::even_split_navy:
		execute_evenly_split_navy(state, c.source, c.data.navy_movement.n);
		break;
	case command_type::toggle_hunt_rebels:
		execute_toggle_rebel_hunting(state, c.source, c.data.army_movement.a);
		break;
	case command_type::toggle_select_province:
		execute_toggle_select_province(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::toggle_immigrator_province:
		execute_toggle_immigrator_province(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::set_direct_migration_in:
		execute_set_direct_migration_in(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::transfer_pop_people:
		execute_transfer_pop(state, c.source, c.data.pop_transfer.source_pop, c.data.pop_transfer.destination, c.data.pop_transfer.amount);
		break;
	case command_type::configure_deportation_campaign:
		execute_configure_deportation_campaign(state, c.source, c.data.deportation_config.source_state, c.data.deportation_config.action,
			c.data.deportation_config.province, c.data.deportation_config.culture, c.data.deportation_config.value);
		break;
	case command_type::configure_movement_control:
		execute_configure_movement_control(state, c.source, c.data.movement_control.province, c.data.movement_control.action, c.data.movement_control.value);
		break;
	case command_type::perform_public_safety_action:
		execute_perform_public_safety_action(state, c.source, c.data.public_safety.province, c.data.public_safety.action, c.data.public_safety.rebel);
		break;
	case command_type::start_deportation_campaign:
		execute_start_deportation_campaign(state, c.source, c.data.deportation_start);
		break;
	case command_type::select_transfer_province:
		execute_select_transfer_province(state, c.source, c.data.province_transfer.province,
			c.data.province_transfer.select_state, c.data.province_transfer.clear_selection);
		break;
	case command_type::transfer_selected_provinces:
		execute_transfer_selected_provinces(state, c.source, c.data.province_transfer.target);
		break;
	case command_type::set_transfer_recipient:
		execute_set_transfer_recipient(state, c.source, c.data.province_transfer.province);
		break;
	case command_type::state_transfer:
		execute_state_transfer(state, c.source, c.data.state_transfer.target, c.data.state_transfer.state);
		break;
	case command_type::command_units:
		execute_command_units(state, c.source, c.data.command_units.target);
		break;
	case command_type::cancel_command_units:
		execute_cancel_command_units(state, c.source, c.data.command_units.target);
		break;
	case command_type::set_unit_control:
		execute_set_unit_control(state, c.source, c.data.unit_control.army, c.data.unit_control.navy, c.data.unit_control.take_control);
		break;
	case command_type::change_unit_type: {
		std::array<dcon::regiment_id, num_packed_units> regs{};
		std::array<dcon::ship_id, num_packed_units> ships{};
		for(size_t i = 0; i < num_packed_units; ++i) {
			regs[i] = c.data.change_unit_type.regs[i];
			ships[i] = c.data.change_unit_type.ships[i];
		}
		execute_change_unit_type(state, c.source, c.data.change_unit_type.new_type, regs, ships);
		break;
	}
	case command_type::ask_for_free_trade_agreement:
		execute_ask_free_trade_agreement(state, c.source, c.data.free_trade_agreement.target);
		break;
	case command_type::switch_embargo_status:
		execute_embargo(state, c.source, c.data.embargo.target);
		break;
	case command_type::release_subject:
		execute_release_subject(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::enable_debt:
		execute_enable_debt(state, c.source, c.data.make_leader.is_general);
		break;
	case command_type::move_capital:
		execute_move_capital(state, c.source, c.data.generic_location.prov);
		break;
	case command_type::toggle_unit_ai_control:
		execute_toggle_unit_ai_control(state, c.source, c.data.army_movement.a);
		break;
	case command_type::toggle_mobilized_is_ai_controlled:
		execute_toggle_mobilized_is_ai_controlled(state, c.source);
		break;
	case command_type::toggle_interested_in_alliance:
		execute_toggle_interested_in_alliance(state, c.source, c.data.diplo_action.target);
		break;
	case command_type::pbutton_script:
		execute_use_province_button(state, c.source, c.data.pbutton.button, c.data.pbutton.id);
		break;
	case command_type::nbutton_script:
		execute_use_nation_button(state, c.source, c.data.nbutton.button, c.data.nbutton.id);
		break;
		// common mp commands
	case command_type::chat_message:
	{
		size_t count = 0;
		for(count = 0; count < sizeof(c.data.chat_message.body); count++)
			if(c.data.chat_message.body[count] == '\0')
				break;
		std::string_view sv(c.data.chat_message.body, c.data.chat_message.body + count);
		execute_chat_message(state, c.source, c.data.chat_message.body, c.data.chat_message.target);
		break;
	}
	case command_type::notify_player_ban:
		execute_notify_player_ban(state, c.source, c.data.nation_pick.target);
		break;
	case command_type::notify_player_kick:
		execute_notify_player_kick(state, c.source, c.data.nation_pick.target);
		break;
	case command_type::notify_player_joins:
		execute_notify_player_joins(state, c.source, c.data.player_name);
		break;
	case command_type::notify_player_leaves:
		execute_notify_player_leaves(state, c.source, c.data.notify_leave.make_ai);
		break;
	case command_type::notify_player_picks_nation:
		execute_notify_player_picks_nation(state, c.source, c.data.nation_pick.target);
		break;
	case command_type::notify_player_oos:
		execute_notify_player_oos(state, c.source);
		break;
	case command_type::advance_tick:
		execute_advance_tick(state, c.source, c.data.advance_tick.checksum, c.data.advance_tick.speed);
		break;
	case command_type::notify_save_loaded:
		execute_notify_save_loaded(state, c.source, c.data.notify_save_loaded.checksum);
		break;
	case command_type::notify_reload:
		execute_notify_reload(state, c.source, c.data.notify_reload.checksum);
		break;
	case command_type::notify_start_game:
		execute_notify_start_game(state, c.source);
		break;
	case command_type::notify_stop_game:
		execute_notify_stop_game(state, c.source);
		break;
	case command_type::notify_pause_game:
		execute_notify_pause_game(state, c.source);
		break;
	case command_type::console_command:
		execute_console_command(state);
		break;
	}
}

static bool is_army_safe_for_control_switch(sys::state const& state, dcon::army_id a) {
	return !state.world.army_get_battle_from_army_battle_participation(a)
		&& !state.world.army_get_is_retreating(a)
		&& !state.world.army_get_navy_from_army_transport(a);
}
static bool is_navy_safe_for_control_switch(sys::state const& state, dcon::navy_id n) {
	auto embarked = state.world.navy_get_army_transport(n);
	return !state.world.navy_get_battle_from_navy_battle_participation(n)
		&& !state.world.navy_get_is_retreating(n)
		&& embarked.begin() == embarked.end();
}
static bool is_direct_subject_of(sys::state const& state, dcon::nation_id target, dcon::nation_id asker) {
	auto ol = state.world.nation_get_overlord_as_subject(target);
	return ol && state.world.overlord_get_ruler(ol) == asker;
}

bool can_command_units(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!asker || !target || asker == target)
		return false;
	if(!is_direct_subject_of(state, target, asker))
		return false;
	if(state.network_mode != sys::network_mode_type::single_player && state.world.nation_get_is_player_controlled(target))
		return false;
	if(state.world.nation_get_overlord_commanding_units(target))
		return false;
	for(auto ar : state.world.nation_get_army_ownership(target)) {
		if(!is_army_safe_for_control_switch(state, ar.get_army().id))
			return false;
	}
	for(auto nv : state.world.nation_get_navy_ownership(target)) {
		if(!is_navy_safe_for_control_switch(state, nv.get_navy().id))
			return false;
	}
	return true;
}
void command_units(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::command_units;
	p.source = asker;
	p.data.command_units.target = target;
	add_to_command_queue(state, p);
}
void execute_command_units(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!can_command_units(state, asker, target))
		return;
	state.world.nation_set_overlord_commanding_units(target, true);
	for(auto ar : state.world.nation_get_army_ownership(target)) {
		auto a = ar.get_army().id;
		if(state.world.army_get_controller_from_army_control(a) == target) {
			auto gen = state.world.army_get_general_from_army_leadership(a);
			if(gen && state.world.leader_get_nation_from_leader_loyalty(gen) != asker) {
				state.world.army_set_general_from_army_leadership(a, dcon::leader_id{});
			}
			military::set_army_controller(state, a, asker);
			if(target == state.local_player_nation) {
				state.deselect(a);
			}
		}
	}
	for(auto nv : state.world.nation_get_navy_ownership(target)) {
		auto n = nv.get_navy().id;
		if(state.world.navy_get_controller_from_navy_control(n) == target) {
			auto adm = state.world.navy_get_admiral_from_navy_leadership(n);
			if(adm && state.world.leader_get_nation_from_leader_loyalty(adm) != asker) {
				state.world.navy_set_admiral_from_navy_leadership(n, dcon::leader_id{});
			}
			military::set_navy_controller(state, n, asker);
			if(target == state.local_player_nation) {
				state.deselect(n);
			}
		}
	}
}

bool can_cancel_command_units(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!asker || !target || asker == target)
		return false;
	if(!is_direct_subject_of(state, target, asker))
		return false;
	if(!state.world.nation_get_overlord_commanding_units(target))
		return false;
	for(auto ar : state.world.nation_get_army_ownership(target)) {
		if(state.world.army_get_controller_from_army_control(ar.get_army().id) == asker && !is_army_safe_for_control_switch(state, ar.get_army().id))
			return false;
	}
	for(auto nv : state.world.nation_get_navy_ownership(target)) {
		if(state.world.navy_get_controller_from_navy_control(nv.get_navy().id) == asker && !is_navy_safe_for_control_switch(state, nv.get_navy().id))
			return false;
	}
	return true;
}
void cancel_command_units(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::cancel_command_units;
	p.source = asker;
	p.data.command_units.target = target;
	add_to_command_queue(state, p);
}
void execute_cancel_command_units(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!can_cancel_command_units(state, asker, target))
		return;
	for(auto ar : state.world.nation_get_army_ownership(target)) {
		auto a = ar.get_army().id;
		if(state.world.army_get_controller_from_army_control(a) == asker) {
			auto gen = state.world.army_get_general_from_army_leadership(a);
			if(gen && state.world.leader_get_nation_from_leader_loyalty(gen) != target) {
				state.world.army_set_general_from_army_leadership(a, dcon::leader_id{});
			}
			military::set_army_controller(state, a, target);
			if(asker == state.local_player_nation) {
				state.deselect(a);
			}
		}
	}
	for(auto nv : state.world.nation_get_navy_ownership(target)) {
		auto n = nv.get_navy().id;
		if(state.world.navy_get_controller_from_navy_control(n) == asker) {
			auto adm = state.world.navy_get_admiral_from_navy_leadership(n);
			if(adm && state.world.leader_get_nation_from_leader_loyalty(adm) != target) {
				state.world.navy_set_admiral_from_navy_leadership(n, dcon::leader_id{});
			}
			military::set_navy_controller(state, n, target);
			if(asker == state.local_player_nation) {
				state.deselect(n);
			}
		}
	}
	state.world.nation_set_overlord_commanding_units(target, false);
}

bool can_set_unit_control(sys::state& state, dcon::nation_id source, dcon::army_id army, dcon::navy_id navy, bool take_control) {
	if(!source || (bool(army) == bool(navy)))
		return false;
	if(army) {
		if(!state.world.army_is_valid(army))
			return false;
		auto owner = military::get_owner_of_unit(state, army);
		auto ctrl = state.world.army_get_controller_from_army_control(army);
		if(!owner || !is_direct_subject_of(state, owner, source))
			return false;
		if(!is_army_safe_for_control_switch(state, army))
			return false;
		if(take_control) {
			if(state.network_mode != sys::network_mode_type::single_player && state.world.nation_get_is_player_controlled(owner))
				return false;
			return state.world.nation_get_overlord_commanding_units(owner) && ctrl == owner;
		} else {
			return ctrl == source;
		}
	} else {
		if(!state.world.navy_is_valid(navy))
			return false;
		auto owner = military::get_owner_of_unit(state, navy);
		auto ctrl = state.world.navy_get_controller_from_navy_control(navy);
		if(!owner || !is_direct_subject_of(state, owner, source))
			return false;
		if(!is_navy_safe_for_control_switch(state, navy))
			return false;
		if(take_control) {
			if(state.network_mode != sys::network_mode_type::single_player && state.world.nation_get_is_player_controlled(owner))
				return false;
			return state.world.nation_get_overlord_commanding_units(owner) && ctrl == owner;
		} else {
			return ctrl == source;
		}
	}
}
void set_unit_control(sys::state& state, dcon::nation_id source, dcon::army_id army, dcon::navy_id navy, bool take_control) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::set_unit_control;
	p.source = source;
	p.data.unit_control.army = army;
	p.data.unit_control.navy = navy;
	p.data.unit_control.take_control = take_control;
	add_to_command_queue(state, p);
}
void execute_set_unit_control(sys::state& state, dcon::nation_id source, dcon::army_id army, dcon::navy_id navy, bool take_control) {
	if(!can_set_unit_control(state, source, army, navy, take_control))
		return;
	if(army) {
		auto owner = military::get_owner_of_unit(state, army);
		auto new_ctrl = take_control ? source : owner;
		auto gen = state.world.army_get_general_from_army_leadership(army);
		if(gen && state.world.leader_get_nation_from_leader_loyalty(gen) != new_ctrl) {
			state.world.army_set_general_from_army_leadership(army, dcon::leader_id{});
		}
		military::set_army_controller(state, army, new_ctrl);
		if(!take_control && source == state.local_player_nation) {
			state.deselect(army);
		}
	} else {
		auto owner = military::get_owner_of_unit(state, navy);
		auto new_ctrl = take_control ? source : owner;
		auto adm = state.world.navy_get_admiral_from_navy_leadership(navy);
		if(adm && state.world.leader_get_nation_from_leader_loyalty(adm) != new_ctrl) {
			state.world.navy_set_admiral_from_navy_leadership(navy, dcon::leader_id{});
		}
		military::set_navy_controller(state, navy, new_ctrl);
		if(!take_control && source == state.local_player_nation) {
			state.deselect(navy);
		}
	}
}

bool can_change_unit_type(sys::state& state, dcon::nation_id source, dcon::unit_type_id new_type,
		std::array<dcon::regiment_id, num_packed_units> const& regs,
		std::array<dcon::ship_id, num_packed_units> const& ships) {
	if(!source || !new_type || uint32_t(new_type.index()) >= state.military_definitions.unit_base_definitions.size())
		return false;
	auto const& new_def = state.military_definitions.unit_base_definitions[new_type];
	if(!(state.world.nation_get_active_unit(source, new_type) || new_def.active))
		return false;

	bool has_reg = false;
	bool has_ship = false;
	for(auto r : regs) {
		if(!r) continue;
		has_reg = true;
		if(!new_def.is_land)
			return false;
		auto army = state.world.regiment_get_army_from_army_membership(r);
		if(!army || military::get_effective_unit_commander(state, army) != source)
			return false;
		if(state.world.army_get_battle_from_army_battle_participation(army)
			|| state.world.army_get_is_retreating(army)
			|| state.world.army_get_navy_from_army_transport(army))
			return false;
	}
	for(auto s : ships) {
		if(!s) continue;
		has_ship = true;
		if(new_def.is_land)
			return false;
		auto old_type = state.world.ship_get_type(s);
		if(!old_type)
			return false;
		auto const& old_def = state.military_definitions.unit_base_definitions[old_type];
		if(old_def.type == military::unit_type::light_ship && new_def.type == military::unit_type::big_ship)
			return false;
		auto navy = state.world.ship_get_navy_from_navy_membership(s);
		if(!navy || military::get_effective_unit_commander(state, navy) != source)
			return false;
		auto embarked = state.world.navy_get_army_transport(navy);
		if(state.world.navy_get_battle_from_navy_battle_participation(navy)
			|| state.world.navy_get_is_retreating(navy)
			|| embarked.begin() != embarked.end())
			return false;
		if(new_def.min_port_level > 0) {
			auto loc = state.world.navy_get_location_from_navy_location(navy);
			if(!loc)
				return false;
			int32_t port_lvl = state.world.province_get_building_level(loc, uint8_t(economy::province_building_type::naval_base));
			if(port_lvl < new_def.min_port_level)
				return false;
		}
	}
	return (has_reg != has_ship);
}
void change_unit_type(sys::state& state, dcon::nation_id source, dcon::unit_type_id new_type,
		std::array<dcon::regiment_id, num_packed_units> const& regs,
		std::array<dcon::ship_id, num_packed_units> const& ships) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::change_unit_type;
	p.source = source;
	p.data.change_unit_type.new_type = new_type;
	for(size_t i = 0; i < num_packed_units; ++i) {
		p.data.change_unit_type.regs[i] = regs[i];
		p.data.change_unit_type.ships[i] = ships[i];
	}
	add_to_command_queue(state, p);
}
void execute_change_unit_type(sys::state& state, dcon::nation_id source, dcon::unit_type_id new_type,
		std::array<dcon::regiment_id, num_packed_units> const& regs,
		std::array<dcon::ship_id, num_packed_units> const& ships) {
	if(!can_change_unit_type(state, source, new_type, regs, ships))
		return;
	for(auto r : regs) {
		if(r) {
			military::upgrade_regiment(state, r, new_type);
		}
	}
	for(auto s : ships) {
		if(s) {
			military::upgrade_ship(state, s, new_type);
		}
	}
}

bool can_ask_free_trade_agreement(sys::state& state, dcon::nation_id asker, dcon::nation_id target, bool ignore_cost, bool ignore_pending) {
	if(!asker || !target || asker == target)
		return false;
	if(!ignore_cost && state.world.nation_get_is_player_controlled(asker) && state.world.nation_get_diplomatic_points(asker) < state.defines.askmilaccess_diplomatic_cost)
		return false;
	if(!ignore_pending) {
		auto rel_1 = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
		if(rel_1 && state.current_date < state.world.unilateral_relationship_get_no_tariffs_until(rel_1))
			return false;
		auto rel_2 = state.world.get_unilateral_relationship_by_unilateral_pair(asker, target);
		if(rel_2 && state.current_date < state.world.unilateral_relationship_get_no_tariffs_until(rel_2))
			return false;
		for(auto const& m : state.pending_messages) {
			if(m.type == diplomatic_message::type::free_trade_agreement &&
					((m.from == asker && m.to == target) || (m.from == target && m.to == asker)))
				return false;
		}
	}
	auto asker_ol = state.world.nation_get_overlord_as_subject(asker);
	auto target_ol = state.world.nation_get_overlord_as_subject(target);
	if(state.world.overlord_get_ruler(asker_ol))
		return false;
	if(state.world.overlord_get_ruler(target_ol) && state.world.overlord_get_ruler(target_ol) != asker)
		return false;
	auto asker_sphere = state.world.nation_get_in_sphere_of(asker);
	auto target_sphere = state.world.nation_get_in_sphere_of(target);
	if(bool(asker_sphere))
		return false;
	if(bool(target_sphere) && target_sphere != asker)
		return false;
	auto rel_1 = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
	auto rel_2 = state.world.get_unilateral_relationship_by_unilateral_pair(asker, target);
	if(rel_1 && state.world.unilateral_relationship_get_embargo(rel_1))
		return false;
	if(rel_2 && state.world.unilateral_relationship_get_embargo(rel_2))
		return false;
	if(military::are_at_war(state, asker, target))
		return false;
	return true;
}
void ask_free_trade_agreement(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::ask_for_free_trade_agreement;
	p.source = asker;
	p.data.free_trade_agreement.target = target;
	add_to_command_queue(state, p);
}
void execute_ask_free_trade_agreement(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!can_ask_free_trade_agreement(state, asker, target))
		return;
	auto& current_diplo = state.world.nation_get_diplomatic_points(asker);
	state.world.nation_set_diplomatic_points(asker, current_diplo - state.defines.askmilaccess_diplomatic_cost);

	diplomatic_message::message m;
	memset(&m, 0, sizeof(diplomatic_message::message));
	m.to = target;
	m.from = asker;
	m.type = diplomatic_message::type::free_trade_agreement;
	diplomatic_message::post(state, m);
}

bool can_embargo(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!asker || !target || asker == target)
		return false;
	auto existing_emb = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
	bool has_emb = existing_emb && state.world.unilateral_relationship_get_embargo(existing_emb);
	if(has_emb) {
		// lifting an embargo is always allowed and free
		return true;
	}
	if(state.world.nation_get_is_player_controlled(asker) && state.world.nation_get_diplomatic_points(asker) < state.defines.askmilaccess_diplomatic_cost)
		return false;
	auto ol = state.world.nation_get_overlord_as_subject(asker);
	auto ol2 = state.world.nation_get_overlord_as_subject(target);
	if(state.world.overlord_get_ruler(ol) || state.world.overlord_get_ruler(ol2))
		return false;
	auto asker_sphere = state.world.nation_get_in_sphere_of(asker);
	auto target_sphere = state.world.nation_get_in_sphere_of(target);
	if(target_sphere && target_sphere == asker)
		return false;
	if(asker_sphere)
		return false;
	auto rel_1 = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
	auto rel_2 = state.world.get_unilateral_relationship_by_unilateral_pair(asker, target);
	if(rel_1 && state.current_date < state.world.unilateral_relationship_get_no_tariffs_until(rel_1))
		return false;
	if(rel_2 && state.current_date < state.world.unilateral_relationship_get_no_tariffs_until(rel_2))
		return false;
	if(military::are_at_war(state, asker, target))
		return false;
	return true;
}
void embargo(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	payload p;
	memset(&p, 0, sizeof(payload));
	p.type = command_type::switch_embargo_status;
	p.source = asker;
	p.data.embargo.target = target;
	add_to_command_queue(state, p);
}
void execute_embargo(sys::state& state, dcon::nation_id asker, dcon::nation_id target) {
	if(!can_embargo(state, asker, target))
		return;
	auto rel = state.world.get_unilateral_relationship_by_unilateral_pair(target, asker);
	if(!rel) {
		rel = state.world.force_create_unilateral_relationship(target, asker);
	}
	if(state.world.unilateral_relationship_get_embargo(rel)) {
		// lifting an embargo is free
		state.world.unilateral_relationship_set_embargo(rel, false);
	} else {
		if(state.world.nation_get_is_player_controlled(asker)) {
			auto& current_diplo = state.world.nation_get_diplomatic_points(asker);
			state.world.nation_set_diplomatic_points(asker, current_diplo - state.defines.askmilaccess_diplomatic_cost);
		}
		state.world.unilateral_relationship_set_embargo(rel, true);
	}
}

void execute_pending_commands(sys::state& state) {
	auto* c = state.incoming_commands.front();
	bool command_executed = false;
	while(c) {
		command_executed = true;
		execute_command(state, *c);
		state.incoming_commands.pop();
		c = state.incoming_commands.front();
	}

	if(command_executed) {
		province::update_connected_regions(state);
		province::update_cached_values(state);
		nations::update_cached_values(state);
		state.game_state_updated.store(true, std::memory_order::release);
	}
}

} // namespace command
