#include <optional>
#include "military.hpp"
#include "military_templates.hpp"
#include "dcon_generated_ids.hpp"
#include "prng.hpp"
#include "effects.hpp"
#include "events.hpp"
#include "ai.hpp"
#include "ai_war.hpp"
#include "demographics.hpp"
#include "politics.hpp"
#include "province_templates.hpp"
#include "rebels.hpp"
#include "triggers.hpp"
#include "container_types.hpp"
#include "math_fns.hpp"
#include "economy_stats.hpp"
#include "province.hpp"
#include "diplomatic_messages.hpp"
#include "economy_constants.hpp"
#include "commands.hpp"
#include "commands_constants.hpp"
#include "economy.hpp"
#include "economy_templates.hpp"
#include "construction.hpp"
#include "logistics.hpp"
#include "validation.hpp"
#include "logistics_templates.hpp"
#include "nations_templates.hpp"

namespace military {

dcon::province_id unit_get_location(const sys::state& state, dcon::army_id unit) {
	return state.world.army_get_location_from_army_location(unit);
}
dcon::province_id unit_get_location(const sys::state& state, dcon::navy_id unit) {
	return state.world.navy_get_location_from_navy_location(unit);
}

dcon::internal::const_iterator_army_foreach_army_supply_route_as_army_generator unit_get_supply_routes(const sys::state& state, dcon::army_id unit) {
	return state.world.army_get_army_supply_route(unit);
}
dcon::internal::iterator_army_foreach_army_supply_route_as_army_generator  unit_get_supply_routes(sys::state& state, dcon::army_id unit) {
	return state.world.army_get_army_supply_route(unit);
}
dcon::internal::const_iterator_navy_foreach_navy_supply_route_as_navy_generator unit_get_supply_routes(const sys::state& state, dcon::navy_id unit) {
	return state.world.navy_get_navy_supply_route(unit);
}
dcon::internal::iterator_navy_foreach_navy_supply_route_as_navy_generator unit_get_supply_routes(sys::state& state, dcon::navy_id unit) {
	return state.world.navy_get_navy_supply_route(unit);
}

dcon::internal::const_iterator_army_foreach_army_membership_as_army_generator unit_get_membership(const sys::state& state, dcon::army_id unit) {
	return state.world.army_get_army_membership(unit);
}
dcon::internal::iterator_army_foreach_army_membership_as_army_generator unit_get_membership(sys::state& state, dcon::army_id unit) {
	return state.world.army_get_army_membership(unit);
}
dcon::internal::const_iterator_navy_foreach_navy_membership_as_navy_generator unit_get_membership(const sys::state& state, dcon::navy_id unit) {
	return state.world.navy_get_navy_membership(unit);
}
dcon::internal::iterator_navy_foreach_navy_membership_as_navy_generator unit_get_membership(sys::state& state, dcon::navy_id unit) {
	return state.world.navy_get_navy_membership(unit);
}

dcon::army_id subunit_get_membership(const sys::state& state, dcon::regiment_id unit) {
	return state.world.regiment_get_army_from_army_membership(unit);
}
dcon::navy_id subunit_get_membership(const sys::state& state, dcon::ship_id unit) {
	return state.world.ship_get_navy_from_navy_membership(unit);
}

dcon::nation_id unit_get_controller(const sys::state& state, dcon::army_id unit) {
	return state.world.army_get_controller_from_army_control(unit);
}
dcon::nation_id unit_get_controller(const sys::state& state, dcon::navy_id unit) {
	return state.world.navy_get_controller_from_navy_control(unit);
}

dcon::unit_type_id subunit_get_type(const sys::state& state, dcon::regiment_id subunit) {
	return state.world.regiment_get_type(subunit);
}
dcon::unit_type_id subunit_get_type(const sys::state& state, dcon::ship_id subunit) {
	return state.world.ship_get_type(subunit);
}
void subunit_set_last_required_supply_percent_base_cost(sys::state& state, dcon::regiment_id unit, float val) {
	state.world.regiment_set_last_required_supply_percent_base_cost(unit, val);
}
void subunit_set_last_required_supply_percent_base_cost(sys::state& state, dcon::ship_id unit, float val) {
	state.world.ship_set_last_required_supply_percent_base_cost(unit, val);
}

float subunit_get_last_required_supply_percent_base_cost(const sys::state& state, dcon::regiment_id unit) {
	return state.world.regiment_get_last_required_supply_percent_base_cost(unit);
}
float subunit_get_last_required_supply_percent_base_cost(const sys::state& state, dcon::ship_id unit) {
	return state.world.ship_get_last_required_supply_percent_base_cost(unit);
}

void subunit_set_last_required_reinforcement_percent_base_cost(sys::state& state, dcon::regiment_id unit, float val) {
	state.world.regiment_set_last_required_reinforcement_percent_base_cost(unit, val);
}
void subunit_set_last_required_reinforcement_percent_base_cost(sys::state& state, dcon::ship_id unit, float val) {
	state.world.ship_set_last_required_reinforcement_percent_base_cost(unit, val);
}

float subunit_get_last_required_reinforcement_percent_base_cost(const sys::state& state, dcon::regiment_id unit) {
	return state.world.regiment_get_last_required_reinforcement_percent_base_cost(unit);
}
float subunit_get_last_required_reinforcement_percent_base_cost(const sys::state& state, dcon::ship_id unit) {
	return state.world.ship_get_last_required_reinforcement_percent_base_cost(unit);
}

template<unit_consumption_type consumption_type>
const economy::commodity_set& unit_type_get_base_commodity_costs(const sys::state& state, dcon::unit_type_id type) {
	if constexpr(consumption_type == unit_consumption_type::supply) {
		return state.military_definitions.unit_base_definitions[type].supply_cost;
	} else if constexpr(consumption_type == unit_consumption_type::reinforcement) {
		return state.military_definitions.unit_base_definitions[type].build_cost;
	}
}

//template<unit_consumption_type consumption_type>
//economy::commodity_set& unit_type_get_base_commodity_costs(sys::state& state, dcon::unit_type_id type) {
//	return const_cast<economy::commodity_set&>( unit_type_get_base_commodity_costs<consumption_type>(static_cast<const sys::state&>(state), type));
//}
template const economy::commodity_set& unit_type_get_base_commodity_costs<unit_consumption_type::supply>(sys::state const& state, dcon::unit_type_id type);
template const economy::commodity_set& unit_type_get_base_commodity_costs<unit_consumption_type::reinforcement>(sys::state const& state, dcon::unit_type_id type);


// this function should be used
// only for provinces owned by a war participant
// US5AC4. What % of the province score should be counted towards occupation. [0.0f;1.0f].
float share_province_score_for_war_occupation(sys::state& state, dcon::war_id w, dcon::province_id p) {
	auto controller = state.world.province_get_nation_from_province_control(p);
	auto owner = state.world.province_get_nation_from_province_ownership(p);
	// province must be occupied
	if(owner == controller) {
		return 0.f;
	}
	// rebels do not count
	if(!controller) {
		return 0.f;
	}
	// US5AC5. count 50% of occupation score for wars declared after targetted war
	auto date = state.world.war_get_start_date(w);
	for(auto candidate_war : state.world.nation_get_war_participant(owner)) {
		if(candidate_war.get_war() == w)
			continue;
		auto is_attacker = candidate_war.get_is_attacker();
		for(auto o : candidate_war.get_war().get_war_participant()) {
			if(o.get_nation() == controller) {
				auto& candidate_date = candidate_war.get_war().get_start_date();
				if(candidate_date < date) {
					return 0.f;
				}
				else {
					return 1.f;
				}
			}
		}
	}
	return 1.f;
}

template auto province_is_blockaded<ve::tagged_vector<dcon::province_id>>(sys::state const&, ve::tagged_vector<dcon::province_id>);
template auto province_is_under_siege<ve::tagged_vector<dcon::province_id>>(sys::state const&, ve::tagged_vector<dcon::province_id>);
template auto battle_is_ongoing_in_province<ve::tagged_vector<dcon::province_id>>(sys::state const&, ve::tagged_vector<dcon::province_id>);

// magic number to scale org damage to match that of Vic2
constexpr inline float land_org_dam_scaler = 6.0f; // 6.0 will match same org damage as base vic2
// magic number to scale str damage to match that of Vic2
constexpr inline float land_str_dam_scaler = 600.0f; // 600.0 will match same str damage as base vic2
// magic number to scale org damage to match that of Vic2
constexpr inline float naval_org_dam_scaler = 100.0f;// 100.0 will match same org damage as base vic2
// Naval strength damage is already accurate without any additional scaler

int32_t total_regiments(sys::state& state, dcon::nation_id n) {
	return state.world.nation_get_active_regiments(n);
}
int32_t total_ships(sys::state& state, dcon::nation_id n) {
	int32_t total = 0;
	for(auto v : state.world.nation_get_navy_control(n)) {
		auto srange = v.get_navy().get_navy_membership();
		total += int32_t(srange.end() - srange.begin());
	}
	return total;
}

void set_siege_progress(sys::state& state, dcon::province_id prov, float new_val) {
	state.world.province_set_siege_progress(prov, new_val);
}

bool is_infantry_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given) {
	if(!best) {
		return true;
	}
	auto curbeststats = state.world.nation_get_unit_stats(n, best);
	auto& curbestdef = (curbeststats.discipline_or_evasion > 0.0f) ? curbeststats : state.military_definitions.unit_base_definitions[best];

	auto stats = state.world.nation_get_unit_stats(n, given);
	auto& def = (stats.discipline_or_evasion > 0.0f) ? stats : state.military_definitions.unit_base_definitions[given];

	if(def.defence_or_hull > curbestdef.defence_or_hull) {
		return true;
	} else if(def.defence_or_hull == curbestdef.defence_or_hull && def.default_organisation > curbestdef.default_organisation) {
		return true;
	} else if(def.defence_or_hull == curbestdef.defence_or_hull && def.default_organisation == curbestdef.default_organisation && def.attack_or_gun_power > curbestdef.attack_or_gun_power) {
		return true;
	}
	return false;
}

bool is_artillery_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given) {
	if(!best) {
		return true;
	}
	auto curbeststats = state.world.nation_get_unit_stats(n, best);
	auto& curbestdef = (curbeststats.discipline_or_evasion > 0.0f) ? curbeststats : state.military_definitions.unit_base_definitions[best];

	auto stats = state.world.nation_get_unit_stats(n, given);
	auto& def = (stats.discipline_or_evasion > 0.0f) ? stats : state.military_definitions.unit_base_definitions[given];

	if(def.support > curbestdef.support) {
		return true;
	} else if(def.support == curbestdef.support && def.discipline_or_evasion > curbestdef.discipline_or_evasion) {
		return true;
	} else if(def.support == curbestdef.support && def.discipline_or_evasion == curbestdef.discipline_or_evasion && def.siege_or_torpedo_attack > curbestdef.siege_or_torpedo_attack) {
		return true;
	}
	return false;
}

bool is_cavalry_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given) {
	if(!best) {
		return true;
	}
	auto curbeststats = state.world.nation_get_unit_stats(n, best);
	auto& basedef = state.military_definitions.unit_base_definitions[best];
	auto& curbestdef = (curbeststats.discipline_or_evasion > 0.0f) ? curbeststats : basedef;

	auto stats = state.world.nation_get_unit_stats(n, given);
	auto& newbasedef = state.military_definitions.unit_base_definitions[given];
	auto& def = (stats.discipline_or_evasion > 0.0f) ? stats : newbasedef;

	if(def.reconnaissance_or_fire_range > curbestdef.reconnaissance_or_fire_range) {
		return true;
	} else if(def.reconnaissance_or_fire_range == curbestdef.reconnaissance_or_fire_range && def.attack_or_gun_power > curbestdef.attack_or_gun_power) {
		return true;
	} else if(def.reconnaissance_or_fire_range == curbestdef.reconnaissance_or_fire_range && def.attack_or_gun_power == curbestdef.attack_or_gun_power && basedef.maneuver > newbasedef.maneuver) {
		return true;
	}
	return false;
}

bool is_transport_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given) {
	if(!best) {
		return true;
	}
	auto curbeststats = state.world.nation_get_unit_stats(n, best);
	auto& curbestdef = (curbeststats.discipline_or_evasion > 0.0f) ? curbeststats : state.military_definitions.unit_base_definitions[best];

	auto stats = state.world.nation_get_unit_stats(n, given);
	auto& def = (stats.discipline_or_evasion > 0.0f) ? stats : state.military_definitions.unit_base_definitions[given];

	if(def.maximum_speed > curbestdef.maximum_speed) {
		return true;
	} else if(def.maximum_speed == curbestdef.maximum_speed && def.defence_or_hull > curbestdef.defence_or_hull) {
		return true;
	} else if(def.maximum_speed == curbestdef.maximum_speed && def.defence_or_hull == curbestdef.defence_or_hull && def.attack_or_gun_power > curbestdef.attack_or_gun_power) {
		return true;
	}
	return false;
}

bool is_light_ship_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given) {
	if(!best) {
		return true;
	}
	auto curbeststats = state.world.nation_get_unit_stats(n, best);
	auto& curbestdef = (curbeststats.discipline_or_evasion > 0.0f) ? curbeststats : state.military_definitions.unit_base_definitions[best];

	auto stats = state.world.nation_get_unit_stats(n, given);
	auto& def = (stats.discipline_or_evasion > 0.0f) ? stats : state.military_definitions.unit_base_definitions[given];

	if(def.maximum_speed > curbestdef.maximum_speed) {
		return true;
	} else if(def.maximum_speed == curbestdef.maximum_speed && def.attack_or_gun_power > curbestdef.attack_or_gun_power) {
		return true;
	} else if(def.maximum_speed == curbestdef.maximum_speed && def.attack_or_gun_power == curbestdef.attack_or_gun_power && def.defence_or_hull > curbestdef.defence_or_hull) {
		return true;
	}
	return false;
}

bool is_big_ship_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given) {
	if(!best) {
		return true;
	}
	auto curbeststats = state.world.nation_get_unit_stats(n, best);
	auto& curbestdef = (curbeststats.discipline_or_evasion > 0.0f) ? curbeststats : state.military_definitions.unit_base_definitions[best];

	auto stats = state.world.nation_get_unit_stats(n, given);
	auto& def = (stats.discipline_or_evasion > 0.0f) ? stats : state.military_definitions.unit_base_definitions[given];

	if(def.attack_or_gun_power > curbestdef.attack_or_gun_power) {
		return true;
	} else if(def.attack_or_gun_power == curbestdef.attack_or_gun_power && def.defence_or_hull > curbestdef.defence_or_hull) {
		return true;
	} else if(def.attack_or_gun_power == curbestdef.attack_or_gun_power && def.defence_or_hull == curbestdef.defence_or_hull && def.siege_or_torpedo_attack > curbestdef.siege_or_torpedo_attack) {
		return true;
	}
	return false;
}

// Evaluate if the nation can reasonably build this unit type
bool will_have_shortages_building_unit(sys::state& state, dcon::nation_id n, dcon::unit_type_id type) {
	auto& def = state.military_definitions.unit_base_definitions[type];
	auto build_time = def.build_time;

	bool lacking_input = false;
	auto m = state.world.nation_get_capital(n).get_state_membership().get_market_from_local_market();

	for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
		if(def.build_cost.commodity_type[i]) {
			auto cid = def.build_cost.commodity_type[i];
			auto amount = def.build_cost.commodity_amounts[i];
			lacking_input = economy::estimate_probability_to_buy_after_demand_increase(state, m, cid, amount / build_time) < 0.1f;
		} else {
			break;
		}
	}

	return lacking_input;
}

dcon::unit_type_id get_best_infantry(sys::state& state, dcon::nation_id n, bool primary_culture, bool evaluate_shortages) {
	dcon::unit_type_id curbest = state.military_definitions.irregular;

	auto ndef = state.world.nation_get_identity_from_identity_holder(n);

	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		auto& def = state.military_definitions.unit_base_definitions[uid];

		if(def.type != military::unit_type::infantry) {
			continue;
		}

		auto available = state.world.nation_get_active_unit(n, uid) || def.active;

		if(!available) {
			continue;
		}

		if(def.primary_culture && !primary_culture) {
			continue;
		}

		if(evaluate_shortages && will_have_shortages_building_unit(state, n, uid)) {
			continue;
		}

		if(is_infantry_better(state, n, curbest, uid)) {
			curbest = uid;
		}
	}
	return curbest;
}

dcon::unit_type_id get_best_artillery(sys::state& state, dcon::nation_id n, bool primary_culture, bool evaluate_shortages) {
	dcon::unit_type_id curbest;

	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		auto def = state.military_definitions.unit_base_definitions[uid];

		if(def.type != military::unit_type::support) {
			continue;
		}

		auto available = state.world.nation_get_active_unit(n, uid) || def.active;

		if(!available) {
			continue;
		}

		if(def.primary_culture && !primary_culture) {
			continue;
		}

		if(evaluate_shortages && will_have_shortages_building_unit(state, n, uid)) {
			continue;
		}

		if(is_artillery_better(state, n, curbest, uid)) {
			curbest = uid;
		}
	}
	return curbest;
}

dcon::unit_type_id get_best_cavalry(sys::state& state, dcon::nation_id n, bool primary_culture, bool evaluate_shortages) {
	dcon::unit_type_id curbest;
	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };

		auto def = state.military_definitions.unit_base_definitions[uid];

		if(def.type != military::unit_type::cavalry) {
			continue;
		}

		auto available = state.world.nation_get_active_unit(n, uid) || def.active;

		if(!available) {
			continue;
		}

		if(def.primary_culture && !primary_culture) {
			continue;
		}

		if(evaluate_shortages && will_have_shortages_building_unit(state, n, uid)) {
			continue;
		}

		if(is_cavalry_better(state, n, curbest, uid)) {
			curbest = uid;
		}
	}
	return curbest;
}

dcon::unit_type_id get_best_transport(sys::state& state, dcon::nation_id n, bool primary_culture, bool evaluate_shortages) {
	dcon::unit_type_id curbest;

	auto ndef = state.world.nation_get_identity_from_identity_holder(n);

	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		auto& def = state.military_definitions.unit_base_definitions[uid];

		auto available = state.world.nation_get_active_unit(n, uid) || def.active;
		if(!available || def.type != military::unit_type::transport || (def.primary_culture && !primary_culture)) {
			continue;
		}

		if(evaluate_shortages && will_have_shortages_building_unit(state, n, uid)) {
			continue;
		}

		if(is_transport_better(state, n, curbest, uid)) {
			curbest = uid;
		}
	}
	return curbest;
}

dcon::unit_type_id get_best_light_ship(sys::state& state, dcon::nation_id n, bool primary_culture, bool evaluate_shortages) {
	dcon::unit_type_id curbest;

	auto ndef = state.world.nation_get_identity_from_identity_holder(n);

	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		auto& def = state.military_definitions.unit_base_definitions[uid];

		auto available = state.world.nation_get_active_unit(n, uid) || def.active;
		if(!available || def.type != military::unit_type::light_ship || (def.primary_culture && !primary_culture)) {
			continue;
		}

		if(evaluate_shortages && will_have_shortages_building_unit(state, n, uid)) {
			continue;
		}

		if(is_light_ship_better(state, n, curbest, uid)) {
			curbest = uid;
		}
	}
	return curbest;
}

dcon::unit_type_id get_best_big_ship(sys::state& state, dcon::nation_id n, bool primary_culture, bool evaluate_shortages) {
	dcon::unit_type_id curbest;

	auto ndef = state.world.nation_get_identity_from_identity_holder(n);

	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		auto& def = state.military_definitions.unit_base_definitions[uid];

		auto available = state.world.nation_get_active_unit(n, uid) || def.active;
		if(!available || def.type != military::unit_type::big_ship || (def.primary_culture && !primary_culture)) {
			continue;
		}

		if(evaluate_shortages && will_have_shortages_building_unit(state, n, uid)) {
			continue;
		}

		if(is_big_ship_better(state, n, curbest, uid)) {
			curbest = uid;
		}
	}
	return curbest;
}

void reset_unit_stats(sys::state& state) {
	for(uint32_t i = 0; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		state.world.for_each_nation([&](dcon::nation_id nid) {
			state.world.nation_set_unit_stats(nid, uid, state.military_definitions.unit_base_definitions[uid]);
		});
	}
}

void apply_base_unit_stat_modifiers(sys::state& state) {
	assert(state.military_definitions.base_army_unit.index() < 2);
	assert(state.military_definitions.base_naval_unit.index() < 2);
	assert(state.military_definitions.base_army_unit.index() != -1);
	assert(state.military_definitions.base_naval_unit.index() != -1);
	for(uint32_t i = 2; i < state.military_definitions.unit_base_definitions.size(); ++i) {
		dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(i) };
		auto base_id = state.military_definitions.unit_base_definitions[uid].is_land
			? state.military_definitions.base_army_unit
			: state.military_definitions.base_naval_unit;
		state.world.for_each_nation([&](dcon::nation_id nid) {
			auto& base_stats = state.world.nation_get_unit_stats(nid, base_id);
			auto& current_stats = state.world.nation_get_unit_stats(nid, uid);
			current_stats += base_stats;
			state.world.nation_set_unit_stats(nid, uid, current_stats); // set the value in dcon even after the += assignment to trap invalid stores and avoid having to create a new struct
			assert(current_stats.maximum_speed > 0.f);
		});
	}
}

void invalidate_unowned_wargoals(sys::state& state) {
	for(auto wg : state.world.in_wargoal) {
		auto war = wg.get_war_from_wargoals_attached();
		if(war) {
			auto s = wg.get_associated_state();
			if(s) {
				auto colonization = s.get_colonization();
				bool being_colonized = (colonization.end() != colonization.begin());
				// If the war is a crisis war, and the targeted state is being colonized, then don't clean it up cause its a colonial crisis wargoal
				if(war.get_is_crisis_war() && being_colonized) {
					continue;
				}
				bool found_state = false;
				for(auto si : wg.get_target_nation().get_state_ownership()) {
					if(si.get_state().get_definition() == s) {
						found_state = true;
						break;
					}
				}
				if(!found_state) {
					state.world.delete_wargoal(wg);
				}
			}
		}
	}
}

void restore_unsaved_values(sys::state& state) {
	state.world.for_each_nation([&](dcon::nation_id n) {
		auto w = state.world.nation_get_war_participant(n);
		if(w.begin() != w.end()) {
			state.world.nation_set_is_at_war(n, true);
		}
	});
	update_all_recruitable_regiments(state);
	regenerate_total_regiment_counts(state);
	update_naval_supply_points(state);
}

template<bool VALIDATE>
bool can_use_cb_against(sys::state& state, dcon::nation_id from, dcon::nation_id target) {
	auto other_cbs = state.world.nation_get_available_cbs(from);
	for(auto& cb : other_cbs) {
		if(cb.target == target && cb_conditions_satisfied(state, from, target, cb.cb_type))
			return true;
	}
	for(auto cb : state.world.in_cb_type) {
		if((cb.get_type_bits() & military::cb_flag::always) != 0) {
			if(cb_conditions_satisfied(state, from, target, cb))
				return true;
		}
	}
	return assertive_identity<VALIDATE>(false);
}
template bool can_use_cb_against<true>(sys::state& state, dcon::nation_id from, dcon::nation_id target);
template bool can_use_cb_against<false>(sys::state& state, dcon::nation_id from, dcon::nation_id target);

bool can_add_always_cb_to_war(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb, dcon::war_id w) {

	auto can_use = state.world.cb_type_get_can_use(cb);
	if(can_use && !trigger::evaluate(state, can_use, trigger::to_generic(target), trigger::to_generic(actor), trigger::to_generic(target))) {
		return false;
	}

	auto allowed_countries = state.world.cb_type_get_allowed_countries(cb);
	auto allowed_states = state.world.cb_type_get_allowed_states(cb);

	bool for_all_state = (state.world.cb_type_get_type_bits(cb) & military::cb_flag::all_allowed_states) != 0;

	if(!allowed_countries && allowed_states) {
		if(for_all_state) {
			for(auto wg : state.world.war_get_wargoals_attached(w)) {
				if(wg.get_wargoal().get_added_by() == actor
					&& wg.get_wargoal().get_type() == cb
					&& wg.get_wargoal().get_target_nation() == target) {

					return false;
				}
			}
		}

		bool any_allowed = false;
		for(auto si : state.world.nation_get_state_ownership(target)) {
			if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
				trigger::to_generic(actor))) {

				any_allowed = true;

				for(auto wg : state.world.war_get_wargoals_attached(w)) {
					if(wg.get_wargoal().get_added_by() == actor
						&& wg.get_wargoal().get_type() == cb
						&& wg.get_wargoal().get_associated_state() == si.get_state().get_definition()
						&& wg.get_wargoal().get_target_nation() == target) {

						any_allowed = false;
						break;
					}
				}
				if(any_allowed)
					break;
			}
		}
		if(!any_allowed)
			return false;
	}

	auto allowed_substates = state.world.cb_type_get_allowed_substate_regions(cb);
	if(allowed_substates) {
		bool any_allowed = [&]() {
			for(auto v : state.world.nation_get_overlord_as_ruler(target)) {
				if(v.get_subject().get_is_substate()) {
					for(auto si : state.world.nation_get_state_ownership(target)) {
						if(trigger::evaluate(state, allowed_substates, trigger::to_generic(si.get_state().id), trigger::to_generic(actor), trigger::to_generic(actor))) {
							return true;
						}
					}
				}
			}
			return false;
			}();
		if(!any_allowed)
			return false;
	}

	if(allowed_countries) {
		bool any_allowed = [&]() {
			for(auto n : state.world.in_nation) {
				if(n != actor) {
					if(trigger::evaluate(state, allowed_countries, trigger::to_generic(target), trigger::to_generic(actor), trigger::to_generic(n.id))) {
						if(allowed_states) { // check whether any state within the target is valid for free / liberate

							bool found_dup = false;

							if(for_all_state) {
								for(auto wg : state.world.war_get_wargoals_attached(w)) {
									if(wg.get_wargoal().get_added_by() == actor
										&& wg.get_wargoal().get_type() == cb
										&& (wg.get_wargoal().get_associated_tag() == n.get_identity_from_identity_holder()
											|| wg.get_wargoal().get_secondary_nation() == n)
										&& wg.get_wargoal().get_target_nation() == target) {

										found_dup = true;
									}
								}
							}

							if(!found_dup) {
								for(auto si : state.world.nation_get_state_ownership(target)) {
									if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor), trigger::to_generic(n.id))) {


										for(auto wg : state.world.war_get_wargoals_attached(w)) {
											if(wg.get_wargoal().get_added_by() == actor
												&& wg.get_wargoal().get_type() == cb
												&& (wg.get_wargoal().get_associated_tag() == n.get_identity_from_identity_holder()
													|| wg.get_wargoal().get_secondary_nation() == n)
												&& wg.get_wargoal().get_associated_state() == si.get_state().get_definition()
												&& wg.get_wargoal().get_target_nation() == target) {

												found_dup = true;
												break;
											}
										}
									}
								}
							}

							if(!found_dup)
								return true;

						} else { // no allowed states trigger -> nation is automatically a valid target
							bool found_dup = false;

							for(auto wg : state.world.war_get_wargoals_attached(w)) {
								if(wg.get_wargoal().get_added_by() == actor
									&& wg.get_wargoal().get_type() == cb
									&& (wg.get_wargoal().get_associated_tag() == n.get_identity_from_identity_holder()
										|| wg.get_wargoal().get_secondary_nation() == n)
									&& wg.get_wargoal().get_target_nation() == target) {

									found_dup = true;
								}
							}

							if(!found_dup) {
								return true;
							}
						}
					}
				}
			}
			return false;
			}();
		if(!any_allowed)
			return false;
	}

	return true;

}

bool cb_conditions_satisfied(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb) {
	auto can_use = state.world.cb_type_get_can_use(cb);
	if(can_use && !trigger::evaluate(state, can_use, trigger::to_generic(target), trigger::to_generic(actor), trigger::to_generic(target))) {
		return false;
	}

	auto allowed_countries = state.world.cb_type_get_allowed_countries(cb);
	auto allowed_states = state.world.cb_type_get_allowed_states(cb);

	if(!allowed_countries && allowed_states) {
		bool any_allowed = false;
		for(auto si : state.world.nation_get_state_ownership(target)) {
			if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor), trigger::to_generic(actor))) {
				any_allowed = true;
				break;
			}
		}
		if(!any_allowed)
			return false;
	}

	auto allowed_substates = state.world.cb_type_get_allowed_substate_regions(cb);
	if(allowed_substates) {
		bool any_allowed = [&]() {
			for(auto v : state.world.nation_get_overlord_as_ruler(target)) {
				if(v.get_subject().get_is_substate()) {
					for(auto si : state.world.nation_get_state_ownership(target)) {
						if(trigger::evaluate(state, allowed_substates, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
							trigger::to_generic(actor))) {
							return true;
						}
					}
				}
			}
			return false;
			}();
		if(!any_allowed)
			return false;
	}

	if(allowed_countries) {
		bool any_allowed = [&]() {
			for(auto n : state.world.in_nation) {
				if(n != actor) {
					if(trigger::evaluate(state, allowed_countries, trigger::to_generic(target), trigger::to_generic(actor), trigger::to_generic(n.id))) {
						if(allowed_states) { // check whether any state within the target is valid for free / liberate
							for(auto si : state.world.nation_get_state_ownership(target)) {
								if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
									trigger::to_generic(n.id))) {
									return true;
								}
							}
						} else { // no allowed states trigger -> nation is automatically a valid target
							return true;
						}
					}
				}
			}
			return false;
			}();
		if(!any_allowed)
			return false;
	}

	return true;
}

template<bool VALIDATE>
bool cb_instance_conditions_satisfied(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb,
		dcon::state_definition_id st, dcon::national_identity_id tag, dcon::nation_id secondary) {

	auto can_use = state.world.cb_type_get_can_use(cb);
	if(can_use && !trigger::evaluate(state, can_use, trigger::to_generic(target), trigger::to_generic(actor), trigger::to_generic(target))) {
		return assertive_identity<VALIDATE>(false);
	}

	auto allowed_countries = state.world.cb_type_get_allowed_countries(cb);
	auto allowed_states = state.world.cb_type_get_allowed_states(cb);

	if(!allowed_countries && allowed_states) {
		bool any_allowed = false;
		if(cb_requires_selection_of_a_state(state, cb)) {
			for(auto si : state.world.nation_get_state_ownership(target)) {
				if(si.get_state().get_definition() == st &&
						trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
							trigger::to_generic(actor))) {
					any_allowed = true;
					break;
				}
			}
		} else {
			for(auto si : state.world.nation_get_state_ownership(target)) {
				if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
					trigger::to_generic(actor))) {
					any_allowed = true;
					break;
				}
			}
		}
		if(!any_allowed)
			return assertive_identity<VALIDATE>(false);
	}

	auto allowed_substates = state.world.cb_type_get_allowed_substate_regions(cb);
	if(allowed_substates) {
		bool any_allowed = [&]() {
			for(auto v : state.world.nation_get_overlord_as_ruler(target)) {
				if(v.get_subject().get_is_substate()) {
					if(cb_requires_selection_of_a_state(state, cb)) {
						for(auto si : state.world.nation_get_state_ownership(v.get_subject())) {
							if(si.get_state().get_definition() == st &&
									trigger::evaluate(state, allowed_substates, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
										trigger::to_generic(actor))) {
								return true;
							}
						}
					} else {
						for(auto si : state.world.nation_get_state_ownership(v.get_subject())) {
							if(trigger::evaluate(state, allowed_substates, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
								trigger::to_generic(actor))) {
								return true;
							}
						}
					}
				}
			}
			return false;
		}();
		if(!any_allowed)
			return assertive_identity<VALIDATE>(false);
	}

	if(allowed_countries) {
		auto secondary_nation = secondary ? secondary : state.world.national_identity_get_nation_from_identity_holder(tag);

		if(secondary_nation != actor && trigger::evaluate(state, allowed_countries, trigger::to_generic(target), trigger::to_generic(actor), trigger::to_generic(secondary_nation))) {
			bool validity = false;
			if(allowed_states) { // check whether any state within the target is valid for free / liberate
				if((state.world.cb_type_get_type_bits(cb) & cb_flag::all_allowed_states) != 0) {
					for(auto si : state.world.nation_get_state_ownership(target)) {
						if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
							trigger::to_generic(secondary_nation))) {
							validity = true;
							break;
						}
					}
				} else {
					for(auto si : state.world.nation_get_state_ownership(target)) {
						if(si.get_state().get_definition() == st &&
								trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(actor),
									trigger::to_generic(secondary_nation))) {
							validity = true;
							break;
						}
					}
				}
			} else { // no allowed states trigger -> nation is automatically a valid target
				validity = true;
			}
			if(!validity)
				return assertive_identity<VALIDATE>(false);
		} else {
			return assertive_identity<VALIDATE>(false);
		}
	}

	return true;
}
template bool cb_instance_conditions_satisfied<true>(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb,
		dcon::state_definition_id st, dcon::national_identity_id tag, dcon::nation_id secondary);
template bool cb_instance_conditions_satisfied<false>(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb,
		dcon::state_definition_id st, dcon::national_identity_id tag, dcon::nation_id secondary);

bool province_is_blockaded(sys::state const& state, dcon::province_id ids) {
	return state.world.province_get_is_blockaded(ids);
}
// returns true if the specified province is blockaded by an enemy navy (does not nessecarily mean the province in question will receive blockade penalties, just that there is an enemy navy
bool province_is_blockaded_by_enemy(const sys::state& state, dcon::province_id prov, dcon::nation_id thisnation) {
	assert(state.world.province_get_is_coast(prov)); // should not be called on land provinces ever
	auto sea_prov = state.world.province_get_port_to(prov);
	for(auto navy : state.world.province_get_navy_location(sea_prov)) {
		if(military::are_at_war(state, thisnation, navy.get_navy().get_controller_from_navy_control())) {
			return true;
		}
	}

	return false;
}

bool compute_blockade_status(sys::state& state, dcon::province_id p) {
	auto controller = state.world.province_get_nation_from_province_control(p);
	auto owner = state.world.province_get_nation_from_province_ownership(p);
	if(!owner)
		return false;

	auto port_to = state.world.province_get_port_to(p);
	if(!port_to)
		return false;

	for(auto n : state.world.province_get_navy_location(port_to)) {
		if(n.get_navy().get_is_retreating() == false && !n.get_navy().get_battle_from_navy_battle_participation()) {
			if(military::are_at_war(state, controller, n.get_navy().get_controller_from_navy_control()))
				return true;
		}
	}
	return false;
}

void update_blockade_status(sys::state& state) {
	province::for_each_land_province(state, [&](dcon::province_id p) {
		state.world.province_set_is_blockaded(p, compute_blockade_status(state, p));
	});
}

bool province_is_under_siege(sys::state const& state, dcon::province_id ids) {
	return state.world.province_get_siege_progress(ids) > 0.0f;
}

float recruited_pop_fraction(sys::state const& state, dcon::nation_id n) {
	auto current = float(state.world.nation_get_active_regiments(n));
	auto maximum = float(state.world.nation_get_recruitable_regiments(n));
	return maximum > 0.0f ? current / maximum : 1.0f;
}

bool state_has_naval_base(sys::state const& state, dcon::state_instance_id si) {
	auto owner = state.world.state_instance_get_nation_from_state_ownership(si);
	auto def = state.world.state_instance_get_definition(si);
	for(auto p : state.world.state_definition_get_abstract_state_membership(def)) {
		if(p.get_province().get_nation_from_province_ownership() == owner) {
			if(p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)) > 0)
				return true;
		}
	}
	return false;
}

uint32_t state_naval_base_level(sys::state const& state, dcon::state_instance_id si) {
	uint32_t level = 0;
	auto owner = state.world.state_instance_get_nation_from_state_ownership(si);
	auto def = state.world.state_instance_get_definition(si);
	for(auto p : state.world.state_definition_get_abstract_state_membership(def)) {
		if(p.get_province().get_nation_from_province_ownership() == owner) {
			level += p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base));
		}
	}
	return level;
}

uint32_t state_railroad_level(sys::state const& state, dcon::state_instance_id si) {
	uint32_t level = 0;
	auto owner = state.world.state_instance_get_nation_from_state_ownership(si);
	auto def = state.world.state_instance_get_definition(si);
	for(auto p : state.world.state_definition_get_abstract_state_membership(def)) {
		if(p.get_province().get_nation_from_province_ownership() == owner) {
			level += p.get_province().get_building_level(uint8_t(economy::province_building_type::railroad));
		}
	}
	return level;
}
// wrapper for are_at_war which also returns true if one of the tags is rebel, and the other is not
bool are_enemies(sys::state const& state, dcon::nation_id a, dcon::nation_id b) {
	return (!b && a) || (b && !a) || are_at_war(state, a, b);
}

bool are_at_war(sys::state const& state, dcon::nation_id a, dcon::nation_id b) {
	bool at_war_with = state.world.nation_get_is_at_war_with(a, b);
	return at_war_with;
}

bool are_on_same_side_in_common_war(sys::state const& state, dcon::nation_id a, dcon::nation_id b) {
	return state.world.nation_get_is_on_same_side_in_war_with(a, b);
}

bool are_in_common_war(sys::state const& state, dcon::nation_id a, dcon::nation_id b) {
	return state.world.nation_get_is_in_common_war_with(a, b);
}

void remove_from_common_allied_wars(sys::state& state, dcon::nation_id a, dcon::nation_id b) {
	// Since removing primary participant effectively stops the war without peace treaty or truces, we shouldn't do it.
	// If A is war leader, remove B. If B is war leader, remove A

	std::vector<dcon::war_id> removeA;
	std::vector<dcon::war_id> removeB;

	// For every war of A, if B is participant on the same side and not primary, remove B
	for(auto wa : state.world.nation_get_war_participant(a)) {
		for(auto o : wa.get_war().get_war_participant()) {
			auto is_primary = (o.get_is_attacker()) ? o.get_war().get_primary_attacker() == o.get_nation() : o.get_war().get_primary_defender() == o.get_nation();
			if(o.get_nation() == b && o.get_is_attacker() == wa.get_is_attacker() && !is_primary) {
				removeB.push_back(wa.get_war());
			}
		}
	}
	// For every war of B, if A is participant on the same side and not primary, remove A
	for(auto wa : state.world.nation_get_war_participant(b)) {
		for(auto o : wa.get_war().get_war_participant()) {
			auto is_primary = (o.get_is_attacker()) ? o.get_war().get_primary_attacker() == o.get_nation() : o.get_war().get_primary_defender() == o.get_nation();
			if(o.get_nation() == a && o.get_is_attacker() == wa.get_is_attacker() && !is_primary) {
				removeA.push_back(wa.get_war());
			}
		}
	}

	for(const auto w : removeA) {
		military::remove_from_war(state, w, a, false);
	}
	for(const auto w : removeB) {
		military::remove_from_war(state, w, b, false);
	}

}

struct participation {
	dcon::war_id w;
	war_role role = war_role::none;
};

participation internal_find_war_between(sys::state const& state, dcon::nation_id a, dcon::nation_id b) {
	for(auto wa : state.world.nation_get_war_participant(a)) {
		auto is_attacker = wa.get_is_attacker();
		for(auto o : wa.get_war().get_war_participant()) {
			if(o.get_nation() == b) {
				if(o.get_is_attacker() != is_attacker)
					return participation{ wa.get_war().id, is_attacker ? war_role::attacker : war_role::defender };
				else
					return participation{};
			}
		}
	}
	return participation{};
}

dcon::war_id find_war_between(sys::state const& state, dcon::nation_id a, dcon::nation_id b) {
	return internal_find_war_between(state, a, b).w;
}

bool joining_war_does_not_violate_constraints(sys::state const& state, dcon::nation_id a, dcon::war_id w, bool as_attacker) {
	auto target_war_participants = state.world.war_get_war_participant(w);
	for(auto wa : state.world.nation_get_war_participant(a)) {
		for(auto other_participants : wa.get_war().get_war_participant()) {
			if(other_participants.get_is_attacker() ==
					wa.get_is_attacker()) { // case: ally on same side -- must not be on opposite site
				for(auto tp : target_war_participants) {
					if(tp.get_nation() == other_participants.get_nation() && tp.get_is_attacker() != as_attacker)
						return false;
				}
			} else { // case opponent -- must not be in new war at all
				for(auto tp : target_war_participants) {
					if(tp.get_nation() == other_participants.get_nation())
						return false;
				}
			}
		}
	}
	return true;
}

bool is_civil_war(sys::state const& state, dcon::war_id w) {
	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if((wg.get_wargoal().get_type().get_type_bits() & cb_flag::is_civil_war) != 0)
			return true;
	}
	return false;
}

bool is_defender_wargoal(sys::state const& state, dcon::war_id w, dcon::wargoal_id wg) {
	auto from = state.world.wargoal_get_added_by(wg);
	for(auto p : state.world.war_get_war_participant(w)) {
		if(p.get_nation() == from)
			return !p.get_is_attacker();
	}
	return false;
}

bool defenders_have_non_status_quo_wargoal(sys::state const& state, dcon::war_id w) {
	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if((wg.get_wargoal().get_type().get_type_bits() & cb_flag::po_status_quo) == 0 && is_defender_wargoal(state, w, wg.get_wargoal()))
			return true;
	}
	return false;
}

bool defenders_have_status_quo_wargoal(sys::state const& state, dcon::war_id w) {
	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if((wg.get_wargoal().get_type().get_type_bits() & cb_flag::po_status_quo) != 0 && is_defender_wargoal(state, w, wg.get_wargoal()))
			return true;
	}
	return false;
}
bool attackers_have_status_quo_wargoal(sys::state const& state, dcon::war_id w) {
	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if((wg.get_wargoal().get_type().get_type_bits() & cb_flag::po_status_quo) != 0 && !is_defender_wargoal(state, w, wg.get_wargoal()))
			return true;
	}
	return false;
}

bool joining_as_attacker_would_break_truce(sys::state& state, dcon::nation_id a, dcon::war_id w) {
	for(auto p : state.world.war_get_war_participant(w)) {
		if(p.get_is_attacker() == false) {
			if(has_truce_with(state, a, p.get_nation())) {
				return true;
			}
		}
	}
	return false;
}

template<regiment_dmg_source damage_source>
float get_war_exhaustion_from_land_losses(sys::state& state, float strength_losses, dcon::nation_id controller) {
	switch(damage_source) {
		case regiment_dmg_source::combat:
			return state.defines.combatloss_war_exhaustion * strength_losses / std::max(1.0f, float(state.world.nation_get_recruitable_regiments(controller)));
		case regiment_dmg_source::attrition:
			return state.defines.alice_attrition_war_exhaustion * strength_losses / std::max(1.0f, float(state.world.nation_get_recruitable_regiments(controller)));
		default:
			assert(false);
			std::abort();
	}
}

int32_t supply_limit_in_province(sys::state& state, dcon::nation_id n, dcon::province_id p) {
	/*
	(province-supply-limit-modifier + 1) x (2.5 if it is owned an controlled or 2 if it is just controlled, you are allied to the
	controller, have military access with the controller, a rebel controls it, it is one of your core provinces, or you are
	sieging it) x (technology-supply-limit-modifier + 1)
	*/
	float modifier = 1.0f;
	auto prov_controller = state.world.province_get_nation_from_province_control(p);
	auto self_controlled = prov_controller == n;
	if(state.world.province_get_nation_from_province_ownership(p) == n && self_controlled) {
		modifier = 2.5f;
	} else if(self_controlled ||
						bool(state.world.province_get_rebel_faction_from_province_rebel_control(p))) { // TODO: check for sieging
		modifier = 2.0f;
	} else if(auto dip_rel = state.world.get_diplomatic_relation_by_diplomatic_pair(prov_controller, n);
						state.world.diplomatic_relation_get_are_allied(dip_rel)) {
		modifier = 2.0f;
	} else if(province::has_safe_access_to_province(state, n, p)) {
		modifier = 2.0f;
	} else if(bool(state.world.get_core_by_prov_tag_key(p, state.world.nation_get_identity_from_identity_holder(n)))) {
		modifier = 2.0f;
	} else if(state.world.province_get_siege_progress(p) > 0.0f) {
		modifier = 2.0f;
	}
	auto base_supply_lim = (state.world.province_get_modifier_values(p, sys::provincial_mod_offsets::supply_limit) + 1.0f);
	auto national_supply_lim = (state.world.nation_get_modifier_values(n, sys::national_mod_offsets::supply_limit) + 1.0f);
	return std::max(int32_t(base_supply_lim * modifier * national_supply_lim), 0);
}
int32_t regiments_created_from_province(sys::state& state, dcon::province_id p) {
	int32_t total = 0;
	for(auto pop : state.world.province_get_pop_location(p)) {
		if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
			auto regs = pop.get_pop().get_regiment_source();
			total += int32_t(regs.end() - regs.begin());
		}
	}
	return total;
}
int32_t mobilized_regiments_created_from_province(sys::state& state, dcon::province_id p) {
	/*
	Mobilized regiments come only from non-colonial provinces.
	*/
	if(fatten(state.world, p).get_is_colonial())
		return 0;

	int32_t total = 0;
	for(auto pop : state.world.province_get_pop_location(p)) {
		if(pop.get_pop().get_poptype() != state.culture_definitions.soldiers &&
				pop.get_pop().get_poptype().get_strata() == uint8_t(culture::pop_strata::poor)) {
			auto regs = pop.get_pop().get_regiment_source();
			total += int32_t(regs.end() - regs.begin());
		}
	}
	return total;
}

int32_t regiments_possible_from_pop(sys::state& state, dcon::pop_id p) {
	auto type = state.world.pop_get_poptype(p);
	if(type == state.culture_definitions.soldiers) {
		auto location = state.world.pop_get_province_from_pop_location(p);
		if(state.world.province_get_is_colonial(location)) {
			float divisor = state.defines.pop_size_per_regiment * state.defines.pop_min_size_for_regiment_colony_multiplier;
			float minimum = state.defines.pop_min_size_for_regiment;

			if(state.world.pop_get_size(p) >= minimum) {
				return int32_t((state.world.pop_get_size(p) / divisor) + 1);
			}
			return 0;
		} else if(!state.world.province_get_is_owner_core(location)) {
			float divisor = state.defines.pop_size_per_regiment * state.defines.pop_min_size_for_regiment_noncore_multiplier;
			float minimum = state.defines.pop_min_size_for_regiment;

			if(state.world.pop_get_size(p) >= minimum) {
				return int32_t((state.world.pop_get_size(p) / divisor) + 1);
			}
			return 0;
		} else {
			float divisor = state.defines.pop_size_per_regiment;
			float minimum = state.defines.pop_min_size_for_regiment;

			if(state.world.pop_get_size(p) >= minimum) {
				return int32_t((state.world.pop_get_size(p) / divisor) + 1);
			}
			return 0;
		}
	} else { // mobilized
		return int32_t(state.world.pop_get_size(p) * mobilization_size(state, nations::owner_of_pop(state, p)) / state.defines.pop_size_per_regiment);
	}
}

int32_t regiments_max_possible_from_province(sys::state& state, dcon::province_id p) {
	/*
	- A soldier pop must be at least define:POP_MIN_SIZE_FOR_REGIMENT to support any regiments
	- If it is at least that large, then it can support one regiment per define:POP_SIZE_PER_REGIMENT x
	define:POP_MIN_SIZE_FOR_REGIMENT_COLONY_MULTIPLIER (if it is located in a colonial province) x
	define:POP_MIN_SIZE_FOR_REGIMENT_NONCORE_MULTIPLIER (if it is non-colonial but uncored)
	*/
	int32_t total = 0;
	if(state.world.province_get_is_colonial(p)) {
		float divisor = state.defines.pop_size_per_regiment * state.defines.pop_min_size_for_regiment_colony_multiplier;
		float minimum = state.defines.pop_min_size_for_regiment;

		for(auto pop : state.world.province_get_pop_location(p)) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
				if(pop.get_pop().get_size() >= minimum) {
					total += int32_t((pop.get_pop().get_size() / divisor) + 1);
				}
			}
		}
	} else if(!state.world.province_get_is_owner_core(p)) {
		float divisor = state.defines.pop_size_per_regiment * state.defines.pop_min_size_for_regiment_noncore_multiplier;
		float minimum = state.defines.pop_min_size_for_regiment;

		for(auto pop : state.world.province_get_pop_location(p)) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
				if(pop.get_pop().get_size() >= minimum) {
					total += int32_t((pop.get_pop().get_size() / divisor) + 1);
				}
			}
		}
	} else {
		float divisor = state.defines.pop_size_per_regiment;
		float minimum = state.defines.pop_min_size_for_regiment;

		for(auto pop : state.world.province_get_pop_location(p)) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
				if(pop.get_pop().get_size() >= minimum) {
					total += int32_t((pop.get_pop().get_size() / divisor) + 1);
				}
			}
		}
	}
	return total;
}
int32_t main_culture_regiments_created_from_province(sys::state& state, dcon::province_id p) {
	int32_t total = 0;
	for(auto pop : state.world.province_get_pop_location(p)) {
		if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers && pop.get_pop().get_is_primary_or_accepted_culture()) {
			auto regs = pop.get_pop().get_regiment_source();
			total += int32_t(regs.end() - regs.begin());
		}
	}
	return total;
}
int32_t main_culture_regiments_max_possible_from_province(sys::state& state, dcon::province_id p) {
	/*
	- A soldier pop must be at least define:POP_MIN_SIZE_FOR_REGIMENT to support any regiments
	- If it is at least that large, then it can support one regiment per define:POP_SIZE_PER_REGIMENT x
	define:POP_MIN_SIZE_FOR_REGIMENT_COLONY_MULTIPLIER (if it is located in a colonial province) x
	define:POP_MIN_SIZE_FOR_REGIMENT_NONCORE_MULTIPLIER (if it is non-colonial but uncored)
	*/
	int32_t total = 0;
	if(state.world.province_get_is_colonial(p)) {
		float divisor = state.defines.pop_size_per_regiment * state.defines.pop_min_size_for_regiment_colony_multiplier;
		float minimum = state.defines.pop_min_size_for_regiment;

		for(auto pop : state.world.province_get_pop_location(p)) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers &&
					pop.get_pop().get_is_primary_or_accepted_culture()) {
				if(pop.get_pop().get_size() >= minimum) {
					total += int32_t((pop.get_pop().get_size() / divisor) + 1);
				}
			}
		}
	} else if(!state.world.province_get_is_owner_core(p)) {
		float divisor = state.defines.pop_size_per_regiment * state.defines.pop_min_size_for_regiment_noncore_multiplier;
		float minimum = state.defines.pop_min_size_for_regiment;

		for(auto pop : state.world.province_get_pop_location(p)) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers &&
					pop.get_pop().get_is_primary_or_accepted_culture()) {
				if(pop.get_pop().get_size() >= minimum) {
					total += int32_t(pop.get_pop().get_size() / divisor);
				}
			}
		}
	} else {
		float divisor = state.defines.pop_size_per_regiment;
		float minimum = state.defines.pop_min_size_for_regiment;

		for(auto pop : state.world.province_get_pop_location(p)) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers &&
					pop.get_pop().get_is_primary_or_accepted_culture()) {
				if(pop.get_pop().get_size() >= minimum) {
					total += int32_t(pop.get_pop().get_size() / divisor);
				}
			}
		}
	}
	return total;
}
int32_t regiments_under_construction_in_province(sys::state& state, dcon::province_id p) {
	int32_t total = 0;
	for(auto pop : state.world.province_get_pop_location(p)) {
		if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
			auto regs = pop.get_pop().get_province_land_construction();
			total += int32_t(regs.end() - regs.begin());
		}
	}
	return total;
}
int32_t main_culture_regiments_under_construction_in_province(sys::state& state, dcon::province_id p) {
	int32_t total = 0;
	for(auto pop : state.world.province_get_pop_location(p)) {
		if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers && pop.get_pop().get_is_primary_or_accepted_culture()) {
			auto regs = pop.get_pop().get_province_land_construction();
			total += int32_t(regs.end() - regs.begin());
		}
	}
	return total;
}


bool can_pop_form_regiment(sys::state& state, dcon::pop_id pop, float divisor) {
	if(state.world.pop_get_size(pop) >= state.defines.pop_min_size_for_regiment) {

		auto amount = int32_t((state.world.pop_get_size(pop) / divisor) + 1);
		auto regs = state.world.pop_get_regiment_source(pop);
		auto building = state.world.pop_get_province_land_construction(pop);

		if(amount > ((regs.end() - regs.begin()) + (building.end() - building.begin()))) {
			return true;
		}
	}
	return false;
}



dcon::pop_id find_available_soldier_anywhere(sys::state& state, dcon::nation_id nation, dcon::unit_type_id type) {

	const auto& unit_stats = state.military_definitions.unit_base_definitions[type];
	if(unit_stats.primary_culture) {
		return find_available_soldier_anywhere(state, nation, [&](sys::state& state, dcon::pop_id pop) {
			return state.world.pop_get_poptype(pop) == state.culture_definitions.soldiers && state.world.pop_get_is_primary_or_accepted_culture(pop);
		});
	}
	else {
		return find_available_soldier_anywhere(state, nation, [&](sys::state& state, dcon::pop_id pop) {
			return state.world.pop_get_poptype(pop) == state.culture_definitions.soldiers;
		});
	}
}


// Calculates whether province can support more regiments
// Considers existing regiments and construction as well
dcon::pop_id find_available_soldier(sys::state& state, dcon::province_id p, dcon::culture_id pop_culture) {

	return find_available_soldier(state, p, [&](sys::state& state, dcon::pop_id pop) {
		return state.world.pop_get_poptype(pop) == state.culture_definitions.soldiers && state.world.pop_get_culture(pop) == pop_culture;
	});

}

int32_t mobilized_regiments_possible_from_province(sys::state& state, dcon::province_id p) {
	/*
	Mobilized regiments come only from unoccupied, non-colonial provinces.
	*/
	auto fp = fatten(state.world, p);
	if(fp.get_is_colonial() || fp.get_nation_from_province_control() != fp.get_nation_from_province_ownership())
		return 0;

	int32_t total = 0;
	// Mobilization size = national-modifier-to-mobilization-size + technology-modifier-to-mobilization-size
	auto mobilization_size =
		std::max(0.0f, fp.get_nation_from_province_ownership().get_modifier_values(sys::national_mod_offsets::mobilization_size));

	for(auto pop : state.world.province_get_pop_location(p)) {
		/*
		In those provinces, mobilized regiments come from non-soldier, non-slave, poor-strata pops with a culture that is either
		the primary culture of the nation or an accepted culture.
		*/
		if(pop_eligible_for_mobilization(state, pop.get_pop())) {
			/*
			The number of regiments these pops can provide is determined by pop-size x mobilization-size /
			define:POP_SIZE_PER_REGIMENT.
			*/
			total += int32_t(pop.get_pop().get_size() * mobilization_size / state.defines.pop_size_per_regiment);
		}
	}
	return total;
}

int32_t mobilized_regiments_pop_limit(sys::state& state, dcon::nation_id n) {
	int32_t total = 0;
	for(auto p : state.world.nation_get_province_ownership(n)) {
		if(p.get_province().get_is_colonial() == false)
			total += mobilized_regiments_possible_from_province(state, p.get_province());
	}
	return total;
}

void update_recruitable_regiments(sys::state& state, dcon::nation_id n) {
	state.world.nation_set_recruitable_regiments(n, uint16_t(0));
	auto& cur_regiments = state.world.nation_get_recruitable_regiments(n);
	for(auto p : state.world.nation_get_province_ownership(n)) {
		state.world.nation_set_recruitable_regiments(n, uint16_t(cur_regiments + uint16_t(regiments_max_possible_from_province(state, p.get_province()))));
	}
}
void update_all_recruitable_regiments(sys::state& state) {
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_recruitable_regiments(ids, ve::int_vector(0)); });
	state.world.for_each_province([&](dcon::province_id p) {
		auto owner = state.world.province_get_nation_from_province_ownership(p);
		if(owner) {
			auto& cur_regiments = state.world.nation_get_recruitable_regiments(owner);
			state.world.nation_set_recruitable_regiments(owner, uint16_t(cur_regiments + uint16_t(regiments_max_possible_from_province(state, p))));
		}
	});
}
void regenerate_total_regiment_counts(sys::state& state) {
	state.world.execute_serial_over_nation([&](auto ids) { state.world.nation_set_active_regiments(ids, ve::int_vector(0)); });
	state.world.for_each_army([&](dcon::army_id a) {
		auto owner = state.world.army_get_controller_from_army_control(a);
		if(owner) {
			auto regs_range = state.world.army_get_army_membership(a);
			auto num_regs = regs_range.end() - regs_range.begin();
			auto& cur_regiments = state.world.nation_get_active_regiments(owner);
			state.world.nation_set_active_regiments(owner, uint16_t(cur_regiments + uint16_t(num_regs)));
		}
	});
}

void regenerate_land_unit_average(sys::state& state) {
	/*
	We also need to know the average land unit score, which we define here as (attack + defense + national land attack modifier +
	national land defense modifier) x discipline
	*/
	auto const max = state.military_definitions.unit_base_definitions.size();
	state.world.for_each_nation([&](dcon::nation_id n) {
		float total = 0;
		float count = 0;

		auto lo_mod = state.world.nation_get_modifier_values(n, sys::national_mod_offsets::land_attack_modifier);
		auto ld_mod = state.world.nation_get_modifier_values(n, sys::national_mod_offsets::land_defense_modifier);

		for(uint32_t i = 2; i < max; ++i) {
			dcon::unit_type_id u{ dcon::unit_type_id::value_base_t(i) };
			if((state.world.nation_get_active_unit(n, u) || state.military_definitions.unit_base_definitions[u].active) && state.military_definitions.unit_base_definitions[u].is_land) {
				auto& reg_stats = state.world.nation_get_unit_stats(n, u);
				total += ((reg_stats.defence_or_hull + ld_mod) + (reg_stats.attack_or_gun_power + lo_mod)) *
					state.military_definitions.unit_base_definitions[u].discipline_or_evasion;
				++count;
			}
		}
		state.world.nation_set_averge_land_unit_score(n, total / count);
	});
}
void regenerate_ship_scores(sys::state& state) {
	/*
	To that we add for each capital ship: (hull points + national-naval-defense-modifier) x (gun power +
	national-naval-attack-modifier) / 250
	*/
	state.world.for_each_nation([&](dcon::nation_id n) {
		float total = 0;
		auto no_mod = state.world.nation_get_modifier_values(n, sys::national_mod_offsets::naval_attack_modifier);
		auto nd_mod = state.world.nation_get_modifier_values(n, sys::national_mod_offsets::naval_defense_modifier);

		for(auto nv : state.world.nation_get_navy_control(n)) {
			for(auto shp : nv.get_navy().get_navy_membership()) {
				if(state.military_definitions.unit_base_definitions[shp.get_ship().get_type()].capital) {
					auto& ship_stats = state.world.nation_get_unit_stats(n, shp.get_ship().get_type());
					total += (ship_stats.defence_or_hull + nd_mod) * (ship_stats.attack_or_gun_power + no_mod);
				}
			}
		}
		state.world.nation_set_capital_ship_score(n, total / 250.0f);
	});
}

int32_t naval_supply_points(sys::state& state, dcon::nation_id n) {
	return int32_t(state.world.nation_get_naval_supply_points(n));
}
int32_t naval_supply_points_used(sys::state& state, dcon::nation_id n) {
	return int32_t(state.world.nation_get_used_naval_supply_points(n));
}

uint32_t naval_supply_from_naval_base(sys::state& state, dcon::province_id prov, dcon::nation_id nation) {
	uint32_t supply = uint32_t(state.defines.naval_base_supply_score_base * (std::pow(2, (dcon::fatten(state.world, prov).get_building_level(uint8_t(economy::province_building_type::naval_base)) - 1))));
	if(dcon::fatten(state.world, prov).get_building_level(uint8_t(economy::province_building_type::naval_base)) != 0) {
		return supply;
	} else {
		for(auto c : dcon::fatten(state.world, prov).get_core()) {
			if(c.get_identity().get_nation_from_identity_holder().id == nation && province::has_access_to_province(state, nation, prov)) {
				return uint32_t(state.defines.naval_base_supply_score_empty);
			}
		}
		if(!province::has_access_to_province(state, nation, prov)) {
			return uint32_t(state.defines.naval_base_supply_score_empty * state.defines.naval_base_non_core_supply_score);
		} else {
			return uint32_t(state.defines.naval_base_supply_score_empty);
		}
	}
}

naval_range_display_data closest_naval_range_port_with_distance(sys::state& state, dcon::province_id prov, dcon::nation_id nation) {
	naval_range_display_data closest{ .closest_port = dcon::province_id{ }, .distance = 9999999.0f, .timestamp = state.current_date };
	if(state.world.nation_get_province_control(nation).begin() != state.world.nation_get_province_control(nation).end()) {
		for(auto p : state.world.nation_get_province_control(nation)) {
			if(auto nb_level = p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)); nb_level > 0) {
				auto dist = province::naval_range_distance(state, p.get_province(), prov, nation);
				if(dist.is_reachable && dist.distance < closest.distance) {
					closest.closest_port = p.get_province();
					closest.distance = dist.distance;
				}
			}
		}
	}
	return closest;
	
}

void update_naval_supply_points(sys::state& state) {
	/*
	- naval supply score: you get define:NAVAL_BASE_SUPPLY_SCORE_BASE x (2 to the power of (its-level - 1)) for each naval base or
	define:NAVAL_BASE_SUPPLY_SCORE_EMPTY for each state without one, multiplied by define:NAVAL_BASE_NON_CORE_SUPPLY_SCORE if it
	is neither a core nor connected to the capital.
	*/
	state.world.for_each_nation([&](dcon::nation_id n) {
		auto cap_region = state.world.province_get_connected_region_id(state.world.nation_get_capital(n));
		float total = 0;
		for(auto si : state.world.nation_get_state_ownership(n)) {
			auto d = state.world.state_instance_get_definition(si.get_state());
			bool saw_coastal = false;
			bool nb_was_core = false;
			bool coast_was_core = false;
			int32_t nb_level = 0;
			for(auto p : state.world.state_definition_get_abstract_state_membership(d)) {
				if(p.get_province().get_nation_from_province_ownership() == n) {
					if(p.get_province().get_is_coast()) {
						saw_coastal = true;
						coast_was_core = coast_was_core || p.get_province().get_is_owner_core();
					}
					nb_level = std::max(nb_level, int32_t(p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base))));
					if(nb_level > 0)
						nb_was_core = p.get_province().get_is_owner_core();
				}
			}
			bool connected = si.get_state().get_capital().get_connected_region_id() == cap_region;

			if(saw_coastal) {
				if(nb_level > 0) {
					if(nb_was_core || connected)
						total += state.defines.naval_base_supply_score_base * float(1 << (nb_level - 1));
					else
						total += state.defines.naval_base_supply_score_base * float(1 << (nb_level - 1)) * state.defines.naval_base_non_core_supply_score;
				} else {
					if(coast_was_core || connected)
						total += state.defines.naval_base_supply_score_empty;
					else
						total += 1.0f;
				}
			}
		}
		state.world.nation_set_naval_supply_points(n, uint16_t(total));
	});

	/*
	- ships consume naval base supply at their supply_consumption_score. Going over the naval supply score comes with various
	penalties (described elsewhere).
	*/
	state.world.for_each_nation([&](dcon::nation_id n) {
		float total = 0;
		for(auto nv : state.world.nation_get_navy_control(n)) {
			for(auto shp : nv.get_navy().get_navy_membership()) {
				total += state.military_definitions.unit_base_definitions[shp.get_ship().get_type()].supply_consumption_score;
			}
		}
		state.world.nation_set_used_naval_supply_points(n, uint16_t(total));
	});
}

float mobilization_size(sys::state const& state, dcon::nation_id n) {
	// Mobilization size = national-modifier-to-mobilization-size + technology-modifier-to-mobilization-size
	return state.world.nation_get_modifier_values(n, sys::national_mod_offsets::mobilization_size);
}

ve::fp_vector ve_mobilization_size(sys::state const& state, ve::tagged_vector<dcon::nation_id> nations) {
	// Mobilization size = national-modifier-to-mobilization-size + technology-modifier-to-mobilization-size
	return state.world.nation_get_modifier_values(nations, sys::national_mod_offsets::mobilization_size);
}

float mobilization_impact(sys::state const& state, dcon::nation_id n) {
	// Mobilization impact = 1 - mobilization-size x (national-mobilization-economy-impact-modifier +
	// technology-mobilization-impact-modifier), to a minimum of zero.
	return std::clamp(
		1.0f - mobilization_size(state, n)
		* state.world.nation_get_modifier_values(n, sys::national_mod_offsets::mobilization_impact),
		0.0f,
		1.0f
	);
}

ve::fp_vector ve_mobilization_impact(sys::state const& state, ve::tagged_vector<dcon::nation_id> nations) {
	auto size = ve_mobilization_size(state, nations);
	auto impact = (1.f - size) * state.world.nation_get_modifier_values(nations, sys::national_mod_offsets::mobilization_impact);
	return ve::min(ve::max(impact, 0.f), 1.f);
}

// calculates the "combat score" of a ship, mainly to be displayed on the battle progressbar to make more advanced ships count for more
float get_ship_combat_score(sys::state& state, dcon::ship_id ship) {
	auto owner = state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(ship));
	auto& stats = state.world.nation_get_unit_stats(owner, state.world.ship_get_type(ship));

	return state.world.ship_get_strength(ship) * stats.defence_or_hull * stats.attack_or_gun_power * (1 + stats.discipline_or_evasion);
}

void update_cbs(sys::state& state) {
	for(auto n : state.world.in_nation) {
		if(state.current_date == n.get_reparations_until()) {
			for(auto urel : n.get_unilateral_relationship_as_source()) {
				urel.set_reparations(false);
			}
		}
		auto current_cbs = n.get_available_cbs();
		for(uint32_t i = current_cbs.size(); i-- > 0;) {
			if(current_cbs[i].expiration && current_cbs[i].expiration <= state.current_date) {
				current_cbs.remove_at(i);
			}
		}

		// check for cancellation
		if(n.get_constructing_cb_type()) {
			/*
			CBs that become invalid (the nations involved no longer satisfy the conditions or enter into a war with each other)
			are canceled (and the player should be notified in this event).
			*/
			auto target = n.get_constructing_cb_target();
			if(military::are_at_war(state, n, target) || state.world.nation_get_owned_province_count(target) == 0 ||
					!cb_conditions_satisfied(state, n, target, n.get_constructing_cb_type())) {
				if(n == state.local_player_nation) {
					notification::post(state, notification::message{
						[](sys::state& state, text::layout_base& contents) {
							text::add_line(state, contents, "msg_fab_canceled_1");
						},
						"msg_fab_canceled_title",
						n, dcon::nation_id{}, dcon::nation_id{},
						sys::message_base_type::cb_fab_cancelled,
						dcon::province_id{ }
					});
				}

				n.set_constructing_cb_is_discovered(false);
				n.set_constructing_cb_progress(0.0f);
				n.set_constructing_cb_target(dcon::nation_id{});
				n.set_constructing_cb_type(dcon::cb_type_id{});
				n.set_constructing_cb_target_state(dcon::state_definition_id{});
			}
		}

		if(n.get_constructing_cb_type() && !nations::is_involved_in_crisis(state, n)) {
			/*
			CB fabrication by a nation is paused while that nation is in a crisis (nor do events related to CB fabrication
			happen). CB fabrication is advanced by points equal to: define:CB_GENERATION_BASE_SPEED x cb-type-construction-speed x
			(national-cb-construction-speed-modifiers + technology-cb-construction-speed-modifier + 1).
			*/

			auto eff_speed = nations::cb_justification_speed(state, n, n.get_constructing_cb_type());

			n.set_constructing_cb_progress(n.get_constructing_cb_progress() + std::max(eff_speed, 0.0f));

			/*
			Each day, a fabricating CB has a define:CB_DETECTION_CHANCE_BASE out of 1000 chance to be detected. If discovered, the
			fabricating country gains the infamy for that war goal x the fraction of fabrication remaining. If discovered
			relations between the two nations are changed by define:ON_CB_DETECTED_RELATION_CHANGE. If discovered, any states with
			a flashpoint in the target nation will have their tension increase by define:TENSION_ON_CB_DISCOVERED
			*/
			if(!n.get_constructing_cb_is_discovered() && eff_speed > 0.0f) {
				auto val = rng::get_random(state, uint32_t((n.id.index() << 3) + 5)) % 1000;
				if(val <= uint32_t(state.defines.cb_detection_chance_base)) {
					execute_cb_discovery(state, n);
					n.set_constructing_cb_is_discovered(true);
				}
			}

			/*
			When fabrication progress reaches 100, the CB will remain valid for define:CREATED_CB_VALID_TIME months (so x30 days
			for us). Note that pending CBs have their target nation fixed, but all other parameters are flexible.
			*/
			if(n.get_constructing_cb_progress() >= 100.0f) {
				add_cb(state, n, n.get_constructing_cb_type(), n.get_constructing_cb_target(), n.get_constructing_cb_target_state());

				if(n == state.local_player_nation) {
					notification::post(state, notification::message{
						[t = n.get_constructing_cb_target(), c = n.get_constructing_cb_type()](sys::state& state, text::layout_base& contents) {
							text::add_line(state, contents, "msg_fab_finished_1", text::variable_type::x, state.world.cb_type_get_name(c), text::variable_type::y, t);
						},
						"msg_fab_finished_title",
						n, dcon::nation_id{}, dcon::nation_id{},
						sys::message_base_type::cb_fab_finished,
						dcon::province_id{ }
					});
				}

				n.set_constructing_cb_is_discovered(false);
				n.set_constructing_cb_progress(0.0f);
				n.set_constructing_cb_target(dcon::nation_id{});
				n.set_constructing_cb_type(dcon::cb_type_id{});
				n.set_constructing_cb_target_state(dcon::state_definition_id{});
			}
		}
	}
}

void add_cb(sys::state& state, dcon::nation_id n, dcon::cb_type_id cb, dcon::nation_id target, dcon::state_definition_id target_state = dcon::state_definition_id{}) {
	assert(state.world.nation_is_valid(n));
	auto current_cbs = state.world.nation_get_available_cbs(n);
	current_cbs.push_back(military::available_cb{ state.current_date + int32_t(state.defines.created_cb_valid_time) * 30, target, cb, target_state });
}

float cb_infamy_country_modifier(sys::state& state, dcon::nation_id target) {
	float total_population = 0.f;
	auto total_countries = 0;

	auto target_civilized = state.world.nation_get_is_civilized(target);

	for(auto n : state.world.in_nation) {
		/* Use correct reference group for average country population calculation.
		Civs are compared vs civs and uncivs vs uncivs as they have just too big a difference in averages.*/
		auto is_civilized = state.world.nation_get_is_civilized(n);

		if(target_civilized != is_civilized) {
			continue;
		}
		auto n_pop = state.world.nation_get_demographics(n, demographics::total);
		total_population += n_pop;
		total_countries += (n_pop > 0) ? 1 : 0;
	}

	float country_population = state.world.nation_get_demographics(target, demographics::total);

	return std::clamp(math::sqrt(country_population / (total_population / total_countries)), 0.5f, 2.0f);
}

/* New logic for conquest infamy: take `demand state` infamy and multiply it by the proportion of the target nation population to the states average
Basically conquest costs the same as conquering every state of the country */
float cb_infamy_conquest_modifier(sys::state& state, dcon::nation_id target) {
	if(target == dcon::nation_id{}) {
		assert(false && "This shouldn't happen");
		return 10.0f; // Default cap for infamy price
	}

	float country_population = state.world.nation_get_demographics(target, demographics::total);

	float total_population = 0.f;
	auto total_states = 0;

	auto target_civilized = state.world.nation_get_is_civilized(target);

	for(auto s : state.world.in_state_instance) {
		/* Use correct reference group for average country population calculation.
		Civs are compared vs civs and uncivs vs uncivs as they have just too big a difference in averages.*/
		auto n = state.world.state_instance_get_nation_from_state_ownership(s);
		auto is_civilized = state.world.nation_get_is_civilized(n);

		if(target_civilized != is_civilized) {
			continue;
		}
		auto s_pop = state.world.state_instance_get_demographics(s, demographics::total);
		total_population += s_pop;
		total_states += (s_pop > 0) ? 1 : 0;
	}

	return std::clamp(math::sqrt(country_population / (total_population / total_states)), 0.5f, 10.0f);
}

float cb_infamy_state_modifier(sys::state& state, dcon::nation_id target, dcon::state_definition_id cb_state) {
	if(cb_state == dcon::state_definition_id{}) {
		// assert(false && "This shouldn't happen");
		return 2.0f; // Default cap for infamy price
	}

	float total_population = 0.f;
	auto total_states = 0;
	float state_population = 0;

	auto target_civilized = state.world.nation_get_is_civilized(target);

	for(auto s : state.world.in_state_instance) {
		/* Use correct reference group for average state population calculation.
		Civs are compared vs civs and uncivs vs uncivs as they have just too big a difference in averages.*/
		auto n = state.world.state_instance_get_nation_from_state_ownership(s);
		auto is_civilized = state.world.nation_get_is_civilized(n);

		if(target_civilized != is_civilized) {
			continue;
		}

		auto s_pop = s.get_demographics(demographics::total);
		total_population += s_pop;
		total_states += (s_pop > 0) ? 1 : 0;

		if(s.get_definition() == cb_state && s.get_nation_from_state_ownership() == target) {
			state_population = s_pop;
		}
	}

	return std::clamp(math::sqrt(state_population / (total_population / total_states)), 0.5f, 2.0f);
}

float cb_infamy(sys::state& state, dcon::cb_type_id t, dcon::nation_id target, dcon::state_definition_id cb_state) {
	float total = 0.0f;
	auto bits = state.world.cb_type_get_type_bits(t);

	if((bits & cb_flag::po_remove_prestige) != 0) {
		total += state.defines.infamy_prestige;
	}
	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		total += state.defines.infamy_clear_union_sphere * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_gunboat) != 0) {
		total += state.defines.infamy_gunboat * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_annex) != 0) {
		total += state.defines.infamy_demand_state * cb_infamy_conquest_modifier(state, target);
	}
	if((bits & cb_flag::po_make_puppet) != 0) {
		total += state.defines.infamy_make_puppet * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_make_substate) != 0) {
		total += state.defines.infamy_make_substate * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_release_puppet) != 0) {
		total += state.defines.infamy_release_puppet * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_status_quo) != 0) {
		total += state.defines.infamy_status_quo;
	}
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		total += state.defines.infamy_install_communist_gov_type * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		total += state.defines.infamy_uninstall_communist_gov_type * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_remove_cores) != 0) {
		total += state.defines.infamy_remove_cores * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_colony) != 0) {
		total += state.defines.infamy_colony * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_destroy_forts) != 0) {
		total += state.defines.infamy_destroy_forts * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		total += state.defines.infamy_destroy_naval_bases * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		total += state.defines.infamy_add_to_sphere * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_disarmament) != 0) {
		total += state.defines.infamy_disarmament * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_reparations) != 0) {
		total += state.defines.infamy_reparations * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		total += state.defines.infamy_unequal_treaty * cb_infamy_country_modifier(state, target);
	}

	auto infamy_state_mod = 1.0f;
	if(military::cb_requires_selection_of_a_state(state, t)) {
		infamy_state_mod = cb_infamy_state_modifier(state, target, cb_state);
	}

	if((bits & cb_flag::po_demand_state) != 0) {
		total += state.defines.infamy_demand_state * infamy_state_mod;
	}
	if((bits & cb_flag::po_transfer_provinces) != 0) {
		total += state.defines.infamy_transfer_provinces * infamy_state_mod;
	}

	return total * state.world.cb_type_get_badboy_factor(t);
}

float truce_break_cb_prestige_cost(sys::state& state, dcon::cb_type_id t) {
	float total = 0.0f;
	auto bits = state.world.cb_type_get_type_bits(t);

	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		total += state.defines.breaktruce_prestige_clear_union_sphere;
	}
	if((bits & cb_flag::po_gunboat) != 0) {
		total += state.defines.breaktruce_prestige_gunboat;
	}
	if((bits & cb_flag::po_annex) != 0) {
		total += state.defines.breaktruce_prestige_annex;
	}
	if((bits & cb_flag::po_demand_state) != 0) {
		total += state.defines.breaktruce_prestige_demand_state;
	}
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		total += state.defines.breaktruce_prestige_add_to_sphere;
	}
	if((bits & cb_flag::po_disarmament) != 0) {
		total += state.defines.breaktruce_prestige_disarmament;
	}
	if((bits & cb_flag::po_reparations) != 0) {
		total += state.defines.breaktruce_prestige_reparations;
	}
	if((bits & cb_flag::po_transfer_provinces) != 0) {
		total += state.defines.breaktruce_prestige_transfer_provinces;
	}
	if((bits & cb_flag::po_remove_prestige) != 0) {
		total += state.defines.breaktruce_prestige_prestige;
	}
	if((bits & cb_flag::po_make_puppet) != 0) {
		total += state.defines.breaktruce_prestige_make_puppet;
	}
	if((bits & cb_flag::po_make_substate) != 0) {
		total += state.defines.breaktruce_prestige_make_substate;
	}
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		total += state.defines.breaktruce_prestige_unequal_treaty;
	}
	if((bits & cb_flag::po_release_puppet) != 0) {
		total += state.defines.breaktruce_prestige_release_puppet;
	}
	if((bits & cb_flag::po_status_quo) != 0) {
		total += state.defines.breaktruce_prestige_status_quo;
	}
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		total += state.defines.breaktruce_prestige_install_communist_gov_type;
	}
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		total += state.defines.breaktruce_prestige_uninstall_communist_gov_type;
	}
	if((bits & cb_flag::po_remove_cores) != 0) {
		total += state.defines.breaktruce_prestige_remove_cores;
	}
	if((bits & cb_flag::po_colony) != 0) {
		total += state.defines.breaktruce_prestige_colony;
	}
	if((bits & cb_flag::po_destroy_forts) != 0) {
		total += state.defines.breaktruce_prestige_destroy_forts;
	}
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		total += state.defines.breaktruce_prestige_destroy_naval_bases;
	}

	return total * state.world.cb_type_get_break_truce_prestige_factor(t);
}
float truce_break_cb_militancy(sys::state& state, dcon::cb_type_id t) {
	float total = 0.0f;
	auto bits = state.world.cb_type_get_type_bits(t);

	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		total += state.defines.breaktruce_militancy_clear_union_sphere;
	}
	if((bits & cb_flag::po_gunboat) != 0) {
		total += state.defines.breaktruce_militancy_gunboat;
	}
	if((bits & cb_flag::po_annex) != 0) {
		total += state.defines.breaktruce_militancy_annex;
	}
	if((bits & cb_flag::po_demand_state) != 0) {
		total += state.defines.breaktruce_militancy_demand_state;
	}
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		total += state.defines.breaktruce_militancy_add_to_sphere;
	}
	if((bits & cb_flag::po_disarmament) != 0) {
		total += state.defines.breaktruce_militancy_disarmament;
	}
	if((bits & cb_flag::po_reparations) != 0) {
		total += state.defines.breaktruce_militancy_reparations;
	}
	if((bits & cb_flag::po_transfer_provinces) != 0) {
		total += state.defines.breaktruce_militancy_transfer_provinces;
	}
	if((bits & cb_flag::po_remove_prestige) != 0) {
		total += state.defines.breaktruce_militancy_prestige;
	}
	if((bits & cb_flag::po_make_puppet) != 0) {
		total += state.defines.breaktruce_militancy_make_puppet;
	}
	if((bits & cb_flag::po_make_substate) != 0) {
		total += state.defines.breaktruce_militancy_make_substate;
	}
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		total += state.defines.breaktruce_militancy_unequal_treaty;
	}
	if((bits & cb_flag::po_release_puppet) != 0) {
		total += state.defines.breaktruce_militancy_release_puppet;
	}
	if((bits & cb_flag::po_status_quo) != 0) {
		total += state.defines.breaktruce_militancy_status_quo;
	}
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		total += state.defines.breaktruce_militancy_install_communist_gov_type;
	}
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		total += state.defines.breaktruce_militancy_uninstall_communist_gov_type;
	}
	if((bits & cb_flag::po_remove_cores) != 0) {
		total += state.defines.breaktruce_militancy_remove_cores;
	}
	if((bits & cb_flag::po_colony) != 0) {
		total += state.defines.breaktruce_militancy_colony;
	}
	if((bits & cb_flag::po_destroy_forts) != 0) {
		total += state.defines.breaktruce_militancy_destroy_forts;
	}
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		total += state.defines.breaktruce_militancy_destroy_naval_bases;
	}

	return total * state.world.cb_type_get_break_truce_militancy_factor(t);
}
float truce_break_cb_infamy(sys::state& state, dcon::cb_type_id t, dcon::nation_id target, dcon::state_definition_id cb_state) {
	float total = 0.0f;
	auto bits = state.world.cb_type_get_type_bits(t);

	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		total += state.defines.breaktruce_infamy_clear_union_sphere * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_gunboat) != 0) {
		total += state.defines.breaktruce_infamy_gunboat * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_annex) != 0) {
		total += state.defines.breaktruce_infamy_annex * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_demand_state) != 0) {
		total += state.defines.breaktruce_infamy_demand_state * cb_infamy_state_modifier(state, target, cb_state);
	}
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		total += state.defines.breaktruce_infamy_add_to_sphere * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_disarmament) != 0) {
		total += state.defines.breaktruce_infamy_disarmament * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_reparations) != 0) {
		total += state.defines.breaktruce_infamy_reparations * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_transfer_provinces) != 0) {
		total += state.defines.breaktruce_infamy_transfer_provinces * cb_infamy_state_modifier(state, target, cb_state);
	}
	if((bits & cb_flag::po_remove_prestige) != 0) {
		total += state.defines.breaktruce_infamy_prestige;
	}
	if((bits & cb_flag::po_make_puppet) != 0) {
		total += state.defines.breaktruce_infamy_make_puppet * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_make_substate) != 0) {
		total += state.defines.breaktruce_infamy_make_substate * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		total += state.defines.breaktruce_infamy_unequal_treaty * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_release_puppet) != 0) {
		total += state.defines.breaktruce_infamy_release_puppet * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_status_quo) != 0) {
		total += state.defines.breaktruce_infamy_status_quo;
	}
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		total += state.defines.breaktruce_infamy_install_communist_gov_type * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		total += state.defines.breaktruce_infamy_uninstall_communist_gov_type * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_remove_cores) != 0) {
		total += state.defines.breaktruce_infamy_remove_cores * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_colony) != 0) {
		total += state.defines.breaktruce_infamy_colony * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_destroy_forts) != 0) {
		total += state.defines.breaktruce_infamy_destroy_forts * cb_infamy_country_modifier(state, target);
	}
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		total += state.defines.breaktruce_infamy_destroy_naval_bases * cb_infamy_country_modifier(state, target);
	}

	return total * state.world.cb_type_get_break_truce_infamy_factor(t);
}

// US101AC4 Calculate victory points that a province P is worth in the nation N. Used for warscore, occupation rate.
// This logic is duplicated in province_victory_points_text UI component
int32_t province_point_cost(sys::state& state, dcon::province_id p, dcon::nation_id n) {
	/*
	All provinces have a base value of 1.
	For non colonial provinces: each level of naval base increases its value by 1.
	Every fort level increases its value by 1.
	If it is a state capital, its value increases by 1 for every factory in the state (factory level does not matter).
	This value is the doubled for non-overseas provinces where the owner has a core.
	It is then tripled for the nation's capital province.
	*/
	
	// colonial provinces don't have a say in these matters
	int32_t total = 1;
	if(state.world.province_get_is_colonial(p)) {
		total = 0;
	}
	if(!state.world.province_get_is_colonial(p)) {
		total += state.world.province_get_building_level(p, uint8_t(economy::province_building_type::naval_base));
	}
	auto fac_range = state.world.province_get_factory_location(p);
	total += int32_t(fac_range.end() - fac_range.begin());
	total += state.world.province_get_building_level(p, uint8_t(economy::province_building_type::fort));

	auto owner_cap = state.world.nation_get_capital(n);
	auto overseas = (state.world.province_get_continent(p) != state.world.province_get_continent(owner_cap)) &&
		(state.world.province_get_connected_region_id(p) != state.world.province_get_connected_region_id(owner_cap));

	if(overseas) {
		total = 0;
	}
	if(state.world.nation_get_capital(n) == p) {
		total += 1;
		total *= 3;
	}
	return total;
}

int32_t peace_cost(sys::state& state, dcon::war_id war, dcon::cb_type_id wargoal, dcon::nation_id from, dcon::nation_id target,
		dcon::nation_id secondary_nation, dcon::state_definition_id wargoal_state, dcon::national_identity_id wargoal_tag) {

	/*
	Each war goal has a value that determines how much it is worth in a peace offer (and peace offers are capped at 100 points of
	war goals). Great war obligatory war goals cost 0. Then we iterate over the po tags and sum up the peace cost for each. Some
	tags have a fixed cost in the defines, such as define:PEACE_COST_RELEASE_PUPPET. For anything that conquers provinces directly
	(ex: demand state), each province is worth its value relative to the total cost of provinces owned by the target (see below)
	x 2.8. For po_clear_union_sphere, the cost is defines:PEACE_COST_CLEAR_UNION_SPHERE x the number of nations that will be
	affected. If the war is a great war, this cost is multiplied by defines:GW_WARSCORE_COST_MOD. If it is a great war, world wars
	are enabled, and the war score is at least defines:GW_WARSCORE_2_THRESHOLD, the cost is multiplied by
	defines:GW_WARSCORE_COST_MOD_2 instead. The peace cost of a single war goal is capped at 100.0.
	*/

	float total = 0.0f;
	auto bits = state.world.cb_type_get_type_bits(wargoal);

	if((bits & cb_flag::great_war_obligatory) != 0) {
		return 0;
	}

	if((bits & cb_flag::po_gunboat) != 0) {
		total += state.defines.peace_cost_gunboat;
	}
	if((bits & cb_flag::po_annex) != 0) {
		total += state.defines.peace_cost_annex;
	}
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		total += state.defines.peace_cost_add_to_sphere;
	}
	if((bits & cb_flag::po_disarmament) != 0) {
		total += state.defines.peace_cost_disarmament;
	}
	if((bits & cb_flag::po_reparations) != 0) {
		total += state.defines.peace_cost_reparations;
	}
	if((bits & cb_flag::po_remove_prestige) != 0) {
		total += state.defines.peace_cost_prestige;
	}
	if((bits & cb_flag::po_make_puppet) != 0) {
		total += state.defines.peace_cost_make_puppet;
	}
	if((bits & cb_flag::po_make_substate) != 0) {
		total += state.defines.peace_cost_make_substate;
	}
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		total += state.defines.peace_cost_unequal_treaty;
	}
	if((bits & cb_flag::po_release_puppet) != 0) {
		total += state.defines.peace_cost_release_puppet;
	}
	if((bits & cb_flag::po_status_quo) != 0) {
		total += state.defines.peace_cost_status_quo;
	}
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		total += state.defines.peace_cost_install_communist_gov_type;
	}
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		total += state.defines.peace_cost_uninstall_communist_gov_type;
	}
	if((bits & cb_flag::po_remove_cores) != 0) {
		total += state.defines.peace_cost_remove_cores;
	}
	if((bits & cb_flag::po_colony) != 0) {
		total += state.defines.peace_cost_colony;
	}
	if((bits & cb_flag::po_destroy_forts) != 0) {
		total += state.defines.peace_cost_destroy_forts;
	}
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		total += state.defines.peace_cost_destroy_naval_bases;
	}

	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		auto from_group = state.world.nation_get_primary_culture(from).get_group_from_culture_group_membership();
		for(auto target_sphere : state.world.nation_get_gp_relationship_as_great_power(target)) {
			if((target_sphere.get_status() & nations::influence::level_mask) == nations::influence::level_in_sphere &&
					target_sphere.get_influence_target().get_primary_culture().get_group_from_culture_group_membership() == from_group) {

				total += state.defines.peace_cost_clear_union_sphere;
			}
		}
	}
	if((bits & (cb_flag::po_transfer_provinces | cb_flag::po_demand_state)) != 0) {
		int32_t sum_target_prov_values = 0;
		for(auto prv : state.world.nation_get_province_ownership(target)) {
			sum_target_prov_values += province_point_cost(state, prv.get_province(), target);
		}
		auto secondary = secondary_nation ? secondary_nation : state.world.national_identity_get_nation_from_identity_holder(wargoal_tag);
		bool is_lib = (bits & cb_flag::po_transfer_provinces) != 0;

		if(sum_target_prov_values > 0) {
			if(auto allowed_states = state.world.cb_type_get_allowed_states(wargoal); allowed_states && (bits & cb_flag::all_allowed_states) != 0) {
				for(auto si : state.world.nation_get_state_ownership(target)) {
					if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(from),
						is_lib ? trigger::to_generic(secondary) : trigger::to_generic(from))) {

						province::for_each_province_in_state_instance(state, si.get_state(), [&](dcon::province_id tprov) {
							total += 280.0f * float(province_point_cost(state, tprov, target)) / float(sum_target_prov_values);
						});
					}
				}
			} else {
				for(auto tprov : state.world.state_definition_get_abstract_state_membership(wargoal_state)) {
					if(tprov.get_province().get_nation_from_province_ownership() == target)
						total += 280.0f * float(province_point_cost(state, tprov.get_province(), target)) / float(sum_target_prov_values);
				}
			}
		}
	}

	if(state.world.war_get_is_great(war)) {
		bool is_attacker = false;
		for(auto par : state.world.war_get_war_participant(war)) {
			if(par.get_nation() == from) {
				is_attacker = par.get_is_attacker();
				break;
			}
		}
		if(state.military_definitions.world_wars_enabled &&
				((is_attacker && primary_warscore(state, war) >= state.defines.gw_warscore_2_threshold) ||
					(!is_attacker && primary_warscore(state, war) <= -state.defines.gw_warscore_2_threshold))) {
			total *= state.defines.gw_warscore_cost_mod_2;
		} else {
			total *= state.defines.gw_warscore_cost_mod;
		}
	}

	return std::min(int32_t(total * state.world.cb_type_get_peace_cost_factor(wargoal)), 100);
}

int32_t cost_of_peace_offer(sys::state& state, dcon::peace_offer_id offer) {
	auto war = state.world.peace_offer_get_war_from_war_settlement(offer);
	int32_t total = 0;
	for(auto wg : state.world.peace_offer_get_peace_offer_item(offer)) {
		total += peace_cost(state, war, wg.get_wargoal().get_type(), wg.get_wargoal().get_added_by(),
				wg.get_wargoal().get_target_nation(), wg.get_wargoal().get_secondary_nation(), wg.get_wargoal().get_associated_state(),
				wg.get_wargoal().get_associated_tag());
	}
	return total;
}
int32_t peace_offer_truce_months(sys::state& state, dcon::peace_offer_id offer) {
	int32_t max_months = 0;
	for(auto wg : state.world.peace_offer_get_peace_offer_item(offer)) {
		max_months = std::max(max_months, int32_t(wg.get_wargoal().get_type().get_truce_months()));
	}
	return max_months + int32_t(state.defines.base_truce_months);
}
int32_t attacker_peace_cost(sys::state& state, dcon::war_id war) {
	int32_t total = 0;
	for(auto wg : state.world.war_get_wargoals_attached(war)) {
		if(is_attacker(state, war, wg.get_wargoal().get_added_by())) {
			total += peace_cost(state, war, wg.get_wargoal().get_type(), wg.get_wargoal().get_added_by(),
					wg.get_wargoal().get_target_nation(), wg.get_wargoal().get_secondary_nation(), wg.get_wargoal().get_associated_state(),
					wg.get_wargoal().get_associated_tag());
		}
	}
	return total;
}
int32_t defender_peace_cost(sys::state& state, dcon::war_id war) {
	int32_t total = 0;
	for(auto wg : state.world.war_get_wargoals_attached(war)) {
		if(!is_attacker(state, war, wg.get_wargoal().get_added_by())) {
			total += peace_cost(state, war, wg.get_wargoal().get_type(), wg.get_wargoal().get_added_by(),
					wg.get_wargoal().get_target_nation(), wg.get_wargoal().get_secondary_nation(), wg.get_wargoal().get_associated_state(),
					wg.get_wargoal().get_associated_tag());
		}
	}
	return total;
}

float successful_cb_prestige(sys::state& state, dcon::cb_type_id t, dcon::nation_id actor) {
	float total = 0.0f;
	auto bits = state.world.cb_type_get_type_bits(t);
	float actor_prestige = nations::prestige_score(state, actor);

	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		total += std::max(state.defines.prestige_clear_union_sphere * actor_prestige, state.defines.prestige_clear_union_sphere_base);
	}
	if((bits & cb_flag::po_gunboat) != 0) {
		total += std::max(state.defines.prestige_gunboat * actor_prestige, state.defines.prestige_gunboat_base);
	}
	if((bits & cb_flag::po_annex) != 0) {
		total += std::max(state.defines.prestige_annex * actor_prestige, state.defines.prestige_annex_base);
	}
	if((bits & cb_flag::po_demand_state) != 0) {
		total += std::max(state.defines.prestige_demand_state * actor_prestige, state.defines.prestige_demand_state_base);
	}
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		total += std::max(state.defines.prestige_add_to_sphere * actor_prestige, state.defines.prestige_add_to_sphere_base);
	}
	if((bits & cb_flag::po_disarmament) != 0) {
		total += std::max(state.defines.prestige_disarmament * actor_prestige, state.defines.prestige_disarmament_base);
	}
	if((bits & cb_flag::po_reparations) != 0) {
		total += std::max(state.defines.prestige_reparations * actor_prestige, state.defines.prestige_reparations_base);
	}
	if((bits & cb_flag::po_transfer_provinces) != 0) {
		total += std::max(state.defines.prestige_transfer_provinces * actor_prestige, state.defines.prestige_transfer_provinces_base);
	}
	if((bits & cb_flag::po_remove_prestige) != 0) {
		total += std::max(state.defines.prestige_prestige * actor_prestige, state.defines.prestige_prestige_base);
	}
	if((bits & cb_flag::po_make_puppet) != 0) {
		total += std::max(state.defines.prestige_make_puppet * actor_prestige, state.defines.prestige_make_puppet_base);
	}
	if((bits & cb_flag::po_make_substate) != 0) {
		total += std::max(state.defines.prestige_make_substate * actor_prestige, state.defines.prestige_make_substate);
	}
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		total += std::max(state.defines.prestige_unequal_treaty * actor_prestige, state.defines.prestige_unequal_treaty);
	}
	if((bits & cb_flag::po_release_puppet) != 0) {
		total += std::max(state.defines.prestige_release_puppet * actor_prestige, state.defines.prestige_release_puppet_base);
	}
	if((bits & cb_flag::po_status_quo) != 0) {
		total += std::max(state.defines.prestige_status_quo * actor_prestige, state.defines.prestige_status_quo_base);
	}
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		total += std::max(state.defines.prestige_install_communist_gov_type * actor_prestige,
				state.defines.prestige_install_communist_gov_type_base);
	}
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		total += std::max(state.defines.prestige_uninstall_communist_gov_type * actor_prestige,
				state.defines.prestige_uninstall_communist_gov_type_base);
	}
	if((bits & cb_flag::po_remove_cores) != 0) {
		total += std::max(state.defines.prestige_remove_cores * actor_prestige, state.defines.prestige_remove_cores_base);
	}
	if((bits & cb_flag::po_colony) != 0) {
		total += std::max(state.defines.prestige_colony * actor_prestige, state.defines.prestige_colony_base);
	}
	if((bits & cb_flag::po_destroy_forts) != 0) {
		total += std::max(state.defines.prestige_destroy_forts * actor_prestige, state.defines.prestige_destroy_forts_base);
	}
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		total +=
			std::max(state.defines.prestige_destroy_naval_bases * actor_prestige, state.defines.prestige_destroy_naval_bases_base);
	}

	return total * state.world.cb_type_get_prestige_factor(t);
}

float crisis_cb_addition_infamy_cost(sys::state& state, dcon::cb_type_id type, dcon::nation_id from, dcon::nation_id target, dcon::state_definition_id cb_state) {
	if((state.world.cb_type_get_type_bits(type) & (military::cb_flag::is_not_constructing_cb)) != 0) {
		// not a constructible CB
		return 0.0f;
	}

	// Always available CBs cost zero infamy
	if((state.world.cb_type_get_type_bits(type) & military::cb_flag::always) != 0 && state.defines.alice_always_available_cbs_zero_infamy != 0.f) {
		return 0.0f;
	}

	return cb_infamy(state, type, target, cb_state) * state.defines.crisis_wargoal_infamy_mult;
}
float cb_addition_infamy_cost(sys::state& state, dcon::war_id war, dcon::cb_type_id type, dcon::nation_id from,
		dcon::nation_id target, dcon::state_definition_id cb_state) {
	if((state.world.cb_type_get_type_bits(type) & (military::cb_flag::is_not_constructing_cb)) != 0) {
		// not a constructible CB
		return 0.0f;
	}

	// Always available CBs cost zero infamy
	if((state.world.cb_type_get_type_bits(type) & military::cb_flag::always) != 0 && state.defines.alice_always_available_cbs_zero_infamy != 0.f) {
		return 0.0f;
	}

	auto other_cbs = state.world.nation_get_available_cbs(from);
	for(auto& cb : other_cbs) {
		if(cb.target == target && cb.cb_type == type && cb_conditions_satisfied(state, from, target, cb.cb_type))
			return 0.0f;
	}

	if(state.world.war_get_is_great(war))
		return cb_infamy(state, type, target, cb_state) * state.defines.gw_justify_cb_badboy_impact;
	else
		return cb_infamy(state, type, target, cb_state);
}

float war_declaration_infamy_cost(sys::state& state, dcon::cb_type_id type, dcon::nation_id from,
		dcon::nation_id target, dcon::state_definition_id cb_state) {
	if((state.world.cb_type_get_type_bits(type) & (military::cb_flag::is_not_constructing_cb)) != 0) {
		// not a constructible CB
		return 0.0f;
	}

	// Always available CBs cost zero infamy
	if((state.world.cb_type_get_type_bits(type) & military::cb_flag::always) != 0 && state.defines.alice_always_available_cbs_zero_infamy != 0.f) {
		return 0.0f;
	}

	auto other_cbs = state.world.nation_get_available_cbs(from);
	for(auto& cb : other_cbs) {
		if(cb.target == target && cb.cb_type == type && cb_conditions_satisfied(state, from, target, cb.cb_type))
			return 0.0f;
	}

	return cb_infamy(state, type, target, cb_state);
}

bool cb_requires_selection_of_a_valid_nation(sys::state const& state, dcon::cb_type_id t) {
	auto allowed_nation = state.world.cb_type_get_allowed_countries(t);
	return bool(allowed_nation);
}
bool cb_requires_selection_of_a_liberatable_tag(sys::state const& state, dcon::cb_type_id t) {
	auto bits = state.world.cb_type_get_type_bits(t);
	return (bits & (cb_flag::po_transfer_provinces)) != 0;
}
bool cb_requires_selection_of_a_state(sys::state const& state, dcon::cb_type_id t) {
	auto bits = state.world.cb_type_get_type_bits(t);
	return (bits & (cb_flag::po_demand_state | cb_flag::po_transfer_provinces | cb_flag::po_destroy_naval_bases | cb_flag::po_destroy_forts)) != 0
		&& (bits & cb_flag::all_allowed_states) == 0;
}

void execute_cb_discovery(sys::state& state, dcon::nation_id n) {
	/*
	 If discovered, the fabricating country gains the infamy for that war goal x the fraction of fabrication remaining. If
	 discovered relations between the two nations are changed by define:ON_CB_DETECTED_RELATION_CHANGE. If discovered, any states
	 with a flashpoint in the target nation will have their tension increase by define:TENSION_ON_CB_DISCOVERED
	*/
	auto infamy = cb_infamy(state, state.world.nation_get_constructing_cb_type(n), state.world.nation_get_constructing_cb_target(n), state.world.nation_get_constructing_cb_target_state(n));
	auto adj_infamy = std::max(0.0f, ((100.0f - state.world.nation_get_constructing_cb_progress(n)) / 100.0f) * infamy);
	state.world.nation_set_infamy(n, state.world.nation_get_infamy(n) + adj_infamy);

	auto target = state.world.nation_get_constructing_cb_target(n);

	nations::adjust_relationship(state, n, target, state.defines.on_cb_detected_relation_change);

	for(auto si : state.world.nation_get_state_ownership(target)) {
		if(si.get_state().get_flashpoint_tag()) {
			si.get_state().set_flashpoint_tension(
					std::min(100.0f, si.get_state().get_flashpoint_tension() + state.defines.tension_on_cb_discovered));
		}
	}

	notification::post(state, notification::message{
		[n, target, adj_infamy](sys::state& state, text::layout_base& contents) {
			if(n == state.local_player_nation) {
				text::add_line(state, contents, "msg_fab_discovered_1", text::variable_type::x, text::fp_one_place{ adj_infamy });
			} else {
				text::add_line(state, contents, "msg_fab_discovered_2", text::variable_type::x, n, text::variable_type::y, target);
			}
		},
		"msg_fab_discovered_title",
		n, target, dcon::nation_id{},
		sys::message_base_type::cb_detected,
		dcon::province_id{ }
	});
}

bool leader_is_in_combat(sys::state& state, dcon::leader_id l) {
	auto army = state.world.leader_get_army_from_army_leadership(l);
	if(state.world.army_get_battle_from_army_battle_participation(army))
		return true;
	auto navy = state.world.leader_get_navy_from_navy_leadership(l);
	if(state.world.navy_get_battle_from_navy_battle_participation(navy))
		return true;
	return false;
}

dcon::leader_id make_new_leader(sys::state& state, dcon::nation_id n, bool is_general) {
	auto l = fatten(state.world, state.world.create_leader());
	l.set_is_admiral(!is_general);

	uint32_t seed_base = (uint32_t(n.index()) << 6) ^ uint32_t(l.id.index());

	auto num_personalities = uint32_t(state.military_definitions.first_background_trait.index() - 1);
	auto num_backgrounds = uint32_t((state.world.leader_trait_size() - num_personalities) - 2);

	auto trait_pair = rng::get_random_pair(state, seed_base);

	l.set_personality(dcon::leader_trait_id{ dcon::leader_trait_id::value_base_t(1 + rng::reduce(uint32_t(trait_pair.high), num_personalities)) });
	l.set_background(dcon::leader_trait_id{ dcon::leader_trait_id::value_base_t(state.military_definitions.first_background_trait.index() + 1 + rng::reduce(uint32_t(trait_pair.low), num_backgrounds)) });

	auto names_pair = rng::get_random_pair(state, seed_base + 1);

	auto names = state.world.culture_get_last_names(state.world.nation_get_primary_culture(n));
	if(names.size() > 0) {
		l.set_name(names.at(rng::reduce(uint32_t(names_pair.high), names.size())));
	}

	l.set_since(state.current_date);

	/* defines:LEADER_MAX_RANDOM_PRESTIGE */
	float r_factor = float(rng::reduce(uint32_t(rng::get_random(state, seed_base + 1)), 100)) / 100.f;
	l.set_prestige(r_factor * state.defines.leader_max_random_prestige);

	state.world.try_create_leader_loyalty(n, l);

	state.world.nation_get_leadership_points(n) -= state.defines.leader_recruit_cost;

	return l;
}

void kill_leader(sys::state& state, dcon::leader_id l) {
	/*
	the player only gets leader death messages if the leader is currently assigned to an army or navy (assuming the message
	setting for it is turned on).
	*/
	if(state.world.leader_get_nation_from_leader_loyalty(l) == state.local_player_nation) {
		if(state.world.leader_get_army_from_army_leadership(l) || state.world.leader_get_navy_from_navy_leadership(l)) {
			dcon::nation_id n = state.local_player_nation;

			auto is_admiral = state.world.leader_get_is_admiral(l);
			auto location = is_admiral ? state.world.navy_get_location_from_navy_location(state.world.leader_get_navy_from_navy_leadership(l)) : state.world.army_get_location_from_army_location(state.world.leader_get_army_from_army_leadership(l));
			auto name = state.world.leader_get_name(l);

			notification::post(state, notification::message{
				[is_admiral, location, name](sys::state& state, text::layout_base& contents) {
					if(is_admiral)
						text::add_line(state, contents, "msg_leader_died_2", text::variable_type::x, state.to_string_view(name), text::variable_type::y, location);
					else
						text::add_line(state, contents, "msg_leader_died_1", text::variable_type::x, state.to_string_view(name), text::variable_type::y, location);
				},
				"msg_leader_died_title",
				n, dcon::nation_id{}, dcon::nation_id{},
				sys::message_base_type::leader_dies,
				dcon::province_id{ }
			});
		}
	}

	state.world.delete_leader(l);
}

struct leader_counts {
	int32_t admirals = 0;
	int32_t generals = 0;
};

leader_counts count_leaders(sys::state& state, dcon::nation_id n) {
	leader_counts result{};
	for(auto l : state.world.nation_get_leader_loyalty(n)) {
		if(l.get_leader().get_is_admiral())
			++result.admirals;
		else
			++result.generals;
	}
	return result;
}
int32_t count_armies(sys::state& state, dcon::nation_id n) {
	auto x = state.world.nation_get_army_control(n);
	return int32_t(x.end() - x.begin());
}
int32_t count_navies(sys::state& state, dcon::nation_id n) {
	auto x = state.world.nation_get_navy_control(n);
	return int32_t(x.end() - x.begin());
}

float calculate_monthly_leadership_points(sys::state& state, dcon::nation_id n) {
	if(state.world.nation_get_owned_province_count(n) == 0) {
		return 0.f;
	}
	// % of officers in the population
	auto optimum_officers = state.world.pop_type_get_research_optimum(state.culture_definitions.officers);
	auto ofrac = state.world.nation_get_demographics(n, demographics::to_key(state, state.culture_definitions.officers)) / state.world.nation_get_demographics(n, demographics::total);
	// How much leadership these officers generate PRE national modifiers
	// officer_leadership_points is `leadership = 3` from poptypes/officers.txt
	auto omod = std::min(1.0f, ofrac / optimum_officers) * float(state.culture_definitions.officer_leadership_points) / state.defines.alice_leadership_generation_divisor;
	// Calculate national modifiers
	auto nmod = (state.world.nation_get_modifier_values(n, sys::national_mod_offsets::leadership_modifier) + 1.0f) *
		state.world.nation_get_modifier_values(n, sys::national_mod_offsets::leadership);

	return state.world.nation_get_leadership_points(n) + omod + nmod;
}

void monthly_leaders_update(sys::state& state) {
	/*
	- A nation gets ((number-of-officers / total-population) / officer-optimum)^1 x officer-leadership-amount +
	national-modifier-to-leadership x (national-modifier-to-leadership-modifier + 1) leadership points per month.
	*/

	state.world.execute_serial_over_nation(
			[&, optimum_officers = state.world.pop_type_get_research_optimum(state.culture_definitions.officers)](auto ids) {
				// % of officers in the population
				auto ofrac = state.world.nation_get_demographics(ids, demographics::to_key(state, state.culture_definitions.officers)) /
					ve::max(state.world.nation_get_demographics(ids, demographics::total), 1.0f);
				// How much leadership these officers generate PRE national modifiers
				// officer_leadership_points is `leadership = 3` from poptypes/officers.txt
				auto omod = ve::min(1.0f, ofrac / optimum_officers) * float(state.culture_definitions.officer_leadership_points) / state.defines.alice_leadership_generation_divisor;
				// Calculate national modifiers
				auto nmod = (state.world.nation_get_modifier_values(ids, sys::national_mod_offsets::leadership_modifier) + 1.0f) *
					state.world.nation_get_modifier_values(ids, sys::national_mod_offsets::leadership);

				state.world.nation_set_leadership_points(ids, ve::select(state.world.nation_get_owned_province_count(ids) != 0, state.world.nation_get_leadership_points(ids) + omod + nmod, 0.0f));
			});

	for(auto n : state.world.in_nation) {
		if(n.get_leadership_points() > state.defines.leader_recruit_cost * 3.0f && state.defines.alice_auto_hire_generals > 0.f) {
			// automatically make new leader
			auto new_l = [&]() {
				auto existing_leaders = count_leaders(state, n);
				auto army_count = count_armies(state, n);
				auto navy_count = count_navies(state, n);
				if(existing_leaders.generals < army_count) {
					return make_new_leader(state, n, true);
				} else if(existing_leaders.admirals < navy_count) {
					return make_new_leader(state, n, false);
				} else {
					auto too_many_generals =
						(existing_leaders.admirals > 0 && navy_count > 0)
						? float(existing_leaders.generals + 1) / float(existing_leaders.admirals + 1) > float(army_count + 1) / float(navy_count + 1)
						: false;
					return make_new_leader(state, n, !too_many_generals);
				}
				}();
			if(state.world.leader_get_is_admiral(new_l)) {
				for(auto v : state.world.nation_get_navy_control(n)) {
					if(!v.get_navy().get_admiral_from_navy_leadership()) {
						state.world.try_create_navy_leadership(v.get_navy(), new_l);
						break;
					}
				}
			} else {
				for(auto a : state.world.nation_get_army_control(n)) {
					if(!a.get_army().get_general_from_army_leadership()) {
						state.world.try_create_army_leadership(a.get_army(), new_l);
						break;
					}
				}
			}
		}
	}
}
void daily_leaders_update(sys::state& state) {
	/*
	Leaders who are both less than 26 years old and not in combat have no chance of death. Otherwise, we take the age of the
	leader and divide by define:LEADER_AGE_DEATH_FACTOR. Then we multiply that result by 2 if the leader is currently in combat.
	That is then the leader's current chance of death out of ... my notes say 11,000 here.
	*/

	for(uint32_t i = state.world.leader_size(); i-- > 0;) {
		dcon::leader_id l{ dcon::leader_id::value_base_t(i) };
		if(!state.world.leader_is_valid(l))
			continue;

		auto age_in_days = state.current_date.to_raw_value() - state.world.leader_get_since(l).to_raw_value();
		if(age_in_days > 365 * 26) { // assume leaders are created at age 20; no death chance prior to 46
			float age_in_years = float(age_in_days) / 365.0f;
			float death_chance =
				(age_in_years * (leader_is_in_combat(state, l) ? 2.0f : 1.0f) / state.defines.leader_age_death_factor) / 11000.0f;

			/*
			float live_chance = 1.0f - death_chance;
			float live_chance_2 = live_chance * live_chance;
			float live_chance_4 = live_chance_2 * live_chance_2;
			float live_chance_8 = live_chance_4 * live_chance_4;
			float live_chance_16 = live_chance_8 * live_chance_8;
			float live_chance_32 = live_chance_16 * live_chance_16;

			float monthly_chance = 1.0f - (live_chance_32 / live_chance_2);
			*/

			auto int_chance = uint32_t(death_chance * float(0xFFFFFFFF));
			auto rvalue = uint32_t(rng::get_random(state, uint32_t(l.index())) & 0xFFFFFFFF);

			if(rvalue < int_chance)
				kill_leader(state, l);
		}
	}
}

bool has_truce_with(sys::state& state, dcon::nation_id attacker, dcon::nation_id target) {
	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(target, attacker);
	if(rel) {
		auto truce_ends = state.world.diplomatic_relation_get_truce_until(rel);
		if(truce_ends && state.current_date < truce_ends)
			return true;
	}
	return false;
}

sys::date truce_end_date(sys::state& state, dcon::nation_id attacker, dcon::nation_id target) {
	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(target, attacker);
	if(rel) {
		auto truce_ends = state.world.diplomatic_relation_get_truce_until(rel);
		if(truce_ends)
			return truce_ends;
	}
	return sys::date{};
}

dcon::regiment_id create_new_regiment(sys::state& state, dcon::nation_id n, dcon::unit_type_id t) {
	auto reg = fatten(state.world, state.world.create_regiment());
	reg.set_type(t);
	// TODO make name
	auto exp = state.world.nation_get_modifier_values(n, sys::national_mod_offsets::land_unit_start_experience) / 100.f;
	exp += state.world.nation_get_modifier_values(n, sys::national_mod_offsets::regular_experience_level) / 100.f;
	reg.set_experience(std::clamp(exp, 0.f, 1.f));
	reg.set_strength(1.f);
	reg.set_org(1.f);
	return reg.id;
}
dcon::ship_id create_new_ship(sys::state& state, dcon::nation_id n, dcon::unit_type_id t) {
	auto shp = fatten(state.world, state.world.create_ship());
	shp.set_type(t);
	// TODO make name
	auto exp = state.world.nation_get_modifier_values(n, sys::national_mod_offsets::naval_unit_start_experience) / 100.f;
	exp += state.world.nation_get_modifier_values(n, sys::national_mod_offsets::regular_experience_level) / 100.f;
	shp.set_experience(std::clamp(exp, 0.f, 1.f));
	shp.set_strength(1.f);
	shp.set_org(1.f);
	return shp.id;
}

dcon::nation_id get_effective_unit_commander(const sys::state& state, dcon::army_id unit) {
	auto army_controller = state.world.army_get_controller_from_army_control(unit);
	auto potential_overlord = state.world.nation_get_overlord_as_subject(army_controller);
	if(bool(potential_overlord) && state.world.overlord_get_commanding_units(potential_overlord)) {
		return state.world.overlord_get_ruler(potential_overlord);
	}
	return army_controller;
}

dcon::nation_id get_effective_unit_commander(const sys::state& state, dcon::navy_id unit) {
	auto navy_controller = state.world.navy_get_controller_from_navy_control(unit);
	auto potential_overlord = state.world.nation_get_overlord_as_subject(navy_controller);
	if(bool(potential_overlord) && state.world.overlord_get_commanding_units(potential_overlord)) {
		return state.world.overlord_get_ruler(potential_overlord);
	}
	return navy_controller;
}

void give_military_access(sys::state& state, dcon::nation_id accessing_nation, dcon::nation_id target) {
	auto ur = state.world.get_unilateral_relationship_by_unilateral_pair(target, accessing_nation);
	if(!ur) {
		ur = state.world.force_create_unilateral_relationship(target, accessing_nation);
	}
	state.world.unilateral_relationship_set_military_access(ur, true);
	state.world.nation_set_has_military_access_from(target, accessing_nation, true);
	logistics::schedule_nation_supply_paths_update(state, accessing_nation); // Schedule supply route updates to all routes owned by the accessing nation
}
void remove_military_access(sys::state& state, dcon::nation_id accessing_nation, dcon::nation_id target) {
	auto ur = state.world.get_unilateral_relationship_by_unilateral_pair(target, accessing_nation);
	if(ur) {
		state.world.unilateral_relationship_set_military_access(ur, false);
		state.world.nation_set_has_military_access_from(target, accessing_nation, false);
	}
	// Schedule supply route updates in routes owned by the accessor, in provinces controlled by the target
	for(auto p : state.world.nation_get_province_control(target)) {
		auto prov = p.get_province();
		logistics::schedule_prov_specific_nation_supply_paths_update(state, prov, accessing_nation);
	}
}

void end_wars_between(sys::state& state, dcon::nation_id a, dcon::nation_id b) {
	dcon::war_id w = find_war_between(state, a, b);
	while(w) {
		military::remove_from_war(state, w, b, false);
		// cleanup_war(state, w, war_result::draw);
		w = find_war_between(state, a, b);
	}
}

void populate_war_text_subsitutions(sys::state& state, dcon::war_id w, text::substitution_map& sub) {
	auto war = fatten(state.world, w);

	dcon::nation_id primary_attacker = state.world.war_get_original_attacker(war);
	dcon::nation_id primary_defender = state.world.war_get_original_target(war);

	text::add_to_substitution_map(sub, text::variable_type::order, std::string_view(""));

	text::add_to_substitution_map(sub, text::variable_type::second, text::get_adjective(state, primary_defender));
	text::add_to_substitution_map(sub, text::variable_type::second_country, primary_defender);
	text::add_to_substitution_map(sub, text::variable_type::first, text::get_adjective(state, primary_attacker));
	text::add_to_substitution_map(sub, text::variable_type::third, war.get_over_tag());
	text::add_to_substitution_map(sub, text::variable_type::state, war.get_over_state());
	text::add_to_substitution_map(sub, text::variable_type::country_adj, state.world.national_identity_get_adjective(war.get_over_tag()));
}

void add_to_war(sys::state& state, dcon::war_id w, dcon::nation_id n, bool as_attacker, bool on_war_creation) {
	assert(n);
	if(state.world.nation_get_owned_province_count(n) == 0)
		return;

	// Sanity check: Must not already be at war with ANY of the participants of the war we are joining
	bool already_at_war = [&]() {
		for(auto par : state.world.war_get_war_participant(w)) {
			if (are_at_war(state, n, par.get_nation())) {
				return true;
			}
		}
		return false;
	}();
	if (already_at_war)
		return;

	state.trade_route_cached_values_out_of_date = true;

	auto participant = state.world.force_create_war_participant(w, n);
	state.world.war_participant_set_is_attacker(participant, as_attacker);
	state.world.nation_set_is_at_war(n, true);
	state.world.nation_set_disarmed_until(n, sys::date{});

	for(auto war_par : state.world.war_get_war_participant(w)) {
		// On opposite side as the joiner; set them to being at war and remove alliances/military access
		if(war_par.get_is_attacker() != as_attacker) {
			if (nations::are_allied(state, n, war_par.get_nation())) {
				nations::break_alliance(state, n, war_par.get_nation());
			}
			if (military::has_military_access_to(state, n, war_par.get_nation())) {
				remove_military_access(state, n, war_par.get_nation());
			}
			if (military::has_military_access_to(state, war_par.get_nation(), n)) {
				remove_military_access(state, war_par.get_nation(), n);
			}
			state.world.nation_set_is_at_war_with(war_par.get_nation(), n, true);
			state.world.nation_set_is_at_war_with(n, war_par.get_nation(), true);

		}
		//	On same side as the joiner, set them to being on the same side in a common war
		else {
			state.world.nation_set_is_on_same_side_in_war_with(war_par.get_nation(), n, true);
			state.world.nation_set_is_on_same_side_in_war_with(n, war_par.get_nation(), true);
		}
		// Regardless on which side they are, we are in a common war with them after joining
		state.world.nation_set_is_in_common_war_with(war_par.get_nation(), n, true);
		state.world.nation_set_is_in_common_war_with(n, war_par.get_nation(), true);
	}

	for(auto dep : state.world.nation_get_overlord_as_ruler(n)) {
		add_to_war(state, w, dep.get_subject(), as_attacker);
	}

	if(!as_attacker && state.world.nation_get_rank(state.world.war_get_primary_defender(w)) > state.world.nation_get_rank(n)) {
		state.world.war_set_primary_defender(w, n);
	}

	for(auto ul : state.world.nation_get_unilateral_relationship_as_source(n)) {
		if(ul.get_war_subsidies()) {
			auto role = get_role(state, w, ul.get_target());
			if(role != war_role::none) {
				if((as_attacker && role == war_role::defender) || (!as_attacker && role == war_role::attacker)) {
					ul.set_war_subsidies(false);

					notification::post(state, notification::message{
						[source = n, target = ul.get_target().id](sys::state& state, text::layout_base& contents) {
							text::add_line(state, contents, "msg_wsub_end_1", text::variable_type::x, source, text::variable_type::y, target);
						},
						"msg_wsub_end_title",
						n, ul.get_target().id, dcon::nation_id{},
						sys::message_base_type::war_subsidies_end,
						dcon::province_id{ }
					});
				}
			}
		}
	}
	for(auto ul : state.world.nation_get_unilateral_relationship_as_target(n)) {
		if(ul.get_war_subsidies()) {
			auto role = get_role(state, w, ul.get_source());
			if(role != war_role::none) {
				if((as_attacker && role == war_role::defender) || (!as_attacker && role == war_role::attacker)) {
					ul.set_war_subsidies(false);

					notification::post(state, notification::message{
						[source = ul.get_source().id, target = n](sys::state& state, text::layout_base& contents) {
							text::add_line(state, contents, "msg_wsub_end_1", text::variable_type::x, source, text::variable_type::y, target);
						},
						"msg_wsub_end_title",
						n, ul.get_target().id, dcon::nation_id{},
						sys::message_base_type::war_subsidies_end,
						dcon::province_id{ }
					});
				}
			}
		}
	}

	if(state.military_definitions.great_wars_enabled && !state.world.war_get_is_great(w)) {
		int32_t gp_attackers = 0;
		int32_t gp_defenders = 0;

		for(auto par : state.world.war_get_war_participant(w)) {
			if(nations::is_great_power(state, par.get_nation())) {
				if(par.get_is_attacker())
					++gp_attackers;
				else
					++gp_defenders;
			}
		}

		if(gp_attackers >= 2 && gp_defenders >= 2) {
			auto old_name = get_war_name(state, w);
			state.world.war_set_is_great(w, true);
			auto it = state.lookup_key(std::string_view{ "great_war_name" });
			if(it) {
				state.world.war_set_name(w, it);
			}

			notification::post(state, notification::message{
				[old_name, w](sys::state& state, text::layout_base& contents) {
					std::string new_war_name = get_war_name(state, w);
					text::add_line(state, contents, "msg_war_becomes_great_1", text::variable_type::x, std::string_view{old_name}, text::variable_type::y, std::string_view{new_war_name});
				},
				"msg_war_becomes_great_title",
				state.local_player_nation, dcon::nation_id{}, dcon::nation_id{},
				sys::message_base_type::war_becomes_great,
				dcon::province_id{ }
			});
		}
	}

	notification::post(state, notification::message{
		[w, n](sys::state& state, text::layout_base& contents) {
			std::string war_name = get_war_name(state, w);
			text::add_line(state, contents, "msg_war_join_1", text::variable_type::x, n, text::variable_type::val, std::string_view{war_name});
		},
		"msg_war_join_title",
		n, get_role(state, w, state.local_player_nation) != war_role::none ? state.local_player_nation : dcon::nation_id{}, dcon::nation_id{ },
		sys::message_base_type::join_war,
		dcon::province_id{ }
	});

	if(!on_war_creation && state.world.nation_get_is_player_controlled(n) == false) {
		ai::add_free_ai_cbs_to_war(state, n, w);
	}
	// update flag black status before we check for collisions with enemy armies
	state.military_definitions.pending_blackflag_update = true;
	military::update_blackflag_status(state);
	for(auto o : state.world.nation_get_army_control(n)) {
		if(o.get_army().get_is_retreating() || o.get_army().get_black_flag() || o.get_army().get_navy_from_army_transport() || o.get_army().get_battle_from_army_battle_participation())
			continue;
		auto ce = o.get_army().get_location_from_army_location();
		army_arrives_in_province(state, o.get_army(), ce, crossing_type::none);
	}
	for(auto o : state.world.nation_get_navy_control(n)) {
		if(o.get_navy().get_is_retreating() || o.get_navy().get_battle_from_navy_battle_participation())
			continue;

		auto loc = o.get_navy().get_location_from_navy_location();
		if(province::is_sea(state, loc))
			navy_arrives_in_province(state, o.get_navy(), loc);
	}
	// Schedule supply route updates in routes owned by enemies, in our controlled provinces 
	for(auto p : state.world.nation_get_province_control(n)) {
		auto prov = p.get_province();
		logistics::schedule_prov_enemy_supply_paths_update(state, p.get_province(), n);
	}
	// Schedule supply route updates in routes owned by the nation joining the war, in all provinces controlled by war participants
	for(auto war_par : state.world.war_get_war_participant(w)) {
		auto nation_par = war_par.get_nation();
		if(nation_par != n) {
			for(auto p : state.world.nation_get_province_control(n)) {
				auto prov = p.get_province();
				logistics::schedule_prov_specific_nation_supply_paths_update(state, prov, n);
			}
		}
	}
}


void give_back_units(sys::state& state, dcon::nation_id target) {
	auto overlord_rel = state.world.nation_get_overlord_as_subject(target);
	if(bool(overlord_rel)) {
		state.world.overlord_set_commanding_units(overlord_rel, false);
	}
}


bool is_attacker(sys::state& state, dcon::war_id w, dcon::nation_id n) {
	for(auto p : state.world.war_get_war_participant(w)) {
		if(p.get_nation() == n)
			return p.get_is_attacker();
	}
	return false;
}

enum class war_state : uint8_t {
	no_common_wars = 0,
	same_side_in_war = 1,
	opposite_side_in_war = 2
};

war_state war_state_between_nations(const sys::state& state, dcon::nation_id a_nation, dcon::nation_id b_nation) {
	auto a_wars = state.world.nation_get_war_participant(a_nation);
	for(auto a_par : a_wars) {
		auto a_war = a_par.get_war();
		bool a_is_attacker = a_par.get_is_attacker();
		for(auto war_par : a_war.get_war_participant()) {
			if(war_par.get_nation() == b_nation) {
				bool b_is_attacker = war_par.get_is_attacker();
				return (a_is_attacker == b_is_attacker ? war_state::same_side_in_war : war_state::opposite_side_in_war);
			}
		}
	}
	return war_state::no_common_wars;
}

war_role get_role(sys::state const& state, dcon::war_id w, dcon::nation_id n) {
	for(auto p : state.world.war_get_war_participant(w)) {
		if(p.get_nation() == n)
			return p.get_is_attacker() ? war_role::attacker : war_role::defender;
	}
	return war_role::none;
}

dcon::war_id create_war(sys::state& state, dcon::nation_id primary_attacker, dcon::nation_id primary_defender,
		dcon::cb_type_id primary_wargoal, dcon::state_definition_id primary_wargoal_state,
		dcon::national_identity_id primary_wargoal_tag, dcon::nation_id primary_wargoal_secondary) {
	assert(primary_attacker);
	assert(primary_defender);
	auto new_war = fatten(state.world, state.world.create_war());
	state.trade_route_cached_values_out_of_date = true;

	// release puppet if subject declares on overlord or vice versa
	{
		auto ol_rel = state.world.nation_get_overlord_as_subject(primary_defender);
		if(auto ol = state.world.overlord_get_ruler(ol_rel); ol && ol == primary_attacker)
			nations::release_vassal(state, ol_rel);
	}
	{
		auto ol_rel = state.world.nation_get_overlord_as_subject(primary_attacker);
		if(auto ol = state.world.overlord_get_ruler(ol_rel); ol && ol == primary_defender)
			nations::release_vassal(state, ol_rel);
	}

	auto real_target = primary_defender;
	auto target_ol_rel = state.world.nation_get_overlord_as_subject(primary_defender);
	if(auto ol = state.world.overlord_get_ruler(target_ol_rel); ol && ol != primary_attacker)
		real_target = ol;

	new_war.set_primary_attacker(primary_attacker);
	new_war.set_primary_defender(real_target);
	new_war.set_start_date(state.current_date);
	new_war.set_over_state(primary_wargoal_state);
	new_war.set_over_tag(primary_wargoal_tag);
	new_war.set_original_target(primary_defender);
	new_war.set_original_attacker(primary_attacker);
	if(primary_wargoal_secondary) {
		new_war.set_over_tag(state.world.nation_get_identity_from_identity_holder(primary_wargoal_secondary));
	}

	add_to_war(state, new_war, primary_attacker, true, true);
	add_to_war(state, new_war, real_target, false, true);

	if(primary_wargoal) {
		add_wargoal(state, new_war, primary_attacker, primary_defender, primary_wargoal, primary_wargoal_state, primary_wargoal_tag,
				primary_wargoal_secondary);
		new_war.set_name(state.world.cb_type_get_war_name(primary_wargoal));
	} else {
		auto it = state.lookup_key(std::string_view{ "agression_war_name" }); // misspelling is intentional; DO NOT CORRECT
		if(it) {
			new_war.set_name(it);
		}
	}

	if(!state.cheat_data.disable_ai) {
		if(state.world.nation_get_is_player_controlled(primary_attacker) == false)
			ai::add_free_ai_cbs_to_war(state, primary_attacker, new_war);
		if(state.world.nation_get_is_player_controlled(primary_defender) == false)
			ai::add_free_ai_cbs_to_war(state, primary_defender, new_war);
	}

	notification::post(state, notification::message{
		[primary_attacker, primary_defender, w = new_war.id](sys::state& state, text::layout_base& contents) {
			std::string resolved_war_name = get_war_name(state, w);
			text::add_line(state, contents, "msg_war_1", text::variable_type::x, primary_attacker, text::variable_type::y, primary_defender, text::variable_type::val, std::string_view{resolved_war_name});
		},
		"msg_war_title",
		primary_attacker, primary_defender, dcon::nation_id{},
		sys::message_base_type::war,
		dcon::province_id{ }
	});

	return new_war;
}

std::string get_war_name(sys::state& state, dcon::war_id war) {
	text::substitution_map sub;
	populate_war_text_subsitutions(state, war, sub);

	auto fat = fatten(state.world, war);
	auto attacker = state.world.nation_get_identity_from_identity_holder(fat.get_primary_attacker());
	auto defender = state.world.nation_get_identity_from_identity_holder(fat.get_primary_defender());
	auto attacker_tag = fatten(state.world, attacker).get_name();
	auto defender_tag = fatten(state.world, defender).get_name();
	auto war_name_sequence = fat.get_name();

	auto attacker_tag_key = attacker_tag;
	auto defender_tag_key = defender_tag;
	auto war_name_key = war_name_sequence;

	if(attacker_tag_key && defender_tag_key && war_name_key) {
		std::string war_name = std::string{ state.to_string_view(war_name_key) };
		auto attacker_name = state.to_string_view(attacker_tag_key);
		auto defender_name = state.to_string_view(defender_tag_key);
		auto combined_name = war_name + std::string("_") + std::string{ attacker_name } + std::string("_") + std::string{ defender_name };
		std::string_view name = std::string_view(combined_name);
		if(auto it = state.lookup_key(name); it)
			return text::resolve_string_substitution(state, it, sub);
	}

	return text::resolve_string_substitution(state, war_name_sequence, sub);
}

bool standard_war_joining_is_possible(sys::state& state, dcon::war_id wfor, dcon::nation_id n, bool as_attacker) {
	auto ol_relation = state.world.nation_get_overlord_as_subject(n);
	auto ol_nation = state.world.overlord_get_ruler(ol_relation);
	return joining_war_does_not_violate_constraints(state, n, wfor, as_attacker) &&
		state.world.nation_get_in_sphere_of(n) != state.world.war_get_primary_attacker(wfor) &&
		ol_nation != state.world.war_get_primary_attacker(wfor);

}
void call_defender_allies(sys::state& state, dcon::war_id wfor) {
	if(is_civil_war(state, wfor))
		return;

	auto n = state.world.war_get_primary_defender(wfor);
	auto sphere = state.world.nation_get_in_sphere_of(n);
	bool called_in_sphere_early = false;
	for(auto drel : state.world.nation_get_diplomatic_relation(n)) {
		auto other_nation = drel.get_related_nations(0) != n ? drel.get_related_nations(0) : drel.get_related_nations(1);
		if(drel.get_are_allied() && standard_war_joining_is_possible(state, wfor, other_nation, false)) {

			diplomatic_message::message m;
			std::memset(&m, 0, sizeof(m));
			m.from = n;
			m.to = other_nation;
			m.type = diplomatic_message::type_t::call_ally_request;
			m.data.war = wfor;
			m.automatic_call = true;
			diplomatic_message::post(state, m);
			if(sphere == other_nation) {
				called_in_sphere_early = true;
			}
		}
	}
	if(state.world.nation_get_in_sphere_of(n) && !called_in_sphere_early) {
		if(joining_war_does_not_violate_constraints(state, state.world.nation_get_in_sphere_of(n), wfor, false)) {

			diplomatic_message::message m;
			std::memset(&m, 0, sizeof(m));
			m.from = n;
			m.to = state.world.nation_get_in_sphere_of(n);
			m.type = diplomatic_message::type_t::call_ally_request;
			m.data.war = wfor;
			m.automatic_call = true;
			diplomatic_message::post(state, m);
		}
	}
}
void call_attacker_allies(sys::state& state, dcon::war_id wfor) {
	if(is_civil_war(state, wfor))
		return;

	auto n = state.world.war_get_primary_attacker(wfor);
	for(auto drel : state.world.nation_get_diplomatic_relation(n)) {
		auto other_nation = drel.get_related_nations(0) != n ? drel.get_related_nations(0) : drel.get_related_nations(1);
		if(drel.get_are_allied() && !has_truce_with(state, other_nation, state.world.war_get_primary_defender(wfor)) &&
				standard_war_joining_is_possible(state, wfor, other_nation, true)) {

			diplomatic_message::message m;
			std::memset(&m, 0, sizeof(m));
			m.from = n;
			m.to = other_nation;
			m.type = diplomatic_message::type_t::call_ally_request;
			m.data.war = wfor;
			m.automatic_call = true;
			diplomatic_message::post(state, m);
		}
	}
}
void add_wargoal(sys::state& state, dcon::war_id wfor, dcon::nation_id added_by, dcon::nation_id target, dcon::cb_type_id type,
		dcon::state_definition_id sd, dcon::national_identity_id tag, dcon::nation_id secondary_nation) {
	auto for_attacker = is_attacker(state, wfor, added_by);

	if(sd) {
		std::vector<dcon::nation_id> targets;
		for(auto p : state.world.state_definition_get_abstract_state_membership(sd)) {
			auto owner = p.get_province().get_nation_from_province_ownership();
			if(std::find(targets.begin(), targets.end(), owner) == targets.end()) {
				for(auto par : state.world.war_get_war_participant(wfor)) {
					if(par.get_nation() == owner && par.get_is_attacker() != for_attacker) {
						auto new_wg = fatten(state.world, state.world.create_wargoal());
						new_wg.set_added_by(added_by);
						new_wg.set_associated_state(sd);
						new_wg.set_associated_tag(tag);
						new_wg.set_secondary_nation(secondary_nation);
						new_wg.set_target_nation(owner);
						new_wg.set_type(type);
						new_wg.set_war_from_wargoals_attached(wfor);
						targets.push_back(owner.id);
					}
				}
			}
		}

		bool is_colonial_claim = (state.world.cb_type_get_type_bits(type) & cb_flag::po_colony) != 0; //doesn't require an owned state
		if(targets.empty()) {
			if(!is_colonial_claim) {
				return; // wargoal not added
			} else {
				auto new_wg = fatten(state.world, state.world.create_wargoal());
				new_wg.set_added_by(added_by);
				new_wg.set_associated_state(sd);
				new_wg.set_associated_tag(tag);
				new_wg.set_secondary_nation(secondary_nation);
				new_wg.set_target_nation(target);
				new_wg.set_type(type);
				new_wg.set_war_from_wargoals_attached(wfor);
			}
		}
	} else {
		auto new_wg = fatten(state.world, state.world.create_wargoal());
		new_wg.set_added_by(added_by);
		new_wg.set_associated_state(sd);
		new_wg.set_associated_tag(tag);
		new_wg.set_secondary_nation(secondary_nation);
		new_wg.set_target_nation(target);
		new_wg.set_type(type);
		new_wg.set_war_from_wargoals_attached(wfor);
	}


	if(auto on_add = state.world.cb_type_get_on_add(type); on_add) {
		effect::execute(state, on_add, trigger::to_generic(added_by), trigger::to_generic(added_by), trigger::to_generic(target),
				uint32_t(state.current_date.value), uint32_t((added_by.index() << 7) ^ target.index() ^ (type.index() << 3)));
		demographics::regenerate_jingoism_support(state, added_by);
	}

	if((state.world.cb_type_get_type_bits(type) & cb_flag::always) == 0) {
		auto cb_set = state.world.nation_get_available_cbs(added_by);
		for(uint32_t i = cb_set.size(); i-- > 0;) {
			if(cb_set.at(i).cb_type == type && cb_set.at(i).target == target) {
				cb_set.remove_at(i);
				break;
			}
		}
	}
	if(added_by != state.local_player_nation && get_role(state, wfor, state.local_player_nation) != war_role::none) {
		notification::post(state, notification::message{
			[added_by, target, type, sd, tag, secondary_nation](sys::state& state, text::layout_base& contents) {
				text::add_line(state, contents, "msg_wargoal_1", text::variable_type::x, added_by);

				text::substitution_map sub;
				text::add_to_substitution_map(sub, text::variable_type::recipient, target);
				text::add_to_substitution_map(sub, text::variable_type::from, added_by);
				if(secondary_nation)
					text::add_to_substitution_map(sub, text::variable_type::third, secondary_nation);
				else if(tag)
					text::add_to_substitution_map(sub, text::variable_type::third, tag);
				text::add_to_substitution_map(sub, text::variable_type::state, sd);
				// Apprently some warogals in vanilla use $REGION$ instead of $STATE$ to denote target state in wargoal loc
				text::add_to_substitution_map(sub, text::variable_type::region, sd);

				auto box = text::open_layout_box(contents);
				text::add_to_layout_box(state, contents, box, state.world.cb_type_get_shortest_desc(type), sub);
				text::close_layout_box(contents, box);
			},
			"msg_wargoal_title",
			added_by, target, state.local_player_nation,
			sys::message_base_type::wargoal_added,
			dcon::province_id{ }
		});
	}
}

void remove_from_war(sys::state& state, dcon::war_id w, dcon::nation_id n, bool as_loss) {
	for(auto vas : state.world.nation_get_overlord_as_ruler(n)) {
		remove_from_war(state, w, vas.get_subject(), as_loss);
	}

	dcon::war_participant_id par;
	for(auto p : state.world.nation_get_war_participant(n)) {
		if(p.get_war() == w) {
			par = p.id;
			break;
		}
	}

	if(!par)
		return;

	/*
	When a losing peace offer is accepted, the ruling party in the losing nation has its party loyalty reduced by
	define:PARTY_LOYALTY_HIT_ON_WAR_LOSS percent in all provinces (this includes accepting a crisis resolution offer in which you
	lose).
	*/

	if(as_loss) {
		auto rp_ideology = state.world.nation_get_ruling_party(n).get_ideology();
		if(rp_ideology) {
			for(auto prv : state.world.nation_get_province_ownership(n)) {
				auto& cur_loyalty = prv.get_province().get_party_loyalty(rp_ideology);
				prv.get_province().set_party_loyalty(rp_ideology, cur_loyalty * (1.0f - state.defines.party_loyalty_hit_on_war_loss));
			}
		}
	}

	/*
	When a war goal is failed (the nation it targets leaves the war without that war goal being enacted): the nation that added it
	loses WAR_FAILED_GOAL_PRESTIGE_BASE^(WAR_FAILED_GOAL_PRESTIGE x current-prestige) x CB-penalty-factor prestige. Every pop in
	that nation gains CB-penalty-factor x define:WAR_FAILED_GOAL_MILITANCY militancy.
	*/

	float pop_militancy = 0.0f;

	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if(wg.get_wargoal().get_added_by() == n) {
			float prestige_loss = std::min(state.defines.war_failed_goal_prestige_base, state.defines.war_failed_goal_prestige * nations::prestige_score(state, n)) * wg.get_wargoal().get_type().get_penalty_factor();
			nations::adjust_prestige(state, n, prestige_loss);

			pop_militancy += state.defines.war_failed_goal_militancy * wg.get_wargoal().get_type().get_penalty_factor();
		}
	}

	if(pop_militancy > 0) {
		for(auto prv : state.world.nation_get_province_ownership(n)) {
			for(auto pop : prv.get_province().get_pop_location()) {
				auto mil = pop_demographics::get_militancy(state, pop.get_pop());
				pop_demographics::set_militancy(state, pop.get_pop().id, std::min(mil + pop_militancy, 10.0f));
			}
		}
	}
	bool was_attacker = state.world.war_participant_get_is_attacker(par);
	state.world.delete_war_participant(par);
	auto rem_wars = state.world.nation_get_war_participant(n);
	if(rem_wars.begin() == rem_wars.end()) {
		// give back units if said nation is a puppet and there are no remaining wars
		if(bool(state.world.nation_get_overlord_as_subject(n))) {
			military::give_back_units(state, n);
		}
		state.world.nation_set_is_at_war(n, false);
	}
	// update diplo relationship
	for(auto war_par : state.world.war_get_war_participant(w)) {
		// Check if we are still at war with/in war together with the war participant
		auto war_state = war_state_between_nations(state, n, war_par.get_nation());

		//	On same opposite as the leaver, set them to no longer being at war if we are no longer at war with them in any other war
		if(war_par.get_is_attacker() != was_attacker) {
			if(war_state != war_state::opposite_side_in_war) {
				state.world.nation_set_is_at_war_with(war_par.get_nation(), n, false);
				state.world.nation_set_is_at_war_with(n, war_par.get_nation(), false);
			}
		}
		//	On same side as the leaver, set them to no longer being on the same side in a common war if we are not on the same side of any other war
		else {
			if(war_state != war_state::same_side_in_war) {
				state.world.nation_set_is_on_same_side_in_war_with(war_par.get_nation(), n, false);
				state.world.nation_set_is_on_same_side_in_war_with(n, war_par.get_nation(), false);
			}
		}
		// Regardless on which side they are, we are no longer in a common war with them after leaving, if we are not in any other common wars
		if(war_state == war_state::no_common_wars) {
			state.world.nation_set_is_in_common_war_with(war_par.get_nation(), n, false);
			state.world.nation_set_is_in_common_war_with(n, war_par.get_nation(), false);
		}
	}

	// Remove invalid occupations
	for(auto p : state.world.nation_get_province_ownership(n)) {
		if(auto c = p.get_province().get_nation_from_province_control(); c && c != n) {
			if(!military::are_at_war(state, c, n)) {
				set_siege_progress(state, p.get_province(), 0.0f);
				province::set_province_controller(state, p.get_province(), n);
				military::eject_ships(state, p.get_province());
			}
		}
	}

	for(auto p : state.world.nation_get_province_control(n)) {
		if(auto c = p.get_province().get_nation_from_province_ownership(); c && c != n) {
			if(!military::are_at_war(state, c, n)) {
				set_siege_progress(state, p.get_province(), 0.0f);
				province::set_province_controller(state, p.get_province(), c);
				military::eject_ships(state, p.get_province());
			}
		}
	}
	// Schedule supply route updates to all routes owned by all participants in the war, and the nation who left the war
	logistics::schedule_nation_supply_paths_update(state, n);
	for(auto war_par : state.world.war_get_war_participant(w)) {
		auto nation_par = war_par.get_nation();
		logistics::schedule_nation_supply_paths_update(state, nation_par);
	}

	if(as_loss) {
		state.world.nation_set_last_war_loss(n, state.current_date);
	}
}

void cleanup_war(sys::state& state, dcon::war_id w, war_result result) {
	auto par = state.world.war_get_war_participant(w);
	state.military_definitions.pending_blackflag_update = true;

	if(state.world.war_get_is_crisis_war(w)) {
		nations::cleanup_crisis(state);
	}

	while(par.begin() != par.end()) {
		if((*par.begin()).get_is_attacker()) {
			remove_from_war(state, w, (*par.begin()).get_nation(), result == war_result::defender_won);
		} else {
			remove_from_war(state, w, (*par.begin()).get_nation(), result == war_result::attacker_won);
		}
	}

	auto nbattles = state.world.war_get_naval_battle_in_war(w);
	while(nbattles.begin() != nbattles.end()) {
		end_battle(state, (*nbattles.begin()).get_battle().id, battle_result::indecisive);
	}

	auto lbattles = state.world.war_get_land_battle_in_war(w);
	while(lbattles.begin() != lbattles.end()) {
		end_battle(state, (*lbattles.begin()).get_battle().id, battle_result::indecisive);
	}
	state.world.delete_war(w);
}

void set_initial_leaders(sys::state& state) {
	for(auto a : state.world.in_army) {
		if(!bool(a.get_general_from_army_leadership())) {
			auto controller = a.get_controller_from_army_control();
			for(auto l : controller.get_leader_loyalty()) {
				if(l.get_leader().get_is_admiral() == false && !bool(l.get_leader().get_army_from_army_leadership())) {
					a.set_general_from_army_leadership(l.get_leader());
					break;
				}
			}
		}
	}
	for(auto a : state.world.in_navy) {
		if(!bool(a.get_admiral_from_navy_leadership())) {
			auto controller = a.get_controller_from_navy_control();
			for(auto l : controller.get_leader_loyalty()) {
				if(l.get_leader().get_is_admiral() == true && !bool(l.get_leader().get_navy_from_navy_leadership())) {
					a.set_admiral_from_navy_leadership(l.get_leader());
					break;
				}
			}
		}
	}
}

void take_from_sphere(sys::state& state, dcon::nation_id member, dcon::nation_id new_gp) {
	auto existing_sphere_leader = state.world.nation_get_in_sphere_of(member);
	if(existing_sphere_leader) {
		nations::remove_from_sphere(state, member, nations::influence::level_hostile);

	}

	if(!nations::is_great_power(state, new_gp))
		return;
	if(nations::is_great_power(state, member)) {
		// edge case which happens when losing nation became a great power during the war
		return;
	}
	if(state.world.nation_get_owned_province_count(member) == 0)
		return;

	auto nrel = state.world.get_gp_relationship_by_gp_influence_pair(member, new_gp);
	if(!nrel) {
		nrel = state.world.force_create_gp_relationship(member, new_gp);
	}

	state.world.gp_relationship_set_influence(nrel, state.defines.max_influence);
	nations::sphere_nation(state, member, new_gp);

	notification::post(state, notification::message{
		[member, existing_sphere_leader, new_gp](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_rem_sphere_2", text::variable_type::x, new_gp, text::variable_type::y, member, text::variable_type::val, existing_sphere_leader);
		},
		"msg_rem_sphere_title",
		new_gp, existing_sphere_leader, member,
		sys::message_base_type::rem_sphere,
		dcon::province_id{ }
	});
}

void implement_war_goal(sys::state& state, dcon::war_id war, dcon::cb_type_id wargoal, dcon::nation_id from,
		dcon::nation_id target, dcon::nation_id secondary_nation, dcon::state_definition_id wargoal_state,
		dcon::national_identity_id wargoal_t) {
	assert(from);
	assert(target);
	assert(wargoal);

	// variable for testing AI changes
	// state.pressed_wargoals++;

	auto bits = state.world.cb_type_get_type_bits(wargoal);
	bool for_attacker = is_attacker(state, war, from);

	// po_unequal_treaty: opens market for 5 years
	if((bits & cb_flag::po_unequal_treaty) != 0) {
		auto enddt = state.current_date + (int32_t)(365 * state.defines.alice_free_trade_agreement_years);

		// One way tariff removal
		auto rel_1 = state.world.get_unilateral_relationship_by_unilateral_pair(target, from);
		if(!rel_1) {
			rel_1 = state.world.force_create_unilateral_relationship(target, from);
		}
		state.world.unilateral_relationship_set_no_tariffs_until(rel_1, enddt);
		state.trade_route_cached_values_out_of_date = true;
	}

	// po_add_to_sphere: leaves its current sphere and has its opinion of that nation set to hostile. Is added to the nation that
	// added the war goal's sphere with max influence.
	if((bits & cb_flag::po_add_to_sphere) != 0) {
		if(secondary_nation) {
			if(secondary_nation != target) {
				if(state.world.nation_get_owned_province_count(secondary_nation) != 0)
					take_from_sphere(state, secondary_nation, from);
			} else { // we see this in the independence cb
				if(state.world.nation_get_owned_province_count(from) != 0)
					take_from_sphere(state, from, dcon::nation_id{});
			}
		} else {
			take_from_sphere(state, target, from);
		}
	}

	// po_clear_union_sphere: every nation of the actors culture group in the target nation's sphere leaves (and has relation set
	// to friendly) and is added to the actor nation's sphere with max influence. All vassals of the target nation affected by
	// this are freed.
	if((bits & cb_flag::po_clear_union_sphere) != 0) {
		auto from_cg = state.world.nation_get_primary_culture(from).get_group_from_culture_group_membership();
		for(auto gprl : state.world.nation_get_gp_relationship_as_great_power(target)) {
			if(gprl.get_influence_target().get_in_sphere_of() == target &&
					gprl.get_influence_target().get_primary_culture().get_group_from_culture_group_membership() == from_cg) {

				take_from_sphere(state, gprl.get_influence_target(), from);
			}
		}
	}

	// po_release_puppet: nation stops being a vassal
	if((bits & cb_flag::po_release_puppet) != 0) {
		assert(secondary_nation);
		if(secondary_nation != target) {
			auto ol = state.world.nation_get_overlord_as_subject(secondary_nation);
			if(ol) {
				nations::release_vassal(state, ol);
			}
		} else { // we see this in the independence cb
			auto ol = state.world.nation_get_overlord_as_subject(from);
			if(ol) {
				nations::release_vassal(state, ol);
			}
		}
	}

	// po_make_puppet: the target nation releases all of its vassals and then becomes a vassal of the acting nation.
	if((bits & cb_flag::po_make_puppet) != 0) {
		// Unless CB has po_save_subjects - release all subjects
		if((bits & cb_flag::po_save_subjects) == 0) {
			for(auto sub : state.world.nation_get_overlord_as_ruler(target)) {
				nations::release_vassal(state, sub);
			}
		} else {
			for(auto sub : state.world.nation_get_overlord_as_ruler(target)) {
				nations::make_vassal(state, sub.get_subject(), from);
			}
		}
		if(state.world.nation_get_owned_province_count(target) > 0) {
			nations::make_vassal(state, target, from);
			take_from_sphere(state, target, from);
		}

		for(auto war_participant : state.world.nation_get_war_participant(target)) {
			military::add_to_war(state, war_participant.get_war(), from, war_participant.get_is_attacker());
		}
	}

	// po_make_substate: the target nation releases all of its vassals and then becomes a vassal of the acting nation.
	if((bits & cb_flag::po_make_substate) != 0) {
		// Unless CB has po_save_subjects - release all subjects
		if((bits & cb_flag::po_save_subjects) == 0) {
			for(auto sub : state.world.nation_get_overlord_as_ruler(target)) {
				nations::release_vassal(state, sub);
			}
		} else {
			for(auto sub : state.world.nation_get_overlord_as_ruler(target)) {
				nations::make_vassal(state, sub.get_subject(), from);
			}
		}

		if(state.world.nation_get_owned_province_count(target) > 0) {
			nations::make_substate(state, target, from);
			take_from_sphere(state, target, from);
		}
	}

	// po_destory_forts: reduces fort levels to zero in any targeted states
	if((bits & cb_flag::po_destroy_forts) != 0) {
		if((bits & cb_flag::all_allowed_states) == 0) {
			for(auto prov : state.world.state_definition_get_abstract_state_membership(wargoal_state)) {
				if(prov.get_province().get_nation_from_province_ownership() == target) {
					prov.get_province().set_building_level(uint8_t(economy::province_building_type::fort), 0);
				}
			}
		} else if(auto allowed_states = state.world.cb_type_get_allowed_states(wargoal); allowed_states) {
			for(auto si : state.world.nation_get_state_ownership(target)) {
				if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(from),
					trigger::to_generic(from))) {
					province::for_each_province_in_state_instance(state, si.get_state(),
							[&](dcon::province_id prov) { state.world.province_set_building_level(prov, uint8_t(economy::province_building_type::fort), 0); });
				}
			}
		}
	}

	// po_destory_naval_bases: as above
	if((bits & cb_flag::po_destroy_naval_bases) != 0) {
		if((bits & cb_flag::all_allowed_states) == 0) {
			for(auto prov : state.world.state_definition_get_abstract_state_membership(wargoal_state)) {
				if(prov.get_province().get_nation_from_province_ownership() == target) {
					prov.get_province().set_building_level(uint8_t(economy::province_building_type::naval_base), 0);
				}
			}
		} else if(auto allowed_states = state.world.cb_type_get_allowed_states(wargoal); allowed_states) {
			for(auto si : state.world.nation_get_state_ownership(target)) {
				if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(from),
					trigger::to_generic(from))) {
					province::for_each_province_in_state_instance(state, si.get_state(),
							[&](dcon::province_id prov) { state.world.province_set_building_level(prov, uint8_t(economy::province_building_type::naval_base), 0); });
				}
			}
		}
	}

	// po_disarmament: a random define:DISARMAMENT_ARMY_HIT fraction of the nations units are destroyed. All current unit
	// constructions are canceled. The nation is disarmed. Disarmament lasts until define:REPARATIONS_YEARS or the nation is at
	// war again.
	if((bits & cb_flag::po_disarmament) != 0) {
		if(state.world.nation_get_owned_province_count(target) > 0) {
			state.world.nation_set_disarmed_until(target, state.current_date + int32_t(state.defines.reparations_years) * 365);
		}
		// Cancel all constructions
		for(const auto po : state.world.nation_get_province_ownership(target)) {
			auto lc = po.get_province().get_province_building_construction();
			while(lc.begin() != lc.end()) {
				state.world.delete_province_building_construction(*(lc.begin()));
			}
			auto nc = po.get_province().get_province_naval_construction();
			while(nc.begin() != nc.end()) {
				auto con = *(nc.begin());
				economy::delete_unit_construction<economy::construction_completed::no>(state, con.id);
			}
		}

		state.world.nation_for_each_state_ownership(target, [&](auto soid) {
			auto sid = state.world.state_ownership_get_state(soid);
			// update naval base flags
			bool any_naval_base = false;
			province::for_each_province_in_state_instance(state, sid, [&](auto pid) {
				if(state.world.province_get_building_level(pid, uint8_t(economy::province_building_type::naval_base)) > 0) {
					any_naval_base = true;
				}
			});

			if(!any_naval_base) {
				state.world.state_instance_set_naval_base_is_taken(sid, false);
			}
		});

		auto uc = state.world.nation_get_province_land_construction(target);
		while(uc.begin() != uc.end()) {
			auto con = *(uc.begin());
			economy::delete_unit_construction<economy::construction_completed::no>(state, con.id);
		}
		// Destroy units (fraction is disarmament hit)
		if(state.defines.disarmament_army_hit > 0.f) {
			auto ar = state.world.nation_get_army_control(target);
			auto total = int32_t(ar.end() - ar.begin());
			auto rem = int32_t(float(total) * state.defines.disarmament_army_hit);
			auto it = ar.begin();
			while(it != ar.end() && rem > 0) {
				if((*it).get_army().get_army_battle_participation()) {
					++it;
				} else {
					military::cleanup_army(state, (*it).get_army());
					delete (&it);
					new (&it) dcon::internal::iterator_nation_foreach_army_control_as_controller(ar.begin());
					--rem;
				}
			}
		}
	}

	// po_reparations: the nation is set to pay reparations for define:REPARATIONS_YEARS
	if((bits & cb_flag::po_reparations) != 0) {
		if(state.world.nation_get_owned_province_count(target) > 0) {
			state.world.nation_set_reparations_until(target, state.current_date + int32_t(state.defines.reparations_years) * 365);
			auto urel = state.world.get_unilateral_relationship_by_unilateral_pair(target, from);
			if(!urel) {
				urel = state.world.force_create_unilateral_relationship(target, from);
			}
			state.world.unilateral_relationship_set_reparations(urel, true);
		}
	}

	// po_remove_prestige: the target loses (current-prestige x define:PRESTIGE_REDUCTION) + define:PRESTIGE_REDUCTION_BASE
	// prestige
	if((bits & cb_flag::po_remove_prestige) != 0) {
		if(state.world.nation_get_owned_province_count(target) > 0) {
			nations::adjust_prestige(state, target,
					-(state.defines.prestige_reduction * nations::prestige_score(state, target) + state.defines.prestige_reduction_base));
		}
	}

	// po_install_communist_gov: The target switches its government type and ruling ideology (if possible) to that of the nation
	// that added the war goal. Relations with the nation that added the war goal are set to 0. The nation leaves its current
	// sphere and enters the actor's sphere if it is a GP. If the war continues, the war leader on the opposite side gains the
	// appropriate `counter_wargoal_on_install_communist_gov` CB, if any and allowed by the conditions of that CB.
	if((bits & cb_flag::po_install_communist_gov_type) != 0) {
		if(state.world.nation_get_owned_province_count(target) > 0) {
			politics::change_government_type(state, target, state.world.nation_get_government_type(from));
			politics::force_ruling_party_ideology(state, target,
					state.world.political_party_get_ideology(state.world.nation_get_ruling_party(from)));
			take_from_sphere(state, target, from);
		}
	}

	// po_uninstall_communist_gov_type: The target switches its government type to that of the nation that added the war goal. The
	// nation leaves its current sphere and enters the actor's sphere if it is a GP.
	if((bits & cb_flag::po_uninstall_communist_gov_type) != 0) {
		if(state.world.nation_get_owned_province_count(target) > 0) {
			politics::change_government_type(state, target, state.world.nation_get_government_type(from));
			take_from_sphere(state, target, from);
		}
	}

	// po_colony: colonization finishes, with the adder of the war goal getting the colony and all other colonizers being kicked
	// out
	if((bits & cb_flag::po_colony) != 0) {
		std::vector<dcon::colonization_id> to_del;
		for(auto c : state.world.state_definition_get_colonization(wargoal_state)) {
			if(c.get_colonizer() != from)
				to_del.push_back(c.id);
		}
		for(auto c : to_del) {
			state.world.delete_colonization(c);
		}
	}

	bool target_existed = state.world.nation_get_owned_province_count(target);

	// po_remove_cores: also cores are removed from any territory taken / target territory if it is already owned by sender
	// po_transfer_provinces: all the valid states are transferred to the nation specified in the war goal. Relations between that
	// country and the nation that added the war goal increase by define:LIBERATE_STATE_RELATION_INCREASE. If the nation is newly
	// created by this, the nation it was created from gets a truce of define:BASE_TRUCE_MONTHS months with it (and it is placed
	// in the liberator's sphere if that nation is a GP).

	if((bits & cb_flag::po_transfer_provinces) != 0) {
		auto target_tag = state.world.nation_get_identity_from_identity_holder(target);
		// No defined wargoal_t leads to defaulting to the from nation
		dcon::nation_id holder = from;
		if(wargoal_t) {
			holder = state.world.national_identity_get_nation_from_identity_holder(wargoal_t);
			if(!holder) {
				holder = state.world.create_nation();
				state.world.nation_set_identity_from_identity_holder(holder, wargoal_t);
			}
			if(auto lprovs = state.world.nation_get_province_ownership(holder); lprovs.begin() == lprovs.end()) {
				nations::create_nation_based_on_template(state, holder, from);
			}
		}
		// add to sphere if not existed
		if(!target_existed && state.world.nation_get_is_great_power(from)) {
			nations::sphere_nation(state, holder, from);
		}
		add_truce(state, holder, target, int32_t(state.defines.base_truce_months) * 30);

		if((bits & cb_flag::all_allowed_states) == 0) {
			for(auto prov : state.world.state_definition_get_abstract_state_membership(wargoal_state)) {
				if(prov.get_province().get_nation_from_province_ownership() == target) {
					province::conquer_province(state, prov.get_province(), holder);
					if((bits & cb_flag::po_remove_cores) != 0) {
						auto find_core = state.world.get_core_by_prov_tag_key(prov.get_province(), target_tag);
						if(find_core) {
							state.world.delete_core(find_core);
						}
					}
				}
			}
		} else if(auto allowed_states = state.world.cb_type_get_allowed_states(wargoal); allowed_states) {
			std::vector<dcon::state_instance_id> prior_states;
			for(auto si : state.world.nation_get_state_ownership(target)) {
				if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(from), trigger::to_generic(holder))) {
					prior_states.push_back(si.get_state());
				}
			}
			for(auto si : prior_states) {
				for(auto prov : state.world.state_definition_get_abstract_state_membership(state.world.state_instance_get_definition(si))) {
					if(prov.get_province().get_nation_from_province_ownership() == target) {
						province::conquer_province(state, prov.get_province(), holder);
						if((bits & cb_flag::po_remove_cores) != 0) {
							auto find_core = state.world.get_core_by_prov_tag_key(prov.get_province(), target_tag);
							if(find_core) {
								state.world.delete_core(find_core);
							}
						}
					}
				}
			}
		}
	}

	// po_demand_state: state is taken (this can turn into annex if it is the last state)
	if((bits & cb_flag::po_demand_state) != 0) {
		auto target_tag = state.world.nation_get_identity_from_identity_holder(target);

		if((bits & cb_flag::all_allowed_states) == 0) {
			for(auto prov : state.world.state_definition_get_abstract_state_membership(wargoal_state)) {
				if(prov.get_province().get_nation_from_province_ownership() == target) {
					province::conquer_province(state, prov.get_province(), from);
					if((bits & cb_flag::po_remove_cores) != 0) {
						auto find_core = state.world.get_core_by_prov_tag_key(prov.get_province(), target_tag);
						if(find_core) {
							state.world.delete_core(find_core);
						}
					}
				}
			}
		} else if(auto allowed_states = state.world.cb_type_get_allowed_states(wargoal); allowed_states) {
			std::vector<dcon::state_instance_id> prior_states;
			for(auto si : state.world.nation_get_state_ownership(target)) {
				if(trigger::evaluate(state, allowed_states, trigger::to_generic(si.get_state().id), trigger::to_generic(from), trigger::to_generic(from))) {
					prior_states.push_back(si.get_state());
				}
			}
			for(auto si : prior_states) {
				for(auto prov :
						state.world.state_definition_get_abstract_state_membership(state.world.state_instance_get_definition(si))) {

					if(prov.get_province().get_nation_from_province_ownership() == target) {
						province::conquer_province(state, prov.get_province(), from);
						if((bits & cb_flag::po_remove_cores) != 0) {
							auto find_core = state.world.get_core_by_prov_tag_key(prov.get_province(), target_tag);
							if(find_core) {
								state.world.delete_core(find_core);
							}
						}
					}
				}
			}
		}

		if(war && target_existed && state.world.nation_get_owned_province_count(target) == 0) {
			if(state.military_definitions.liberate) {
				auto counter_wg = fatten(state.world, state.world.create_wargoal());
				counter_wg.set_added_by(
						for_attacker ? state.world.war_get_primary_defender(war) : state.world.war_get_primary_attacker(war));
				counter_wg.set_target_nation(from);
				counter_wg.set_associated_tag(state.world.nation_get_identity_from_identity_holder(target));
				counter_wg.set_type(state.military_definitions.liberate);
				state.world.force_create_wargoals_attached(war, counter_wg);
			}
		}
	}

	// po_annex: nation is annexed, vassals and substates are released, diplomatic relations are dissolved.
	if((bits & cb_flag::po_annex) != 0 && target != from) {
		// Unless CB has po_save_subjects - release all subjects
		if((bits & cb_flag::po_save_subjects) == 0) {
			// Release vassals
			for(auto n : state.world.in_nation) {
				auto rel = state.world.nation_get_overlord_as_subject(n);
				auto overlord = state.world.overlord_get_ruler(rel);

				if(overlord == target) {
					nations::release_vassal(state, rel);
				}
			}
		} else {
			// Transfer vassals
			for(auto n : state.world.in_nation) {
				auto rel = state.world.nation_get_overlord_as_subject(n);
				auto overlord = state.world.overlord_get_ruler(rel);

				if(overlord == target) {
					nations::make_vassal(state, n, from);
				}
			}
		}

		auto target_tag = state.world.nation_get_identity_from_identity_holder(target);
		auto target_owns = state.world.nation_get_province_ownership(target);

		while(target_owns.begin() != target_owns.end()) {
			auto prov = (*target_owns.begin()).get_province();
			province::conquer_province(state, prov, from);
			if((bits & cb_flag::po_remove_cores) != 0) {
				auto find_core = state.world.get_core_by_prov_tag_key(prov, target_tag);
				if(find_core) {
					state.world.delete_core(find_core);
				}
			}
		}

		if(target_existed) {
			if(war && state.military_definitions.liberate) {
				auto counter_wg = fatten(state.world, state.world.create_wargoal());
				counter_wg.set_added_by(
						for_attacker ? state.world.war_get_primary_defender(war) : state.world.war_get_primary_attacker(war));
				counter_wg.set_target_nation(from);
				counter_wg.set_associated_tag(state.world.nation_get_identity_from_identity_holder(target));
				counter_wg.set_type(state.military_definitions.liberate);
				state.world.force_create_wargoals_attached(war, counter_wg);
			}
		}
	}

	// other/in general: the `on_po_accepted` member of the CB is run. Primary slot: target of the war goal. This slot: nation
	// that added the war goal.
	auto accepted_effect = state.world.cb_type_get_on_po_accepted(wargoal);
	if(accepted_effect) {
		effect::execute(state, accepted_effect, trigger::to_generic(target), trigger::to_generic(from), trigger::to_generic(from),
				uint32_t((state.current_date.value << 8) ^ target.index()), uint32_t(from.index() ^ (wargoal.index() << 3)));
	}

	// The nation that added the war goal gains prestige. This is done, by calculating the sum ,over all the po tags, of
	// base-prestige-for-that-tag v (nations-current-prestige x prestige-for-that-tag) and then multiplying the result by the CB's
	// prestige factor. The nation that was targeted by the war goal also loses that much prestige.
	float prestige_gain = successful_cb_prestige(state, wargoal, from) * (war ? 1.0f : state.defines.crisis_wargoal_prestige_mult);
	if(state.world.nation_get_owned_province_count(from) > 0)
		nations::adjust_prestige(state, from, prestige_gain);
	if(state.world.nation_get_owned_province_count(target) > 0)
		nations::adjust_prestige(state, target, -prestige_gain);
}

void merge_navies_impl(sys::state& state, dcon::navy_id a, dcon::navy_id b) {
	assert(state.world.navy_get_controller_from_navy_control(a) == state.world.navy_get_controller_from_navy_control(b));
	// take leader
	auto a_leader = state.world.navy_get_admiral_from_navy_leadership(a);
	auto b_leader = state.world.navy_get_admiral_from_navy_leadership(b);
	if(!a_leader && b_leader) {
		state.world.navy_set_admiral_from_navy_leadership(a, b_leader);
	}
	sys::date a_since = state.world.navy_get_outside_naval_range_since(a);
	sys::date b_since = state.world.navy_get_outside_naval_range_since(b);
	sys::date new_out_of_range_since = (a_since.value > b_since.value && b_since.value != 0 ? b_since : a_since );

	state.world.navy_set_outside_naval_range_since(a, new_out_of_range_since);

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
}



void run_gc(sys::state& state) {


	//
	// peace offers from dead nations
	//

	auto remove_pending_offer = [&](dcon::peace_offer_id id) {
		for(auto& m : state.pending_messages) {
			if(m.type == diplomatic_message::type::peace_offer && m.data.peace == id) {
				m.type = diplomatic_message::type::none;
				return;
			}
		}
		};
	for(auto po : state.world.in_peace_offer) {
		if(!po.get_nation_from_pending_peace_offer()) {
			remove_pending_offer(po);
			state.world.delete_peace_offer(po);
		} else if(!po.get_war_from_war_settlement() && !po.get_is_crisis_offer()) {
			remove_pending_offer(po);
			state.world.delete_peace_offer(po);
		} else if(state.current_crisis_state == sys::crisis_state::inactive && po.get_is_crisis_offer()) {
			remove_pending_offer(po);
			state.world.delete_peace_offer(po);
		}
	}

	//
	// war goals from nations that have left the war
	//

	static std::vector<dcon::wargoal_id> to_delete;
	to_delete.clear();
	for(auto w : state.world.in_war) {
		for(auto wg : w.get_wargoals_attached()) {
			if(get_role(state, w, wg.get_wargoal().get_added_by()) == war_role::none || get_role(state, w, wg.get_wargoal().get_target_nation()) == war_role::none)
				to_delete.push_back(wg.get_wargoal());
		}
	}
	for(auto g : to_delete)
		state.world.delete_wargoal(g);

	for(auto w : state.world.in_war) {
		if(get_role(state, w, w.get_primary_attacker()) != war_role::attacker || w.get_primary_attacker().get_overlord_as_subject().get_ruler()) {
			int32_t best_rank = 0;
			dcon::nation_id n;
			for(auto par : w.get_war_participant()) {
				if(par.get_is_attacker() && !(par.get_nation().get_overlord_as_subject().get_ruler())) {
					if(!n || par.get_nation().get_rank() < best_rank) {
						best_rank = par.get_nation().get_rank();
						n = par.get_nation();
					}
				}
			}
			if(!n) {
				cleanup_war(state, w, military::war_result::draw);
				continue;
			}
			w.set_primary_attacker(n);
		}
		if(get_role(state, w, w.get_primary_defender()) != war_role::defender || w.get_primary_defender().get_overlord_as_subject().get_ruler()) {
			int32_t best_rank = 0;
			dcon::nation_id n;
			for(auto par : w.get_war_participant()) {
				if(!par.get_is_attacker() && !(par.get_nation().get_overlord_as_subject().get_ruler())) {
					if(!n || par.get_nation().get_rank() < best_rank) {
						best_rank = par.get_nation().get_rank();
						n = par.get_nation();
					}
				}
			}
			if(!n) {
				cleanup_war(state, w, military::war_result::draw);
				continue;
			}
			w.set_primary_defender(n);
		}
		bool non_sq_war_goal = false;
		for(auto wg : w.get_wargoals_attached()) {
			// Has to truly be a status quo, not a pseudo status quo like the american cb on GFM
			if(wg.get_wargoal().get_type().get_type_bits() == cb_flag::po_status_quo) {
				// ignore status quo
			} else {
				non_sq_war_goal = true;
				break;
			}
		}
		if(!non_sq_war_goal)
			cleanup_war(state, w, military::war_result::draw);
	}


	//
	// wargoals that do not belong to a peace offer or war
	//
	for(auto wg : state.world.in_wargoal) {
		auto po = wg.get_peace_offer_from_peace_offer_item();
		auto wr = wg.get_war_from_wargoals_attached();
		if(!po && !wr)
			state.world.delete_wargoal(wg);
	}

	//
	// empty armies / navies or leaderless ones
	//
	for(uint32_t i = state.world.navy_size(); i-- > 0; ) {
		dcon::navy_id n{ dcon::navy_id::value_base_t(i) };
		if(state.world.navy_is_valid(n)) {
			auto rng = state.world.navy_get_navy_membership(n);
			if(!state.world.navy_get_battle_from_navy_battle_participation(n)) {
				if(rng.begin() == rng.end() || !state.world.navy_get_controller_from_navy_control(n)) {
					military::cleanup_navy(state, n);
				}
			}
		}
	}
	for(uint32_t i = state.world.army_size(); i-- > 0; ) {
		dcon::army_id n{ dcon::army_id::value_base_t(i) };
		if(state.world.army_is_valid(n)) {
			auto rng = state.world.army_get_army_membership(n);
			if(!state.world.army_get_battle_from_army_battle_participation(n)) {
				if(rng.begin() == rng.end() || (!state.world.army_get_controller_from_army_rebel_control(n) && !state.world.army_get_controller_from_army_control(n))) {
					military::cleanup_army(state, n);
				}
			}
		}
	}
}

void add_truce_between_sides(sys::state& state, dcon::war_id w, int32_t months) {
	auto wpar = state.world.war_get_war_participant(w);
	auto num_par = int32_t(wpar.end() - wpar.begin());
	auto end_truce = state.current_date + months * 31;

	for(int32_t i = 0; i < num_par; ++i) {
		auto this_par = *(wpar.begin() + i);
		auto this_nation = this_par.get_nation();

		auto attacker = this_par.get_is_attacker();

		for(int32_t j = i + 1; j < num_par; ++j) {
			auto other_par = *(wpar.begin() + j);
			auto other_nation = other_par.get_nation();

			if(!other_nation.get_overlord_as_subject().get_ruler() && attacker != other_par.get_is_attacker()) {
				auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(this_nation, other_nation);
				if(!rel) {
					rel = state.world.force_create_diplomatic_relation(this_nation, other_nation);
				}
				auto& current_truce = state.world.diplomatic_relation_get_truce_until(rel);
				if(!current_truce || current_truce < end_truce)
					state.world.diplomatic_relation_set_truce_until(rel, end_truce);
			}
		}
	}
}
void add_truce_from_nation(sys::state& state, dcon::war_id w, dcon::nation_id n, int32_t months) {
	auto end_truce = state.current_date + months * 31;
	bool attacker = military::is_attacker(state, w, n);

	for(auto par : state.world.war_get_war_participant(w)) {
		auto other_nation = par.get_nation();


		auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(n, other_nation);
		if(!rel) {
			rel = state.world.force_create_diplomatic_relation(n, other_nation);
		}
		auto& current_truce = state.world.diplomatic_relation_get_truce_until(rel);
		if(!current_truce || current_truce < end_truce)
			state.world.diplomatic_relation_set_truce_until(rel, end_truce);
	}
}

void add_truce(sys::state& state, dcon::nation_id a, dcon::nation_id b, int32_t days) {
	auto end_truce = state.current_date + days;

	auto rel = state.world.get_diplomatic_relation_by_diplomatic_pair(a, b);
	if(!rel) {
		rel = state.world.force_create_diplomatic_relation(a, b);
	}
	auto& current_truce = state.world.diplomatic_relation_get_truce_until(rel);
	if(!current_truce || current_truce < end_truce)
		state.world.diplomatic_relation_set_truce_until(rel, end_truce);
}

void implement_peace_offer(sys::state& state, dcon::peace_offer_id offer) {
	dcon::nation_id from = state.world.peace_offer_get_nation_from_pending_peace_offer(offer);
	dcon::nation_id target = state.world.peace_offer_get_target(offer);


	auto war = state.world.peace_offer_get_war_from_war_settlement(offer);


	if(war) {
		notification::post(state, notification::message{
			[from, target, pa = state.world.war_get_primary_attacker(war), pd = state.world.war_get_primary_defender(war), name = state.world.war_get_name(war), tag = state.world.war_get_over_tag(war), st = state.world.war_get_over_state(war)](sys::state& state, text::layout_base& contents) {
				text::substitution_map sub;
				text::add_to_substitution_map(sub, text::variable_type::order, std::string_view(""));
				text::add_to_substitution_map(sub, text::variable_type::second, text::get_adjective(state, pd));
				text::add_to_substitution_map(sub, text::variable_type::second_country, pd);
				text::add_to_substitution_map(sub, text::variable_type::first, text::get_adjective(state, pa));
				text::add_to_substitution_map(sub, text::variable_type::third, tag);
				text::add_to_substitution_map(sub, text::variable_type::state, st);

				std::string resolved_war_name = text::resolve_string_substitution(state, name, sub);
				text::add_line(state, contents, "msg_peace_offer_accepted_1", text::variable_type::x, target, text::variable_type::y, from, text::variable_type::val, std::string_view{resolved_war_name});
			},
			"msg_peace_offer_accepted_title",
			target, from, dcon::nation_id{},
			sys::message_base_type::peace_accepted,
			dcon::province_id{ }
		});
	}

	bool contains_sq = false;
	//implementation order matters
	for(auto wg_offered : state.world.peace_offer_get_peace_offer_item(offer)) {
		auto wg = wg_offered.get_wargoal();
		implement_war_goal(state, state.world.peace_offer_get_war_from_war_settlement(offer), wg.get_type(),
			wg.get_added_by(), wg.get_target_nation(), wg.get_secondary_nation(), wg.get_associated_state(), wg.get_associated_tag());
		if((wg.get_type().get_type_bits() & military::cb_flag::po_status_quo) != 0)
			contains_sq = true;
	}

	if(war) {
		auto truce_months = military::peace_offer_truce_months(state, offer);
		// remove successful WG
		auto offer_range = state.world.peace_offer_get_peace_offer_item(offer);
		while(offer_range.begin() != offer_range.end()) {
			state.world.delete_wargoal((*offer_range.begin()).get_wargoal());
		}

		if((state.world.war_get_primary_attacker(war) == from && state.world.war_get_primary_defender(war) == target)
			|| (contains_sq && military::is_attacker(state, war, from))) {

			if(state.world.war_get_is_great(war)) {
				if(state.world.peace_offer_get_is_concession(offer) == false) {
					for(auto par : state.world.war_get_war_participant(war)) {
						if(par.get_is_attacker() == false) {
							implement_war_goal(state, war, state.military_definitions.standard_great_war, from, par.get_nation(),
									dcon::nation_id{}, dcon::state_definition_id{}, dcon::national_identity_id{});
						}
					}
				} else {
					for(auto par : state.world.war_get_war_participant(war)) {
						if(par.get_is_attacker() == true) {
							implement_war_goal(state, war, state.military_definitions.standard_great_war, target, par.get_nation(),
									dcon::nation_id{}, dcon::state_definition_id{}, dcon::national_identity_id{});
						}
					}
				}
			}
			add_truce_between_sides(state, war, truce_months);
			cleanup_war(state, war,
					state.world.peace_offer_get_is_concession(offer) ? war_result::defender_won : war_result::attacker_won);

		} else if((state.world.war_get_primary_attacker(war) == target && state.world.war_get_primary_defender(war) == from)
			|| (contains_sq && !military::is_attacker(state, war, from))) {

			if(state.world.war_get_is_great(war)) {
				if(state.world.peace_offer_get_is_concession(offer) == false) {
					for(auto par : state.world.war_get_war_participant(war)) {
						if(par.get_is_attacker() == true) {
							implement_war_goal(state, war, state.military_definitions.standard_great_war, from, par.get_nation(),
									dcon::nation_id{}, dcon::state_definition_id{}, dcon::national_identity_id{});
						}
					}
				} else {
					for(auto par : state.world.war_get_war_participant(war)) {
						if(par.get_is_attacker() == false) {
							implement_war_goal(state, war, state.military_definitions.standard_great_war, target, par.get_nation(),
									dcon::nation_id{}, dcon::state_definition_id{}, dcon::national_identity_id{});
						}
					}
				}
			}
			add_truce_between_sides(state, war, truce_months);
			cleanup_war(state, war,
					state.world.peace_offer_get_is_concession(offer) ? war_result::attacker_won : war_result::defender_won);

		} else if(state.world.war_get_primary_attacker(war) == from || state.world.war_get_primary_defender(war) == from) {

			if(state.world.war_get_is_great(war) && state.world.peace_offer_get_is_concession(offer) == false) {
				implement_war_goal(state, war, state.military_definitions.standard_great_war, from, target, dcon::nation_id{},
						dcon::state_definition_id{}, dcon::national_identity_id{});
			}

			if(state.world.nation_get_owned_province_count(state.world.war_get_primary_attacker(war)) == 0) {
				add_truce_between_sides(state, war, truce_months);
				cleanup_war(state, war, war_result::defender_won);
			} else if(state.world.nation_get_owned_province_count(state.world.war_get_primary_defender(war)) == 0) {
				add_truce_between_sides(state, war, truce_months);
				cleanup_war(state, war, war_result::attacker_won);
			} else {
				add_truce_from_nation(state, war, target, truce_months);
				remove_from_war(state, war, target, state.world.peace_offer_get_is_concession(offer) == false);
			}
		} else if(state.world.war_get_primary_attacker(war) == target || state.world.war_get_primary_defender(war) == target) {

			if(state.world.war_get_is_great(war) && state.world.peace_offer_get_is_concession(offer) == true) {
				implement_war_goal(state, war, state.military_definitions.standard_great_war, target, from, dcon::nation_id{},
						dcon::state_definition_id{}, dcon::national_identity_id{});
			}

			if(state.world.nation_get_owned_province_count(state.world.war_get_primary_attacker(war)) == 0) {
				add_truce_between_sides(state, war, truce_months);
				cleanup_war(state, war, war_result::defender_won);
			} else if(state.world.nation_get_owned_province_count(state.world.war_get_primary_defender(war)) == 0) {
				add_truce_between_sides(state, war, truce_months);
				cleanup_war(state, war, war_result::attacker_won);
			} else {
				add_truce_from_nation(state, war, from, truce_months);
				remove_from_war(state, war, from, state.world.peace_offer_get_is_concession(offer) == true);
			}
		} else {
			assert(false);
		}
	} else { // crisis offer
		bool crisis_attackers_won = (from == state.primary_crisis_attacker) == (state.world.peace_offer_get_is_concession(offer) == false);

		auto truce_months = military::peace_offer_truce_months(state, offer);

		for(auto wg : state.world.peace_offer_get_peace_offer_item(offer)) {
			add_truce(state, wg.get_wargoal().get_added_by(), wg.get_wargoal().get_target_nation(), truce_months * 31);
		}

		for(auto swg : state.crisis_attacker_wargoals) {
			bool was_part_of_offer = false;
			for(auto wg : state.world.peace_offer_get_peace_offer_item(offer)) {
				if(wg.get_wargoal().get_added_by() == swg.added_by)
					was_part_of_offer = true;
			}

			if(!was_part_of_offer) {
				float prestige_loss = std::min(state.defines.war_failed_goal_prestige_base,
																	state.defines.war_failed_goal_prestige * state.defines.crisis_wargoal_prestige_mult *
																			nations::prestige_score(state, swg.added_by)) *
					state.world.cb_type_get_penalty_factor(swg.cb);
				nations::adjust_prestige(state, swg.added_by, prestige_loss);

				auto pop_militancy = state.defines.war_failed_goal_militancy * state.defines.crisis_wargoal_militancy_mult * state.world.cb_type_get_penalty_factor(swg.cb);
				if(pop_militancy > 0) {
					for(auto prv : state.world.nation_get_province_ownership(swg.added_by)) {
						for(auto pop : prv.get_province().get_pop_location()) {
							auto mil = pop_demographics::get_militancy(state, pop.get_pop());
							pop_demographics::set_militancy(state, pop.get_pop().id, std::min(mil + pop_militancy, 10.0f));
						}
					}
				}

				if(crisis_attackers_won) {
					// Wargoal added by attacker. They won, but leader ignored wargoal
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_attacker,
							-state.defines.crisis_winner_relations_impact);
				} else {
					// Wargoal added by attacker. They lost
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_defender,
							-state.defines.crisis_winner_relations_impact);
				}
			} else {
				if(crisis_attackers_won) {
					// Wargoal added by attacker. They won and leader enforced WG
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_attacker,
							state.defines.crisis_winner_relations_impact);
				} else {
					// Wargoal added by attacker. They lost and defender leader enforced WG
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_defender,
							state.defines.crisis_winner_relations_impact);
				}
			}
		}

		for(auto swg : state.crisis_attacker_wargoals) {
			bool was_part_of_offer = false;
			for(auto wg : state.world.peace_offer_get_peace_offer_item(offer)) {
				if(wg.get_wargoal().get_added_by() == swg.added_by)
					was_part_of_offer = true;
			}

			if(!was_part_of_offer) {
				float prestige_loss = std::min(state.defines.war_failed_goal_prestige_base,
																	state.defines.war_failed_goal_prestige * state.defines.crisis_wargoal_prestige_mult *
																			nations::prestige_score(state, swg.added_by)) *
					state.world.cb_type_get_penalty_factor(swg.cb);
				nations::adjust_prestige(state, swg.added_by, prestige_loss);

				auto pop_militancy = state.defines.war_failed_goal_militancy * state.defines.crisis_wargoal_militancy_mult * state.world.cb_type_get_penalty_factor(swg.cb);
				if(pop_militancy > 0) {
					for(auto prv : state.world.nation_get_province_ownership(swg.added_by)) {
						for(auto pop : prv.get_province().get_pop_location()) {
							auto mil = pop_demographics::get_militancy(state, pop.get_pop());
							pop_demographics::set_militancy(state, pop.get_pop().id, std::min(mil + pop_militancy, 10.0f));
						}
					}
				}

				if(crisis_attackers_won) {
					// Wargoal added by defender. They lost, but leader ignored wargoal
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_defender,
							-state.defines.crisis_winner_relations_impact);
				} else {
					// Wargoal added by defender. They won and defender leader enforced WG
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_attacker,
							-state.defines.crisis_winner_relations_impact);
				}
			} else {
				if(crisis_attackers_won) {
					// Wargoal added by defender. They lost and attacker leader enforced WG
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_attacker,
							state.defines.crisis_winner_relations_impact);
				} else {
					// Wargoal added by defender. They won and defender leader enforced WG
					nations::adjust_relationship(state, swg.added_by, state.primary_crisis_defender,
							state.defines.crisis_winner_relations_impact);
				}
			}
		}

		for(auto& par : state.crisis_participants) {
			if(!par.id)
				break;

			if(par.merely_interested == false && par.id != state.primary_crisis_attacker && par.id != state.primary_crisis_defender) {
				if(crisis_attackers_won != par.supports_attacker) {
					if(par.supports_attacker) {
						nations::adjust_relationship(state, par.id, state.primary_crisis_attacker,
								-state.defines.crisis_winner_relations_impact);
					} else {
						nations::adjust_relationship(state, par.id, state.primary_crisis_defender,
								-state.defines.crisis_winner_relations_impact);
					}
				} else {
					if(par.supports_attacker) {
						nations::adjust_relationship(state, par.id, state.primary_crisis_attacker,
								state.defines.crisis_winner_relations_impact);
					} else {
						nations::adjust_relationship(state, par.id, state.primary_crisis_defender,
								state.defines.crisis_winner_relations_impact);
					}
				}
			}
		}

		if(crisis_attackers_won) {

			float p_factor = 0.05f * (state.defines.crisis_winner_prestige_factor_base +
											 state.defines.crisis_winner_prestige_factor_year * float(state.current_date.value) / float(365));

			nations::adjust_prestige(state, state.primary_crisis_defender,
					-p_factor * nations::prestige_score(state, state.primary_crisis_attacker));
			nations::adjust_prestige(state, state.primary_crisis_attacker,
					p_factor * nations::prestige_score(state, state.primary_crisis_attacker));

			auto rp_ideology = state.world.nation_get_ruling_party(state.primary_crisis_defender).get_ideology();
			if(rp_ideology) {
				for(auto prv : state.world.nation_get_province_ownership(state.primary_crisis_defender)) {
					auto& cur_loyalty = prv.get_province().get_party_loyalty(rp_ideology);
					prv.get_province().set_party_loyalty(rp_ideology, cur_loyalty * (1.0f - state.defines.party_loyalty_hit_on_war_loss));
				}
			}
		} else {

			float p_factor = 0.05f * (state.defines.crisis_winner_prestige_factor_base +
											 state.defines.crisis_winner_prestige_factor_year * float(state.current_date.value) / float(365));

			nations::adjust_prestige(state, state.primary_crisis_attacker,
					-p_factor * nations::prestige_score(state, state.primary_crisis_attacker));
			nations::adjust_prestige(state, state.primary_crisis_defender,
					p_factor * nations::prestige_score(state, state.primary_crisis_attacker));

			auto rp_ideology = state.world.nation_get_ruling_party(state.primary_crisis_attacker).get_ideology();
			if(rp_ideology) {
				for(auto prv : state.world.nation_get_province_ownership(state.primary_crisis_attacker)) {
					auto& cur_loyalty = prv.get_province().get_party_loyalty(rp_ideology);
					prv.get_province().set_party_loyalty(rp_ideology, cur_loyalty * (1.0f - state.defines.party_loyalty_hit_on_war_loss));
				}
			}
		}
	}

	state.world.peace_offer_set_war_from_war_settlement(offer, dcon::war_id{});
	state.world.peace_offer_set_is_crisis_offer(offer, false);
}

void reject_peace_offer(sys::state& state, dcon::peace_offer_id offer) {
	dcon::nation_id from = state.world.peace_offer_get_nation_from_pending_peace_offer(offer);
	dcon::nation_id target = state.world.peace_offer_get_target(offer);
	notification::message m;

	auto war = state.world.peace_offer_get_war_from_war_settlement(offer);

	if(war) {
		notification::post(state, notification::message{
			[from, target, pa = state.world.war_get_primary_attacker(war), pd = state.world.war_get_primary_defender(war), name = state.world.war_get_name(war), tag = state.world.war_get_over_tag(war), st = state.world.war_get_over_state(war)](sys::state& state, text::layout_base& contents) {
				text::substitution_map sub;
				text::add_to_substitution_map(sub, text::variable_type::order, std::string_view(""));
				text::add_to_substitution_map(sub, text::variable_type::second, text::get_adjective(state, pd));
				text::add_to_substitution_map(sub, text::variable_type::second_country, pd);
				text::add_to_substitution_map(sub, text::variable_type::first, text::get_adjective(state, pa));
				text::add_to_substitution_map(sub, text::variable_type::third, tag);
				text::add_to_substitution_map(sub, text::variable_type::state, st);

				std::string resolved_war_name = text::resolve_string_substitution(state, name, sub);
				text::add_line(state, contents, "msg_peace_offer_rejected_1", text::variable_type::x, target, text::variable_type::y, from, text::variable_type::val, std::string_view{resolved_war_name});
			},
			"msg_peace_offer_rejected_title",
			target, from, dcon::nation_id{},
			sys::message_base_type::peace_rejected,
			dcon::province_id{ }
		});
	}

	// TODO: detect
	/*
	If a "good" peace offer is refused, the refusing nation gains define:GOOD_PEACE_REFUSAL_WAREXH war exhaustion and all of its
	pops gain define:GOOD_PEACE_REFUSAL_MILITANCY. What counts as a good offer, well if the peace offer is considered "better"
	than expected. This seems to be a complicated thing to calculate involving: the direction the war is going in (sign of the
	latest war score change), the overall quantity of forces on each side (with navies counting for less), time since the war
	began, war exhaustion, war score, the peace cost of the offer, and whether the recipient will be annexed as a result.
	*/

	state.world.peace_offer_set_war_from_war_settlement(offer, dcon::war_id{});
	state.world.peace_offer_set_is_crisis_offer(offer, false);
}

void update_ticking_war_score(sys::state& state) {
	for(auto wg : state.world.in_wargoal) {
		auto war = wg.get_war_from_wargoals_attached();
		if(!war)
			continue;

		auto attacker_goal = military::is_attacker(state, war, wg.get_added_by());
		auto role = attacker_goal ? war_role::attacker : war_role::defender;

		/*
		#### Occupation score

		Percentage occupied is the share of victory points in the country under occupation.

		Increases by occupation-percentage x define:TWS_FULFILLED_SPEED (up to define:TWS_CB_LIMIT_DEFAULT) when the percentage
		occupied is >= define:TWS_FULFILLED_IDLE_SPACE or when the occupation percentage is > 0 and the current occupation score
		is negative. If there is no occupation, the score decreases by define:TWS_NOT_FULFILLED_SPEED. This can only take the
		score into negative after define:TWS_GRACE_PERIOD_DAYS, at which point it can go to -define:TWS_CB_LIMIT_DEFAULT.
		*/

		auto bits = wg.get_type().get_type_bits();
		static float score = 0;
		if((bits & (cb_flag::po_annex | cb_flag::po_transfer_provinces | cb_flag::po_demand_state)) != 0) {
			// Calculate occupations
			float total_points = 0.0f;
			float occupied = 0.0f;
			if(wg.get_associated_state()) {
				for(auto prv : wg.get_associated_state().get_abstract_state_membership()) {
					if(prv.get_province().get_nation_from_province_ownership() == wg.get_target_nation()) {
						score = (float) province_point_cost(state, prv.get_province(), wg.get_target_nation());
						total_points += score;
						occupied += share_province_score_for_war_occupation(state, war, prv.get_province()) * score;
					}
				}
			} else if((bits & cb_flag::po_annex) != 0) {
				for(auto prv : wg.get_target_nation().get_province_ownership()) {
					score = (float)province_point_cost(state, prv.get_province(), wg.get_target_nation());
					total_points += score;
					occupied += share_province_score_for_war_occupation(state, war, prv.get_province()) * score;
				}
			} else if(auto allowed_states = wg.get_type().get_allowed_states(); allowed_states) {
				auto from_slot = wg.get_secondary_nation().id ? wg.get_secondary_nation().id : wg.get_associated_tag().get_nation_from_identity_holder().id;
				bool is_lib = (bits & cb_flag::po_transfer_provinces) != 0;
				for(auto st : wg.get_target_nation().get_state_ownership()) {
					if(trigger::evaluate(state, allowed_states, trigger::to_generic(st.get_state().id), trigger::to_generic(wg.get_added_by().id), is_lib ? trigger::to_generic(from_slot) : trigger::to_generic(wg.get_added_by().id))) {
						province::for_each_province_in_state_instance(state, st.get_state(), [&](dcon::province_id prv) {
							score = (float)province_point_cost(state, prv, wg.get_target_nation());
							total_points += score;
							occupied += share_province_score_for_war_occupation(state, war, prv) * score;
						});
					}
				}
			}

			// Adjust warscore based on occupation rates
			if(total_points > 0.0f) {
				float fraction = occupied / total_points;
				if(fraction >= state.defines.tws_fulfilled_idle_space || (wg.get_ticking_war_score() < 0 && occupied > 0.0f)) {
					wg.set_ticking_war_score(wg.get_ticking_war_score() + state.defines.tws_fulfilled_speed * fraction);
				} else if(occupied == 0.0f) {
					// Ticking warscore may go into negative only after grace period ends
					// Ticking warscore may drop to zero before grace period ends
					if(wg.get_ticking_war_score() > 0.0f || war.get_start_date() + int32_t(state.defines.tws_grace_period_days) <= state.current_date) {
						wg.set_ticking_war_score(wg.get_ticking_war_score() - state.defines.tws_not_fulfilled_speed);
					}
					}
				}
			}

		// Ticking warscope for make_puppet war
		// If capital of the target nation is occupied - increase ticking warscore
		// If any province of the target nation is occupied - no changes
		// Otherwise, after grace period, decrease ticking warscore
		if((bits & cb_flag::po_make_puppet) != 0 || (bits & cb_flag::po_make_substate) != 0) {
			auto target = wg.get_target_nation().get_capital();
			bool any_occupied = false;
			for(auto prv : wg.get_target_nation().get_province_ownership()) {
				if(!prv.get_province().get_is_colonial() && get_role(state, war, prv.get_province().get_nation_from_province_control()) == role) {
					any_occupied = true;
				}
			}

			if(get_role(state, war, target.get_nation_from_province_control()) == role) {
				wg.set_ticking_war_score(wg.get_ticking_war_score() + state.defines.tws_fulfilled_speed);
			} else if(any_occupied) {
				// We hold some non-colonial province of the target, stay at zero
			}
			// Ticking warscore may go into negative only after grace period ends
			// Ticking warscore may drop to zero before grace period ends
			else if(wg.get_ticking_war_score() > 0.0f || war.get_start_date() + int32_t(state.defines.tws_grace_period_days) <= state.current_date) {
				wg.set_ticking_war_score(wg.get_ticking_war_score() - state.defines.tws_not_fulfilled_speed);
			}
		}

		if(wg.get_type().get_tws_battle_factor() > 0) {

			/*
			#### Battle score

			- zero if fewer than define:TWS_BATTLE_MIN_COUNT have been fought
			- only if the war goal has tws_battle_factor > 0
			- calculate relative losses for each side (something on the order of the difference in losses / 10,000 for land combat
			or the difference in losses / 10 for sea combat) with the points going to the winner, and then take the total of the
			relative loss scores for both sides and divide by the relative loss score for the defender.
			- subtract from tws_battle_factor and then divide by define:TWS_BATTLE_MAX_ASPECT (limited to -1 to +1). This then
			works is the occupied percentage described below.
			*/
			if(war.get_number_of_battles() >= uint16_t(state.defines.tws_battle_min_count)) {

				float ratio = 0.0f;
				if(attacker_goal) {
					ratio = war.get_defender_battle_score() > 0.0f ? war.get_attacker_battle_score() / war.get_defender_battle_score() : 10.0f;
				} else {
					ratio = war.get_attacker_battle_score() > 0.0f ? war.get_defender_battle_score() / war.get_attacker_battle_score() : 10.0f;
				}
				if(ratio >= wg.get_type().get_tws_battle_factor()) {
					auto effective_percentage = std::min(ratio / state.defines.tws_battle_max_aspect, 1.0f);
					wg.set_ticking_war_score(wg.get_ticking_war_score() + state.defines.tws_fulfilled_speed * effective_percentage);
				} else if(ratio <= 1.0f / wg.get_type().get_tws_battle_factor() && ratio > 0.0f) {
					auto effective_percentage = std::min(1.0f / (ratio * state.defines.tws_battle_max_aspect), 1.0f);
					wg.set_ticking_war_score(wg.get_ticking_war_score() - state.defines.tws_fulfilled_speed * effective_percentage);
				} else if(ratio == 0.0f) {
					wg.set_ticking_war_score(wg.get_ticking_war_score() - state.defines.tws_fulfilled_speed);
				}
			}
		}

		// Ticking warscore may not be bigger than 2x the wargoal enforcement cost
		auto max_score = peace_cost(state, war, wg.get_type(), wg.get_added_by(), wg.get_target_nation(), wg.get_secondary_nation(), wg.get_associated_state(), wg.get_associated_tag()) * 2.f;
		wg.set_ticking_war_score(std::clamp(wg.get_ticking_war_score(), -float(max_score), float(max_score)));
	}
}

float primary_warscore_from_blockades(sys::state& state, dcon::war_id w) {
	auto pattacker = state.world.war_get_primary_attacker(w);
	auto pdefender = state.world.war_get_primary_defender(w);

	auto d_cpc = state.world.nation_get_central_ports(pdefender);
	int32_t d_blockaded_in_war = 0;
	for(auto p : state.world.nation_get_province_ownership(pdefender)) {
		if(military::province_is_blockaded(state, p.get_province()) && !province::is_overseas(state, p.get_province().id)) {
			for(auto v : state.world.province_get_navy_location(p.get_province().get_port_to())) {
				if(!v.get_navy().get_is_retreating() && !v.get_navy().get_battle_from_navy_battle_participation()) {
					if(military::get_role(state, w, v.get_navy().get_controller_from_navy_control()) == military::war_role::attacker) {
						++d_blockaded_in_war;
						break; // out of inner loop
					}
				}
			}
		}
	}
	auto def_b_frac = std::clamp(d_cpc > 0 ? float(d_blockaded_in_war) / float(d_cpc) : 0.0f, 0.0f, 1.0f);

	int32_t a_blockaded_in_war = 0;
	for(auto p : state.world.nation_get_province_ownership(pattacker)) {
		if(military::province_is_blockaded(state, p.get_province()) && !province::is_overseas(state, p.get_province().id)) {
			for(auto v : state.world.province_get_navy_location(p.get_province().get_port_to())) {
				if(!v.get_navy().get_is_retreating() && !v.get_navy().get_battle_from_navy_battle_participation()) {
					if(military::get_role(state, w, v.get_navy().get_controller_from_navy_control()) == military::war_role::defender) {
						++a_blockaded_in_war;
						break; // out of inner loop
					}
				}
			}
		}
	}
	auto a_cpc = state.world.nation_get_central_ports(pattacker);
	auto att_b_frac = std::clamp(a_cpc > 0 ? float(a_blockaded_in_war) / float(a_cpc) : 0.0f, 0.0f, 1.0f);

	return 25.0f * (def_b_frac - att_b_frac);
}

float primary_warscore(sys::state& state, dcon::war_id w) {
	// return immediately if one side has 100% warscore from occupation (full occupation). This supercedes all else
	auto occupation_score = primary_warscore_from_occupation(state, w);
	if(occupation_score >= 100.0f || occupation_score <= -100.0f) {
		return std::clamp(occupation_score, -100.0f, 100.0f);
	}
	return std::clamp(
		// US5AC4
		occupation_score
		// US5AC1
		+ primary_warscore_from_battles(state, w)
		// US5AC2
		+ primary_warscore_from_blockades(state, w)
		// US5AC3
		+ primary_warscore_from_war_goals(state, w), -100.0f, 100.0f);
}

float primary_warscore_from_occupation(sys::state& state, dcon::war_id w) {
	float total = 0.0f;

	auto pattacker = state.world.war_get_primary_attacker(w);
	auto pdefender = state.world.war_get_primary_defender(w);

	float sum_attacker_prov_values = 0;
	float sum_attacker_occupied_values = 0;
	for(auto prv : state.world.nation_get_province_ownership(pattacker)) {
		auto v = (float) province_point_cost(state, prv.get_province(), pattacker);
		sum_attacker_prov_values += v;
		sum_attacker_occupied_values += share_province_score_for_war_occupation(state, w, prv.get_province()) * v;
	}

	float sum_defender_prov_values = 0;
	float sum_defender_occupied_values = 0;
	for(auto prv : state.world.nation_get_province_ownership(pdefender)) {
		auto v = (float) province_point_cost(state, prv.get_province(), pdefender);
		sum_defender_prov_values += v;
		sum_defender_occupied_values += share_province_score_for_war_occupation(state, w, prv.get_province()) * v;
	}
	// if one side occupues 100% of victory points, then it is 100 warscore no matter what the other side may occupy
	if(sum_defender_prov_values > 0) {
		float defender_total = (sum_defender_occupied_values * 100.0f) / sum_defender_prov_values;
		if(defender_total >= 100.0f) {
			return defender_total;
		}
		else {
			total += defender_total;
		}
	}
		
	if(sum_attacker_prov_values > 0) {
		float attacker_total = (sum_attacker_occupied_values * 100.0f) / sum_attacker_prov_values;
		if(attacker_total >= 100.0f) {
			return -attacker_total;
		}
		else {
			total -= attacker_total;
		}
	}

	return total;
}
float primary_warscore_from_battles(sys::state& state, dcon::war_id w) {
	return std::clamp(state.world.war_get_attacker_battle_score(w) - state.world.war_get_defender_battle_score(w),
			-state.defines.max_warscore_from_battles, state.defines.max_warscore_from_battles);
}
float primary_warscore_from_war_goals(sys::state& state, dcon::war_id w) {
	float total = 0.0f;

	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if(is_attacker(state, w, wg.get_wargoal().get_added_by())) {
			total += wg.get_wargoal().get_ticking_war_score();
		} else {
			total -= wg.get_wargoal().get_ticking_war_score();
		}
	}

	return total;
}

float directed_warscore(
	sys::state& state,
	dcon::war_id w,
	dcon::nation_id potential_beneficiary,
	dcon::nation_id target
) {
	float total = 0.0f;

	auto beneficiary_is_primary_attacker = state.world.war_get_primary_attacker(w) == potential_beneficiary;
	auto beneficiary_is_primary_defender = state.world.war_get_primary_defender(w) == potential_beneficiary;

	auto beneficiary_is_war_leader = beneficiary_is_primary_attacker || beneficiary_is_primary_defender;

	auto target_is_primary_attacker = state.world.war_get_primary_attacker(w) == target;
	auto target_is_primary_defender = state.world.war_get_primary_defender(w) == target;

	auto target_is_war_leader = target_is_primary_attacker || target_is_primary_defender;

	if(beneficiary_is_primary_attacker && target_is_primary_defender)
		return primary_warscore(state, w);
	if(target_is_primary_attacker && beneficiary_is_primary_defender)
		return -primary_warscore(state, w);

	float beneficiary_score_from_occupation = 0;
	float beneficiary_potential_score_from_occupation = 0;
	for(auto prv : state.world.nation_get_province_ownership(target)) {
		auto v = (float) province_point_cost(state, prv.get_province(), target);
		beneficiary_potential_score_from_occupation += v;

		if(beneficiary_is_primary_attacker || beneficiary_is_primary_defender) {
			beneficiary_score_from_occupation += share_province_score_for_war_occupation(state, w, prv.get_province()) * v;
		} else {
			if(prv.get_province().get_nation_from_province_control() == potential_beneficiary)
				beneficiary_score_from_occupation += v;
		}
	}

	float against_beneficiary_score_from_occupation = 0;
	float against_beneficiary_potential_score_from_occupation = 0;
	for(auto prv : state.world.nation_get_province_ownership(potential_beneficiary)) {
		auto v = (float) province_point_cost(state, prv.get_province(), potential_beneficiary);
		against_beneficiary_potential_score_from_occupation += v;
		against_beneficiary_score_from_occupation += share_province_score_for_war_occupation(state, w, prv.get_province()) * v;
	}

	// if one country has full occupied the other (100% occupation warscore), then stick return early as it supercedes all alse
	if(beneficiary_potential_score_from_occupation > 0) {
		float beneficiary_occupation_score = (beneficiary_score_from_occupation * 100.0f / beneficiary_potential_score_from_occupation);
		if(beneficiary_occupation_score >= 100.0f) {
			return beneficiary_occupation_score;
		}
		else {
			total += beneficiary_occupation_score;
		}
		
	}
		

	if(against_beneficiary_potential_score_from_occupation > 0) {
		float against_beneficiary_occupation_score = (against_beneficiary_score_from_occupation * 100.0f / against_beneficiary_potential_score_from_occupation);
		if(against_beneficiary_occupation_score >= 100.0f) {
			return -against_beneficiary_occupation_score;
		}
		else {
			total -= against_beneficiary_occupation_score;
		}
	}
		

	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		auto wargoal_is_added_by_beneficiary = wg.get_wargoal().get_added_by() == potential_beneficiary;
		auto wargoal_is_added_by_target = wg.get_wargoal().get_added_by() == target;
		auto wargoal_targets_beneficiary = wg.get_wargoal().get_target_nation() == potential_beneficiary;
		auto wargoal_targets_target = wg.get_wargoal().get_target_nation() == target;

		if(
			(wargoal_is_added_by_beneficiary || beneficiary_is_war_leader) && wargoal_targets_target
		) {
			total += wg.get_wargoal().get_ticking_war_score();
		} else if(
			wargoal_is_added_by_target && (wargoal_targets_beneficiary || beneficiary_is_war_leader)
		) {
			total -= wg.get_wargoal().get_ticking_war_score();
		} else if(
			wargoal_is_added_by_beneficiary	&& (wargoal_targets_target || target_is_war_leader)
		) {
			total += wg.get_wargoal().get_ticking_war_score();
		} else if(
			(wargoal_is_added_by_target || target_is_war_leader) && wargoal_targets_beneficiary
		) {
			total -= wg.get_wargoal().get_ticking_war_score();
		}
	}

	auto d_cpc = state.world.nation_get_central_ports(target);
	int32_t d_blockaded_in_war = 0;
	for(auto p : state.world.nation_get_province_ownership(target)) {
		if(military::province_is_blockaded(state, p.get_province()) && !province::is_overseas(state, p.get_province().id)) {
			for(auto v : state.world.province_get_navy_location(p.get_province().get_port_to())) {
				if(!v.get_navy().get_is_retreating() && !v.get_navy().get_battle_from_navy_battle_participation()) {

					if(beneficiary_is_primary_attacker) {
						if(get_role(state, w, v.get_navy().get_controller_from_navy_control()) == war_role::attacker) {
							++d_blockaded_in_war;
							break; // out of inner loop
						}
					} else if(beneficiary_is_primary_defender) {
						if(get_role(state, w, v.get_navy().get_controller_from_navy_control()) == war_role::defender) {
							++d_blockaded_in_war;
							break; // out of inner loop
						}
					} else {
						if(v.get_navy().get_controller_from_navy_control() == potential_beneficiary) {
							++d_blockaded_in_war;
							break; // out of inner loop
						}
					}
				}
			}
		}
	}
	auto def_b_frac = std::clamp(d_cpc > 0 ? float(d_blockaded_in_war) / float(d_cpc) : 0.0f, 0.0f, 1.0f);

	int32_t a_blockaded_in_war = 0;
	for(auto p : state.world.nation_get_province_ownership(potential_beneficiary)) {
		if(military::province_is_blockaded(state, p.get_province()) && !province::is_overseas(state, p.get_province().id)) {
			for(auto v : state.world.province_get_navy_location(p.get_province().get_port_to())) {
				if(!v.get_navy().get_is_retreating() && !v.get_navy().get_battle_from_navy_battle_participation()) {
					if(target_is_primary_attacker) {
						if(get_role(state, w, v.get_navy().get_controller_from_navy_control()) == war_role::attacker) {
							++a_blockaded_in_war;
							break; // out of inner loop
						}
					} else if(target_is_primary_defender) {
						if(get_role(state, w, v.get_navy().get_controller_from_navy_control()) == war_role::defender) {
							++a_blockaded_in_war;
							break; // out of inner loop
						}
					} else {
						if(v.get_navy().get_controller_from_navy_control() == target) {
							++a_blockaded_in_war;
							break; // out of inner loop
						}
					}
				}
			}
		}
	}
	auto a_cpc = state.world.nation_get_central_ports(potential_beneficiary);
	auto att_b_frac = std::clamp(a_cpc > 0 ? float(a_blockaded_in_war) / float(a_cpc) : 0.0f, 0.0f, 1.0f);

	total += 25.0f * (def_b_frac - att_b_frac);

	return std::clamp(total, 0.0f, 100.0f);
}


bool try_force_peace(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::war_id in_war, dcon::peace_offer_id pending_offer) {
	auto directed_warscore = military::directed_warscore(state, in_war, source, target);
	// check gamerule to see if auto concession peaces can be rejected
	if(gamerule::check_gamerule(state, state.hardcoded_gamerules.auto_concession_peace, uint8_t(gamerule::auto_concession_peace_settings::cannot_reject))) {
		// A concession offer must be accepted when target concedes all wargoals
		if(directed_warscore < 0.0f && state.world.peace_offer_get_is_concession(pending_offer)) {
			if(military::cost_of_peace_offer(state, pending_offer) >= 100) {
				military::implement_peace_offer(state, pending_offer);
				return true;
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

				if(target == state.local_player_nation) {
					sound::play_interface_sound(state, sound::get_enemycapitulated_sound(state), state.user_settings.interface_volume * state.user_settings.master_volume);
				}
				return true;
			}
		}
	}

	
	// A peace offer must be accepted when war score reaches 100.
	if(directed_warscore >= 100.0f && (!state.world.nation_get_is_player_controlled(target) || !state.world.peace_offer_get_is_concession(pending_offer)) && military::cost_of_peace_offer(state, pending_offer) <= 100) {
		military::implement_peace_offer(state, pending_offer);

		if(target == state.local_player_nation) {
			sound::play_interface_sound(state, sound::get_wecapitulated_sound(state), state.user_settings.interface_volume * state.user_settings.master_volume);
		}
		return true;
	}
	else {
		return false;
	}
}



void upgrade_ship(sys::state& state, dcon::ship_id ship, dcon::unit_type_id new_type) {
	state.world.ship_set_type(ship, new_type);
	state.world.ship_set_strength(ship, 0.01f);
}
void upgrade_regiment(sys::state& state, dcon::regiment_id ship, dcon::unit_type_id new_type) {
	state.world.regiment_set_type(ship, new_type);
	state.world.regiment_set_strength(ship, 0.01f);
}

bool can_embark_onto_sea_tile(sys::state& state, dcon::nation_id from, dcon::province_id p, dcon::army_id a) {
	int32_t max_cap = 0;
	for(auto n : state.world.province_get_navy_location(p)) {
		if(n.get_navy().get_controller_from_navy_control() == from &&
				!bool(n.get_navy().get_battle_from_navy_battle_participation())) {
			max_cap = std::max(free_transport_capacity(state, n.get_navy()), max_cap);
		}
	}
	auto regs = state.world.army_get_army_membership(a);
	return int32_t(regs.end() - regs.begin()) <= max_cap;
}

dcon::navy_id find_embark_target(sys::state& state, dcon::nation_id from, dcon::province_id p, dcon::army_id a) {
	auto regs = state.world.army_get_army_membership(a);
	int32_t count = int32_t(regs.end() - regs.begin());

	int32_t max_cap = 0;
	for(auto n : state.world.province_get_navy_location(p)) {
		if(n.get_navy().get_controller_from_navy_control() == from) {
			if(free_transport_capacity(state, n.get_navy()) >= count)
				return n.get_navy();
		}
	}
	return dcon::navy_id{};
}

float effective_army_speed(sys::state& state, dcon::army_id a) {
	auto owner = state.world.army_get_controller_from_army_control(a);
	if(!owner)
		owner = state.world.rebel_faction_get_ruler_from_rebellion_within(state.world.army_get_controller_from_army_rebel_control(a));

	float min_speed = 10000.0f;
	for(auto reg : state.world.army_get_army_membership(a)) {
		auto reg_speed = state.world.nation_get_unit_stats(owner, reg.get_regiment().get_type()).maximum_speed;
		min_speed = std::min(min_speed, reg_speed);
	}

	/*
	 slowest ship or regiment x
	 (possibly-some-modifier-for-crossing-water) x (define:LAND_SPEED_MODIFIER or define:NAVAL_SPEED_MODIFIER) x (leader-speed-trait
	 + 1)
	 (Speed bonus from railroads & modifiers are handled by the movement_cost modifier, which is subtracted by the distance later)
	*/
	auto leader = state.world.army_get_general_from_army_leadership(a);
	auto bg = get_leader_background_wrapper(state, leader);
	auto per = get_leader_personality_wrapper(state, leader);
	auto leader_move = state.world.leader_trait_get_speed(bg) + state.world.leader_trait_get_speed(per);
	// US8AC1 Army can be commanded to "Strategic Redeployment" increasing its speed but limiting org to 10%
	// Yes, it applies the infrastructure bonus again
	auto special_order_mod = state.world.army_get_special_order(a) == military::special_army_order::strategic_redeployment ? (state.defines.strategic_redeployment_speed_modifier +
		state.defines.strategic_redeployment_infrastructure_factor * state.world.province_get_building_level(state.world.army_get_location_from_army_location(a), uint8_t(economy::province_building_type::railroad)) *
								state.economy_definitions.building_definitions[int32_t(economy::province_building_type::railroad)].infrastructure) : 1.f;
	return min_speed * (state.world.army_get_is_retreating(a) ? 2.0f : 1.0f) * (leader_move + 1.0f) * special_order_mod * state.defines.land_speed_modifier;
}
float effective_navy_speed(sys::state& state, dcon::navy_id n) {
	auto owner = state.world.navy_get_controller_from_navy_control(n);

	float min_speed = 10000.0f;
	for(auto reg : state.world.navy_get_navy_membership(n)) {
		auto reg_speed = state.world.nation_get_unit_stats(owner, reg.get_ship().get_type()).maximum_speed;
		min_speed = std::min(min_speed, reg_speed);
	}

	auto leader = state.world.navy_get_admiral_from_navy_leadership(n);
	auto bg = get_leader_background_wrapper(state, leader);
	auto per = get_leader_personality_wrapper(state, leader);
	auto leader_move = state.world.leader_trait_get_speed(bg) + state.world.leader_trait_get_speed(per);
	return min_speed * (leader_move + 1.0f);
}
float get_avg_movement_cost_modifier(const sys::state& state, dcon::nation_id as_nation, dcon::province_id prov_a, dcon::province_id prov_b) {
	// take the average of the modifiers in the two provinces. If prov is a sea prov use 1.0f as the movement_cost.
	float prov_a_mod = province::is_land(state, prov_a) ? std::max(province::get_province_modifier_without_hostile_buildings(state, as_nation, prov_a, sys::provincial_mod_offsets::movement_cost) + 1.0f, 0.01f) : 1.0f;
	float prov_b_mod = province::is_land(state, prov_b) ? std::max(province::get_province_modifier_without_hostile_buildings(state, as_nation, prov_b, sys::provincial_mod_offsets::movement_cost) + 1.0f, 0.01f) : 1.0f;
	float avg_mods = (prov_a_mod + prov_b_mod) / 2.0f;
	return avg_mods;
}

float get_avg_movement_cost_modifier_unowned(sys::state& state, dcon::province_id prov_a, dcon::province_id prov_b) {
	// take the average of the modifiers in the two provinces. If prov is a sea prov use 1.0f as the movement_cost.
	float prov_a_mod = province::is_land(state, prov_a) ? province::movement_cost(state, prov_a) : 1.0f;
	float prov_b_mod = province::is_land(state, prov_b) ? province::movement_cost(state, prov_b) : 1.0f;
	float avg_mods = (prov_a_mod + prov_b_mod) / 2.0f;
	return avg_mods;
}

float effective_military_distance(sys::state& state, dcon::nation_id as_nation, dcon::province_id from, dcon::province_id to) {
	auto adj = state.world.get_province_adjacency_by_province_pair(from, to);
	float distance = province::distance_km(state, adj);
	float avg_mods = get_avg_movement_cost_modifier(state, as_nation, from, to);
	float effective_distance = std::max(0.1f, distance * avg_mods);
	return effective_distance;
}

float movement_time_from_to(sys::state& state, dcon::army_id a, dcon::province_id from, dcon::province_id to) {
	auto controller = state.world.army_get_controller_from_army_control(a);
	float effective_distance = effective_military_distance(state, controller, from, to);

	float effective_speed = effective_army_speed(state, a);

	float days = effective_speed > 0.0f ? effective_distance / (effective_speed * state.defines.alice_army_marching_hours_per_day) : 50;
	assert(days > 0.0f);
	return days;
}
float movement_time_from_to(sys::state& state, dcon::navy_id n, dcon::province_id from, dcon::province_id to) {
	auto controller = state.world.navy_get_controller_from_navy_control(n);
	float effective_distance = effective_military_distance(state, controller, from, to);

	float effective_speed = effective_navy_speed(state, n);

	float days = effective_speed > 0.0f ? effective_distance / (effective_speed * state.defines.alice_navy_sailing_hours_per_day) : 50;
	assert(days > 0.0f);
	return days;
}

arrival_time_info_raw arrival_time_to_in_days(sys::state& state, dcon::army_id a, dcon::province_id to, dcon::province_id from) {
	auto float_days = movement_time_from_to(state, a, from, to);

	float travel_days = std::ceil(float_days);
	float extra_days = travel_days - float_days;

	return arrival_time_info_raw{ .travel_days = int32_t(travel_days), .unused_travel_days = extra_days };
}

arrival_time_info_raw arrival_time_to_in_days(sys::state& state, dcon::navy_id n, dcon::province_id to, dcon::province_id from) {
	auto float_days = movement_time_from_to(state, n, from, to);

	float travel_days = std::ceil(float_days);
	float extra_days = travel_days - float_days;

	return arrival_time_info_raw{ .travel_days = int32_t(travel_days), .unused_travel_days = extra_days };
}

arrival_time_info arrival_time_to(sys::state& state, dcon::army_id a, dcon::province_id p) {

	auto arrival_raw_data = arrival_time_to_in_days(state, a, p, state.world.army_get_location_from_army_location(a));

	return arrival_time_info{ .arrival_time = state.current_date + arrival_raw_data.travel_days, .unused_travel_days = arrival_raw_data.unused_travel_days };
}
arrival_time_info arrival_time_to(sys::state& state, dcon::navy_id n, dcon::province_id p) {
	auto arrival_raw_data = arrival_time_to_in_days(state, n, p, state.world.navy_get_location_from_navy_location(n));


	return arrival_time_info{ .arrival_time = state.current_date + arrival_raw_data.travel_days, .unused_travel_days = arrival_raw_data.unused_travel_days };
}
uint16_t crossing_type_to_battle_regiment_type(crossing_type crossing_type) {
	switch(crossing_type) {
	case crossing_type::none:
		return battle_regiment::crossing_none;
	case crossing_type::river:
		return battle_regiment::crossing_river;
	case crossing_type::sea:
		return battle_regiment::crossing_strait;
	default:
		assert(false && "Invalid crossing type passed to crossing_type_to_battle_regiment_type");
		return battle_regiment::crossing_none;
	}
}

void add_regiment_to_reserves(sys::state& state, dcon::dcon_vv_fat_id<battle_regiment> reserves, battle_regiment reg) {
	reserves.push_back(reg);

}

void update_land_battle_combat_width(sys::state& state, dcon::land_battle_id battle) {
	int32_t previous_combat_width = state.world.land_battle_get_combat_width(battle);
	int32_t new_combat_width = int32_t(max_combat_width);
	for(auto a : state.world.land_battle_get_army_battle_participation(battle)) {
		auto army_owner = state.world.army_get_controller_from_army_control(a.get_army());
		auto army_owner_combat_width = int32_t(state.world.nation_get_modifier_values(army_owner, sys::national_mod_offsets::combat_width) + state.defines.base_combat_width);
		new_combat_width = std::min(army_owner_combat_width, new_combat_width);
	}
	auto battle_location = state.world.land_battle_get_location_from_land_battle_location(battle);
	auto prov_width_modifier = state.world.province_get_modifier_values(battle_location, sys::provincial_mod_offsets::combat_width) + 1.0f;
	new_combat_width = std::clamp(int32_t(new_combat_width * prov_width_modifier), int32_t(min_combat_width), int32_t(max_combat_width));
	// if the new combat width is smaller, remove the ones on the slots which are about to be shrunk away, and move them to reserves
	if(new_combat_width < previous_combat_width) {
		auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
		auto& att_back = state.world.land_battle_get_attacker_back_line(battle);
		auto& def_front = state.world.land_battle_get_defender_front_line(battle);
		auto& def_back = state.world.land_battle_get_defender_back_line(battle);
		auto reserves = state.world.land_battle_get_reserves(battle);
		for(int32_t i = new_combat_width; i < previous_combat_width; ++i) {
			if(att_front[i].regiment) {
				add_regiment_to_reserves(state, reserves, att_front[i]);
				att_front[i] = battle_regiment{ };
			}
			if(att_back[i].regiment) {
				add_regiment_to_reserves(state, reserves, att_back[i]);
				att_back[i] = battle_regiment{ };
			}
			if(def_front[i].regiment) {
				add_regiment_to_reserves(state, reserves, def_front[i]);
				def_front[i] = battle_regiment{ };
			}
			if(def_back[i].regiment) {
				add_regiment_to_reserves(state, reserves, def_back[i]);
				def_back[i] = battle_regiment{ };
			}
		}
	}
	state.world.land_battle_set_combat_width(battle, uint8_t(new_combat_width));
}

void add_army_to_battle(sys::state& state, dcon::army_id a, dcon::land_battle_id b, war_role r, crossing_type crossing) {
	assert(state.world.army_is_valid(a));
	assert(state.world.land_battle_is_valid(b));
	bool battle_attacker = (r == war_role::attacker) == state.world.land_battle_get_war_attacker_is_attacker(b);
	if(battle_attacker) {
		if(!state.world.land_battle_get_general_from_attacking_general(b)) {
			state.world.land_battle_set_general_from_attacking_general(b, state.world.army_get_general_from_army_leadership(a));
		}

		auto reserves = state.world.land_battle_get_reserves(b);
		uint16_t crossing_flag = crossing_type_to_battle_regiment_type(crossing);
		for(auto reg : state.world.army_get_army_membership(a)) {

			auto type = state.military_definitions.unit_base_definitions[reg.get_regiment().get_type()].type;
			switch(type) {
			case unit_type::infantry:
			{
				reserves.push_back(
						battle_regiment{ reg.get_regiment().id, true, battle_regiment::type_infantry, crossing_flag, 0  });
				auto& atk_infantry = state.world.land_battle_get_attacker_infantry(b);
				state.world.land_battle_set_attacker_infantry(b, atk_infantry + reg.get_regiment().get_strength());
				break;
			}	
			case unit_type::cavalry:
			{
				reserves.push_back(
						battle_regiment{ reg.get_regiment().id, true, battle_regiment::type_cavalry, crossing_flag, 0 });
				auto& atk_cav = state.world.land_battle_get_attacker_cav(b);
				state.world.land_battle_set_attacker_cav(b, atk_cav + reg.get_regiment().get_strength());
				break;
			}				
			case unit_type::special:
			case unit_type::support:
			{
				reserves.push_back(
						battle_regiment{ reg.get_regiment().id, true, battle_regiment::type_support, crossing_flag, 0 });
				auto& atk_sup = state.world.land_battle_get_attacker_support(b);
				state.world.land_battle_set_attacker_support(b, atk_sup + reg.get_regiment().get_strength());
				break;
			}				
			default:
				assert(false);
			}
		}
	} else {
		auto dig_in = state.world.army_get_dig_in(a);

		if(!state.world.land_battle_get_general_from_defending_general(b)) {
			state.world.land_battle_set_general_from_defending_general(b, state.world.army_get_general_from_army_leadership(a));
		}
		auto reserves = state.world.land_battle_get_reserves(b);
		for(auto reg : state.world.army_get_army_membership(a)) {

			auto type = state.military_definitions.unit_base_definitions[reg.get_regiment().get_type()].type;
			switch(type) {
			case unit_type::infantry:
			{
				reserves.push_back(battle_regiment{ reg.get_regiment().id, false,  battle_regiment::type_infantry, battle_regiment::crossing_none, dig_in });

				auto& def_infantry = state.world.land_battle_get_defender_infantry(b);
				state.world.land_battle_set_defender_infantry(b, def_infantry + reg.get_regiment().get_strength());

				break;
			}			
			case unit_type::cavalry:
			{
				reserves.push_back(battle_regiment{ reg.get_regiment().id, false,  battle_regiment::type_cavalry, battle_regiment::crossing_none, dig_in });

				auto& def_cav = state.world.land_battle_get_defender_cav(b);
				state.world.land_battle_set_defender_cav(b, def_cav + reg.get_regiment().get_strength());
				break;
			}
			case unit_type::special:
			case unit_type::support:
			{
				reserves.push_back(battle_regiment{ reg.get_regiment().id, false,  battle_regiment::type_support, battle_regiment::crossing_none, dig_in });

				auto& def_sup = state.world.land_battle_get_defender_support(b);
				state.world.land_battle_set_defender_support(b, def_sup + reg.get_regiment().get_strength());
				break;
			}		
			default:
				assert(false);
			}
		}
	}
	state.world.army_set_battle_from_army_battle_participation(a, b);
	update_battle_leaders(state, b);
}
template <apply_attrition_on_arrival attrition_tick>
void army_arrives_in_province(sys::state& state, dcon::army_id a, dcon::province_id p, crossing_type crossing, dcon::land_battle_id from) {
	assert(state.world.army_is_valid(a));
	assert(!state.world.army_get_battle_from_army_battle_participation(a));

	auto prev_location = state.world.army_get_location_from_army_location(a);

	state.world.army_set_location_from_army_location(a, p);

	// Schedule a supply route paths update if the location was changed from the previous one, and updates supply routes passing through destination and previous location if they are enemies with the army owner
	if(prev_location != p) {
		auto army_owner = state.world.army_get_controller_from_army_control(a);
		logistics::schedule_prov_enemy_supply_paths_update(state, p, army_owner);
		// Now that the army is in a diffrent province, update the connected supply routes' paths to reflect it. simply move over to a new path if one exists or create one withput pathing. Schedule a path update for the new path it will be using
		for(auto sup_route : state.world.army_get_army_supply_route(a)) {
			dcon::market_id origin_market = logistics::supply_route_get_origin_market(state, sup_route.id);
			dcon::province_id dest = logistics::supply_route_get_destination(state, sup_route.id);
			dcon::supply_route_path_id sup_path = state.world.get_supply_route_path_by_origin_destination_pair(dest, origin_market);
			if(!sup_path) {
				sup_path = logistics::create_supply_route_path_no_pathing(state, dest, origin_market, false);
			}
			state.world.force_create_army_route_path(sup_route, sup_path );
			logistics::schedule_immediate_supply_path_update(state, sup_path);
		}
		if(prev_location) {
			logistics::schedule_prov_enemy_supply_paths_update(state, prev_location, army_owner);
		}
	}

	bool is_sea_prov = province::is_sea(state, p);
	auto regs = state.world.army_get_army_membership(a);
	if(!is_sea_prov && !state.world.army_get_black_flag(a) && !state.world.army_get_is_retreating(a) && regs.begin() != regs.end()) {
		auto owner_nation = state.world.army_get_controller_from_army_control(a);

		// look for existing battle
		for(auto b : state.world.province_get_land_battle_location(p)) {
			if(b.get_battle() != from) {
				auto battle_war = b.get_battle().get_war_from_land_battle_in_war();
				if(battle_war) {
					auto owner_role = get_role(state, battle_war, owner_nation);
					if(owner_role != war_role::none) {
						add_army_to_battle(state, a, b.get_battle(), owner_role, crossing);
						return; // done -- only one battle per
					}
				} else { // rebels
					add_army_to_battle(state, a, b.get_battle(), bool(owner_nation) ? war_role::defender : war_role::attacker, crossing);
					return;
				}
			}
		}

		// start battle
		dcon::land_battle_id gather_to_battle;
		dcon::war_id battle_in_war;

		for(auto o : state.world.province_get_army_location(p)) {
			if(o.get_army() == a)
				continue;
			if(o.get_army().get_is_retreating() || o.get_army().get_black_flag() || o.get_army().get_navy_from_army_transport() || o.get_army().get_battle_from_army_battle_participation())
				continue;

			auto other_nation = o.get_army().get_controller_from_army_control();

			if(bool(owner_nation) != bool(other_nation)) { // battle vs. rebels
				auto new_battle = fatten(state.world, state.world.create_land_battle());
				new_battle.set_war_attacker_is_attacker(!bool(owner_nation));
				new_battle.set_start_date(state.current_date);
				new_battle.set_location_from_land_battle_location(p);
				new_battle.set_dice_rolls(make_dice_rolls(state, uint32_t(new_battle.id.value)));

				auto cw_a = state.defines.base_combat_width +
					state.world.nation_get_modifier_values(owner_nation, sys::national_mod_offsets::combat_width);
				auto cw_b = state.defines.base_combat_width +
					state.world.nation_get_modifier_values(other_nation, sys::national_mod_offsets::combat_width);
				new_battle.set_combat_width(uint8_t(
					std::clamp(int32_t(std::min(cw_a, cw_b) *
						(state.world.province_get_modifier_values(p, sys::provincial_mod_offsets::combat_width) + 1.0f)),
						int32_t(min_combat_width), int32_t(max_combat_width))));

				add_army_to_battle(state, a, new_battle, !bool(owner_nation) ? war_role::attacker : war_role::defender, crossing);
				add_army_to_battle(state, o.get_army(), new_battle, bool(owner_nation) ? war_role::attacker : war_role::defender, crossing_type::none);

				gather_to_battle = new_battle.id;
				break;
			} else if(auto par = internal_find_war_between(state, owner_nation, other_nation); par.role != war_role::none) {
				auto new_battle = fatten(state.world, state.world.create_land_battle());
				new_battle.set_war_attacker_is_attacker(par.role == war_role::attacker);
				new_battle.set_start_date(state.current_date);
				new_battle.set_war_from_land_battle_in_war(par.w);
				new_battle.set_location_from_land_battle_location(p);
				new_battle.set_dice_rolls(make_dice_rolls(state, uint32_t(new_battle.id.value)));

				auto cw_a = state.defines.base_combat_width +
					state.world.nation_get_modifier_values(owner_nation, sys::national_mod_offsets::combat_width);
				auto cw_b = state.defines.base_combat_width +
					state.world.nation_get_modifier_values(other_nation, sys::national_mod_offsets::combat_width);
				new_battle.set_combat_width(uint8_t(
					std::clamp(int32_t(std::min(cw_a, cw_b) *
						(state.world.province_get_modifier_values(p, sys::provincial_mod_offsets::combat_width) + 1.0f)),
						int32_t(min_combat_width), int32_t(max_combat_width))));

				add_army_to_battle(state, a, new_battle, par.role, crossing);
				add_army_to_battle(state, o.get_army(), new_battle, par.role == war_role::attacker ? war_role::defender : war_role::attacker, crossing_type::none);

				gather_to_battle = new_battle.id;
				battle_in_war = par.w;
				break;
			}

		}

		if(gather_to_battle) {
			for(auto o : state.world.province_get_army_location(p)) {
				if(o.get_army() == a)
					continue;
				if(o.get_army().get_is_retreating() || o.get_army().get_black_flag() || o.get_army().get_navy_from_army_transport() || o.get_army().get_battle_from_army_battle_participation())
					continue;

				auto other_nation = o.get_army().get_controller_from_army_control();
				if(battle_in_war) {
					if(auto role = get_role(state, battle_in_war, other_nation); role != war_role::none) {
						add_army_to_battle(state, o.get_army(), gather_to_battle, role, crossing);
					}
				} else { // battle vs. rebels
					add_army_to_battle(state, o.get_army(), gather_to_battle, !bool(other_nation) ? war_role::attacker : war_role::defender, crossing);
				}
			}

			if(battle_in_war) { // gather as part of war
				for(auto par : state.world.war_get_war_participant(battle_in_war)) {
					if(par.get_nation().get_is_player_controlled() == false)
						ai::gather_to_battle(state, par.get_nation(), p);
				}
			} else if(state.world.nation_get_is_player_controlled(owner_nation) == false) { // gather vs. rebels
				ai::gather_to_battle(state, owner_nation, p);
			}
		}
	}
	// apply an attrition tick if the flag is set. In vic2, armies take one attrition tick immediately upon arriving in a new province. The apply_attrition_to_army functon will check if it is eligible to take attrition
	if constexpr(attrition_tick == apply_attrition_on_arrival::yes) {
		apply_monthly_attrition_to_army(state, a);
		
	}
}

void add_navy_to_battle(sys::state& state, dcon::navy_id n, dcon::naval_battle_id b, war_role r) {
	assert(state.world.navy_is_valid(n));
	bool battle_attacker = (r == war_role::attacker) == state.world.naval_battle_get_war_attacker_is_attacker(b);
	if(battle_attacker) {
		// try add admiral as leader
		if(!state.world.naval_battle_get_admiral_from_attacking_admiral(b)) {
			state.world.naval_battle_set_admiral_from_attacking_admiral(b, state.world.navy_get_admiral_from_navy_leadership(n));
		}
		// put ships in slots
		auto slots = state.world.naval_battle_get_slots(b);
		for(auto ship : state.world.navy_get_navy_membership(n)) {
			if(ship.get_ship().get_strength() <= 0.0f)
				continue;

			auto type = state.military_definitions.unit_base_definitions[ship.get_ship().get_type()].type;
			switch(type) {
			case unit_type::big_ship:
				slots.push_back(ship_in_battle{ ship.get_ship().id, -1,
						naval_battle_distance_to_center | ship_in_battle::mode_seeking | ship_in_battle::is_attacking | ship_in_battle::type_big , 0});
				state.world.naval_battle_get_attacker_big_ships(b)++;
				break;
			case unit_type::light_ship:
				slots.push_back(ship_in_battle{ ship.get_ship().id, -1,
						naval_battle_distance_to_center | ship_in_battle::mode_seeking | ship_in_battle::is_attacking | ship_in_battle::type_small, 0});
				state.world.naval_battle_get_attacker_small_ships(b)++;
				break;
			case unit_type::transport:
				slots.push_back(ship_in_battle{ ship.get_ship().id, -1,
						naval_battle_distance_to_center | ship_in_battle::mode_seeking | ship_in_battle::is_attacking | ship_in_battle::type_transport, 0});
				state.world.naval_battle_get_attacker_transport_ships(b)++;
				break;
			default:
				assert(false);
			}
		}
	} else {
		if(!state.world.naval_battle_get_admiral_from_defending_admiral(b)) {
			state.world.naval_battle_set_admiral_from_defending_admiral(b, state.world.navy_get_admiral_from_navy_leadership(n));
		}
		auto slots = state.world.naval_battle_get_slots(b);
		for(auto ship : state.world.navy_get_navy_membership(n)) {
			if(ship.get_ship().get_strength() <= 0.0f)
				continue;

			auto type = state.military_definitions.unit_base_definitions[ship.get_ship().get_type()].type;
			switch(type) {
			case unit_type::big_ship:
				slots.push_back(ship_in_battle{ ship.get_ship().id, -1, naval_battle_distance_to_center | ship_in_battle::mode_seeking | ship_in_battle::type_big, 0});
				state.world.naval_battle_get_defender_big_ships(b)++;
				break;
			case unit_type::light_ship:
				slots.push_back(ship_in_battle{ ship.get_ship().id, -1, naval_battle_distance_to_center | ship_in_battle::mode_seeking | ship_in_battle::type_small, 0 });
				state.world.naval_battle_get_defender_small_ships(b)++;
				break;
			case unit_type::transport:
				slots.push_back(
						ship_in_battle{ ship.get_ship().id, -1, naval_battle_distance_to_center | ship_in_battle::mode_seeking | ship_in_battle::type_transport, 0});
				state.world.naval_battle_get_defender_transport_ships(b)++;
				break;
			default:
				assert(false);
			}
		}
	}

	state.world.navy_set_battle_from_navy_battle_participation(n, b);

	update_battle_leaders(state, b);
}


std::vector<dcon::nation_id> get_one_side_war_participants(sys::state& state, dcon::war_id war, bool attackers) {
	std::vector<dcon::nation_id> result;
	if(attackers) {
		for(auto wp : state.world.war_get_war_participant(war)) {
			if(wp.get_is_attacker()) {
				result.push_back(wp.get_nation().id);
			}
		}
	}
	else {
		for(auto wp : state.world.war_get_war_participant(war)) {
			if(!wp.get_is_attacker()) {
				result.push_back(wp.get_nation().id);
			}
		}
	}
	return result;
}
template<battle_is_ending battle_state>
void retreat(sys::state& state, dcon::navy_id n, retreat_type retreat_type, std::span<const dcon::province_id> retreat_path) {
	auto nation_controller = state.world.navy_get_controller_from_navy_control(n);
	assert(nation_controller);
	assert(retreat_path.size() > 0);
	state.world.navy_set_is_retreating(n, true);
	set_navy_path(state, n, retreat_path, true);

	for(auto em : state.world.navy_get_army_transport(n)) {
		stop_army_movement(state, em.get_army());
	}
	// if the battle isn't about to end, start retreating the ships from the navy
	if constexpr(battle_state == battle_is_ending::no) {
		auto battle = state.world.navy_get_battle_from_navy_battle_participation(n);
		assert(bool(battle));
		for(auto shp : state.world.navy_get_navy_membership(n)) {
			for(auto& s : state.world.naval_battle_get_slots(battle)) {
				if(s.ship == shp.get_ship() && (s.flags & s.mode_mask) != s.mode_sunk && (s.flags & s.mode_mask) != s.mode_retreated) {
					military::single_ship_start_retreat(state, s, battle);
				}
			}
		}
	}
	state.world.navy_set_moving_to_merge(n, false);
}
template void retreat<battle_is_ending::yes>(sys::state& state, dcon::navy_id n, retreat_type retreat_type, std::span<const dcon::province_id> retreat_path);
template void retreat<battle_is_ending::no>(sys::state& state, dcon::navy_id n, retreat_type retreat_type, std::span<const dcon::province_id> retreat_path);

template<battle_is_ending battle_state>
bool try_retreat(sys::state& state, dcon::navy_id n, retreat_type retreat_type) {
	auto province_start = state.world.navy_get_location_from_navy_location(n);
	auto nation_controller = state.world.navy_get_controller_from_navy_control(n);

	if(!nation_controller)
		return false;
	auto retreat_path = command::can_retreat_from_naval_battle(state, nation_controller, n, retreat_type);
	if(retreat_path.size() > 0) {
		retreat<battle_state>(state, n, retreat_type, retreat_path);
		return true;
	} else {
		return false;
	}
}
template bool try_retreat<battle_is_ending::yes>(sys::state& state, dcon::navy_id n, retreat_type retreat_type);
template bool try_retreat<battle_is_ending::no>(sys::state& state, dcon::navy_id n, retreat_type retreat_type);

bool try_retreat(sys::state& state, dcon::army_id n, military::retreat_type retreat_type, bool end_finished_battle, dcon::province_id destination = dcon::province_id{ }) {
	auto nation_controller = state.world.army_get_controller_from_army_control(n);

	auto retreat_path = command::can_retreat_from_land_battle(state, nation_controller, n, retreat_type, destination);
	if(retreat_path.size() > 0) {
		retreat(state, n, retreat_path, end_finished_battle);
		return true;
	} else {
		return false;
	}
}


void retreat(sys::state& state, dcon::army_id n, const std::vector<dcon::province_id>& retreat_path, bool end_finished_battle) {
	auto nation_controller = state.world.army_get_controller_from_army_control(n);
	auto battle = state.world.army_get_battle_from_army_battle_participation(n);

	assert(nation_controller);
	assert(battle);
	assert(retreat_path.size() > 0);
	state.world.army_set_is_retreating(n, true);
	set_army_path(state, n, retreat_path, nation_controller, true);
	// Move away FROM battle
	if(battle) {
		state.world.army_set_is_retreating(n, true);
		bool battle_attacker = military::is_attacker_in_battle(state, n);
		state.world.army_set_battle_from_army_battle_participation(n, dcon::land_battle_id{});
		for(auto reg : state.world.army_get_army_membership(n)) {
			{
				auto& line = state.world.land_battle_get_attacker_front_line(battle);
				for(auto& lr : line) {
					if(lr.regiment == reg.get_regiment())
						lr = battle_regiment{ };
				}
			}
			{
				auto& line = state.world.land_battle_get_attacker_back_line(battle);
				for(auto& lr : line) {
					if(lr.regiment == reg.get_regiment())
						lr = lr = battle_regiment{ };
				}
			}
			{
				auto& line = state.world.land_battle_get_defender_front_line(battle);
				for(auto& lr : line) {
					if(lr.regiment == reg.get_regiment())
						lr = lr = battle_regiment{ };
				}
			}
			{
				auto& line = state.world.land_battle_get_defender_back_line(battle);
				for(auto& lr : line) {
					if(lr.regiment == reg.get_regiment())
						lr = lr = battle_regiment{ };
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
		if(end_finished_battle) {
			// if there is still an army in the battle which is in OUR side, then the battle shouldnt end.
			bool battle_end = [&]() {
				for(auto army : state.world.land_battle_get_army_battle_participation(battle)) {
					if(battle_attacker == military::is_attacker_in_battle(state, army.get_army())) {
						return false;
					}
				}
				return true;
			}();
			// If we were the attacker and the battle ends as a result of us retreating, that means the defender won and vice-verca
			if(battle_end) {
				military::battle_result result = (battle_attacker ? military::battle_result::defender_won : military::battle_result::attacker_won);
				military::end_battle(state, battle, result, nation_controller);
			} 
		}
	}
}

dcon::nation_id get_naval_battle_lead_attacker(sys::state& state, dcon::naval_battle_id b) {
	auto by_admiral =
		state.world.leader_get_nation_from_leader_loyalty(state.world.naval_battle_get_admiral_from_attacking_admiral(b));
	if(by_admiral)
		return by_admiral;

	auto war = state.world.naval_battle_get_war_from_naval_battle_in_war(b);
	bool war_attackers = state.world.naval_battle_get_war_attacker_is_attacker(b);

	for(auto nbp : state.world.naval_battle_get_navy_battle_participation(b)) {
		if(war_attackers && is_attacker(state, war, nbp.get_navy().get_controller_from_navy_control())) {
			return nbp.get_navy().get_controller_from_navy_control();
		} else if(!war_attackers && !is_attacker(state, war, nbp.get_navy().get_controller_from_navy_control())) {
			return nbp.get_navy().get_controller_from_navy_control();
		}
	}

	return dcon::nation_id{};
}

dcon::nation_id get_naval_battle_lead_defender(sys::state& state, dcon::naval_battle_id b) {
	auto by_admiral =
		state.world.leader_get_nation_from_leader_loyalty(state.world.naval_battle_get_admiral_from_defending_admiral(b));
	if(by_admiral)
		return by_admiral;

	auto war = state.world.naval_battle_get_war_from_naval_battle_in_war(b);
	bool war_attackers = state.world.naval_battle_get_war_attacker_is_attacker(b);

	for(auto nbp : state.world.naval_battle_get_navy_battle_participation(b)) {
		if(!war_attackers && is_attacker(state, war, nbp.get_navy().get_controller_from_navy_control())) {
			return nbp.get_navy().get_controller_from_navy_control();
		} else if(war_attackers && !is_attacker(state, war, nbp.get_navy().get_controller_from_navy_control())) {
			return nbp.get_navy().get_controller_from_navy_control();
		}
	}

	return dcon::nation_id{};
}

dcon::nation_id get_land_battle_lead_attacker(sys::state& state, dcon::land_battle_id b) {
	auto by_general =
		state.world.leader_get_nation_from_leader_loyalty(state.world.land_battle_get_general_from_attacking_general(b));
	if(by_general)
		return by_general;

	auto war = state.world.land_battle_get_war_from_land_battle_in_war(b);
	bool war_attackers = state.world.land_battle_get_war_attacker_is_attacker(b);

	if(!war) {
		if(war_attackers)
			return dcon::nation_id{};

		for(auto nbp : state.world.land_battle_get_army_battle_participation(b)) {
			auto c = nbp.get_army().get_controller_from_army_control();
			if(c)
				return c;
		}
	}

	for(auto nbp : state.world.land_battle_get_army_battle_participation(b)) {
		if(war_attackers && is_attacker(state, war, nbp.get_army().get_controller_from_army_control())) {
			return nbp.get_army().get_controller_from_army_control();
		} else if(!war_attackers && !is_attacker(state, war, nbp.get_army().get_controller_from_army_control())) {
			return nbp.get_army().get_controller_from_army_control();
		}
	}

	return dcon::nation_id{};
}

dcon::nation_id get_land_battle_lead_defender(sys::state& state, dcon::land_battle_id b) {
	auto by_general =
		state.world.leader_get_nation_from_leader_loyalty(state.world.land_battle_get_general_from_defending_general(b));
	if(by_general)
		return by_general;

	auto war = state.world.land_battle_get_war_from_land_battle_in_war(b);
	bool war_attackers = state.world.land_battle_get_war_attacker_is_attacker(b);

	if(!war) {
		if(!war_attackers)
			return dcon::nation_id{};

		for(auto nbp : state.world.land_battle_get_army_battle_participation(b)) {
			auto c = nbp.get_army().get_controller_from_army_control();
			if(c)
				return c;
		}
	}

	for(auto nbp : state.world.land_battle_get_army_battle_participation(b)) {
		if(!war_attackers && is_attacker(state, war, nbp.get_army().get_controller_from_army_control())) {
			return nbp.get_army().get_controller_from_army_control();
		} else if(war_attackers && !is_attacker(state, war, nbp.get_army().get_controller_from_army_control())) {
			return nbp.get_army().get_controller_from_army_control();
		}
	}

	return dcon::nation_id{};
}

float get_leader_battle_select_score(sys::state& state, dcon::leader_id l, bool is_attacking) {
	auto per = get_leader_personality_wrapper(state, l);
	auto bak = get_leader_background_wrapper(state, l);
	// For selecting a general/admiral in a battle, it should select the one with the best attack or defence depending on if we are defending or attacking. The only stats which matters for the "battle leader" general is atk/def anyways
	float atk_def_stat = [&]() {
		if(is_attacking) {
			return state.world.leader_trait_get_attack(per) + state.world.leader_trait_get_attack(bak);
		} else {
			return state.world.leader_trait_get_defense(per) + state.world.leader_trait_get_defense(bak);
		}
	}();
	

	return atk_def_stat;
}

bool is_attacker_in_battle(const sys::state& state, dcon::army_id a) {
	assert(state.world.army_get_battle_from_army_battle_participation(a)); // make sure the army is actually in a battle
	auto battle = state.world.army_get_battle_from_army_battle_participation(a);
	auto war = state.world.land_battle_get_war_from_land_battle_in_war(battle);
	auto thisnation = state.world.army_get_controller_from_army_control(a);
	bool war_attacker = state.world.land_battle_get_war_attacker_is_attacker(battle);
	// country vs country if war is not invalid
	if(war) {
		for(const auto par : state.world.nation_get_war_participant(thisnation)) {
			if(par.get_war() == war) {
				if((par.get_is_attacker() && war_attacker) || (!par.get_is_attacker() && !war_attacker)) {
					return true;
				} else if((!par.get_is_attacker() && war_attacker) || (par.get_is_attacker() && !war_attacker)) {
					return false;
				}
			}

		}
		return false;
	}
	// country vs rebels
	else {
		// if the "this" nation is the rebels, and they are attacking
		if(!thisnation) {
			return war_attacker;
		}
		// if the "this" nation is not rebels
		else {
			return !war_attacker;
		}
	}
}
float get_leader_select_score(sys::state& state, dcon::leader_id l) {
	/*
	- Each side has a leader that is in charge of the combat, which is the leader with the greatest
	value as determined by the following formula: (organization x 5 + attack + defend + morale +
	speed + attrition + experience / 2 + reconnaissance / 5  + reliability / 5) x (prestige + 1)
	*/
	auto per = get_leader_personality_wrapper(state, l);
	auto bak = get_leader_background_wrapper(state, l);
	auto org = state.world.leader_trait_get_organisation(per) + state.world.leader_trait_get_organisation(bak);
	float atk = state.world.leader_trait_get_attack(per) + state.world.leader_trait_get_attack(bak);
	float def = state.world.leader_trait_get_defense(per) + state.world.leader_trait_get_defense(bak);
	
	auto spd = state.world.leader_trait_get_speed(per) + state.world.leader_trait_get_speed(bak);
	auto mor = state.world.leader_trait_get_morale(per) + state.world.leader_trait_get_morale(bak);
	auto att = state.world.leader_trait_get_experience(per) + state.world.leader_trait_get_experience(bak);
	auto rel = state.world.leader_trait_get_reliability(per) + state.world.leader_trait_get_reliability(bak);
	auto exp = state.world.leader_trait_get_experience(per) + state.world.leader_trait_get_experience(bak);
	auto rec = state.world.leader_trait_get_reconnaissance(per) + state.world.leader_trait_get_reconnaissance(bak);
	auto lp = state.world.leader_get_prestige(l);
	return (org * 5.f + atk + def + mor + spd + att + exp / 2.f + rec / 5.f + rel / 5.f) * (lp + 1.f);
}

bool is_attacker_in_battle(sys::state& state, dcon::navy_id a) {
	assert(state.world.navy_get_battle_from_navy_battle_participation(a)); // make sure the army is actually in a battle
	auto battle = state.world.navy_get_battle_from_navy_battle_participation(a);
	auto war = state.world.naval_battle_get_war_from_naval_battle_in_war(battle);
	auto thisnation = state.world.navy_get_controller_from_navy_control(a);
	// country vs country
	bool war_attacker = state.world.naval_battle_get_war_attacker_is_attacker(battle);
	for(const auto par : state.world.nation_get_war_participant(thisnation)) {
		if(par.get_war() == war) {
			if((par.get_is_attacker() && war_attacker) || (!par.get_is_attacker() && !war_attacker)) {
				return true;
			} else if((!par.get_is_attacker() && war_attacker) || (par.get_is_attacker() && !war_attacker)) {
				return false;
			}
		}
	}
	return false;

}

// this wrapper will also assign the proper background to a no_leader general if detected
dcon::leader_trait_id get_leader_background_wrapper(const sys::state& state, dcon::leader_id id) {
	return (bool(id)) ? state.world.leader_get_background(id) : state.military_definitions.first_background_trait;
}
// the wrapper will assign the proper personality to a no_leader general if detected
dcon::leader_trait_id get_leader_personality_wrapper(const sys::state& state, dcon::leader_id id) {
	return (bool(id)) ? state.world.leader_get_personality(id) : dcon::leader_trait_id(0);
}


void update_battle_leaders(sys::state& state, dcon::land_battle_id b) {
	/*auto la = get_land_battle_lead_attacker(state, b);*/
	dcon::leader_id a_lid;
	// starting a_score and d_score set to low number, so no-leader won't take over sometimes even if there is a leader available
	float a_score = -999.f;
	/*auto ld = get_land_battle_lead_defender(state, b);*/
	dcon::leader_id d_lid;
	float d_score = -999.f;
	for(const auto a : state.world.land_battle_get_army_battle_participation(b)) {
		auto l = a.get_army().get_general_from_army_leadership();
		// if its no leader, skip
		if(!l.is_valid()) {
			continue;
		}
		bool is_attacking = is_attacker_in_battle(state, a.get_army());
		auto score = get_leader_battle_select_score(state, l, is_attacking);
		/*if(a.get_army().get_controller_from_army_control() == la) {*/
		if(is_attacking) {
			if(score > a_score) {
				a_lid = l;
				a_score = score;
			}
		} /*else if(a.get_army().get_controller_from_army_control() == ld) {*/
		else if(!is_attacking) {
			if(score > d_score) {
				d_lid = l;
				d_score = score;
			}
		}
	}
	auto aa = state.world.land_battle_get_attacking_general(b);
	state.world.attacking_general_set_general(aa, a_lid);
	auto ab = state.world.land_battle_get_defending_general(b);
	state.world.defending_general_set_general(ab, d_lid);
}
void update_battle_leaders(sys::state& state, dcon::naval_battle_id b) {
	/*auto la = get_naval_battle_lead_attacker(state, b);*/
	dcon::leader_id a_lid;
	// starting a_score and d_score set to low number, so no-leader won't take over sometimes even if there is a leader available
	float a_score = -999.f;
	/*auto ld = get_naval_battle_lead_defender(state, b);*/
	dcon::leader_id d_lid;
	float d_score = -999.f;
	for(const auto a : state.world.naval_battle_get_navy_battle_participation(b)) {
		auto l = a.get_navy().get_admiral_from_navy_leadership();
		// if its no leader, skip
		if(!l.is_valid()) {
			continue;
		}
		bool is_attacking = is_attacker_in_battle(state, a.get_navy());
		auto score = get_leader_battle_select_score(state, l, is_attacking);
		if(is_attacking) {
			if(score > a_score) {
				a_lid = l;
				a_score = score;
			}
		} else if(!is_attacking) {
			if(score > d_score) {
				d_lid = l;
				d_score = score;
			}
		}
	}
	auto aa = state.world.naval_battle_get_attacking_admiral(b);
	state.world.attacking_admiral_set_admiral(aa, a_lid);
	auto ab = state.world.naval_battle_get_defending_admiral(b);
	state.world.defending_admiral_set_admiral(ab, d_lid);
}

bool has_unit_type_unlocked(const sys::state& state, dcon::nation_id nation_as, dcon::unit_type_id unit) {
	return state.military_definitions.unit_base_definitions[unit].active || state.world.nation_get_active_unit(nation_as, unit);
}

void update_fastest_units(sys::state& state) {
	concurrency::parallel_for(uint32_t(0), state.world.nation_size(), [&](uint32_t i) {
		dcon::nation_id nation{ dcon::nation_id::value_base_t(i) };
		if(!nations::exists(state, nation)) {
			return;
		}
		dcon::unit_type_id fastest_land_unit{};
		dcon::unit_type_id fastest_transport_unit{};
		for(uint32_t j = 2; j < state.military_definitions.unit_base_definitions.size(); j++) {
			dcon::unit_type_id uid = dcon::unit_type_id{ dcon::unit_type_id::value_base_t(j) };
			if(!has_unit_type_unlocked(state, nation, uid)) {
				continue;
			}
			// Currently, primary culture-only units do not count
			if(state.military_definitions.unit_base_definitions[uid].primary_culture) {
				continue;
			}
			float unit_speed = state.world.nation_get_unit_stats(nation, uid).maximum_speed;
			switch(state.military_definitions.unit_base_definitions[uid].type) {
			case unit_type::transport:
			{
				float cur_speed = ( bool(fastest_transport_unit) ? state.world.nation_get_unit_stats(nation, fastest_transport_unit).maximum_speed : 0.0f );
				fastest_transport_unit = (unit_speed > cur_speed ? uid : fastest_transport_unit);
				break;
			}
			case unit_type::infantry:
			case unit_type::support:
			case unit_type::cavalry:
			case unit_type::special:
			{
				float cur_speed = (bool(fastest_land_unit) ? state.world.nation_get_unit_stats(nation, fastest_land_unit).maximum_speed : 0.0f);
				fastest_land_unit = (unit_speed > cur_speed ? uid : fastest_land_unit);
				break;
			}
			default:
				break;
			}
		}
		state.world.nation_set_fastest_unlocked_transport_unit(nation, fastest_transport_unit);
		state.world.nation_set_fastest_unlocked_land_unit(nation, fastest_land_unit);
	});
}

void delete_regiment_safe_wrapper(sys::state& state, dcon::regiment_id reg) {
	if(state.world.regiment_is_valid(reg)) {
		auto army = state.world.regiment_get_army_from_army_membership(reg);
		auto battle = state.world.army_get_battle_from_army_battle_participation(army);
		if(battle) {
			auto& att_back = state.world.land_battle_get_attacker_back_line(battle);
			auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
			auto& def_back = state.world.land_battle_get_defender_back_line(battle);
			auto& def_front = state.world.land_battle_get_defender_front_line(battle);
			auto reserves = state.world.land_battle_get_reserves(battle);
			bool found = false;
			for(uint32_t j = reserves.size(); j-- > 0;) {
				if(reserves[j].regiment == reg) {
					std::swap(reserves[j], reserves[reserves.size() - 1]);
					reserves.pop_back();
					found = true;
					break;
				}
			}
			if(!found) {
				auto combat_width = state.world.land_battle_get_combat_width(battle);
				for(uint32_t i = 0; i < combat_width; i++) {
					if(att_back[i].regiment == reg) {
						att_back[i] = battle_regiment{};
						break;
					}
					if(att_front[i].regiment == reg) {
						att_front[i] = battle_regiment{};
						break;
					}
					;
					if(def_back[i].regiment == reg) {
						def_back[i] = battle_regiment{};
						break;
					}
					if(def_front[i].regiment == reg) {
						def_front[i] = battle_regiment{};
						break;
					}
				}
			}
			
		}
		state.world.delete_regiment(reg);
	}
}

static std::optional<bool> battle_war_side(sys::state const& state, dcon::war_id war, dcon::nation_id nation,
		bool war_attacker_is_attacker) {
	if(war && nation) {
		for(auto member : state.world.nation_get_war_participant(nation)) {
			if(member.get_war() == war)
				return member.get_is_attacker() == war_attacker_is_attacker;
		}
	}
	return std::nullopt;
}

static std::optional<bool> land_battle_side(sys::state const& state, dcon::land_battle_id battle, dcon::army_id army) {
	auto nation = state.world.army_get_controller_from_army_control(army);
	auto orientation = state.world.land_battle_get_war_attacker_is_attacker(battle);
	if(auto war = state.world.land_battle_get_war_from_land_battle_in_war(battle); war)
		return battle_war_side(state, war, nation, orientation);
	if(nation)
		return !orientation;
	if(state.world.army_get_controller_from_army_rebel_control(army))
		return orientation;
	return std::nullopt;
}

static std::optional<bool> naval_battle_side(sys::state const& state, dcon::naval_battle_id battle, dcon::navy_id navy) {
	return battle_war_side(state, state.world.naval_battle_get_war_from_naval_battle_in_war(battle),
			state.world.navy_get_controller_from_navy_control(navy), state.world.naval_battle_get_war_attacker_is_attacker(battle));
}

void cleanup_army(sys::state& state, dcon::army_id n) {
	if(!state.world.army_is_valid(n))
		return;

	auto regs = state.world.army_get_army_membership(n);
	while(regs.begin() != regs.end()) {
		military::delete_regiment_safe_wrapper(state, (*regs.begin()).get_regiment().id);
	}

	auto b = state.world.army_get_battle_from_army_battle_participation(n);
	if(b) {
		state.world.army_set_is_retreating(n, true); // prevents army from re-entering battles

		if(auto side = land_battle_side(state, b, n); side) {
			bool ally_remains = false;
			bool opponent_remains = false;
			for(auto bp : state.world.land_battle_get_army_battle_participation_as_battle(b)) {
				if(bp.get_army() == n)
					continue;
				if(auto remaining_side = land_battle_side(state, b, bp.get_army()); remaining_side) {
					if(remaining_side == side) {
						ally_remains = true;
						break;
					}
					opponent_remains = true;
				}
			}
			if(!ally_remains) {
				auto winner = *side ? battle_result::defender_won : battle_result::attacker_won;
				end_battle(state, b, opponent_remains ? winner : battle_result::indecisive);
			}
		}
	}

	state.world.delete_army(n);
}

void cleanup_navy(sys::state& state, dcon::navy_id n) {
	if(!state.world.navy_is_valid(n))
		return;

	auto shps = state.world.navy_get_navy_membership(n);
	while(shps.begin() != shps.end()) {
		delete_ship_safe(state, (*shps.begin()).get_ship());
	}
	auto em = state.world.navy_get_army_transport(n);
	while(em.begin() != em.end()) {
		cleanup_army(state, (*em.begin()).get_army());
	}

	auto b = state.world.navy_get_battle_from_navy_battle_participation(n);

	state.world.navy_set_is_retreating(n, true); // prevents navy from re-entering battles
	if(b) {
		if(auto side = naval_battle_side(state, b, n); side) {
			bool ally_remains = false;
			bool opponent_remains = false;
			for(auto bp : state.world.naval_battle_get_navy_battle_participation_as_battle(b)) {
				if(bp.get_navy() == n)
					continue;
				if(auto remaining_side = naval_battle_side(state, b, bp.get_navy()); remaining_side) {
					if(remaining_side == side) {
						ally_remains = true;
						break;
					}
					opponent_remains = true;
				}
			}
			if(!ally_remains) {
				auto winner = *side ? battle_result::defender_won : battle_result::attacker_won;
				end_battle(state, b, opponent_remains ? winner : battle_result::indecisive);
			}
		}
	}

	state.world.delete_navy(n);
}

void adjust_leader_prestige(sys::state& state, dcon::leader_id l, float value) {
	// dont adjust prestige to a invalid leader (no leader), as it will be an invalid write
	if(l) {
		auto v = state.world.leader_get_prestige(l);
		v = std::clamp(v + value, 0.f, 1.f); //from 0% to 100%
		state.world.leader_set_prestige(l, v);
	}
	
}

// Won and lost battles give leadership points to highlight the growing experience of the military high command
void adjust_leadership_from_battle(sys::state& state, dcon::nation_id n, float value) {
	state.world.nation_set_leadership_points(n, state.world.nation_get_leadership_points(n) + value);
}

void adjust_regiment_experience(sys::state& state, dcon::nation_id n, dcon::regiment_id l, float value) {
	auto v = state.world.regiment_get_experience(l);

	auto min_exp = std::clamp(state.world.nation_get_modifier_values(n, sys::national_mod_offsets::regular_experience_level) / 100.f, 0.f, 1.f);

	v = std::clamp(v + value, min_exp, 1.f); //from regular_experience_level to 100%

	state.world.regiment_set_experience(l, v);
}
void adjust_ship_experience(sys::state& state, dcon::nation_id n, dcon::ship_id r, float value) {
	auto v = state.world.ship_get_experience(r);

	auto min_exp = std::clamp(state.world.nation_get_modifier_values(n, sys::national_mod_offsets::regular_experience_level) / 100.f, 0.f, 1.f);

	v = std::clamp(v + value, min_exp, 1.f);
	state.world.ship_set_experience(r, v); //from regular_experience_level to 100%
}


bool nation_participating_in_battle(sys::state& state, dcon::land_battle_id battle, dcon::nation_id nation) {
	assert(state.world.land_battle_is_valid(battle));
	for(auto army : state.world.land_battle_get_army_battle_participation(battle)) {
		auto army_controller = state.world.army_get_controller_from_army_control(army.get_army().id);
		if(nation == army_controller) {
			return true;
		}
	}
	return false;
}



bool nation_participating_in_battle(sys::state& state, dcon::naval_battle_id battle, dcon::nation_id nation) {
	assert(state.world.naval_battle_is_valid(battle));
	for(auto navy : state.world.naval_battle_get_navy_battle_participation(battle)) {
		auto navy_controller = state.world.navy_get_controller_from_navy_control(navy.get_navy().id);
		if(nation == navy_controller) {
			return true;
		}
	}
	return false;
}




static bool queues_battle_events(sys::state const& state, battle_result result) {
	return result != battle_result::indecisive &&
		(!state.national_definitions.on_battle_won.empty() || !state.national_definitions.on_battle_lost.empty());
}

static void queue_battle_outcome(sys::state& state, battle_participants& participants, battle_result result,
		dcon::province_id province, uint32_t battle_seed) {
	if(participants[0].empty() || participants[1].empty())
		return;
	auto queue_side = [&](auto& nations, auto const& pool, uint32_t seed, bool won) {
		if(pool.empty())
			return;
		std::sort(nations.begin(), nations.end(), [](auto a, auto b) { return a.index() < b.index(); });
		nations.erase(std::unique(nations.begin(), nations.end()), nations.end());
		for(auto nation : nations)
			state.battle_selections.push_back({seed, nation, province, won});
	};
	bool attacker_won = result == battle_result::attacker_won;
	queue_side(participants[attacker_won], state.national_definitions.on_battle_won, battle_seed, true);
	queue_side(participants[!attacker_won], state.national_definitions.on_battle_lost, battle_seed ^ 0x80000000u, false);
}

void end_battle(sys::state& state, dcon::land_battle_id b, battle_result result, dcon::nation_id extra_notify) {
	if(!state.world.land_battle_is_valid(b))
		return;
	auto war = state.world.land_battle_get_war_from_land_battle_in_war(b);
	auto location = state.world.land_battle_get_location_from_land_battle_location(b);

	assert(location);

	auto stackwipe = [&](dcon::army_id a) {
		// disband regiment with pop death when they are being stackwiped, and set the army to be ready for garbage collection
		while(state.world.army_get_army_membership(a).begin() != state.world.army_get_army_membership(a).end()) {
			disband_regiment_w_pop_death<regiment_dmg_source::combat>(state, (*state.world.army_get_army_membership(a).begin()).get_regiment());
		}
		state.world.army_set_controller_from_army_control(a, dcon::nation_id{});
		state.world.army_set_controller_from_army_rebel_control(a, dcon::rebel_faction_id{});
		state.world.army_set_is_retreating(a, true);
		};

	auto a_nation = get_land_battle_lead_attacker(state, b);
	auto d_nation = get_land_battle_lead_defender(state, b);

	bool notify = nation_participating_in_battle(state, b, state.local_player_nation) || state.local_player_nation == extra_notify;
	battle_participants participants;
	if(queues_battle_events(state, result)) {
		auto rebel_nation = state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id);
		for(auto member : state.world.land_battle_get_army_battle_participation(b)) {
			auto army = member.get_army();
			auto nation = dcon::nation_id(army.get_controller_from_army_control());
			if(!nation && army.get_controller_from_army_rebel_control())
				nation = rebel_nation;
			if(nation) {
				if(auto side = land_battle_side(state, b, army); side)
					participants[*side].push_back(nation);
			}
		}
		// In the decisive voluntary retreat the last army has already detached.
		if(extra_notify && (!war || battle_war_side(state, war, extra_notify,
				state.world.land_battle_get_war_attacker_is_attacker(b))))
			participants[result != battle_result::attacker_won].push_back(extra_notify);
	}

	for(auto n : state.world.land_battle_get_army_battle_participation(b)) {
		auto nation_owner = state.world.army_get_controller_from_army_control(n.get_army());

		auto role_in_war = bool(war)
			? get_role(state, war, n.get_army().get_controller_from_army_control())
			: (bool(nation_owner) ? war_role::defender : war_role::attacker);

		bool battle_attacker = (role_in_war == war_role::attacker) == state.world.land_battle_get_war_attacker_is_attacker(b);


		if(battle_attacker && result == battle_result::defender_won) {
			if(!is_battle_retreatable(state, b)) {
				stackwipe(n.get_army());
			} else {
				if(!try_retreat(state, n.get_army(), military::retreat_type::automatic, false))
					stackwipe(n.get_army());
			}
		} else if(!battle_attacker && result == battle_result::attacker_won) {
			if(!is_battle_retreatable(state, b)) {
				stackwipe(n.get_army());
			} else {
				if(!try_retreat(state, n.get_army(), retreat_type::automatic, false))
					stackwipe(n.get_army());
			}
		}
	}

	/*
	On finishing a battle:
	War score is gained based on the difference in losses (in absolute terms) divided by 5 plus 0.1 to a minimum of 0.1
	*/

	for(auto& ref : state.lua_on_battle_end) {
		lua_rawgeti(state.lua_game_loop_environment, LUA_REGISTRYINDEX, ref);
		lua_pushnumber(state.lua_game_loop_environment, b.index());
		lua_pushboolean(state.lua_game_loop_environment, result != battle_result::indecisive);
		lua_pushboolean(state.lua_game_loop_environment, result == battle_result::attacker_won);
		auto pcall_result = lua_pcall(state.lua_game_loop_environment, 3, 0, 0);
		if(pcall_result) {
			state.lua_notification(lua_tostring(state.lua_game_loop_environment, -1));
			lua_settop(state.lua_game_loop_environment, 0);
		}
		assert(lua_gettop(state.lua_game_loop_environment) == 0);
	}

	if(result != battle_result::indecisive) {
		if(war)
			state.world.war_set_number_of_battles(war, uint16_t(state.world.war_get_number_of_battles(war) + 1));

		auto a_leader = state.world.land_battle_get_general_from_attacking_general(b);
		auto b_leader = state.world.land_battle_get_general_from_defending_general(b);

		if(result == battle_result::attacker_won) {
			auto total_def_loss = state.world.land_battle_get_defender_cav_lost(b) + state.world.land_battle_get_defender_infantry_lost(b) + state.world.land_battle_get_defender_support_lost(b);
			auto total_att_loss = state.world.land_battle_get_attacker_cav_lost(b) + state.world.land_battle_get_attacker_infantry_lost(b) + state.world.land_battle_get_attacker_support_lost(b);
			auto score = std::max(0.0f, 3.0f * (total_def_loss - total_att_loss) / 10.0f);

			if(war) {
				if(state.world.land_battle_get_war_attacker_is_attacker(b)) {
					state.world.war_set_attacker_battle_score(war, state.world.war_get_attacker_battle_score(war) + score);
				} else {
					state.world.war_set_defender_battle_score(war, state.world.war_get_defender_battle_score(war) + score);
				}
			}


			if(a_nation && d_nation) { // no prestige for beating up rebels
				nations::adjust_prestige(state, a_nation, score / 50.0f);
				nations::adjust_prestige(state, d_nation, score / -50.0f);

				adjust_leader_prestige(state, a_leader, score / 100.f);
				adjust_leader_prestige(state, b_leader, -score / 100.f);
			}

			// Both victories and losses give leadership points to showcase growing experience of the high command
			if(a_nation)
				adjust_leadership_from_battle(state, a_nation, score / state.defines.alice_battle_won_score_to_leadership);
			if(d_nation)
				adjust_leadership_from_battle(state, d_nation, score / state.defines.alice_battle_lost_score_to_leadership);

			// Report.
			if(notify) {
				land_battle_report rep;
				rep.attacker_infantry_losses = state.world.land_battle_get_attacker_infantry_lost(b);
				rep.attacker_infantry = state.world.land_battle_get_attacker_infantry(b);
				rep.attacker_cavalry_losses = state.world.land_battle_get_attacker_cav_lost(b);
				rep.attacker_cavalry = state.world.land_battle_get_attacker_cav(b);
				rep.attacker_support_losses = state.world.land_battle_get_attacker_support_lost(b);
				rep.attacker_support = state.world.land_battle_get_attacker_support(b);

				rep.defender_infantry_losses = state.world.land_battle_get_defender_infantry_lost(b);
				rep.defender_infantry = state.world.land_battle_get_defender_infantry(b);
				rep.defender_cavalry_losses = state.world.land_battle_get_defender_cav_lost(b);
				rep.defender_cavalry = state.world.land_battle_get_defender_cav(b);
				rep.defender_support_losses = state.world.land_battle_get_defender_support_lost(b);
				rep.defender_support = state.world.land_battle_get_defender_support(b);

				rep.attacker_won = (result == battle_result::attacker_won);

				rep.attacking_nation = a_nation;
				rep.defending_nation = d_nation;
				rep.attacking_general = state.world.land_battle_get_general_from_attacking_general(b);
				rep.defending_general = state.world.land_battle_get_general_from_defending_general(b);

				rep.location = state.world.land_battle_get_location_from_land_battle_location(b);
				rep.player_on_winning_side = bool(war)
					? is_attacker(state, war, state.local_player_nation) == state.world.land_battle_get_war_attacker_is_attacker(b)
					: !state.world.land_battle_get_war_attacker_is_attacker(b);

				if(war) {
					if(rep.player_on_winning_side) {
						rep.warscore_effect = score;
						rep.prestige_effect = score / 50.0f;
					} else {
						rep.warscore_effect = -score;
						rep.prestige_effect = -score / 50.0f;
					}
				}

				auto discard = state.land_battle_reports.try_push(rep);
			}

		} else if(result == battle_result::defender_won) {
			auto total_def_loss = state.world.land_battle_get_defender_cav_lost(b) + state.world.land_battle_get_defender_infantry_lost(b) + state.world.land_battle_get_defender_support_lost(b);
			auto total_att_loss = state.world.land_battle_get_attacker_cav_lost(b) + state.world.land_battle_get_attacker_infantry_lost(b) + state.world.land_battle_get_attacker_support_lost(b);
			auto score = std::max(0.0f, 3.0f * (total_att_loss - total_def_loss) / 10.0f);

			if(war) {
				if(state.world.land_battle_get_war_attacker_is_attacker(b)) {
					state.world.war_set_defender_battle_score(war, state.world.war_get_defender_battle_score(war) + score);
				} else {
					state.world.war_set_attacker_battle_score(war, state.world.war_get_attacker_battle_score(war) + score);
				}
			}

			if(a_nation && d_nation) {
				nations::adjust_prestige(state, a_nation, score / -50.0f);
				nations::adjust_prestige(state, d_nation, score / 50.0f);

				adjust_leader_prestige(state, a_leader, -score / 50.f / 100.f);
				adjust_leader_prestige(state, b_leader, score / 50.f / 100.f);
			}

			// Both victories and losses give leadership points to showcase growing experience of the high command
			if(a_nation)
				adjust_leadership_from_battle(state, a_nation, score / state.defines.alice_battle_lost_score_to_leadership);
			if(d_nation)
				adjust_leadership_from_battle(state, d_nation, score / state.defines.alice_battle_won_score_to_leadership);

			// Report
			if(notify) {
				land_battle_report rep;
				rep.attacker_infantry_losses = state.world.land_battle_get_attacker_infantry_lost(b);
				rep.attacker_infantry = state.world.land_battle_get_attacker_infantry(b);
				rep.attacker_cavalry_losses = state.world.land_battle_get_attacker_cav_lost(b);
				rep.attacker_cavalry = state.world.land_battle_get_attacker_cav(b);
				rep.attacker_support_losses = state.world.land_battle_get_attacker_support_lost(b);
				rep.attacker_support = state.world.land_battle_get_attacker_support(b);

				rep.defender_infantry_losses = state.world.land_battle_get_defender_infantry_lost(b);
				rep.defender_infantry = state.world.land_battle_get_defender_infantry(b);
				rep.defender_cavalry_losses = state.world.land_battle_get_defender_cav_lost(b);
				rep.defender_cavalry = state.world.land_battle_get_defender_cav(b);
				rep.defender_support_losses = state.world.land_battle_get_defender_support_lost(b);
				rep.defender_support = state.world.land_battle_get_defender_support(b);

				rep.attacker_won = (result == battle_result::attacker_won);

				rep.attacking_nation = a_nation;
				rep.defending_nation = d_nation;
				rep.attacking_general = state.world.land_battle_get_general_from_attacking_general(b);
				rep.defending_general = state.world.land_battle_get_general_from_defending_general(b);

				rep.location = state.world.land_battle_get_location_from_land_battle_location(b);
				rep.player_on_winning_side = bool(war)
					? is_attacker(state, war, state.local_player_nation) != state.world.land_battle_get_war_attacker_is_attacker(b)
					: state.world.land_battle_get_war_attacker_is_attacker(b);

				if(war) {
					if(rep.player_on_winning_side) {
						rep.warscore_effect = score;
						rep.prestige_effect = score / 50.0f;
					} else {
						rep.warscore_effect = -score;
						rep.prestige_effect = -score / 50.0f;
					}
				}
				auto discard = state.land_battle_reports.try_push(rep);
				assert(discard);
			}
		}
	}


	if(result != battle_result::indecisive) { // so we don't restart battles as the war is ending
		auto par_range = state.world.land_battle_get_army_battle_participation(b);
		while(par_range.begin() != par_range.end()) {
			auto n = (*par_range.begin()).get_army();
			n.set_battle_from_army_battle_participation(dcon::land_battle_id{});
			army_arrives_in_province(state, n, location, crossing_type::none, b);
		}
	}

	auto battle_seed = uint32_t(b.index()) ^ (uint32_t(location.index()) << 16);
	if(war)
		battle_seed ^= uint32_t(state.world.war_get_number_of_battles(war)) * 0x9E3779B9u;
	state.world.delete_land_battle(b);
	queue_battle_outcome(state, participants, result, location, battle_seed);
}

void end_battle(sys::state& state, dcon::naval_battle_id b, battle_result result, dcon::nation_id lead_attacker,
		dcon::nation_id lead_defender, battle_participants participants) {
	if(!state.world.naval_battle_is_valid(b))
		return;
 	auto war = state.world.naval_battle_get_war_from_naval_battle_in_war(b);
	auto location = state.world.naval_battle_get_location_from_naval_battle_location(b);


	assert(war);
	assert(location);

	if(!lead_attacker) {
		lead_attacker = get_naval_battle_lead_attacker(state, b);;
	}
	if(!lead_defender) {
		lead_defender = get_naval_battle_lead_defender(state, b);
	}

	if(queues_battle_events(state, result)) {
		for(auto member : state.world.naval_battle_get_navy_battle_participation(b)) {
			auto navy = member.get_navy();
			if(auto side = naval_battle_side(state, b, navy); side)
				participants[*side].push_back(navy.get_controller_from_navy_control());
		}
	}

	for(auto n : state.world.naval_battle_get_navy_battle_participation(b)) {
		auto role_in_war = get_role(state, war, n.get_navy().get_controller_from_navy_control());
		bool battle_attacker = (role_in_war == war_role::attacker) == state.world.naval_battle_get_war_attacker_is_attacker(b);

		// only check if a retreat path can be made. If it can't (no accesible port anywhere) stackwipe them. Navies does not normally get stackwiped if the navy automatically retreats before the battle is retreatable (navies are close enough to the center)
		// They can however, get stackwiped if a retreat path to a accesible port cannot be made
		if(battle_attacker && result == battle_result::defender_won) {
			// If the navy is already in the retreating state (from having manually initiated a retreat earlier) we don't need to try to initiate another retreat.
			if(!state.world.navy_get_is_retreating(n.get_navy())) {
				if(!try_retreat<battle_is_ending::yes>(state, n.get_navy(), retreat_type::automatic)) {
					stackwipe_navy(state, n.get_navy());
				}
			}
			
			
		}
		else if(!battle_attacker && result == battle_result::attacker_won) {
			if(!state.world.navy_get_is_retreating(n.get_navy())) {
				if(!try_retreat<battle_is_ending::yes>(state, n.get_navy(), retreat_type::automatic)) {
					stackwipe_navy(state, n.get_navy());
				}
			}
			
			
		}
	}

	/*
	On finishing a naval battle:
	Both sides compute their scaled losses fraction, which is (1 + (sum over ship type: supply-consumption-score x strength-losses))
	as a percentage of (total possible naval supply + 1). The scaled losses fraction of the loser / the sum of the scaled losses
	forms the base of the prestige gain for the nation and the leader in charge on the winning side. The winning leader gets that
	value / 100 as added prestige. The winning nations gets (defineLEADER_PRESTIGE_NAVAL_GAIN + 1) x (prestige-from-tech-modifier +
	1) x that value. Similarly, the losing nation and leader have their prestige reduced, calculated in the same way.

	War score is gained based on the difference in losses (in absolute terms) divided by 5 plus 0.1 to a minimum of 0.1
	*/

	if(result != battle_result::indecisive) {
		state.world.war_set_number_of_battles(war, uint8_t(state.world.war_get_number_of_battles(war) + 1));

		auto a_leader = state.world.naval_battle_get_admiral_from_attacking_admiral(b);
		auto b_leader = state.world.naval_battle_get_admiral_from_defending_admiral(b);

		if(result == battle_result::attacker_won) {
			auto score = std::max(0.0f,
					(state.world.naval_battle_get_defender_loss_value(b) - state.world.naval_battle_get_attacker_loss_value(b)) / 10.0f);
			if(state.world.naval_battle_get_war_attacker_is_attacker(b)) {
				state.world.war_set_attacker_battle_score(war, state.world.war_get_attacker_battle_score(war) + score);
			} else {
				state.world.war_set_defender_battle_score(war, state.world.war_get_defender_battle_score(war) + score);
			}


			if(lead_attacker && lead_defender) {
				nations::adjust_prestige(state, lead_attacker, score / 50.0f);
				nations::adjust_prestige(state, lead_defender, score / -50.0f);
				adjust_leader_prestige(state, a_leader, score / 50.f / 100.f);
				adjust_leader_prestige(state, b_leader, score / -50.f / 100.f);

				// Report
				if(nation_participating_in_battle(state, b, state.local_player_nation) || state.local_player_nation == lead_defender || state.local_player_nation == lead_attacker) {
					naval_battle_report rep;
					rep.attacker_big_losses = state.world.naval_battle_get_attacker_big_ships_lost(b);
					rep.attacker_big_ships = state.world.naval_battle_get_attacker_big_ships(b);
					rep.attacker_small_losses = state.world.naval_battle_get_attacker_small_ships_lost(b);
					rep.attacker_small_ships = state.world.naval_battle_get_attacker_small_ships(b);
					rep.attacker_transport_losses = state.world.naval_battle_get_attacker_transport_ships_lost(b);
					rep.attacker_transport_ships = state.world.naval_battle_get_attacker_transport_ships(b);

					rep.defender_big_losses = state.world.naval_battle_get_defender_big_ships_lost(b);
					rep.defender_big_ships = state.world.naval_battle_get_defender_big_ships(b);
					rep.defender_small_losses = state.world.naval_battle_get_defender_small_ships_lost(b);
					rep.defender_small_ships = state.world.naval_battle_get_defender_small_ships(b);
					rep.defender_transport_losses = state.world.naval_battle_get_defender_transport_ships_lost(b);
					rep.defender_transport_ships = state.world.naval_battle_get_defender_transport_ships(b);

					rep.attacker_won = (result == battle_result::attacker_won);

					rep.attacking_nation = get_naval_battle_lead_attacker(state, b);
					rep.defending_nation = get_naval_battle_lead_defender(state, b);
					rep.attacking_admiral = state.world.naval_battle_get_admiral_from_attacking_admiral(b);
					rep.defending_admiral = state.world.naval_battle_get_admiral_from_defending_admiral(b);

					rep.location = state.world.naval_battle_get_location_from_naval_battle_location(b);
					rep.player_on_winning_side =
						is_attacker(state, war, state.local_player_nation) == state.world.naval_battle_get_war_attacker_is_attacker(b);

					if(rep.player_on_winning_side) {
						rep.warscore_effect = score;
						rep.prestige_effect = score / 50.0f;
					} else {
						rep.warscore_effect = -score;
						rep.prestige_effect = -score / 50.0f;
					}
					auto discard = state.naval_battle_reports.try_push(rep);
				}
			}
		} else if(result == battle_result::defender_won) {
			auto score = std::max(0.0f,
					(state.world.naval_battle_get_attacker_loss_value(b) - state.world.naval_battle_get_defender_loss_value(b)) / 10.0f);
			if(state.world.naval_battle_get_war_attacker_is_attacker(b)) {
				state.world.war_set_attacker_battle_score(war, state.world.war_get_attacker_battle_score(war) + score);
			} else {
				state.world.war_set_defender_battle_score(war, state.world.war_get_defender_battle_score(war) + score);
			}

			if(lead_attacker && lead_defender) {
				nations::adjust_prestige(state, lead_attacker, score / -50.0f);
				nations::adjust_prestige(state, lead_defender, score / 50.0f);
				adjust_leader_prestige(state, a_leader, score / -50.f / 100.f);
				adjust_leader_prestige(state, b_leader, score / 50.f / 100.f);

				// Report
				if(nation_participating_in_battle(state, b, state.local_player_nation) || state.local_player_nation == lead_defender || state.local_player_nation == lead_attacker) {
					naval_battle_report rep;
					rep.attacker_big_losses = state.world.naval_battle_get_attacker_big_ships_lost(b);
					rep.attacker_big_ships = state.world.naval_battle_get_attacker_big_ships(b);
					rep.attacker_small_losses = state.world.naval_battle_get_attacker_small_ships_lost(b);
					rep.attacker_small_ships = state.world.naval_battle_get_attacker_small_ships(b);
					rep.attacker_transport_losses = state.world.naval_battle_get_attacker_transport_ships_lost(b);
					rep.attacker_transport_ships = state.world.naval_battle_get_attacker_transport_ships(b);

					rep.defender_big_losses = state.world.naval_battle_get_defender_big_ships_lost(b);
					rep.defender_big_ships = state.world.naval_battle_get_defender_big_ships(b);
					rep.defender_small_losses = state.world.naval_battle_get_defender_small_ships_lost(b);
					rep.defender_small_ships = state.world.naval_battle_get_defender_small_ships(b);
					rep.defender_transport_losses = state.world.naval_battle_get_defender_transport_ships_lost(b);
					rep.defender_transport_ships = state.world.naval_battle_get_defender_transport_ships(b);

					rep.attacker_won = (result == battle_result::attacker_won);

					rep.attacking_nation = get_naval_battle_lead_attacker(state, b);
					rep.defending_nation = get_naval_battle_lead_defender(state, b);
					rep.attacking_admiral = state.world.naval_battle_get_admiral_from_attacking_admiral(b);
					rep.defending_admiral = state.world.naval_battle_get_admiral_from_defending_admiral(b);

					rep.location = state.world.naval_battle_get_location_from_naval_battle_location(b);
					rep.player_on_winning_side =
						is_attacker(state, war, state.local_player_nation) != state.world.naval_battle_get_war_attacker_is_attacker(b);

					if(rep.player_on_winning_side) {
						rep.warscore_effect = score;
						rep.prestige_effect = score / 50.0f;
					} else {
						rep.warscore_effect = -score;
						rep.prestige_effect = -score / 50.0f;
					}
					auto discard = state.naval_battle_reports.try_push(rep);
				}
			}
		}
	}

	if(result != battle_result::indecisive) { // so we don't restart battles as the war is ending
		auto par_range = state.world.naval_battle_get_navy_battle_participation(b);
		while(par_range.begin() != par_range.end()) {
			auto n = (*par_range.begin()).get_navy();
			n.set_battle_from_navy_battle_participation(dcon::naval_battle_id{});
			navy_arrives_in_province(state, n, location, b);
		}
	}

	auto battle_seed = uint32_t(b.index()) ^ (uint32_t(location.index()) << 16) ^ 0xDA3E39CBu
		^ (uint32_t(state.world.war_get_number_of_battles(war)) * 0x9E3779B9u);
	state.world.delete_naval_battle(b);
	queue_battle_outcome(state, participants, result, location, battle_seed);
}

inline constexpr float combat_modifier_table[] = { 0.0f, 0.02f, 0.04f, 0.06f, 0.08f, 0.10f, 0.12f, 0.16f, 0.20f, 0.25f, 0.30f,
		0.35f, 0.40f, 0.45f, 0.50f, 0.60f, 0.70f, 0.80f, 0.90f };


template<regiment_dmg_source damage_source>
void regiment_add_pending_damage_safe(sys::state& state, dcon::regiment_id reg, float value) {
	float new_pending_dmg = std::min(state.world.regiment_get_strength(reg), value);
	if constexpr(damage_source == regiment_dmg_source::combat) {
		state.world.regiment_set_pending_combat_damage(reg, state.world.regiment_get_pending_combat_damage(reg) + new_pending_dmg);
	}
	else if constexpr(damage_source == regiment_dmg_source::attrition) {
		state.world.regiment_set_pending_attrition_damage(reg, state.world.regiment_get_pending_attrition_damage(reg) + new_pending_dmg);
	}
}


float reduce_regiment_strength_safe(sys::state& state, dcon::regiment_id reg, float value) {
	float actual_str_reduction = std::min(state.world.regiment_get_strength(reg), value);
	state.world.regiment_set_strength(reg, state.world.regiment_get_strength(reg) - actual_str_reduction);
	return actual_str_reduction;
}
float reduce_ship_strength_safe(sys::state& state, dcon::ship_id reg, float value) {
	float actual_str_reduction = std::min(state.world.ship_get_strength(reg), value);
	state.world.ship_set_strength(reg, state.world.ship_get_strength(reg) - actual_str_reduction);
	return actual_str_reduction;

}

template<regiment_dmg_source damage_source>
float regiment_take_str_damage(sys::state& state, dcon::regiment_id reg, float value) {
	regiment_add_pending_damage_safe<damage_source>(state, reg, value);
	return reduce_regiment_strength_safe(state, reg, value);
}

float regiment_take_org_damage(sys::state& state, dcon::regiment_id reg, float value) {
	float actual_org_reduction = std::min(state.world.regiment_get_org(reg), value);
	state.world.regiment_set_org(reg, state.world.regiment_get_org(reg) - actual_org_reduction);
	return actual_org_reduction;
}

dcon::nation_id tech_nation_for_regiment(const sys::state& state, dcon::regiment_id r) {
	auto army = state.world.regiment_get_army_from_army_membership(r);
	auto nation = state.world.army_get_controller_from_army_control(army);
	if(nation)
		return nation;
	auto rf = state.world.army_get_controller_from_army_rebel_control(army);
	auto ruler = state.world.rebel_faction_get_ruler_from_rebellion_within(rf);
	if(ruler)
		return ruler;
	return state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id);
}
dcon::nation_id tech_nation_for_army(const sys::state& state, dcon::army_id army) {
	auto nation = state.world.army_get_controller_from_army_control(army);
	if(nation)
		return nation;
	auto rf = state.world.army_get_controller_from_army_rebel_control(army);
	auto ruler = state.world.rebel_faction_get_ruler_from_rebellion_within(rf);
	if(ruler)
		return ruler;
	return state.world.national_identity_get_nation_from_identity_holder(state.national_definitions.rebel_id);
}

void delete_ship_safe(sys::state& state, dcon::ship_id ship) {
	auto navy = state.world.ship_get_navy_from_navy_membership(ship);
	assert(navy);
	auto battle = state.world.navy_get_battle_from_navy_battle_participation(navy);
	if(battle) {
		auto slots = state.world.naval_battle_get_slots(battle);
		for(auto slot : slots) {
			if(bool(slot.ship) && (slot.flags & ship_in_battle::mode_sunk) == 0) {
				if(ship == slot.ship) {
					uint16_t type = slot.flags & ship_in_battle::type_mask;
					auto unit_type = state.world.ship_get_type(slot.ship);
					bool is_attacker = is_attacker_in_battle(state, navy);
					if(is_attacker) {
						switch(type) {
						case ship_in_battle::type_big:
						{
							state.world.naval_battle_set_attacker_big_ships_lost(battle, state.world.naval_battle_get_attacker_big_ships_lost(battle) + 1);
							break;
						}
						case ship_in_battle::type_small:
						{
							state.world.naval_battle_set_attacker_small_ships_lost(battle, state.world.naval_battle_get_attacker_small_ships_lost(battle) + 1);
							break;

						}
						case ship_in_battle::type_transport:
						{
							state.world.naval_battle_set_attacker_transport_ships_lost(battle, state.world.naval_battle_get_attacker_transport_ships_lost(battle) + 1);
							break;
						}
						default:
							assert(false);
						}
						state.world.naval_battle_set_attacker_loss_value(battle, state.world.naval_battle_get_attacker_loss_value(battle) + state.military_definitions.unit_base_definitions[unit_type].supply_consumption_score);
					} else {
						switch(type) {
						case ship_in_battle::type_big:
						{
							state.world.naval_battle_set_defender_big_ships_lost(battle, state.world.naval_battle_get_defender_big_ships_lost(battle) + 1);
							break;
						}
						case ship_in_battle::type_small:
						{
							state.world.naval_battle_set_defender_small_ships_lost(battle, state.world.naval_battle_get_defender_small_ships_lost(battle) + 1);
							break;

						}
						case ship_in_battle::type_transport:
						{
							state.world.naval_battle_set_defender_transport_ships_lost(battle, state.world.naval_battle_get_defender_transport_ships_lost(battle) + 1);
							break;
						}
						default:
							assert(false);
						}
						state.world.naval_battle_set_defender_loss_value(battle, state.world.naval_battle_get_defender_loss_value(battle) + state.military_definitions.unit_base_definitions[unit_type].supply_consumption_score);
					}
					slot.flags &= ~ship_in_battle::mode_mask;
					slot.flags |= ship_in_battle::mode_sunk;
					slot.ship = dcon::ship_id{ };
					break;
				}
			}
		}
	}
	state.world.delete_ship(ship);
}

void delete_ship_safe_w_army_transport_loss(sys::state& state, dcon::ship_id ship) {
	auto ship_type = state.world.ship_get_type(ship);
	auto type = state.military_definitions.unit_base_definitions[ship_type].type;
	if(type == military::unit_type::transport) {
		auto navy = state.world.ship_get_navy_from_navy_membership(ship);
		assert(navy);
		auto free_transport_cap = free_transport_capacity(state, navy);
		while(free_transport_cap <= 0) {
			for(auto army : state.world.navy_get_army_transport(navy)) {
				auto army_regiments = state.world.army_get_army_membership(army.get_army());
				if(army_regiments.begin() != army_regiments.end()) {
					disband_regiment_w_pop_death<regiment_dmg_source::combat>(state, (*army_regiments.begin()).get_regiment());
					free_transport_cap++;
				}
			}
		}

	}
	delete_ship_safe(state, ship);
}

bool will_recieve_attrition(sys::state& state, dcon::navy_id a) {
	return relative_monthly_attrition_amount(state, a, state.world.navy_get_location_from_navy_location(a)) > 0.0f;
}

float peacetime_attrition_limit(sys::state& state, dcon::nation_id n, dcon::province_id prov) {
	auto supply_limit = supply_limit_in_province(state, n, prov);
	auto prov_attrition_mod = state.world.province_get_modifier_values(prov, sys::provincial_mod_offsets::attrition);
	auto attrition_mod = 1.0f + state.world.nation_get_modifier_values(n, sys::national_mod_offsets::land_attrition);

	return (supply_limit + prov_attrition_mod) / (attrition_mod * 3.0f);
}

bool will_recieve_attrition(sys::state& state, dcon::army_id a) {
	auto prov = state.world.army_get_location_from_army_location(a);

	if(province::is_sea(state, prov)) {
		return true;
	}

	return relative_monthly_attrition_amount(state, a, prov) > 0.0f;
}

float navy_attrition_modifiers(const sys::state& state, dcon::navy_id a, dcon::province_id prov)
{
	/*Sea attrition is always 0% if adjacent to a land province which is controlled by the navy controller or the navy controller is allied or in a common war with the land province controller.
	If adjacent to a land province and the above isn't the case, the unit will only take attrition if it is outside the supply range decided by define:SUPPLY_RANGE * supply_range modifiers. Any port lvl 1 or higher counts as a supply origin point
	If on the deep ocean (all adjacent provinces are sea), the unit will always take attrition.
	Sea attrition only ticks monthly, and does not tick on province arrival.
	Each valid attrition tick has a base of 1.0% added to (months_outside_naval_range * 2.0%)
	Navies docked in a land province or in battles cannot take attrition
	The raw values used are monthly, but scaled down to be daily so it can be applied daily
	*/

	sys::date outside_rng_since = state.world.navy_get_outside_naval_range_since(a);
	if (outside_rng_since == sys::date{}) {
		return 0.0f;
	}
	assert(state.current_date.value >= outside_rng_since.value);
	uint32_t months_outside_naval_rng = (state.current_date.value - outside_rng_since.value) / sys::month_approx_days;
	return navy_outside_range_base_daily_attrition + float(months_outside_naval_rng) * navy_months_outside_range_daily_attrition;
}
// Checks if it is at all possible in any scenario for the navy to receive attrition. Not the same as will_recieve_attrition
bool navy_eligible_for_attrition(const sys::state& state, dcon::navy_id a) {
	return !bool(state.world.navy_get_battle_from_navy_battle_participation(a));
}

float ship_attrition_modifiers(const sys::state& state, dcon::ship_id ship) {
	uint8_t days_low_supply = state.world.ship_get_days_low_supply(ship);
	float current_str = state.world.ship_get_strength(ship);
	float min_str = state.defines.naval_low_supply_damage_min_str / 100.0f;
	if (days_low_supply >= uint8_t(state.defines.naval_low_supply_damage_days_delay) && current_str > min_str) {
		float supply_sat = state.world.ship_get_supply_satisfaction(ship);
		float max_damage_per_day = state.defines.naval_low_supply_damage_per_day / 100.0f;
		return std::max((state.defines.naval_low_supply_damage_supply_status - supply_sat) * max_damage_per_day / state.defines.naval_low_supply_damage_supply_status, 0.0f);
	}
	else {
		return 0.0f;
	}
}


float relative_monthly_attrition_amount(const sys::state& state, dcon::navy_id a, dcon::province_id prov) {
	if (navy_eligible_for_attrition(state, a)) {
		float navy_att_mods = navy_attrition_modifiers(state, a, prov);
		auto ships = state.world.navy_get_navy_membership(a);
		uint32_t ship_count = uint32_t(ships.end() - ships.begin());
		float ship_attrition_total = 0;
		for (auto s : ships) {
			auto ship = s.get_ship();
			ship_attrition_total += ship_attrition_modifiers(state, ship);
		}
		ship_attrition_total /= static_cast<float>(ship_count);
		return (ship_attrition_total + navy_att_mods) * float(sys::month_approx_days); // scale up attrition since it is daily by default now
	}
	else {
		return 0.0f;
	}
}

float sum_army_weight(sys::state& state, const std::vector<dcon::army_id>& armies) {
	float total_army_weight = 0;
	for(auto ar : armies) {
		if(!state.world.army_get_black_flag(ar) && !state.world.army_get_is_retreating(ar) && !bool(state.world.army_get_battle_from_army_battle_participation(ar))) {
			for(auto rg : state.world.army_get_army_membership(ar)) {
				total_army_weight += (state.defines.pop_size_per_regiment / 1000.0f) * rg.get_regiment().get_strength();
			}
		}
	}
	return total_army_weight;
}

float local_army_weight(sys::state& state, dcon::province_id prov) {
	float total_army_weight = 0;
	for(auto ar : state.world.province_get_army_location(prov)) {
		if(ar.get_army().get_black_flag() == false && ar.get_army().get_is_retreating() == false) {
			for(auto rg : ar.get_army().get_army_membership()) {
				total_army_weight += (state.defines.pop_size_per_regiment / 1000.0f) * rg.get_regiment().get_strength();
			}
		}
	}
	return total_army_weight;
}
float local_army_weight_max(sys::state& state, dcon::province_id prov) {
	float total_army_weight = 0;
	for(auto ar : state.world.province_get_army_location(prov)) {
		if(ar.get_army().get_black_flag() == false && ar.get_army().get_is_retreating() == false) {
			for(auto rg : ar.get_army().get_army_membership()) {
				total_army_weight += (state.defines.pop_size_per_regiment / 1000.0f);
			}
		}
	}
	return total_army_weight;
}
float local_enemy_army_weight_max(sys::state& state, dcon::province_id prov, dcon::nation_id nation) {
	float total_army_weight = 0;
	for(auto ar : state.world.province_get_army_location(prov)) {
		if(
			ar.get_army().get_black_flag() == false
			&& ar.get_army().get_is_retreating() == false
			&& are_at_war(state, nation, ar.get_army().get_controller_from_army_control())
		) {
			for(auto rg : ar.get_army().get_army_membership()) {
				total_army_weight += (state.defines.pop_size_per_regiment / 1000.0f);
			}
		}
	}
	return total_army_weight;
}

float relative_monthly_attrition_amount(sys::state& state, dcon::army_id a, dcon::province_id prov, const std::vector<dcon::army_id>& extra_armies) {
	return relative_monthly_attrition_amount(state, a, prov, sum_army_weight(state, extra_armies));
}

float relative_monthly_attrition_amount(sys::state& state, dcon::army_id a, dcon::province_id prov, float additional_army_weight) {
	// an army cannot take attrition if it is blackflagged, retreating, or in a battle
	if(state.world.army_get_black_flag(a) || state.world.army_get_is_retreating(a) || bool(state.world.army_get_battle_from_army_battle_participation(a))) {
		return 0.0f;
	}
	auto ar = fatten(state.world, a);
	auto army_controller = ar.get_controller_from_army_control();
	// if sea province, use the sea transport attrition, and apply national attrition modifiers
	if(province::is_sea(state, prov)) {
		auto value = state.defines.alice_army_sea_transport_attrition * (1.0f + army_controller.get_modifier_values(sys::national_mod_offsets::land_attrition));
		return value * 0.01f;
	}

	/*
	First we calculate (total-strength / define:POP_SIZE_PER_REGIMENT) x MAX(national-attrition-modifier + province-attrition-modifier + 1, with a maximum value of 0) -
	effective-province-supply-limit (rounded down to the nearest integer). We then reduce that value to at most the max-attrition
	modifier of the province, and finally we add (define:SEIGE_ATTRITION + fort-level * define:ALICE_FORT_SIEGE_ATTRITION_PER_LEVEL) if the army is conducting a siege. Units taking
	attrition lose max-strength x attrition-value x 0.01 points of strength. This strength loss is treated just like damage
	taken in combat, meaning that it will reduce the size of the backing pop.

	PETER:
		this is way too strong and destroys AI armies to 0 during siege
		makes attrition stronger or weaker depending on the number of regiments
		while they have the same amount of soldiers
		logic will be adjusted to deal damage relatively to current regiment size
	*/

	float total_army_weight = local_army_weight(state, prov) + additional_army_weight;

	auto supply_limit = supply_limit_in_province(state, army_controller, prov);
	auto attrition_mods = std::max( 1.0f + army_controller.get_modifier_values(sys::national_mod_offsets::land_attrition) + state.world.province_get_modifier_values(prov, sys::provincial_mod_offsets::attrition), 0.0f);

	float hostile_fort = state.world.province_get_building_level(prov, uint8_t(economy::province_building_type::fort));

	auto max_attrition = std::max(0.f, state.world.province_get_modifier_values(prov, sys::provincial_mod_offsets::max_attrition));

	// US101AC3 Forts increase hostile siege attrition by state.defines.alice_fort_siege_attrition_per_level per level
	float siege_attrition = 0.0f;
	if(state.world.province_get_siege_progress(prov) > 0.f) {
		siege_attrition = state.defines.siege_attrition + hostile_fort * state.defines.alice_fort_siege_attrition_per_level;
	}

	// Multiplying army weight by local attrition modifier (often coming from terrain) wasn't a correct approach
	auto value = std::clamp((total_army_weight - supply_limit) * attrition_mods, 0.0f, max_attrition) + siege_attrition;
	return std::min(1.f, value * 0.01f);
}
float attrition_amount(sys::state& state, dcon::navy_id a) {
	return relative_monthly_attrition_amount(state, a, state.world.navy_get_location_from_navy_location(a));
}
float attrition_amount(sys::state& state, dcon::army_id a) {
	return relative_monthly_attrition_amount(state, a, state.world.army_get_location_from_army_location(a));
}

void apply_monthly_attrition_to_army(sys::state& state, dcon::army_id army) {
	auto prov = state.world.army_get_location_from_army_location(army);
	float attrition_value = relative_monthly_attrition_amount(state, army, prov);
	if(attrition_value == 0.0f) {
		return;
	}
	for(auto rg : state.world.army_get_army_membership(army)) {
		military::regiment_take_str_damage<military::regiment_dmg_source::attrition>(state, rg.get_regiment(), attrition_value * rg.get_regiment().get_strength());
	}
}
void apply_daily_attrition_to_navy(sys::state& state, dcon::navy_id navy) {
	if (navy_eligible_for_attrition(state, navy)) {
		auto prov = state.world.navy_get_location_from_navy_location(navy);
		float navy_attr_mod = navy_attrition_modifiers(state, navy, prov);
		for(auto ship : state.world.navy_get_navy_membership(navy)) {
			float final_attrition_value = navy_attr_mod + ship_attrition_modifiers(state, ship.get_ship());
			reduce_ship_strength_safe(state, ship.get_ship(), final_attrition_value);
		}
	}
}
void apply_daily_attrition(sys::state& state) {
	concurrency::parallel_for(uint32_t(0), state.world.navy_size(), [&](uint32_t i) {
		dcon::navy_id navy{ dcon::navy_id::value_base_t(i) };
		if (state.world.navy_is_valid(navy)) {
			apply_daily_attrition_to_navy(state, navy);
		}
	});
}

void apply_monthly_attrition(sys::state& state) {

	concurrency::parallel_for(uint32_t(0), state.world.province_size(), [&](uint32_t i) {
		dcon::province_id prov{ dcon::province_id::value_base_t(i) };
		assert(state.world.province_is_valid(prov));
		for(auto ar : state.world.province_get_army_location(prov)) {
			apply_monthly_attrition_to_army(state, ar.get_army());
		}
	});
}

void apply_regiment_damage(sys::state& state) {
	for(uint32_t i = state.world.regiment_size(); i-- > 0;) {
		dcon::regiment_id s{ dcon::regiment_id::value_base_t(i) };
		if(state.world.regiment_is_valid(s)) {
			auto& pending_combat_damage = state.world.regiment_get_pending_combat_damage(s);
			auto& pending_attrition_damage = state.world.regiment_get_pending_attrition_damage(s);
			auto& current_strength = state.world.regiment_get_strength(s);
			auto backing_pop = state.world.regiment_get_pop_from_regiment_source(s);
			auto in_nation = state.world.army_get_controller_from_army_control(state.world.regiment_get_army_from_army_membership(s));

		
			if(pending_combat_damage > 0) {
				auto tech_nation = tech_nation_for_regiment(state, s);
				if(bool(in_nation)) {
					// give war exhaustion for the losses
					auto& current_war_ex = state.world.nation_get_war_exhaustion(in_nation);
					auto extra_war_ex = get_war_exhaustion_from_land_losses<regiment_dmg_source::combat>(state, pending_combat_damage, in_nation);
					state.world.nation_set_war_exhaustion(in_nation, std::min(current_war_ex + extra_war_ex, state.world.nation_get_modifier_values(in_nation, sys::national_mod_offsets::max_war_exhaustion)));
				}
				if(backing_pop) {
					auto& psize = state.world.pop_get_size(backing_pop);
					float damage_modifier = std::max(state.defines.soldier_to_pop_damage - state.world.nation_get_modifier_values(tech_nation, sys::national_mod_offsets::soldier_to_pop_loss), 0.0f);
					state.world.pop_set_size(backing_pop, psize - state.defines.pop_size_per_regiment * pending_combat_damage * damage_modifier);
				}
				state.world.regiment_set_pending_combat_damage(s, 0.0f);
			}
			if(pending_attrition_damage > 0) {
				auto tech_nation = tech_nation_for_regiment(state, s);
				if(bool(in_nation)) {
					// give war exhaustion for the losses
					auto& current_war_ex = state.world.nation_get_war_exhaustion(in_nation);
					auto extra_war_ex = get_war_exhaustion_from_land_losses<regiment_dmg_source::attrition>(state, pending_attrition_damage, in_nation);
					state.world.nation_set_war_exhaustion(in_nation, std::min(current_war_ex + extra_war_ex, state.world.nation_get_modifier_values(in_nation, sys::national_mod_offsets::max_war_exhaustion)));
				}
				if(backing_pop) {
					auto& psize = state.world.pop_get_size(backing_pop);
					float damage_modifier = std::max(state.defines.soldier_to_pop_damage - state.world.nation_get_modifier_values(tech_nation, sys::national_mod_offsets::soldier_to_pop_loss), 0.0f);
					state.world.pop_set_size(backing_pop, psize - state.defines.pop_size_per_regiment * pending_attrition_damage * damage_modifier);
				}
				state.world.regiment_set_pending_attrition_damage(s, 0.0f);
			}
			
			auto psize = state.world.pop_get_size(backing_pop);
			// Check if the regiment has no attached pop without having been deleted (from demotion, migration etc).
			// The find soldier function cannot find a pop for an invalid nation id (rebel armies) so it will take care of that
			if(!bool(backing_pop)) {
				// try to find a new pop to replace the old. if not possible, then delete the regiment
				auto new_pop = find_available_soldier_anywhere(state, in_nation, state.world.regiment_get_type(s));
				if(bool(new_pop)) {
					state.world.try_create_regiment_source(s, new_pop);
				}
				else {
					military::delete_regiment_safe_wrapper(state, s);
				}
			}
			else if(psize <= 1.0f) {
				// try to find a new pop
				auto new_pop = find_available_soldier_anywhere(state, in_nation, state.world.regiment_get_type(s));
				if(bool(new_pop)) {
					state.world.try_create_regiment_source(s, new_pop);
				}
				else {
					military::delete_regiment_safe_wrapper(state, s);
				}
				state.world.delete_pop(backing_pop);
			}
		}
	}
}
void update_single_navy_outside_range(sys::state& state, dcon::navy_id navy, dcon::province_id navy_location)
{
	assert(navy_location);
	auto navy_controller = state.world.navy_get_controller_from_navy_control(navy);;
	bool is_in_range = state.world.navy_get_outside_naval_range_since(navy) == sys::date{};
	// cheapest checks
	if(province::is_land(state, navy_location) || province::sea_province_is_adjacent_to_accessible_coast(state, navy_location, navy_controller)) {
		state.world.navy_set_outside_naval_range_since(navy, sys::date{});
		return;
	}
	// Fairly cheap check
	if(province::province_is_deep_waters(state, navy_location)) {
		if (is_in_range){
			state.world.navy_set_outside_naval_range_since(navy, state.current_date);
		}
		return;
	}
	// Expensive check
	for(auto p : state.world.nation_get_province_control(navy_controller)) {
		if(auto nb_level = p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)); nb_level > 0) {
			auto dist = province::naval_range_distance(state, p.get_province(), navy_location, navy_controller);
			if(dist.is_reachable && dist.distance <= state.defines.supply_range * (1.0f + state.world.nation_get_modifier_values(navy_controller, sys::national_mod_offsets::supply_range))) {
				state.world.navy_set_outside_naval_range_since(navy, sys::date{});
				return;
			}
		}
	}
	if (is_in_range) {
		state.world.navy_set_outside_naval_range_since(navy, state.current_date);
	}
}
// Should run monthly to catch non-movement changes (port being occupied etc). navy_arrives_in_province will take care of updating it on every movement
void update_navies_outside_range(sys::state& state) {
	concurrency::parallel_for(uint32_t(0), state.world.navy_size(), [&](uint32_t i) {
		auto navy = dcon::navy_id{dcon::navy_id::value_base_t(i) };
		bool valid = state.world.navy_is_valid(navy);
		if (valid) {
			auto prov = state.world.navy_get_location_from_navy_location(navy);
			update_single_navy_outside_range(state, navy, prov);
		}
	});
}

uint16_t unit_type_to_battle_regiment_type(unit_type utype) {
	switch(utype) {
	case unit_type::infantry:
		return battle_regiment::type_infantry;
	case unit_type::support:
	case unit_type::special:
		return battle_regiment::type_support;
	case unit_type::cavalry:
		return battle_regiment::type_cavalry;
	default:
		assert(false);
	}
	return battle_regiment::type_infantry;
}


uint32_t get_reserves_count_by_side(sys::state& state, dcon::land_battle_id b, bool attacker) {
	uint32_t count = 0;
	auto reserves = state.world.land_battle_get_reserves(b);
	for(uint32_t i = 0; i < reserves.size(); i++) {
		bool battle_attacker = (reserves[i].flags & battle_regiment::is_attacking) != 0;
		if((battle_attacker && attacker) || (!battle_attacker && !attacker)) {
			count++;
		}
	}
	return count;
}

battle_regiment pop_regiment_from_reserves(sys::state& state, dcon::dcon_vv_fat_id<battle_regiment> reserves, uint32_t idx_to_grab) {
	assert(idx_to_grab < reserves.size());
	battle_regiment reg =  reserves[idx_to_grab];
	std::swap(reserves[idx_to_grab], reserves[reserves.size() - 1]);
	reserves.pop_back();
	return reg;
}

bool is_regiment_in_reserve(const sys::state& state, dcon::regiment_id reg) {
	auto army = state.world.regiment_get_army_from_army_membership(reg);
	auto bat = state.world.army_get_battle_from_army_battle_participation(army);
	assert(bat);
	auto reserves = state.world.land_battle_get_reserves(bat);
	for(uint32_t i = reserves.size(); i-- > 0;) {
		if(reserves[i].regiment == reg) {
			return true;
		}
	}
	return false;
}
// gets the effective default organization of a regiment (ie raw max org, based on techs and leading general)
float unit_get_effective_default_org(const sys::state& state, dcon::regiment_id reg) {
	auto army = state.world.regiment_get_army_from_army_membership(reg);
	auto tech_nation = tech_nation_for_army(state, army);
	auto type = state.world.regiment_get_type(reg);
	auto leader = state.world.army_get_general_from_army_leadership(army);
	auto leader_bg = get_leader_background_wrapper(state, leader);
	auto leader_per = get_leader_personality_wrapper(state, leader);

	auto base_org = state.world.nation_get_unit_stats(tech_nation, type).default_organisation;
	auto leader_org_mod = state.world.leader_trait_get_organisation(leader_bg) + state.world.leader_trait_get_organisation(leader_per);
	auto leader_prestige_org_mod = state.world.leader_get_prestige(leader) * state.defines.leader_prestige_to_max_org_factor;
	auto national_org_mod = 1.0f + state.world.nation_get_modifier_values(tech_nation, sys::national_mod_offsets::land_organisation);
	return base_org * (1.0f + leader_org_mod + leader_prestige_org_mod) * national_org_mod;
}

// gets the effective default organization of a ship (ie raw max org, based on techs and leading admiral)
float unit_get_effective_default_org(const sys::state& state, dcon::ship_id ship) {
	auto navy = state.world.ship_get_navy_from_navy_membership(ship);
	auto owner = state.world.navy_get_controller_from_navy_control(navy);
	auto type = state.world.ship_get_type(ship);
	auto leader = state.world.navy_get_admiral_from_navy_leadership(navy);
	auto leader_bg = get_leader_background_wrapper(state, leader);
	auto leader_per = get_leader_personality_wrapper(state, leader);

	auto base_org = state.world.nation_get_unit_stats(owner, type).default_organisation;
	auto leader_org_mod = state.world.leader_trait_get_organisation(leader_bg) + state.world.leader_trait_get_organisation(leader_per);
	auto leader_prestige_org_mod = state.world.leader_get_prestige(leader) * state.defines.leader_prestige_to_max_org_factor;
	auto national_org_mod = 1.0f + state.world.nation_get_modifier_values(owner, sys::national_mod_offsets::naval_organisation);
	return base_org * (1.0f + leader_org_mod + leader_prestige_org_mod) * national_org_mod;
}

// implementation of what it sorts by can change, for now it sorts by strength and puts the highest str brigades in front of the queue
void sort_reserves_by_deployment_order(sys::state& state, dcon::dcon_vv_fat_id<battle_regiment> reserves) {
	// We must use stable_sort here or the sorting of identical values may not be deterministic
	std::stable_sort(reserves.begin(), reserves.end(), [&state](battle_regiment a, battle_regiment b) { return state.world.regiment_get_strength(b.regiment) > state.world.regiment_get_strength(a.regiment); });
}
// gets the recon efficiency of an army, for display in ui mostly
float get_army_recon_eff(sys::state& state, dcon::army_id army) {
	dcon::nation_id tech_nation = tech_nation_for_army(state, army);
	float total_strength = 0;
	float total_recon_strength = 0;
	for(auto r : state.world.army_get_army_membership(army)) {
		auto reg = r.get_regiment();
		if(reg.get_strength() > 0.0f) {
			total_strength += reg.get_strength();
			float recon = state.world.nation_get_unit_stats(tech_nation, reg.get_type()).reconnaissance_or_fire_range;
			if(recon > 0.0f) {
				total_recon_strength += reg.get_strength();
			}
		}
	}
	// guard for DBZ errors if this is run on an army that has no regiments, before it is disbanded.
	if(total_strength == 0) {
		return 0;
	}
	return std::clamp((total_recon_strength / total_strength) / state.defines.recon_unit_ratio, 0.0f, 1.0f);
}

// gets the siege efficiency of an army, for display in ui mostly
float get_army_siege_eff(sys::state& state, dcon::army_id army) {
	dcon::nation_id tech_nation = tech_nation_for_army(state, army);
	float total_strength = 0;
	float total_siege_strength = 0;
	for(auto r : state.world.army_get_army_membership(army)) {
		auto reg = r.get_regiment();
		if(reg.get_strength() > 0.0f) {
			total_strength += reg.get_strength();
			float siege = state.world.nation_get_unit_stats(tech_nation, reg.get_type()).siege_or_torpedo_attack;
			if(siege > 0.0f) {
				total_siege_strength += reg.get_strength();
			}
		}
	}
	// guard for DBZ errors if this is run on an army that has no regiments, before it is disbanded.
	if(total_strength == 0) {
		return 0;
	}
	return std::clamp((total_siege_strength / total_strength) / state.defines.engineer_unit_ratio, 0.0f, 1.0f);
}


uint8_t get_effective_regiment_dig_in(const sys::state& state, battle_regiment bat_regiment, float recon) {
	assert(recon >= 0);
	return uint8_t(bat_regiment.get_dig_in() / (recon + 1.0f));
}



float get_effective_battle_attacker_recon(const sys::state& state, dcon::land_battle_id battle) {
	float total_attacking_strength = 0;
	float total_recon_strength = 0;
	float highest_recon = 0;
	for(auto a : state.world.land_battle_get_army_battle_participation(battle)) {
		auto army = a.get_army();
		dcon::nation_id tech_nation = tech_nation_for_army(state, army);
		if(is_attacker_in_battle(state, army)) {
			for(auto r : state.world.army_get_army_membership(army)) {
				auto reg = r.get_regiment();
				if(reg.get_strength() > 0.0f) {
					total_attacking_strength += reg.get_strength();
					float recon = state.world.nation_get_unit_stats(tech_nation, reg.get_type()).reconnaissance_or_fire_range;
					if(recon > 0.0f) {
						highest_recon = std::max(recon, highest_recon);
						total_recon_strength += reg.get_strength();
					}
				}
			}
		}
	}
	// if there is 0 attacking strength left the day before the battle ends, return early to avoid DBZ error
	if(total_attacking_strength == 0) {
		return 0.0f;
	}
	return highest_recon * std::clamp((total_recon_strength / total_attacking_strength) / state.defines.recon_unit_ratio, 0.0f, 1.0f);

}


// caluclates expected strength damage, has no side effects
float get_reg_str_damage(const sys::state& state, dcon::regiment_id damage_dealer, dcon::regiment_id damage_receiver, float battle_modifiers, bool backline, bool attacker, float fort_mod = 1.0f) {
	auto dmg_dealer_tech_nation = tech_nation_for_regiment(state, damage_dealer);
	auto dmg_receiver_tech_nation = tech_nation_for_regiment(state, damage_receiver);
	auto dmg_dealer_str = state.world.regiment_get_strength(damage_dealer);
	auto receiver_exp = state.world.regiment_get_experience(damage_receiver);
	const auto& dmg_dealer_stats = state.world.nation_get_unit_stats(dmg_dealer_tech_nation, state.world.regiment_get_type(damage_dealer));
	float unit_dmg_stat;
	float unit_dmg_support;
	// if the damage deal is attacker
	if(attacker) {
		unit_dmg_stat = dmg_dealer_stats.attack_or_gun_power;
	}
	// if the damage deal is defender
	else {
		unit_dmg_stat = dmg_dealer_stats.defence_or_hull;
		// if the damage dealer is defending, set fort mod to 1;
		fort_mod = 1.f;
	}
	// if the damage dealer is in the backline (can use support)
	if(backline) {
		unit_dmg_support = dmg_dealer_stats.support;
	}
	// if the dmg dealer is frontline
	else {
		unit_dmg_support = 1.f;
	}

	float raw_casualties = dmg_dealer_str * (unit_dmg_stat * 0.1f + 1.0f) * unit_dmg_support * battle_modifiers * land_str_dam_scaler * ( 1.f / (fort_mod * (state.defines.base_military_tactics + state.world.nation_get_modifier_values(dmg_receiver_tech_nation, sys::national_mod_offsets::military_tactics)))) * (1.f / (1.f + receiver_exp));
	// scale casualties to the strength per unit in the mod, so it is returned as a percentage of max strength
	return raw_casualties / state.defines.pop_size_per_regiment;
}
// caluclates expected org damage, has no side effects
float get_reg_org_damage(const sys::state& state, dcon::regiment_id damage_dealer, dcon::regiment_id damage_receiver, float battle_modifiers, bool backline, bool attacker, float fort_mod = 1.0f) {
	auto dmg_dealer_tech_nation = tech_nation_for_regiment(state, damage_dealer);
	auto dmg_receiver_tech_nation = tech_nation_for_regiment(state, damage_receiver);
	auto dmg_dealer_str = state.world.regiment_get_strength(damage_dealer);
	auto receiver_exp = state.world.regiment_get_experience(damage_receiver);
	const auto& dmg_dealer_stats = state.world.nation_get_unit_stats(dmg_dealer_tech_nation, state.world.regiment_get_type(damage_dealer));
	const auto& dmg_receiver_stats = state.world.nation_get_unit_stats(dmg_receiver_tech_nation, state.world.regiment_get_type(damage_receiver));

	auto max_org = unit_get_effective_default_org(state, damage_receiver);

	float unit_dmg_stat;
	float unit_dmg_support;
	// if the damage deal is attacker
	if(attacker) {
		unit_dmg_stat = dmg_dealer_stats.attack_or_gun_power;
	}
	// if the damage deal is defender
	else {
		unit_dmg_stat = dmg_dealer_stats.defence_or_hull;
		// if the damage dealer is defending, set fort mod to 1;
		fort_mod = 1.f;
	}
	// if the damage dealer is in the backline (can use support)
	if(backline) {
		unit_dmg_support = dmg_dealer_stats.support;
	}
	// if the dmg dealer is frontline
	else {
		unit_dmg_support = 1.f;
	}
	float raw_org_damage = dmg_dealer_str  * (unit_dmg_stat * 0.1f + 1.0f) * unit_dmg_support * battle_modifiers * land_org_dam_scaler * (1.f / (fort_mod * dmg_receiver_stats.discipline_or_evasion)) * (1.0f / (1.0f + receiver_exp));
	// scale org damage to max org of the unit, so it is returned as a percentage of its max org
	return raw_org_damage / max_org;
}



// Gets the combat modifier for the given roll value
float get_combat_roll_modifier(int32_t roll) {
	return combat_modifier_table[std::clamp(roll + 3, 0, 18)]; // add three to roll as the minimum modifier is a -3 roll, and we need to index into an array.
}


// US101AC5 defines the general algorithm for getting the effective fort level with said amount of total strength of units who are enemies with the fort controller,
// total strength of siege units who are enemies with the fort controller, and the highest siege stat among them.
int32_t get_effective_fort_level(sys::state& state, dcon::province_id location, float total_strength, float strength_siege_units, float max_siege_value) {
	/*
		We find the effective level of the fort by subtracting: (rounding this value down to to the nearest integer)
		greatest-siege-value-present x
		((the ratio of the strength of regiments with siege present to the total strength of all regiments) ^
		define:ENGINEER_UNIT_RATIO) / define:ENGINEER_UNIT_RATIO, reducing it to a minimum of 0.
		*/

	return std::clamp(int32_t(state.world.province_get_modifier_values(location, sys::provincial_mod_offsets::fort_level)) -
									 int32_t(max_siege_value *
										 std::min(strength_siege_units / total_strength, state.defines.engineer_unit_ratio) /
										 state.defines.engineer_unit_ratio),
				0, 10);

}
// gets the fort level for combat in the specified province, taking all of the units in the province into account
int32_t get_combat_fort_level(sys::state& state, dcon::province_id location) {
	auto location_controller = state.world.province_get_nation_from_province_control(location);
	float total_enemy_strength = 0;
	float strength_siege_units = 0;
	float max_siege_value = 0;
	for(auto ar : state.world.province_get_army_location(location)) {
		auto army = ar.get_army();
		auto army_controller = army.get_controller_from_army_control();
		// only units in a battle and hostile to the fort controller can count towards reducing fort level
		if(army.get_battle_from_army_battle_participation() && are_enemies(state, location_controller, army_controller)) {
			auto army_stats = tech_nation_for_army(state, ar.get_army());
			for(auto r : army.get_army_membership()) {
				auto reg_str = r.get_regiment().get_strength();
				if(reg_str > 0.001f) {
					auto type = r.get_regiment().get_type();
					auto& stats = state.world.nation_get_unit_stats(army_stats, type);

					total_enemy_strength += reg_str;

					if(stats.siege_or_torpedo_attack > 0.0f) {
						strength_siege_units += reg_str;
						max_siege_value = std::max(max_siege_value, stats.siege_or_torpedo_attack);
					}
				}
			}
		}
	}
	return get_effective_fort_level(state, location, total_enemy_strength, strength_siege_units, max_siege_value);
}


struct regiment_damage_taken {
	float strength_damage = 0.0f;
	float org_damage = 0.0f;
};
struct regiment_damage_buffer {
	std::array<regiment_damage_taken, max_combat_width> att_front_damage{};
	std::array<regiment_damage_taken, max_combat_width> def_front_damage{};
};


void land_battle_apply_damage(sys::state& state, dcon::land_battle_id battle, const regiment_damage_buffer& dmg_buffer ) {
	auto combat_width = state.world.land_battle_get_combat_width(battle);
	auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
	auto& def_front = state.world.land_battle_get_defender_front_line(battle);

	state.world.land_battle_set_attacker_casualties(battle, 0);
	state.world.land_battle_set_defender_casualties(battle, 0);

	float defender_casualties = 0;
	float attacker_casualties = 0;

	auto apply_damage = [&]<battle_role DmgReceiverRole>(uint8_t slot_idx, std::array<battle_regiment, max_combat_width>& combat_slots, const std::array<regiment_damage_taken, max_combat_width>& dmg_to_apply) {
		auto bat_regiment = combat_slots[slot_idx];
		if(bat_regiment.regiment) {
			float actual_str_dmg = regiment_take_str_damage<regiment_dmg_source::combat>(state, bat_regiment.regiment, dmg_to_apply[slot_idx].strength_damage);
			regiment_take_org_damage(state, bat_regiment.regiment, dmg_to_apply[slot_idx].org_damage);
			if constexpr(DmgReceiverRole == battle_role::attacker) {
				attacker_casualties += actual_str_dmg;
			}
			else {
				defender_casualties += actual_str_dmg;
			}
			switch(bat_regiment.get_type()) {
			case battle_regiment::type_infantry:
			{
				if constexpr(DmgReceiverRole == battle_role::attacker) {
					auto cur_lost = state.world.land_battle_get_attacker_infantry_lost(battle);
					state.world.land_battle_set_attacker_infantry_lost(battle, cur_lost + actual_str_dmg);
				}
				else {
					auto cur_lost = state.world.land_battle_get_defender_infantry_lost(battle);
					state.world.land_battle_set_defender_infantry_lost(battle, cur_lost + actual_str_dmg);
				}
				break;
			}
			case battle_regiment::type_cavalry:
			{
				if constexpr(DmgReceiverRole == battle_role::attacker) {
					auto cur_lost = state.world.land_battle_get_attacker_cav_lost(battle);
					state.world.land_battle_set_attacker_cav_lost(battle, cur_lost + actual_str_dmg);
				} else {
					auto cur_lost = state.world.land_battle_get_defender_cav_lost(battle);
					state.world.land_battle_set_defender_cav_lost(battle, cur_lost + actual_str_dmg);
				}
				break;
			}
			case battle_regiment::type_support:
			{
				if constexpr(DmgReceiverRole == battle_role::attacker) {
					auto cur_lost = state.world.land_battle_get_attacker_support_lost(battle);
					state.world.land_battle_set_attacker_support_lost(battle, cur_lost + actual_str_dmg);
				} else {
					auto cur_lost = state.world.land_battle_get_defender_support_lost(battle);
					state.world.land_battle_set_defender_support_lost(battle, cur_lost + actual_str_dmg);
				}
				break;
			}
			default:
				assert(false && "Invalid unit type passed to land_battle_apply_damage");
				break;
			}
		}

	};

	assert(combat_width <= max_combat_width);
	for(uint8_t i = 0; i < combat_width; ++i) {
		apply_damage.template operator()<battle_role::attacker>(i, att_front, dmg_buffer.att_front_damage);
		apply_damage.template operator()<battle_role::defender>(i, def_front, dmg_buffer.def_front_damage);
	}

	auto cur_def_casualties = state.world.land_battle_get_defender_casualties(battle);
	state.world.land_battle_set_defender_casualties(battle, cur_def_casualties + defender_casualties);

	auto cur_atk_casualties = state.world.land_battle_get_attacker_casualties(battle);
	state.world.land_battle_set_attacker_casualties(battle, cur_atk_casualties + attacker_casualties);
}

void land_battle_process_line_damage(sys::state& state, dcon::land_battle_id battle) {

	auto& att_back = state.world.land_battle_get_attacker_back_line(battle);
	auto& def_back = state.world.land_battle_get_defender_back_line(battle);
	auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
	auto& def_front = state.world.land_battle_get_defender_front_line(battle);
	auto combat_width = state.world.land_battle_get_combat_width(battle);

	auto both_dice = state.world.land_battle_get_dice_rolls(battle);
	auto attacker_eff_recon = get_effective_battle_attacker_recon(state, battle);

	auto attacking_nation = get_land_battle_lead_attacker(state, battle);
	auto defending_nation = get_land_battle_lead_defender(state, battle);

	bool attacker_gas =
		state.world.nation_get_has_gas_attack(attacking_nation) && !state.world.nation_get_has_gas_defense(defending_nation);
	bool defender_gas =
		state.world.nation_get_has_gas_attack(defending_nation) && !state.world.nation_get_has_gas_defense(attacking_nation);

	auto attacker_dice = both_dice & 0x0F;
	auto defender_dice = (both_dice >> 4) & 0x0F;

	auto location = state.world.land_battle_get_location_from_land_battle_location(battle);
	auto terrain_bonus = state.world.province_get_modifier_values(location, sys::provincial_mod_offsets::defense);

	auto attacker_per = fatten(state.world, get_leader_personality_wrapper(state, state.world.land_battle_get_general_from_attacking_general(battle)));
	auto attacker_bg = fatten(state.world, get_leader_background_wrapper(state, state.world.land_battle_get_general_from_attacking_general(battle)));

	auto attack_bonus =
		int32_t(state.world.leader_trait_get_attack(attacker_per) + state.world.leader_trait_get_attack(attacker_bg));

	auto defender_per = fatten(state.world, get_leader_personality_wrapper(state, state.world.land_battle_get_general_from_defending_general(battle)));
	auto defender_bg = fatten(state.world, get_leader_background_wrapper(state, state.world.land_battle_get_general_from_defending_general(battle)));

	auto atk_leader_exp_mod = 1 + attacker_per.get_experience() + attacker_bg.get_experience();
	auto def_leader_exp_mod = 1 + defender_per.get_experience() + defender_bg.get_experience();

	auto defence_bonus =
		int32_t(state.world.leader_trait_get_defense(defender_per) + state.world.leader_trait_get_defense(defender_bg));
	// Battle-wide roll modifiers

	int32_t attacker_battle_mod = attacker_dice + attack_bonus + int32_t(attacker_gas ? state.defines.gas_attack_modifier : 0.0f) + int32_t(-terrain_bonus);
	int32_t defender_battle_mod = defender_dice + defence_bonus + int32_t(defender_gas ? state.defines.gas_attack_modifier : 0.0f);

	// Fort modifier
	float defender_fort_mod = 1.0f;
	auto local_control = state.world.province_get_nation_from_province_control(location);
	if((!attacking_nation && local_control) ||
			(attacking_nation && (!bool(local_control) || military::are_at_war(state, attacking_nation, local_control)))) {
		defender_fort_mod = 1.0f + state.defines.alice_fort_mil_tactics_discipline_per_level * get_combat_fort_level(state, location);
	}


	auto accumulate_line_damage = [&]<battle_role DmgDealerRole, battle_line DmgDealerLine>(uint8_t position, const std::array<battle_regiment, max_combat_width>& dmg_dealer_line, const std::array<battle_regiment, max_combat_width>& dmg_receiver_line, std::array<regiment_damage_taken, max_combat_width>& dmg_buffer) {
		auto damage_dealer = dmg_dealer_line[position];
		if(damage_dealer.regiment) {
			assert(state.world.regiment_is_valid(damage_dealer.regiment));

			auto target_regiment = get_land_combat_target(state, damage_dealer.regiment, position, dmg_receiver_line);

			if(target_regiment.regiment) {
				auto battle_modifiers = (DmgDealerRole == battle_role::attacker ? attacker_battle_mod : defender_battle_mod);
				auto target_dig_in = get_effective_regiment_dig_in(state, target_regiment, attacker_eff_recon);
				float unit_modifiers = get_combat_roll_modifier(battle_modifiers + (-target_dig_in) + get_regiment_crossing_modifier(damage_dealer));
				float actual_fort_mod = (DmgDealerRole == battle_role::attacker ? defender_fort_mod : 1.0f);

				bool backline = (DmgDealerLine == battle_line::backline ? true : false);
				bool attacker = (DmgDealerRole == battle_role::attacker ? true : false);
				auto str_damage = get_reg_str_damage(state, damage_dealer.regiment, target_regiment.regiment, unit_modifiers, backline, attacker, actual_fort_mod);
				auto org_damage = get_reg_org_damage(state, damage_dealer.regiment, target_regiment.regiment, unit_modifiers, backline, attacker, actual_fort_mod);
				auto dmg_dealer_army = state.world.regiment_get_army_from_army_membership(damage_dealer.regiment);
				auto dmg_dealer_army_owner = state.world.army_get_controller_from_army_control(dmg_dealer_army);
				auto target_strength = state.world.regiment_get_strength(target_regiment.regiment);

				// give xp to the damaging unit
				auto leader_exp_mod = (DmgDealerRole == battle_role::attacker ? atk_leader_exp_mod : def_leader_exp_mod);
				adjust_regiment_experience(state, dmg_dealer_army_owner, damage_dealer.regiment, std::min(target_strength, str_damage) * 5.f * state.defines.exp_gain_div * leader_exp_mod);
				dmg_buffer[position].strength_damage += str_damage;
				dmg_buffer[position].org_damage += org_damage;

			}
		}
	};
	// accumulate the damage
	regiment_damage_buffer dmg_buffer{ };
	assert(combat_width <= max_combat_width);
	for(uint8_t i = 0; i < combat_width; ++i) {
		accumulate_line_damage.template operator()<battle_role::attacker, battle_line::backline>(i, att_back, def_front, dmg_buffer.def_front_damage);
		accumulate_line_damage.template operator()<battle_role::defender, battle_line::backline>(i, def_back, att_front, dmg_buffer.att_front_damage);
		accumulate_line_damage.template operator()<battle_role::attacker, battle_line::frontline>(i, att_front, def_front, dmg_buffer.def_front_damage);
		accumulate_line_damage.template operator()<battle_role::defender, battle_line::frontline>(i, def_front, att_front, dmg_buffer.att_front_damage);
	}

	// then apply the damage
	land_battle_apply_damage(state, battle, dmg_buffer);
}

bool should_regiment_be_moved_to_reserves(const sys::state& state, dcon::regiment_id regiment) {
	return state.world.regiment_get_strength(regiment) <= state.defines.alice_reg_move_to_reserve_str || state.world.regiment_get_org(regiment) < state.defines.alice_reg_move_to_reserve_org;
}

void land_battle_compact_battle_slots(sys::state& state, dcon::land_battle_id battle) {
	auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
	auto& att_back = state.world.land_battle_get_attacker_back_line(battle);
	auto& def_front = state.world.land_battle_get_defender_front_line(battle);
	auto& def_back = state.world.land_battle_get_defender_back_line(battle);

	auto compact = [](std::array<battle_regiment, max_combat_width>& a) {
		int32_t low = 0;
		while(low < 30 && a[low].regiment) {
			low += 2;
		}
		int32_t high = low + 2;
		while(high < 30 && !a[high].regiment)
			high += 2;

		while(high < 30) {
			a[low] = a[high];
			a[high] = battle_regiment{};

			high += 2;
			while(high < 30 && !a[high].regiment)
				high += 2;

			low += 2;
		}

		low = 1;
		while(low < 30 && a[low].regiment) {
			low += 2;
		}
		high = low + 2;
		while(high < 30 && !a[high].regiment)
			high += 2;

		while(high < 30) {
			a[low] = a[high];
			a[high] = battle_regiment{};

			high += 2;
			while(high < 30 && !a[high].regiment)
				high += 2;

			low += 2;
		}
		};

	compact(att_back);
	compact(att_front);
	compact(def_back);
	compact(def_front);

	// prefer slot zero
	if(!att_back[0].regiment) {
		std::swap(att_back[0], att_back[1]);
	}
	if(!def_back[0].regiment) {
		std::swap(def_back[0], def_back[1]);
	}
	if(!att_front[0].regiment) {
		std::swap(att_front[0], att_front[1]);
	}
	if(!def_front[0].regiment) {
		std::swap(def_front[0], def_front[1]);
	}
}


void land_battle_clear_dead_regiments_from_battle_slots(sys::state& state, dcon::land_battle_id battle) {
	auto combat_width = state.world.land_battle_get_combat_width(battle);
	auto reserves = state.world.land_battle_get_reserves(battle);
	auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
	auto& def_front = state.world.land_battle_get_defender_front_line(battle);
	auto& att_back = state.world.land_battle_get_attacker_back_line(battle);
	auto& def_back = state.world.land_battle_get_defender_back_line(battle);


	// clear dead / retreated regiments out
	// puts them back into the reserve
	auto try_clear_regiment = [&](uint8_t slot_idx, std::array<battle_regiment, max_combat_width>& combat_slots) {
		auto current_regiment = combat_slots[slot_idx];
		if(current_regiment.regiment && should_regiment_be_moved_to_reserves(state, current_regiment.regiment)) {
			current_regiment.set_dig_in(0);
			add_regiment_to_reserves(state, reserves, current_regiment);
			combat_slots[slot_idx] = battle_regiment{ };
		}
	};

	for(uint8_t i = 0; i < combat_width; ++i) {
		try_clear_regiment(i, att_front);
		try_clear_regiment(i, def_front);
		try_clear_regiment(i, att_back);
		try_clear_regiment(i, def_back);
	}
}



// Calculates a heuristic score of how effective this unit will be while attacking/defending, and as a backline unit vs frontline unit
template<battle_role Role, battle_line Line>
float regiment_heuristic_score(const sys::state& state, dcon::regiment_id regiment) {
	auto tech_nation = tech_nation_for_regiment(state, regiment);
	const auto& unit_stats = state.world.nation_get_unit_stats(tech_nation, state.world.regiment_get_type(regiment));
	float damage_stat_val = (Role == battle_role::attacker ? unit_stats.attack_or_gun_power : unit_stats.defence_or_hull);
	float support_mod = (Line == battle_line::backline ? unit_stats.support : 1.0f);

	// calculate a heurstic of how effective this unit will be. On the backline xp & military tactics does not matter as they reduce damage taken, and backline isnt expected to take damage directly
	if constexpr(Line == battle_line::backline) {
		return state.world.regiment_get_strength(regiment) * (damage_stat_val * 0.1f + 1.0f) * support_mod;
	}
	else {
		return state.world.regiment_get_strength(regiment) * (damage_stat_val * 0.1f + 1.0f) * support_mod * (state.defines.base_military_tactics + state.world.nation_get_modifier_values(tech_nation, sys::national_mod_offsets::military_tactics));
	}
}

bool is_reserve_regiment_deployable(const sys::state& state, dcon::regiment_id regiment) {
	return state.world.regiment_get_strength(regiment) > state.defines.alice_reg_deploy_from_reserve_str &&
		state.world.regiment_get_org(regiment) >= state.defines.alice_reg_deploy_from_reserve_org;
}

struct battle_regiment_fetch_result {
	int32_t index;
	float unit_score;
};
// Fetches the most effective regiment from a collection in accordance with its job (attacker or defender, backline or frontline) and its current position in the combat slots relative to the enemy combat slots
template<battle_role Role, battle_line Line>
battle_regiment_fetch_result fetch_best_battle_unit_from_collection(const sys::state& state, int32_t position, std::span<const battle_regiment> regiment_span, const std::array<battle_regiment, max_combat_width>& opposing_frontline_slots) {
	battle_regiment_fetch_result best_result = {-1, 0 };
	for(size_t reg_idx = regiment_span.size(); reg_idx-- > 0;) {
		battle_regiment current_regiment = regiment_span[reg_idx];
		bool correct_side (Role == battle_role::attacker ? current_regiment.get_is_attacking() : !current_regiment.get_is_attacking());
		if(correct_side && is_reserve_regiment_deployable(state, current_regiment.regiment)) {
		
			// calculate a heurstic of how effective this unit will be if deployed
			float unit_score = regiment_heuristic_score<Role, Line>(state, current_regiment.regiment);
			auto tech_nation = tech_nation_for_regiment(state, current_regiment.regiment);
			const auto& unit_stats = state.world.nation_get_unit_stats(tech_nation, state.world.regiment_get_type(current_regiment.regiment));
			battle_regiment potential_target = get_regiment_at_offset_in_combat_slots(position, uint32_t(unit_stats.maneuver), opposing_frontline_slots);
			if(reg_idx != 0 && !potential_target.regiment) {
				// can't hit anything (yet), so decrement the potential effectiveness. Slot 0 should always have a target, or the battle will end
				unit_score *= 0.25f;
			}
			if(unit_score > best_result.unit_score) {
				best_result.unit_score = unit_score;
				best_result.index = int32_t(reg_idx);

			}
		}
	}
	return best_result;
}
void land_battle_deploy_reserves_to_battle_slots(sys::state& state, dcon::land_battle_id battle) {
	auto combat_width = state.world.land_battle_get_combat_width(battle);
	auto reserves = state.world.land_battle_get_reserves(battle);
	auto& att_front = state.world.land_battle_get_attacker_front_line(battle);
	auto& def_front = state.world.land_battle_get_defender_front_line(battle);
	auto& att_back = state.world.land_battle_get_attacker_back_line(battle);
	auto& def_back = state.world.land_battle_get_defender_back_line(battle);


	// return false if there were no suitable units to deploy in reserves
	auto try_deploy_regiment = [&]<battle_role Role, battle_line Line>(uint8_t slot_idx, std::array<battle_regiment, max_combat_width>& combat_slots, std::array<battle_regiment, max_combat_width>& opposing_frontline_combat_slots) {
		const auto current_regiment = combat_slots[slot_idx];
		if(!current_regiment.regiment) {
			battle_regiment_fetch_result result = fetch_best_battle_unit_from_collection<Role, Line>(state, slot_idx, reserves, opposing_frontline_combat_slots);
			// if found a unit, add to combat slots and remove it from reserves
			if(result.index != -1) {
				combat_slots[slot_idx] = pop_regiment_from_reserves(state, reserves, result.index);
			} else {
				// If there is no unit available here, then return false and let the caller act on it
				return false;
			}
		}
		// If backline, we may need to swap out support units for better ones if available
		else if constexpr(Line == battle_line::backline) {
			battle_regiment_fetch_result result = fetch_best_battle_unit_from_collection<Role, Line>(state, slot_idx, reserves, opposing_frontline_combat_slots);
			// early exit  due to no units being available
			if(result.index == -1) {
				return false;
			}
			float current_unit_score = regiment_heuristic_score<Role, Line>(state, current_regiment.regiment);
			auto tech_nation = tech_nation_for_regiment(state, current_regiment.regiment);
			const auto& unit_stats = state.world.nation_get_unit_stats(tech_nation, state.world.regiment_get_type(current_regiment.regiment));
			battle_regiment potential_target = get_regiment_at_offset_in_combat_slots(slot_idx, uint32_t(unit_stats.maneuver), opposing_frontline_combat_slots);
			if(slot_idx != 0 && !potential_target.regiment) {
				// can't hit anything (yet), so decrement the potential effectiveness. Position 0 should always have a target, or the battle will end
				current_unit_score *= 0.25f;
			}
			if(result.unit_score > current_unit_score) {
				// kick current regiment back to reserves, and replace it with the better unit
				add_regiment_to_reserves(state, reserves, current_regiment);
				combat_slots[slot_idx] = pop_regiment_from_reserves(state, reserves, result.index);

			}
		}
		return true;
	};
	bool attacker_backline_units_available = true;
	bool defender_backline_units_available = true;
	bool attacker_frontline_units_available = true;
	bool defender_frontline_units_available = true;
	//  Deploy units, or skip if no more units are available to deploy
	for(uint8_t slot_idx = 0; slot_idx < combat_width; ++slot_idx) {
		if(attacker_backline_units_available) {
			attacker_backline_units_available = try_deploy_regiment.template operator() < battle_role::attacker, battle_line::backline > (slot_idx, att_back, def_front);
		}
		if(defender_backline_units_available) {
			defender_backline_units_available = try_deploy_regiment.template operator() < battle_role::defender, battle_line::backline > (slot_idx, def_back, att_front);
		}
		if(attacker_frontline_units_available) {
			attacker_frontline_units_available = try_deploy_regiment.template operator() < battle_role::attacker, battle_line::frontline > (slot_idx, att_front, def_front);
		}
		if(defender_frontline_units_available) {
			defender_frontline_units_available = try_deploy_regiment.template operator() < battle_role::defender, battle_line::frontline > (slot_idx, def_front, att_front);
		}
		// move backline units to the front if no frontline unit was found
		if(!att_front[slot_idx].regiment && att_back[slot_idx].regiment) {
			std::swap(att_front[slot_idx], att_back[slot_idx]);
		}
		if(!def_front[slot_idx].regiment && def_back[slot_idx].regiment) {
			std::swap(def_front[slot_idx], def_back[slot_idx]);
		}
		
		
		
	}
}


battle_regiment get_regiment_at_offset_in_combat_slots(int32_t position, uint32_t max_offset, const std::array<battle_regiment, max_combat_width>& combat_slots) {
	// special case if combat witdh positon (i) is 1 and maneuve is 1 or higher, if that is the case i - cnt * 2 = -1 which would be negative instead of targeting position 0
	if(combat_slots[position].regiment) {
		return combat_slots[position];
	}
	if(position == 1 && max_offset >= 1.0f && combat_slots[0].regiment) {
		return combat_slots[0];
	} else {
		for(int32_t cnt = 1; position - cnt * 2 >= 0 && cnt <= int32_t(max_offset); ++cnt) {
			if(combat_slots[position - cnt * 2].regiment) {
				return combat_slots[position - cnt * 2];
			}
		}
	}
	return battle_regiment{ };
}

// gets the land combat target of a regiment in a battle, given its combat width position and the opposing frontline. Will return a regiment id 0 if it is unable to taget any regiment
battle_regiment get_land_combat_target(const sys::state& state, dcon::regiment_id damage_dealer, int32_t position, const std::array<battle_regiment, max_combat_width>& opposing_line)
{
	auto tech_nation = tech_nation_for_regiment(state, damage_dealer);
	const auto& stats = state.world.nation_get_unit_stats(tech_nation, state.world.regiment_get_type(damage_dealer));
	//dcon::regiment_id target = opposing_line[position].regiment;
	return get_regiment_at_offset_in_combat_slots(position, int32_t(stats.maneuver), opposing_line);
	//if(auto mv = stats.maneuver; !target && mv > 0.0f) {
	//	// special case if combat witdh positon (i) is 1 and maneuve is 1 or higher, if that is the case i - cnt * 2 = -1 which would be negative instead of targeting position 0
	//	if(position == 1 && mv >= 1.0f && opposing_line[0].regiment) {
	//		target = opposing_line[0].regiment;
	//	} else {
	//		for(int32_t cnt = 1; position - cnt * 2 >= 0 && cnt <= int32_t(mv); ++cnt) {
	//			if(opposing_line[position - cnt * 2].regiment) {
	//				target = opposing_line[position - cnt * 2].regiment;
	//				break;
	//			}
	//		}
	//	}
	//}
	//return target;
}



// computes the coordination penalty (from 0.0 with no penalty, to 1.0 which is full penalty) based on how much we outnumber the enemy
// The penalty is applied to the "friendly ships" side
float naval_battle_get_coordination_penalty(sys::state& state, uint32_t friendly_ships, uint32_t enemy_ships) {
	// guard against dbz error, battle should end anyway before this, but incase it dosent it wont crash.
	if(friendly_ships == 0) {
		return 0.0f;
	}
	return std::clamp(1 - (float(enemy_ships) / float(friendly_ships)), 0.0f, 1.0f);

}
// computes the coordination bonus (from 0.0 with no bonus, to 1.0 which is full bonus) based on how much the enemy outnumbers our side
// The bonus is applied to the "friendly ships" side
float naval_battle_get_coordination_bonus(sys::state& state, uint32_t friendly_ships, uint32_t enemy_ships) {
	return naval_battle_get_coordination_penalty(state, enemy_ships, friendly_ships);

}

// gets the stacking penalty depending on the ratio of friendly & enenmy ships. The stacking penalty is supposed to be from the perspective of the friendly ships
float get_damage_reduction_stacking_penalty(sys::state& state, uint32_t friendly_ships, uint32_t enemy_ships) {

	// if the max targets per ship is only one, stacking penalties are effectively disabled anyway. Also avoid DBZ error later
	if(state.defines.naval_combat_max_targets == 1.0f) {
		return 1.0f;
	}
	float outnumber_ratio = std::clamp(float(friendly_ships + 1) / float(enemy_ships + 1), 1.0f, state.defines.naval_combat_max_targets);
	return 1.0f - (state.defines.alice_naval_combat_stacking_damage_penalty * (outnumber_ratio - 1) / (state.defines.naval_combat_max_targets - 1));
}

// gets a target for a ship in a naval battle, returns the target index of the target if a valid target was found, otherwise returns -1 if no valid target was found or the random chance roll failed
int16_t get_naval_battle_target(sys::state& state, const ship_in_battle& ship, dcon::naval_battle_id battle, uint32_t defender_ships, uint32_t attacker_ships) {

	bool is_attacker = (ship.flags & ship_in_battle::is_attacking) != 0;
	dcon::leader_id navy_admiral = state.world.navy_get_admiral_from_navy_leadership(state.world.ship_get_navy_from_navy_membership(ship.ship));

	auto admiral_recon = state.world.leader_trait_get_reconnaissance(get_leader_personality_wrapper(state, navy_admiral)) + state.world.leader_trait_get_reconnaissance(get_leader_background_wrapper(state, navy_admiral));

	uint32_t friendly_ships = is_attacker ? attacker_ships : defender_ships;

	uint32_t enemy_ships = is_attacker ? defender_ships : attacker_ships;

	auto target_pick_chance = std::clamp((state.defines.naval_combat_seeking_chance + admiral_recon) + (state.defines.alice_naval_combat_enemy_stacking_target_select_bonus * naval_battle_get_coordination_bonus(state, friendly_ships, enemy_ships)) - (state.defines.naval_combat_stacking_target_select * naval_battle_get_coordination_penalty(state, friendly_ships, enemy_ships)), state.defines.naval_combat_seeking_chance_min, 1.0f);

	auto slots = state.world.naval_battle_get_slots(battle);

	// comput the chance it is able to get a target
	auto random = rng::get_random(state, ship.ship.value * state.current_date.to_raw_value());
	if((random % 100000 + 1) <= target_pick_chance * 100000) {
		// if the ship is attacking
		if(is_attacker) {
			// if no ships left to target, return -1
			if(defender_ships == 0) {
				return -1;
			}
			auto pick = rng::get_random(state, uint32_t(ship.ship.value)) % defender_ships;

			for(uint32_t k = slots.size(); k-- > 0;) {
				auto ship_battle = slots[k];
				switch(slots[k].flags & ship_in_battle::mode_mask) {

				case ship_in_battle::mode_seeking:
				case ship_in_battle::mode_approaching:
				case ship_in_battle::mode_retreating:
				case ship_in_battle::mode_engaged:
					if((slots[k].flags & ship_in_battle::is_attacking) == 0 && slots[k].ships_targeting_this < state.defines.naval_combat_max_targets) {
						if(pick == 0) {
							return int16_t(k);
						} else {
							--pick;
						}
					}
					break;
				default:
					break;
				}
			}
		} else {
			// if no ships left to target, return -1
			if(attacker_ships == 0) {
				return -1;
			}
			auto pick = rng::get_random(state, uint32_t(ship.ship.value)) % attacker_ships;

			for(uint32_t k = slots.size(); k-- > 0;) {
				switch(slots[k].flags & ship_in_battle::mode_mask) {

				case ship_in_battle::mode_seeking:
				case ship_in_battle::mode_approaching:
				case ship_in_battle::mode_retreating:
				case ship_in_battle::mode_engaged:
					if((slots[k].flags & ship_in_battle::is_attacking) != 0 && slots[k].ships_targeting_this < state.defines.naval_combat_max_targets) {
						if(pick == 0) {
							return int16_t(k);
						} else {
							--pick;
						}
					}
					break;
				default:
					break;
				}
			}
		}
	}
	
	return -1;

}

void notify_on_new_land_battle(sys::state& state, dcon::land_battle_id battle, dcon::nation_id nation_as) {
	war_role battle_role = war_role::none;
	for(auto n : state.world.land_battle_get_army_battle_participation(battle)) {
		auto army_controller = n.get_army().get_controller_from_army_control();
		if(army_controller == nation_as) {
			if(is_attacker_in_battle(state, n.get_army())) {
				assert(battle_role != war_role::defender);
				battle_role = war_role::attacker;
				break;

			} else {
				assert(battle_role != war_role::attacker);
				battle_role = war_role::defender;
				break;
			}
		}

	}
	auto location = state.world.land_battle_get_location_from_land_battle_location(battle);
	// notify if attacking
	dcon::nation_id enemy_nation = (battle_role == war_role::attacker) ? get_land_battle_lead_defender(state, battle) : get_land_battle_lead_attacker(state, battle);
	bool show_notification = ((enemy_nation == dcon::nation_id{ } && state.user_settings.notify_rebels_defeat) || enemy_nation != dcon::nation_id{ });
	if(battle_role == war_role::attacker && show_notification) {
		notification::post(state, notification::message{
			.body = [=](sys::state& state, text::layout_base& layout) {

				auto identity = state.world.nation_get_identity_from_identity_holder(nation_as);
				auto govt_type = state.world.nation_get_government_type(nation_as);
				auto ruler_name = state.world.national_identity_get_government_ruler_name(identity, govt_type);
				auto govt_type_ruler = state.world.government_type_get_ruler_name(govt_type);
				auto location_name = state.world.province_get_name(location);

				auto enemy_name = bool(enemy_nation) ? text::get_name(state, enemy_nation) : state.world.national_identity_get_name( state.national_definitions.rebel_id);

				text::add_line(state, layout, "ATTACKTHEM_2", text::variable_type::monarchtitle, text::produce_simple_string(state, govt_type_ruler));
				text::add_line(state, layout, "ATTACKTHEM_3", text::variable_type::prov, text::produce_simple_string(state, location_name));
				text::add_line(state, layout, "alice_attackthem_4", text::variable_type::defender, text::produce_simple_string(state, enemy_name));
			},

			.title = "ATTACKTHEM_1",
			.source = nation_as,
			.target = dcon::nation_id{ },
			.third = dcon::nation_id{ },
			.type = sys::message_base_type::land_combat_starts_by_nation,
			.province_source = location,

		});


	}
	// notify if defending
	else if(battle_role == war_role::defender && show_notification) {
		notification::post(state, notification::message{
			.body = [=](sys::state& state, text::layout_base& layout) {

				auto identity = state.world.nation_get_identity_from_identity_holder(nation_as);
				auto govt_type = state.world.nation_get_government_type(nation_as);
				auto ruler_name = state.world.national_identity_get_government_ruler_name(identity, govt_type);
				auto govt_type_ruler = state.world.government_type_get_ruler_name(govt_type);
				auto location_name = state.world.province_get_name(location);


				auto enemy_name = bool(enemy_nation) ? text::get_name(state, enemy_nation) : state.world.national_identity_get_name(state.national_definitions.rebel_id);

				text::add_line(state, layout, "ATTACKUS_2", text::variable_type::monarchtitle, text::produce_simple_string(state, govt_type_ruler));
				text::add_line(state, layout, "ATTACKUS_3", text::variable_type::prov, text::produce_simple_string(state, location_name));
				text::add_line(state, layout, "alice_attackus_4", text::variable_type::attacker, text::produce_simple_string(state, enemy_name));
			},

			.title = "ATTACKUS_1",
			.source = nation_as,
			.target = dcon::nation_id{ },
			.third = dcon::nation_id{ },
			.type = sys::message_base_type::land_combat_starts_on_nation,
			.province_source = location
		});

	}
}
// Gets the crossing roll modifier of the given battle regiment
int32_t get_regiment_crossing_modifier(battle_regiment battle_reg)  {
	switch(battle_reg.get_crossing()) {
	case battle_regiment::crossing_strait:
		return military::strait_crossing_modifier;
	case battle_regiment::crossing_river:
		return military::river_crossing_modifier;
	default:
		return 0;
	}
}



void update_land_battles(sys::state& state) {
	auto isize = state.world.land_battle_size();
	auto to_delete = ve::vectorizable_buffer<uint8_t, dcon::land_battle_id>(isize);

	concurrency::parallel_for(0, int32_t(isize), [&](int32_t index) {
		dcon::land_battle_id b{ dcon::land_battle_id::value_base_t(index) };

		if(!state.world.land_battle_is_valid(b))
			return;


		if(state.world.land_battle_get_start_date(b) == state.current_date) {
			notify_on_new_land_battle(state, b, state.local_player_nation);
		}

		update_land_battle_combat_width(state, b);
		

		// New roll
		if((state.current_date.value - state.world.land_battle_get_start_date(b).value) % 5 == 4) {
			uint8_t new_dice = make_dice_rolls(state, uint32_t(index));
			state.world.land_battle_set_dice_rolls(b, new_dice);
			auto attacker_dice = new_dice & 0x0F;
			auto defender_dice = (new_dice >> 4) & 0x0F;
			// if the attacker rolls higher than the defender, remove 1 level of dig-in from each defender army, and each defender unit.
			if(attacker_dice > defender_dice) {
				for(auto a : state.world.land_battle_get_army_battle_participation(b)) {
					auto army = a.get_army();
					if(!is_attacker_in_battle(state, army) && army.get_dig_in() > 0) {
						army.set_dig_in(army.get_dig_in() - 1);
					}
				}
				auto& def_front = state.world.land_battle_get_defender_front_line(b);
				auto& def_back = state.world.land_battle_get_defender_back_line(b);
				auto reserves = state.world.land_battle_get_reserves(b);
				auto combat_width = state.world.land_battle_get_combat_width(b);

				for(uint8_t i = 0; i < combat_width; ++i) {
					auto def_front_dig_in = def_front[i].get_dig_in();
					auto def_back_dig_in = def_back[i].get_dig_in();
					if(def_front[i].regiment && def_front_dig_in > 0) {
						def_front[i].set_dig_in(def_front_dig_in - 1);
					}
					if(def_back[i].regiment && def_back_dig_in > 0) {
						def_back[i].set_dig_in(def_back_dig_in - 1);
					}
				}
				for(auto& bat_reg : reserves) {
					auto dig_in = bat_reg.get_dig_in();
					if(!bat_reg.get_is_attacking() && dig_in > 0) {
						bat_reg.set_dig_in(dig_in - 1);
					}
				}
			}
			
		}

		// calculate modifier values for each side

		/*
		Combat modifiers:
		In addition to the dice, both sides are affected by:
		Attack or defend trait of the leader in charge (attack for attackers, defend for defenders)
		define:GAS_ATTACK_MODIFIER if the side has gas attack and the other side doesn't have gas defense
		terrain defense bonus (defender only)
		-1 for attacking across a river or -2 for attacking from the sea
		minus the least dig in value on the opposing side / 2 (if the side has at a fraction of units with reconnaissance at least
		define:RECON_UNIT_RATIO) or divided by (greatest-regiment-reconnaissance x (leader-reconnaissance + 1) x
		fraction-of-reconnaissance-unit-strength / total-strength)
		*/

		// Effective military tactics = define:BASE_MILITARY_TACTICS + tactics-from-tech

		/*
		Units attack the opposing front row, and may look either left or right of their position up to `maneuver` positions.
		Units on the attacking side use their `attack` stat to do damage, while units on the defending side use `defense`.
		Strength damage dealt: unit-strength x (attack/defense x 0.1 + 1) x Modifier-Table\[modifiers + 2\] x 2 /
		((effective-fort-level x 0.1 + 1) x opposing-effective-military-tactics x (experience-of-opposing-regiment x 0.1 + 1))
		Organization damage dealt: unit-strength x (attack/defense x 0.1 + 1) x Modifier-Table\[modifiers + 2\] x 2 /
		((effective-fort-level x 0.1 + 1) x opposing-discipline (if non zero) x (experience-of-opposing-regiment x 0.1 + 1)) Units
		attacking from the back row have these values multiplied by the unit's support value.

		If the unit is in a province controlled by a hostile power, we find the effective level of the fort as with a siege (We find
		the effective level of the fort by subtracting: (rounding this value down to to the nearest integer)
		greatest-siege-value-present x
		((the ratio of the strength of regiments with siege present to the total strength of all regiments) ^
		define:ENGINEER_UNIT_RATIO) / define:ENGINEER_UNIT_RATIO, reducing it to a minimum of 0.)

		When a regiment takes strength damage, the size of the pop backing it is reduced by: define:POP_SIZE_PER_REGIMENT x
		damage-amount x define:SOLDIER_TO_POP_DAMAGE / (max-strength x (solder-to-pop-loss-from-tech + 1)). Note that this applied to
		damage from attrition as well.
		*/


		// the max org divisor to org damage is calculated by getting the effective default org (ie max org) of a unit, and dividing it by 30.
		// 30 is the startind default org for most units, so org damage is normalized to what it was previously, if no org bonuses.
		// this will scale the org damage taken to the actual max org of the unit

		land_battle_process_line_damage(state, b);


		for(auto& ref : state.lua_on_battle_tick) {
			lua_rawgeti(state.lua_game_loop_environment, LUA_REGISTRYINDEX, ref);
			lua_pushnumber(state.lua_game_loop_environment, b.index());
			auto result = lua_pcall(state.lua_game_loop_environment, 1, 0, 0);
			if(result) {
				state.lua_notification(lua_tostring(state.lua_game_loop_environment, -1));
				lua_settop(state.lua_game_loop_environment, 0);
			}
			assert(lua_gettop(state.lua_game_loop_environment) == 0);
		}


		land_battle_clear_dead_regiments_from_battle_slots(state, b);

		land_battle_compact_battle_slots(state, b);


		land_battle_deploy_reserves_to_battle_slots(state, b);

		auto& def_front = state.world.land_battle_get_defender_front_line(b);
		auto& att_front = state.world.land_battle_get_attacker_front_line(b);

		if(!def_front[0].regiment) {
			to_delete.set(b, uint8_t(1));
			return;
		} else if(!att_front[0].regiment) {
			to_delete.set(b, uint8_t(2));
			return;
		}
	});

	for(auto i = isize; i-- > 0;) {
		dcon::land_battle_id b{ dcon::land_battle_id::value_base_t(i) };
		if(state.world.land_battle_is_valid(b) && to_delete.get(b) != 0) {
			end_battle(state, b, to_delete.get(b) == uint8_t(1) ? battle_result::attacker_won : battle_result::defender_won);
		}
	}
}

// just a helper method for determining if a naval battle slot index is valid or invalid
bool naval_slot_index_valid(int16_t index) {
	return index > -1;
}

float required_avg_dist_to_center_for_retreat(sys::state& state) {
	return state.defines.naval_combat_retreat_min_distance * naval_battle_distance_to_center;
}


// pass a value of -1 to clear target
void ship_in_battle_set_target(ship_in_battle& ship, int16_t target_index, dcon::dcon_vv_fat_id<ship_in_battle>& ship_slots) {
	if(naval_slot_index_valid(ship.target_slot)) {
		assert(ship_slots[ship.target_slot].ships_targeting_this > 0);
		ship_slots[ship.target_slot].ships_targeting_this--;
	}
	ship.target_slot = target_index;
	if(naval_slot_index_valid(target_index)) {
		ship_slots[target_index].ships_targeting_this++;
	}
}

// updates the ship in a naval battle after it has been hit by another ship, and may alter its state and battle-related statistics accordingly. Returns false if the target is no longer targetable (sunk), otherwise true
bool update_ship_in_naval_battle_after_hit(sys::state& state, ship_in_battle& ship, dcon::naval_battle_id battle, int32_t& defender_ships, int32_t& attacker_ships) {

	auto ship_owner =
		state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(ship.ship));
	auto type = state.world.ship_get_type(ship.ship);

	auto slots = state.world.naval_battle_get_slots(battle);

	switch(ship.flags & ship_in_battle::mode_mask) {
	case ship_in_battle::mode_seeking:
	case ship_in_battle::mode_approaching:
	case ship_in_battle::mode_engaged:
	case ship_in_battle::mode_retreating:
		if(state.world.ship_get_strength(ship.ship) <= 0) {
			if((ship.flags & ship_in_battle::is_attacking) != 0) {
				if((ship.flags & ship_in_battle::type_mask) == ship_in_battle::type_big) {
					state.world.naval_battle_set_attacker_big_ships_lost(battle, state.world.naval_battle_get_attacker_big_ships_lost(battle) + 1);
				} else if((ship.flags & ship_in_battle::type_mask) == ship_in_battle::type_small) {
					state.world.naval_battle_set_attacker_small_ships_lost(battle, state.world.naval_battle_get_attacker_small_ships_lost(battle) + 1);
				} else if((ship.flags & ship_in_battle::type_mask) == ship_in_battle::type_transport) {
					state.world.naval_battle_set_attacker_transport_ships_lost(battle, state.world.naval_battle_get_attacker_transport_ships_lost(battle) + 1);
				}
				state.world.naval_battle_set_attacker_loss_value(battle, state.world.naval_battle_get_attacker_loss_value(battle) + state.military_definitions.unit_base_definitions[type].supply_consumption_score);
				attacker_ships--;
			} else {
				if((ship.flags & ship_in_battle::type_mask) == ship_in_battle::type_big) {
					state.world.naval_battle_set_defender_big_ships_lost(battle, state.world.naval_battle_get_defender_big_ships_lost(battle) + 1);
				} else if((ship.flags & ship_in_battle::type_mask) == ship_in_battle::type_small) {
					state.world.naval_battle_set_defender_small_ships_lost(battle, state.world.naval_battle_get_defender_small_ships_lost(battle) + 1);
				} else if((ship.flags & ship_in_battle::type_mask) == ship_in_battle::type_transport) {
					state.world.naval_battle_set_defender_transport_ships_lost(battle, state.world.naval_battle_get_defender_transport_ships_lost(battle) + 1);
				}
				state.world.naval_battle_set_defender_loss_value(battle, state.world.naval_battle_get_defender_loss_value(battle) + state.military_definitions.unit_base_definitions[type].supply_consumption_score);
				defender_ships--;
			}
			ship.flags &= ~ship_in_battle::mode_mask;
			ship.flags |= ship_in_battle::mode_sunk;
			// reset the ship's target as it is now sunk.
			ship_in_battle_set_target(ship, -1, slots);
			ship.ship = dcon::ship_id{ };
			return false;
		}
		break;
	default:
		break;
	}
	return true;


}

/*
Torpedo attack: is treated as 0 except against big ships
Damage to organization is (gun-power + torpedo-attack) * Modifier-Table\[modifiers + 2\] (see above) * strength * ( 1 / target-hull) *
(1 / (1 + target-ship-exp)) * define:NAVAL_COMBAT_DAMAGE_ORG_MULT

Damage to strength is
Damage to organization is (gun-power + torpedo-attack) * Modifier-Table\[modifiers + 2\] (see above) * strength * ( 1 / target-hull) *
(1 / (1 + target-ship-exp)) * (if no org: define:NAVAL_COMBAT_DAMAGE_MULT_NO_ORG) * define:NAVAL_COMBAT_DAMAGE_STR_MULT

Evasion reduces the chance for an attack to hit the target in vanilla V2, however here we just put it as an additional damage reduction modifier (20% evasion = 20% damage reduction) at the end.

In addition, a custom define has been added which is not in base V2: alice_naval_combat_stacking_damage_penalty. This reduces damage done by the outnumbering side, maxed out at the amount in the define.
*/


// returns the strength damage in percent (from 1.0 to 0.0) that the target would receive if it was attacked by the damage dealer. Has no side effects
float get_ship_strength_damage(sys::state& state, const ship_in_battle& damage_dealer, const ship_in_battle& target, float battle_modifiers, int32_t attacker_ships, int32_t defender_ships) {
	bool target_is_big = (target.flags & ship_in_battle::type_mask) == ship_in_battle::type_big;

	bool is_attacker = (damage_dealer.flags & ship_in_battle::is_attacking) != 0;

	auto dmg_dealer_owner =
		state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(damage_dealer.ship));

	auto dmg_dealer_type = state.world.ship_get_type(damage_dealer.ship);

	auto& dmg_dealer_stats = state.world.nation_get_unit_stats(dmg_dealer_owner, dmg_dealer_type);

	auto dmg_dealer_str = state.world.ship_get_strength(damage_dealer.ship);


	auto target_owner =
		state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(target.ship));
	auto target_type = state.world.ship_get_type(target.ship);
	assert(target_type);
	auto& target_stats = state.world.nation_get_unit_stats(target_owner, target_type);

	auto& targ_ship_exp = state.world.ship_get_experience(target.ship);

	bool target_no_org = state.world.ship_get_org(target.ship) == 0.0f;


	int32_t friendly_ships;
	int32_t enemy_ships;

	if(is_attacker) {
		friendly_ships = attacker_ships;
		enemy_ships = defender_ships;
	} else {
		friendly_ships = defender_ships;
		enemy_ships = attacker_ships;
	}

	auto stacking_dmg_penalty = get_damage_reduction_stacking_penalty(state, friendly_ships, enemy_ships);


	return (dmg_dealer_stats.attack_or_gun_power + (target_is_big ? dmg_dealer_stats.siege_or_torpedo_attack : 0.0f)) * (1 / target_stats.defence_or_hull) * (1 / (1 + targ_ship_exp)) * dmg_dealer_str * battle_modifiers * (target_no_org ? state.defines.naval_combat_damage_mult_no_org : 1.0f) * (1.0f - target_stats.discipline_or_evasion) * stacking_dmg_penalty * state.defines.naval_combat_damage_str_mult;


	// old formula:
	/*float str_damage = (dmg_dealer_stats.attack_or_gun_power + (target_is_big ? dmg_dealer_stats.siege_or_torpedo_attack : 0.0f)) *
		(battle_modifiers) * state.defines.naval_combat_damage_str_mult /
		((target_stats.defence_or_hull + 1.0f) * (1 + targ_ship_exp));*/
}


// returns the org damage in percent (from 1.0 to 0.0) that the target would receive if it was attacked by the damage dealer. Has no side effects
float get_ship_org_damage(sys::state& state, const ship_in_battle& damage_dealer, const ship_in_battle& target, float battle_modifiers, int32_t attacker_ships, int32_t defender_ships ) {
	bool target_is_big = (target.flags & ship_in_battle::type_mask) == ship_in_battle::type_big;

	bool is_attacker = (damage_dealer.flags & ship_in_battle::is_attacking) != 0;

	auto dmg_dealer_owner =
		state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(damage_dealer.ship));

	auto dmg_dealer_type = state.world.ship_get_type(damage_dealer.ship);

	auto& dmg_dealer_stats = state.world.nation_get_unit_stats(dmg_dealer_owner, dmg_dealer_type);

	auto dmg_dealer_str = state.world.ship_get_strength(damage_dealer.ship);


	auto target_owner =
		state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(target.ship));
	auto target_type = state.world.ship_get_type(target.ship);
	assert(target_type);
	auto& target_stats = state.world.nation_get_unit_stats(target_owner, target_type);

	auto& targ_ship_exp = state.world.ship_get_experience(target.ship);

	int32_t friendly_ships;
	int32_t enemy_ships;

	if(is_attacker) {
		friendly_ships = attacker_ships;
		enemy_ships = defender_ships;
	}
	else {
		friendly_ships = defender_ships;
		enemy_ships = attacker_ships;
	}

	auto stacking_dmg_penalty = get_damage_reduction_stacking_penalty(state, friendly_ships, enemy_ships);

	// this is the org damage in raw numbers instead of percentages, ie what needs to be effectively subtacted from the "default org" member of a given unit
	float raw_org_dmg = (dmg_dealer_stats.attack_or_gun_power + (target_is_big ? dmg_dealer_stats.siege_or_torpedo_attack : 0.0f)) * (1 / target_stats.defence_or_hull) * (1 / (1 + targ_ship_exp)) * dmg_dealer_str * battle_modifiers * naval_org_dam_scaler * (1.0f - target_stats.discipline_or_evasion) * stacking_dmg_penalty * state.defines.naval_combat_damage_org_mult;
	// this calculates the percentages to be returned, and possibly subtracted from the percentage "org" dcon member later
	float percentage_org_dmg = raw_org_dmg / unit_get_effective_default_org(state, target.ship);
	return percentage_org_dmg;


	// old forumla: 
	/*auto max_org_divisor = unit_get_effective_default_org(state, tship) / 30;
	float org_damage = (1 / max_org_divisor) * (ship_stats.attack_or_gun_power + (target_is_big ? ship_stats.siege_or_torpedo_attack : 0.0f)) *
		(is_attacker ? attacker_mod : defender_mod) * state.defines.naval_combat_damage_org_mult /
		((ship_target_stats.defence_or_hull + 1.0f) *
				(1.0f + state.world.nation_get_modifier_values(ship_target_owner,
					sys::national_mod_offsets::naval_organisation))
			* (1 + targ_ship_exp));*/
}

// processes one ship in a battle shooting at another, and modifies both the damage dealer, target and number of defending&attacking ships accordingly
void ship_do_damage(sys::state& state, dcon::naval_battle_id battle, ship_in_battle& damage_dealer, ship_in_battle& target, float battle_modifiers, float leader_exp_mod, int32_t& defender_ships, int32_t& attacker_ships) {
	assert(target.ship);

	auto ship_target_owner =
		state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(target.ship));
	auto ttype = state.world.ship_get_type(target.ship);
	assert(ttype);

	auto dmg_dealer_owner = state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(damage_dealer.ship));


	float org_damage = get_ship_org_damage(state, damage_dealer, target, battle_modifiers, attacker_ships, defender_ships);


	float str_damage = get_ship_strength_damage(state, damage_dealer, target, battle_modifiers, attacker_ships, defender_ships);

	auto& torg = state.world.ship_get_org(target.ship);
	state.world.ship_set_org(target.ship, std::max(0.0f, torg - org_damage));
	military::reduce_ship_strength_safe(state, target.ship, str_damage);


	adjust_ship_experience(state, dmg_dealer_owner, damage_dealer.ship, str_damage * 5.f * state.defines.exp_gain_div * leader_exp_mod);

	if(!update_ship_in_naval_battle_after_hit(state, target, battle, defender_ships, attacker_ships)) {
		// if the previus target is no longer targetable (eg sunk), then switch to seeking mode immediately
		damage_dealer.flags &= ~ship_in_battle::mode_mask;
		damage_dealer.flags |= ship_in_battle::mode_seeking;
	}


}

// checks if a given ship should start retreating. No side effects
bool should_ship_retreat(sys::state& state, const ship_in_battle& ship, dcon::naval_battle_id battle) {

	switch(ship.flags & ship_in_battle::mode_mask) {
		case ship_in_battle::mode_seeking:
		case ship_in_battle::mode_approaching:
		case ship_in_battle::mode_engaged:
		{

	
			// always start retreating if the ship has 0% org and meets the define requirement for avg distance to center
			float cur_dist_center_line = state.world.naval_battle_get_avg_distance_from_center_line(battle);
			float min_dist_for_retreat = required_avg_dist_to_center_for_retreat(state);
			if(state.world.ship_get_org(ship.ship) <= 0.0f && cur_dist_center_line <= min_dist_for_retreat) {
				return true;
			}
			else if(state.world.ship_get_strength(ship.ship) <= state.defines.naval_combat_retreat_str_org_level ||
			state.world.ship_get_org(ship.ship) <= state.defines.naval_combat_retreat_str_org_level) {
				// compute random chance for an early retreat
				uint64_t random = rng::get_random(state, ship.ship.value * state.current_date.to_raw_value());
				if((random % 100000 + 1) <= (state.defines.naval_combat_retreat_chance * 100000)) {
					return true;
				}
			}
			break;
		}
		default:
		{
			break;
		}
		
	}
	return false;
}



// makes a single ship start retreating to disengage
void single_ship_start_retreat(sys::state& state, ship_in_battle& ship, dcon::naval_battle_id battle) {

	auto slots = state.world.naval_battle_get_slots(battle);

	ship.flags &= ~ship_in_battle::mode_mask;
	ship.flags |= ship_in_battle::mode_retreating;
	// decrement the number of ships targeting this ships' target, as it is now retreating and unable to target anything.
	ship_in_battle_set_target(ship, -1, slots);
}


void notify_on_new_naval_battle(sys::state& state, dcon::naval_battle_id battle, dcon::nation_id nation_as) {
	war_role battle_role = war_role::none;
	for(auto n : state.world.naval_battle_get_navy_battle_participation(battle)) {
		auto navy_controller = n.get_navy().get_controller_from_navy_control();
		if(navy_controller == nation_as) {
			if(is_attacker_in_battle(state, n.get_navy())) {
				assert(battle_role != war_role::defender);
				battle_role = war_role::attacker;
				break;
				
			}
			else {
				assert(battle_role != war_role::attacker);
				battle_role = war_role::defender;
				break;		
			}
		}

	}
	auto location = state.world.naval_battle_get_location_from_naval_battle_location(battle);
	// notify if attacking
	if(battle_role == war_role::attacker) {
		notification::post(state, notification::message{
			.body = [=](sys::state& state, text::layout_base& layout) {

				auto identity = state.world.nation_get_identity_from_identity_holder(nation_as);
				auto govt_type = state.world.nation_get_government_type(nation_as);
				auto ruler_name = state.world.national_identity_get_government_ruler_name(identity, govt_type);
				auto govt_type_ruler = state.world.government_type_get_ruler_name(govt_type);
				auto location_name = state.world.province_get_name(location);


				auto enemy_nation = get_naval_battle_lead_defender(state, battle);
				auto enemy_name = text::get_name(state, enemy_nation);

				text::add_line(state, layout, "NAVALATTACKTHEM_2", text::variable_type::monarchtitle, text::produce_simple_string(state, govt_type_ruler));
				text::add_line(state, layout, "NAVALATTACKTHEM_3", text::variable_type::prov, text::produce_simple_string(state, location_name));
				text::add_line(state, layout, "alice_navalattackitem_4", text::variable_type::defender, text::produce_simple_string(state, enemy_name));
			},

			.title = "NAVALATTACKTHEM_1",
			.source = nation_as,
			.target = dcon::nation_id{ },
			.third = dcon::nation_id{ },
			.type = sys::message_base_type::naval_combat_starts_by_nation,
			.province_source = location,

		});


	}
	// notify if defending
	else if(battle_role == war_role::defender) {
		notification::post(state, notification::message{
			.body = [=](sys::state& state, text::layout_base& layout) {

				auto identity = state.world.nation_get_identity_from_identity_holder(nation_as);
				auto govt_type = state.world.nation_get_government_type(nation_as);
				auto ruler_name = state.world.national_identity_get_government_ruler_name(identity, govt_type);
				auto govt_type_ruler = state.world.government_type_get_ruler_name(govt_type);
				auto location_name = state.world.province_get_name(location);


				auto enemy_nation = get_naval_battle_lead_attacker(state, battle);
				auto enemy_name = text::get_name(state, enemy_nation);

				text::add_line(state, layout, "NAVALATTACKUS_2", text::variable_type::monarchtitle, text::produce_simple_string(state, govt_type_ruler));
				text::add_line(state, layout, "NAVALATTACKUS_3", text::variable_type::prov, text::produce_simple_string(state, location_name));
				text::add_line(state, layout, "NAVALATTACKUS_4", text::variable_type::attacker, text::produce_simple_string(state, enemy_name));
			},

			.title = "NAVALATTACKUS_1",
			.source = nation_as,
			.target = dcon::nation_id{ },
			.third = dcon::nation_id{ },
			.type = sys::message_base_type::naval_combat_starts_on_nation,
			.province_source = location
		});

	}
}

void stackwipe_navy(sys::state& state, dcon::navy_id navy) {
	//then delete all the ships from the navy
	auto all_navy_ships = state.world.navy_get_navy_membership(navy);
	while(all_navy_ships.begin() != all_navy_ships.end()) {
		delete_ship_safe_w_army_transport_loss(state, (*all_navy_ships.begin()).get_ship());
	}	
	// then set the navy to retreat to not interfere with other navies. Empty navies will get cleaned up later
	state.world.navy_set_is_retreating(navy, true);
}


/*
Naval battle general info:

When a battle starts, all ships will start 100 distance from the "center line", and will move towards it once a target is found. No ship may move past the center line into the enemy navies' half.
Manual retreating is only available once all non-retreating or sunk ships are on average close enough to the center line.
How close they have to be is specified in define:NAVAL_COMBAT_RETREAT_MIN_DISTANCE, which is treated as a decimal between 1 ( can retreat within 100 distance of the center), to 0 (Have to be exacly on the center)

When the manual retreat condition is not satisfied, automatic retreats from having very low org (Not sure about the exact threshold, but it appears to be quite low, so i set it to 0 org) are disabled aswell.
Ships can however still retreat even in this state if they get the random roll from define:NAVAL_COMBAT_RETREAT_CHANCE whilst being below define:NAVAL_COMBAT_RETREAT_STR_ORG_LEVEL strength or org.

When a manual retreat of navies are ordered, all ships which are part of the navy(ies) will start retreating, and the navy will only leave the battle once all of its ships are disengaged or sunk.

Ships are supposed to be "pushed back" from the center line when a new target is acquired, however the exact formula of how this is done is unknown (specifically how combat duration affects it), so currently it does not push them back

Ships are also supposed to fire conurrently with eachother rather than sequentially, however it does not do this so far. It isn't that important since navies will start outside of firing range of eachother, and speeds are partially randomized so the same side dosen't a deterministic "first shot"

If one side of a naval battle has less than a tenth of the total hull of the other side when the battle starts, the side with less hull is instantly stackwiped.

A navy is also stackwiped if there is no accessible ports for the retreat to path to (yes PORTS, not coast). 

*/



void update_naval_battles(sys::state& state) {
	auto isize = state.world.naval_battle_size();
	auto to_delete = ve::vectorizable_buffer<uint8_t, dcon::naval_battle_id>(isize);
	auto last_retreat = tagged_vector<naval_battle_last_retreat, dcon::naval_battle_id>(isize);

	concurrency::parallel_for(0, int32_t(isize), [&](int32_t index) {
		dcon::naval_battle_id b{ dcon::naval_battle_id::value_base_t(index) };

		if(!state.world.naval_battle_is_valid(b))
			return;

		auto slots = state.world.naval_battle_get_slots(b);

		
		if(state.world.naval_battle_get_start_date(b) == state.current_date) {
			// notify if needed about new battle
			notify_on_new_naval_battle(state, b, state.local_player_nation);


			// compare total hull of new battles to see if it's an instant wipe.
			float attacker_hull = 0;
			float defender_hull = 0;
			for(uint32_t j = slots.size(); j-- > 0;) {
				if(state.world.ship_is_valid(slots[j].ship)) {
					bool is_attacking = (slots[j].flags & ship_in_battle::is_attacking) != 0;
					auto controller = state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(slots[j].ship));
					auto type = state.world.ship_get_type(slots[j].ship);
					if(is_attacking) {
						attacker_hull += state.world.nation_get_unit_stats(controller, type).defence_or_hull;
					}
					else {
						defender_hull += state.world.nation_get_unit_stats(controller, type).defence_or_hull;
					}
				}
			}
			if(defender_hull * 10.0f < attacker_hull) {

				for(auto battle_participation : state.world.naval_battle_get_navy_battle_participation(b)) {
					auto navy = battle_participation.get_navy();
					if(!is_attacker_in_battle(state, navy)) {
						stackwipe_navy(state, navy);
					}
				}
				to_delete.set(b, uint8_t(1));
				return;
			}
			else if(attacker_hull * 10.0f < defender_hull) {
				for(auto battle_participation : state.world.naval_battle_get_navy_battle_participation(b)) {
					auto navy = battle_participation.get_navy();
					if(is_attacker_in_battle(state, navy)) {
						stackwipe_navy(state, navy);
					}
				}
				to_delete.set(b, uint8_t(2));
				return;
			}
		}
		
		int32_t attacker_ships = 0;
		int32_t defender_ships = 0;

		for(uint32_t j = slots.size(); j-- > 0;) {
			switch(slots[j].flags & ship_in_battle::mode_mask) {
			case ship_in_battle::mode_seeking:
			case ship_in_battle::mode_approaching:
			case ship_in_battle::mode_retreating:
			case ship_in_battle::mode_engaged:
				if((slots[j].flags & ship_in_battle::is_attacking) != 0)
					++attacker_ships;
				else
					++defender_ships;
				break;
			default:
				break;
			}
		}

		if(defender_ships == 0) {
			to_delete.set(b, uint8_t(1));
			return;
		} else if(attacker_ships == 0) {
			to_delete.set(b, uint8_t(2));
			return;
		}

		if((state.current_date.value - state.world.naval_battle_get_start_date(b).value) % 5 == 4) {
			state.world.naval_battle_set_dice_rolls(b, make_dice_rolls(state, uint32_t(index)));
		}

		auto both_dice = state.world.naval_battle_get_dice_rolls(b);
		auto attacker_dice = both_dice & 0x0F;
		auto defender_dice = (both_dice >> 4) & 0x0F;

		auto attacker_per = fatten(state.world, get_leader_personality_wrapper(state, state.world.naval_battle_get_admiral_from_attacking_admiral(b)));
		auto attacker_bg = fatten(state.world, get_leader_background_wrapper(state, state.world.naval_battle_get_admiral_from_attacking_admiral(b)));

		auto attack_bonus =
			int32_t(state.world.leader_trait_get_attack(attacker_per) + state.world.leader_trait_get_attack(attacker_bg));
		/*auto attacker_org_bonus =
				1.0f + state.world.leader_trait_get_organisation(attacker_per) + state.world.leader_trait_get_organisation(attacker_bg);*/

		auto defender_per = fatten(state.world, get_leader_personality_wrapper(state, state.world.naval_battle_get_admiral_from_defending_admiral(b)));
		auto defender_bg = fatten(state.world, get_leader_background_wrapper(state, state.world.naval_battle_get_admiral_from_defending_admiral(b)));

		auto atk_leader_exp_mod = 1 + attacker_per.get_experience() + attacker_bg.get_experience();
		auto def_leader_exp_mod = 1 + defender_per.get_experience() + defender_bg.get_experience();

		auto defence_bonus =
			int32_t(state.world.leader_trait_get_defense(defender_per) + state.world.leader_trait_get_defense(defender_bg));
		/*auto defender_org_bonus =
				1.0f + state.world.leader_trait_get_organisation(defender_per) + state.world.leader_trait_get_organisation(defender_bg);*/

		auto attacker_mod = combat_modifier_table[std::clamp(attacker_dice + attack_bonus + 3, 0, 18)];
		auto defender_mod = combat_modifier_table[std::clamp(defender_dice + defence_bonus + 3, 0, 18)];

		for(uint32_t j = slots.size(); j-- > 0;) {
			auto ship_owner =
				state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(slots[j].ship));
			auto ship_type = state.world.ship_get_type(slots[j].ship);
			auto& ship_battle = slots[j];
			assert((slots[j].flags & ship_in_battle::mode_mask) == ship_in_battle::mode_sunk || (slots[j].flags & ship_in_battle::mode_mask) == ship_in_battle::mode_retreated || ship_type);

			auto& ship_stats = state.world.nation_get_unit_stats(ship_owner, ship_type);

			auto aship = slots[j].ship;
			auto aship_owner =
				state.world.navy_get_controller_from_navy_control(state.world.ship_get_navy_from_navy_membership(aship));

			bool is_attacker = (slots[j].flags & ship_in_battle::is_attacking) != 0;

			switch(slots[j].flags & ship_in_battle::mode_mask) {
			case ship_in_battle::mode_approaching:
			{
				assert(naval_slot_index_valid(slots[j].target_slot));
				assert(state.world.ship_is_valid(slots[j].ship));

				auto target_mode = slots[slots[j].target_slot].flags & ship_in_battle::mode_mask;
				if(target_mode == ship_in_battle::mode_retreated || target_mode == ship_in_battle::mode_sunk) {
					slots[j].flags &= ~ship_in_battle::mode_mask;
					slots[j].flags |= ship_in_battle::mode_seeking;
					break;
				}

				/*
				An approaching ship:
				Has its distance reduced by (random-value-in-range-\[0.0 - 0.5) + 0.5) x max-speed x
				define:NAVAL_COMBAT_SPEED_TO_DISTANCE_FACTOR * 100 to a minimum of 0. Switches to engaged when its distance + the
				target's distance is less than its fire range
				*/

				float speed = ship_stats.maximum_speed * naval_battle_speed_mult * state.defines.naval_combat_speed_to_distance_factor *
				(0.5f + float(rng::get_random(state, uint32_t(slots[j].ship.value)) & 0x7FFF) / float(0xFFFF));
				auto old_distance = slots[j].get_distance();
				auto adjust = std::clamp(uint16_t(speed), uint16_t(0), old_distance);
				slots[j].set_distance( old_distance - adjust);

				if(slots[j].get_distance() + slots[slots[j].target_slot].get_distance() < naval_battle_distance_to_center * ship_stats.reconnaissance_or_fire_range) {

					slots[j].flags &= ~ship_in_battle::mode_mask;
					slots[j].flags |= ship_in_battle::mode_engaged;

					// do one round of attacking right after arriving at a new target, to reduce idle time while finding new targets
					auto leader_exp_mod = (is_attacker ? atk_leader_exp_mod : def_leader_exp_mod);
					ship_do_damage(state, b, slots[j], slots[slots[j].target_slot], is_attacker ? attacker_mod : defender_mod, leader_exp_mod, defender_ships, attacker_ships);
				}

				break;
			}
			case ship_in_battle::mode_engaged:
			{
				assert(naval_slot_index_valid(slots[j].target_slot));
				assert(state.world.ship_is_valid(slots[j].ship));
				
				auto target_mode = slots[slots[j].target_slot].flags & ship_in_battle::mode_mask;
				if(target_mode == ship_in_battle::mode_retreated || target_mode == ship_in_battle::mode_sunk) {
					slots[j].flags &= ~ship_in_battle::mode_mask;
					slots[j].flags |= ship_in_battle::mode_seeking;
					break;
				}

				auto distance = slots[j].get_distance();
				auto target_distance = slots[slots[j].target_slot].get_distance();
				// if target is out of range, switch to approaching
				if(distance + target_distance > naval_battle_distance_to_center * ship_stats.reconnaissance_or_fire_range) {
					slots[j].flags &= ~ship_in_battle::mode_mask;
					slots[j].flags |= ship_in_battle::mode_approaching;
					break;
				}
			

				auto leader_exp_mod = (is_attacker ? atk_leader_exp_mod : def_leader_exp_mod);

				ship_do_damage(state, b, slots[j], slots[slots[j].target_slot], is_attacker ? attacker_mod : defender_mod, leader_exp_mod, defender_ships, attacker_ships);


				break;
			}
			case ship_in_battle::mode_retreating:
			{
				/*
				A retreating ship will increase its distance by define:NAVAL_COMBAT_RETREAT_SPEED_MOD x
				define:NAVAL_COMBAT_SPEED_TO_DISTANCE_FACTOR x (random value in the range \[0.0 - 0.5) + 0.5) x ship-max-speed.
				*/
				assert(state.world.ship_is_valid(slots[j].ship));
				float speed = ship_stats.maximum_speed * naval_battle_speed_mult * state.defines.naval_combat_retreat_speed_mod *
					state.defines.naval_combat_speed_to_distance_factor *
					(0.5f + float(rng::get_random(state, uint32_t(slots[j].ship.value)) & 0x7FFF) / float(0xFFFF));

				auto old_distance = slots[j].get_distance();
				auto new_distance = std::min(uint16_t(uint16_t(speed) + old_distance), naval_battle_distance_to_center);
				slots[j].set_distance(new_distance);

				// set to retreated if distance is far enough
				if(slots[j].get_distance() >= naval_battle_distance_to_center) {
					slots[j].flags &= ~ship_in_battle::mode_mask;
					slots[j].flags |= ship_in_battle::mode_retreated;
					if((slots[j].flags & ship_in_battle::is_attacking) != 0) {
						attacker_ships--;
					}
					else {
						defender_ships--;
					}
				}

				break;
			}
			case ship_in_battle::mode_seeking:
			{
				/*
				When a target is selected, distance is increased by random-value-in-range-\[0.0, 1.0) x (1.0 -
				combat-duration^define:NAVAL_COMBAT_SHIFT_BACK_DURATION_SCALE) / NAVAL_COMBAT_SHIFT_BACK_DURATION_SCALE) x
				NAVAL_COMBAT_SHIFT_BACK_ON_NEXT_TARGET to a maximum of 1000, and the ship switches to approaching.
				*/
				int16_t target_index = get_naval_battle_target(state, slots[j], b, defender_ships, attacker_ships);
				assert(state.world.ship_is_valid(slots[j].ship));
				// get ship target, put into target_index variable
				if(naval_slot_index_valid(target_index)) {

					ship_in_battle_set_target(slots[j], target_index, slots);

					auto old_distance = slots[j].get_distance();
					auto new_distance = std::min(uint16_t(old_distance + 40), naval_battle_distance_to_center);

					slots[j].flags &= ~ship_in_battle::mode_mask;
					slots[j].flags |= ship_in_battle::mode_approaching;
					//slots[j].distance = new_distance;

				}
				break;
			}
			default:
				// if the ship is sunk, make sure no ships are still targeting it
				break;
			}
		}
		uint32_t sum_dist_from_center = 0;
		uint32_t count = 0;
		for(uint32_t j = slots.size(); j-- > 0;) { // calculate average distance from center line before testing retreats. Only counts non retreating or sunk units
			uint16_t mode = slots[j].flags & ship_in_battle::mode_mask;
			switch(mode) {
				case ship_in_battle::mode_approaching:
				case ship_in_battle::mode_engaged:
				case ship_in_battle::mode_seeking:
					sum_dist_from_center += slots[j].get_distance();
;					count++;
					break;
				default:
					break;
			}
			

		}
		if(count == 0) {
			count = 1;
		}
		state.world.naval_battle_set_avg_distance_from_center_line(b, float(sum_dist_from_center) / float(count));

		for(uint32_t j = slots.size(); j-- > 0;) { // test health&str to see if they should try to retreat

			if(should_ship_retreat(state, slots[j], b)) {
				single_ship_start_retreat(state, slots[j], b);
			}
		}

		// check if all ships of a retreating navy has fully retreated. If so then remove them from the battle
		std::vector<dcon::navy_id> to_retreat{ };
		// iterate though navies in battle backwards, to remove as we go if needed
		for(auto iterator = state.world.naval_battle_get_navy_battle_participation(b).end(); iterator.operator--() != state.world.naval_battle_get_navy_battle_participation(b).begin(); ) {
			auto navy = (*iterator).get_navy();
			if(navy.get_is_retreating()) {
				std::vector<ship_in_battle*> to_be_removed{ };

				bool can_retreat = [&]() {
					for(uint32_t j = slots.size(); j-- > 0;) {
						if(state.world.ship_get_navy_from_navy_membership(slots[j].ship) == navy) {
							if((slots[j].flags & ship_in_battle::mode_mask) != ship_in_battle::mode_retreated &&
							   (slots[j].flags & ship_in_battle::mode_mask) != ship_in_battle::mode_sunk) {
								return false;
							} else if((slots[j].flags & ship_in_battle::mode_mask) == ship_in_battle::mode_retreated) {
								to_be_removed.push_back(&slots[j]);
							}

						}

					}
					return true;
					}();

				if(can_retreat) {
					if((attacker_ships == 0 || defender_ships == 0)
						&& queues_battle_events(state, battle_result::attacker_won)) {
						if(auto side = naval_battle_side(state, b, navy); side)
							last_retreat[b].leaving_at_end[*side].push_back(state.world.navy_get_controller_from_navy_control(navy));
					}
					// anonymize ship ID of the ships that are retreating out of the battle. Targets depend on the index of the slots vector so can't remove em fully
					for(auto battle_ship : to_be_removed) {
						assert((battle_ship->flags & ship_in_battle::mode_mask) == ship_in_battle::mode_retreated);
						assert(state.world.ship_is_valid(battle_ship->ship));
						battle_ship->ship = dcon::ship_id{ };

					}
					if(is_attacker_in_battle(state, navy)) {
						last_retreat[b].last_retreat_attacker = state.world.navy_get_controller_from_navy_control(navy);
					}
					else {
						last_retreat[b].last_retreat_defender = state.world.navy_get_controller_from_navy_control(navy);
					}
					state.world.delete_navy_battle_participation(*iterator);
				}

			}
		}
		if(!to_retreat.empty()) {
			update_battle_leaders(state, b);
		}
		if(defender_ships == 0) {
			to_delete.set(b, uint8_t(1));
			return;
		} else if(attacker_ships == 0) {
			to_delete.set(b, uint8_t(2));
			return;
		}
	});


	for(auto i = isize; i-- > 0;) {
		dcon::naval_battle_id b{ dcon::naval_battle_id::value_base_t(i) };
		if(state.world.naval_battle_is_valid(b) && to_delete.get(b) != 0) {
			auto lead_atk = get_naval_battle_lead_attacker(state, b);
			auto lead_def = get_naval_battle_lead_defender(state, b);
			if(!lead_atk) {
				lead_atk = last_retreat[b].last_retreat_attacker;
			}
			if(!lead_def) {
				lead_def = last_retreat[b].last_retreat_defender;
			}
			end_battle(state, b, to_delete.get(b) == uint8_t(1) ? battle_result::attacker_won : battle_result::defender_won, lead_atk, lead_def,
				std::move(last_retreat[b].leaving_at_end));
		}
	}

	for(uint32_t i = state.world.ship_size(); i-- > 0;) {
		dcon::ship_id s{ dcon::ship_id::value_base_t(i) };
		if(state.world.ship_is_valid(s)) {
			if(state.world.ship_get_strength(s) <= 0.0f) {
				delete_ship_safe_w_army_transport_loss(state, s);
			}
		}
	}
}

uint8_t make_dice_rolls(sys::state& state, uint32_t seed) {
	int32_t roll_range = int32_t(state.defines.alice_combat_max_dice_roll - state.defines.alice_combat_min_dice_roll) + 1;
	int32_t roll_add = int32_t(state.defines.alice_combat_min_dice_roll);
	auto rvals = rng::get_random_pair(state, seed);
	auto low_roll = (rvals.low % roll_range) + roll_add;
	auto high_roll = (rvals.high % roll_range) + roll_add;
	return uint8_t((high_roll << 4) | low_roll);
}

crossing_type get_crossing_type(const sys::state& state, dcon::province_adjacency_id adj) {
	auto bits = state.world.province_adjacency_get_type(adj);
	if((bits & (province::border::sea_strait_crossing_bit | province::border::coastal_bit)) != 0) {
		return crossing_type::sea;
	}
	else if((bits & province::border::river_crossing_bit) != 0) {
		return crossing_type::river;
	}
	else {
		return crossing_type::none;
	}
}


void navy_arrives_in_province(sys::state& state, dcon::navy_id n, dcon::province_id p, dcon::naval_battle_id from) {
	assert(state.world.navy_is_valid(n));
	assert(!state.world.navy_get_battle_from_navy_battle_participation(n));


	auto prev_location = state.world.navy_get_location_from_navy_location(n);
	bool is_sea_prov = province::is_sea(state, p);
	// Schedule a supply route paths update if the location was changed from the previous one, and updates supply routes passing through destination and previous location if they are enemies with the army owner
	// and update the time outside range
	if(prev_location != p) {
		update_single_navy_outside_range(state, n, p);
		auto navy_owner = state.world.navy_get_controller_from_navy_control(n);
		logistics::schedule_prov_enemy_supply_paths_update(state, p, navy_owner);
		for(auto sup_route : state.world.navy_get_navy_supply_route(n)) {
			dcon::market_id origin_market = logistics::supply_route_get_origin_market(state, sup_route.id);
			dcon::province_id dest = logistics::supply_route_get_destination(state, sup_route.id);
			dcon::supply_route_path_id sup_path = state.world.get_supply_route_path_by_origin_destination_pair(dest, origin_market);
			if(!sup_path) {
				sup_path = logistics::create_supply_route_path_no_pathing(state, dest, origin_market, false);
			}
			state.world.force_create_navy_route_path(sup_route, sup_path);
			logistics::schedule_immediate_supply_path_update(state, sup_path);
		}
		// If new province is a sea province, schedule a logistics path update for enemy routes in all connected adjacencies which could be blocked
		if (is_sea_prov) {
			for (auto blocked_adj : state.world.province_get_province_adjacency_as_blocking_prov(p)) {
				logistics::schedule_prov_enemy_supply_paths_update(state, blocked_adj.get_connected_provinces(0), navy_owner);
				logistics::schedule_prov_enemy_supply_paths_update(state, blocked_adj.get_connected_provinces(1), navy_owner);
			}
		}
		if(prev_location) {
			logistics::schedule_prov_enemy_supply_paths_update(state, prev_location, navy_owner);
		}

	}
	state.world.navy_set_location_from_navy_location(n, p);
	auto ships = state.world.navy_get_navy_membership(n);
	if(!state.world.navy_get_is_retreating(n) && is_sea_prov && ships.begin() != ships.end()) {
		auto owner_nation = state.world.navy_get_controller_from_navy_control(n);

		// look for existing battle
		for(auto b : state.world.province_get_naval_battle_location(p)) {
			if(b.get_battle() != from) {
				auto battle_war = b.get_battle().get_war_from_naval_battle_in_war();
				auto owner_role = get_role(state, battle_war, owner_nation);
				if(owner_role != war_role::none) {
					add_navy_to_battle(state, n, b.get_battle(), owner_role);
					return; // done -- only one battle per
				}
			}
		}

		// start battle
		dcon::naval_battle_id gather_to_battle;
		dcon::war_id battle_in_war;

		for(auto o : state.world.province_get_navy_location(p)) {
			if(o.get_navy() == n)
				continue;
			if(o.get_navy().get_is_retreating() || o.get_navy().get_battle_from_navy_battle_participation())
				continue;

			auto other_nation = o.get_navy().get_controller_from_navy_control();

			if(auto par = internal_find_war_between(state, owner_nation, other_nation); par.role != war_role::none) {
				auto new_battle = fatten(state.world, state.world.create_naval_battle());
				new_battle.set_avg_distance_from_center_line(naval_battle_distance_to_center);
				new_battle.set_war_attacker_is_attacker(par.role == war_role::attacker);
				new_battle.set_start_date(state.current_date);
				new_battle.set_war_from_naval_battle_in_war(par.w);
				new_battle.set_location_from_naval_battle_location(p);
				new_battle.set_dice_rolls(make_dice_rolls(state, uint32_t(new_battle.id.value)));

				add_navy_to_battle(state, n, new_battle, par.role);
				add_navy_to_battle(state, o.get_navy(), new_battle,
						par.role == war_role::attacker ? war_role::defender : war_role::attacker);

				gather_to_battle = new_battle.id;
				battle_in_war = par.w;
				break;
			}
		}

		if(gather_to_battle) {
			for(auto o : state.world.province_get_navy_location(p)) {
				if(o.get_navy() == n)
					continue;
				if(o.get_navy().get_is_retreating() || o.get_navy().get_battle_from_navy_battle_participation())
					continue;

				auto other_nation = o.get_navy().get_controller_from_navy_control();

				if(auto role = get_role(state, battle_in_war, other_nation); role != war_role::none) {
					add_navy_to_battle(state, o.get_navy(), gather_to_battle, role);
				}
			}
		}
	}
}

void update_movement(sys::state& state) {
	// Army movement
	for(auto a : state.world.in_army) {
		auto arrival = a.get_arrival_time();
		auto path = a.get_path();
		auto from = state.world.army_get_location_from_army_location(a);
		auto army_owner = state.world.army_get_controller_from_army_control(a);
		assert(!arrival || arrival >= state.current_date);

		// If army is moving and in battle, we skip and increment the arrival date by one so they save their movement progress until the battle is over
		if(arrival != sys::date{} && a.get_battle_from_army_battle_participation()) {
			a.set_arrival_time(arrival + 1);
			continue;
		}

		// US7AC1 Handle "move to siege" order
		if (path.size() > 0 && army_owner && a.get_special_order() == military::special_army_order::move_to_siege) {
			// Army was ordered to chain siege and it has not yet finished siege
			auto province_controller = state.world.province_get_nation_from_province_control(from);

			// Must be able to siege the province the army is in
			if(siege_potential(state, army_owner, province_controller) && state.world.province_get_nation_from_province_control(from) != army_owner && command::can_stop_army_movement(state, army_owner, a)) {
				// Delay the army until it finishes siege
				state.world.army_set_arrival_time(a, sys::date{ });
				state.world.army_set_unused_travel_days(a, 0.0f);
				continue;
			}
			else if (arrival == sys::date{}) {
				auto next_dest = path.at(path.size() - 1);
				auto arrival_data = arrival_time_to(state, a, next_dest);
				state.world.army_set_arrival_time(a, arrival_data.arrival_time);
				state.world.army_set_unused_travel_days(a, arrival_data.unused_travel_days);
			}
		}
		// US8AC1 Handle "strategic redeployment" order
		else if(path.size() > 0 && army_owner && a.get_special_order() == military::special_army_order::strategic_redeployment) {
			// While moving - limit the org
			for(auto r : state.world.army_get_army_membership(a)) {
				r.get_regiment().set_org(0.1f);
			}
		}
		// US8AC1 Movement finished - reset the order to let army reorg
		else if(path.size() == 0 && a.get_special_order() == military::special_army_order::strategic_redeployment) {
			a.set_special_order(military::special_army_order::none);
		}

		// US5AC1 Army arrives to province
		if(arrival == state.current_date) {
			assert(path.size() > 0);
			auto dest = path.at(path.size() - 1);
			path.pop_back();

			state.world.army_set_is_retreating(a, false); // can only be in the retreating state for max 1 province arrivial
			auto adj = state.world.get_province_adjacency_by_province_pair(dest, from);
			crossing_type crossing = get_crossing_type(state, adj);
			// Can the army reach the target
			if(province::is_sea(state, dest)) { // sea province
				// check for embarkation possibility, then embark
				auto to_navy = find_embark_target(state, a.get_controller_from_army_control(), dest, a);
				if(to_navy) {
					army_arrives_in_province<apply_attrition_on_arrival::no>(state, a, dest, crossing_type::none);
					a.set_navy_from_army_transport(to_navy);
					a.set_black_flag(false);
				} else {
					// if there are not enough transports by the time the movement happens, eject them back to land and check for enemy armies to collide with
					stop_army_movement(state, a);
					a.set_is_retreating(false);
					army_arrives_in_province(state, a, from, crossing, dcon::land_battle_id{});
				}
			} else { // land province
				if(a.get_black_flag()) {
					auto n = state.world.province_get_nation_from_province_ownership(dest);
					// Since AI and pathfinding can lead armies into unowned provinces that are completely locked by other nations,
					// make armies go back to home territories for black flag removal
					if(n == a.get_controller_from_army_control().id) {
						a.set_black_flag(false);
					}
					army_arrives_in_province<apply_attrition_on_arrival::yes>(state, a, dest, crossing, dcon::land_battle_id{});
					a.set_navy_from_army_transport(dcon::navy_id{});
				} else if(province::has_access_to_province(state, a.get_controller_from_army_control(), dest)) {
					if(auto n = a.get_navy_from_army_transport()) {
						if(!n.get_battle_from_navy_battle_participation()) {
							army_arrives_in_province<apply_attrition_on_arrival::yes>(state, a, dest, crossing, dcon::land_battle_id{});
							a.set_navy_from_army_transport(dcon::navy_id{});
						} else {
							stop_army_movement(state, a);
						}
					} else {
						auto path_bits = state.world.province_adjacency_get_type(adj);
						if((path_bits & province::border::non_adjacent_bit) != 0 && province::is_crossing_blocked(state, a.get_controller_from_army_control(), from, dest)) { // strait crossing which is blocked
							// if the strait is blocked by the time the movement happens, stop the unit and check for enemy armies to collide with
							stop_army_movement(state, a);
							a.set_is_retreating(false);
							army_arrives_in_province<apply_attrition_on_arrival::no>(state, a, from, crossing, dcon::land_battle_id{});
						} else {
							army_arrives_in_province<apply_attrition_on_arrival::yes>(state, a, dest, crossing, dcon::land_battle_id{});
						}
					}
				} else {
					// if the dest prov is inaccesible when the movement happens, stop movement and check for collision with enemy armies
					stop_army_movement(state, a);
					a.set_is_retreating(false);
					army_arrives_in_province(state, a, from, crossing, dcon::land_battle_id{});
				}
			}

			// Handle pursue to engage special order
			if(!a.get_battle_from_army_battle_participation() && a.get_special_order() == military::special_army_order::pursue_to_engage) {
				auto target_army = a.get_army_pursuit_as_source().get_target();

				if(!target_army) {
					state.world.army_set_special_order(a, military::special_army_order::none);
					continue;
				}
				
				// Update the path
				auto npath = command::can_move_army(state, army_owner, a, state.world.army_get_location_from_army_location(target_army), true);

				// Has valid path and has to change direction
				if(npath.size() > 0) {
					auto new_next_dest = npath.at(npath.size() - 1);
					auto cur_next_dest = path.at(path.size() - 1);
					if(cur_next_dest != new_next_dest) {
						command::execute_move_army(state, army_owner, a, state.world.army_get_location_from_army_location(target_army), true, military::special_army_order::pursue_to_engage);
					}
				}
				else {
					// Continue moving to the last known location
					state.world.army_set_special_order(a, military::special_army_order::none);
				}
			}

			if(path.size() > 0) {
				// Army was ordered chain move
				auto next_dest = path.at(path.size() - 1);
				update_movement_arrival_days_on_unit(state, next_dest, a.get_location_from_army_location(), a.id);
			} else {
				a.set_arrival_time(sys::date{});
				a.set_unused_travel_days(0.0f);
				if(a.get_is_retreating()) {
					a.set_is_retreating(false);
				}
				if(a.get_moving_to_merge()) {
					a.set_moving_to_merge(false);
					[&]() {
						for(auto ar : state.world.province_get_army_location(dest)) {
							if(ar.get_army().get_controller_from_army_control() == a.get_controller_from_army_control() && ar.get_army() != a && !ar.get_army().get_moving_to_merge()) {
								auto regs = state.world.army_get_army_membership(a);
								while(regs.begin() != regs.end()) {
									(*regs.begin()).set_army(ar.get_army());
								}
								return;
							}
						}
						}();
				}
				if(state.world.army_get_is_rebel_hunter(a)
					&& state.world.province_get_nation_from_province_control(dest)
					&& state.world.nation_get_is_player_controlled(state.world.army_get_controller_from_army_control(a))
					&& !state.world.army_get_battle_from_army_battle_participation(a)
					&& !state.world.army_get_navy_from_army_transport(a)) {

					military::send_rebel_hunter_to_next_province(state, a, state.world.army_get_location_from_army_location(a));
				}
			}
		}
	}

	// Navy movement
	for(auto n : state.world.in_navy) {
		auto arrival = n.get_arrival_time();
		assert(!arrival || arrival >= state.current_date);
		if(arrival != sys::date{} && n.get_battle_from_navy_battle_participation()) {
			n.set_arrival_time(arrival + 1);
			continue;
		}
		if(auto path = n.get_path(); arrival == state.current_date) {
			assert(path.size() > 0);
			auto from = n.get_location_from_navy_location();
			auto dest = path.at(path.size() - 1);
			path.pop_back();

			if(province::is_land(state, dest)) { // land province
				if(province::has_naval_access_to_province(state, n.get_controller_from_navy_control(), dest)) {

					navy_arrives_in_province(state, n, dest, dcon::naval_battle_id{ });

					// check for whether there are troops to disembark
					auto attached = state.world.navy_get_army_transport(n);
					while(attached.begin() != attached.end()) {
						auto a = (*attached.begin()).get_army();

						a.set_navy_from_army_transport(dcon::navy_id{});
						stop_army_movement(state, a);
						army_arrives_in_province<apply_attrition_on_arrival::no>(state, a, dest, crossing_type::sea);

						auto acontroller = a.get_controller_from_army_control();

						// ai code
						if(acontroller && !acontroller.get_is_player_controlled()) {
							auto army_dest = a.get_ai_province();
							if(army_dest && army_dest != dest) {
								auto apath = province::make_land_unit_path(state, dest, army_dest, acontroller, a);
								if(apath.size() > 0) {
									set_army_path(state, a, apath, acontroller);
									auto activity = ai::army_activity(a.get_ai_activity());
									if(activity == ai::army_activity::transport_guard) {
										a.set_ai_activity(uint8_t(ai::army_activity::on_guard));
									} else if(activity == ai::army_activity::transport_attack) {
										a.set_ai_activity(uint8_t(ai::army_activity::attack_gathered));
									}
								} else {
									a.set_ai_activity(uint8_t(ai::army_activity::on_guard));
								}
							} else {
								a.set_ai_activity(uint8_t(ai::army_activity::on_guard));
							}
						}
					}
				} else {
					// if the destination province becomes inaccesible by the time the movement happens, stop movement and check for enemy navy collision
					stop_navy_movement(state, n);
					n.set_is_retreating(false);
					navy_arrives_in_province(state, n, from, dcon::naval_battle_id{});
				}
			} else { // sea province

				auto adj = state.world.get_province_adjacency_by_province_pair(dest, from);
				auto path_bits = state.world.province_adjacency_get_type(adj);
				if((path_bits & province::border::non_adjacent_bit) != 0 && province::is_crossing_blocked(state, n.get_controller_from_navy_control(), adj)) { // hostile canal crossing
					// if the canal province becomes hostile by the time the movement happens, stop movement and check for enemy navy collision
					stop_navy_movement(state, n);
					n.set_is_retreating(false);
					navy_arrives_in_province(state, n, from, dcon::naval_battle_id{});
					
				}
				else {
					navy_arrives_in_province(state, n, dest, dcon::naval_battle_id{});

					// take embarked units along with
					for(auto a : state.world.navy_get_army_transport(n)) {
						army_arrives_in_province<apply_attrition_on_arrival::no>(state, a.get_army(), dest, crossing_type::none);
						stop_army_movement(state, a.get_army());
					}
				}
			}

			if(path.size() > 0) {
				auto next_dest = path.at(path.size() - 1);
				update_movement_arrival_days_on_unit(state, next_dest, n.get_location_from_navy_location(), n.id);
			} else {
				n.set_arrival_time(sys::date{});
				n.set_unused_travel_days(0.0f);
				if(n.get_is_retreating()) {
					n.set_is_retreating(false);
				}
				if(n.get_moving_to_merge()) {
					n.set_moving_to_merge(false);
					[&]() {
						for(auto ar : state.world.province_get_navy_location(dest)) {
							if(ar.get_navy().get_controller_from_navy_control() == n.get_controller_from_navy_control() && ar.get_navy() != n && !ar.get_navy().get_moving_to_merge()) {
								auto regs = state.world.navy_get_navy_membership(n);
								while(regs.begin() != regs.end()) {
									(*regs.begin()).set_navy(ar.get_navy());
								}
								auto a = state.world.navy_get_army_transport(n);
								while(a.begin() != a.end()) {
									(*a.begin()).set_navy(ar.get_navy());
								}
								return;
							}
						}
						}();
				}
			}
		}
	}
}

template<typename T>
void update_movement_arrival_days_on_unit(sys::state& state, dcon::province_id to, dcon::province_id from, T army) {
	auto arrival_data = military::arrival_time_to_in_days(state, army, to, from);
	if constexpr(std::is_same<dcon::army_id, T>()) {
		auto& unused_travel_days = state.world.army_get_unused_travel_days(army);
		state.world.army_set_unused_travel_days(army, unused_travel_days + arrival_data.unused_travel_days);
		if(unused_travel_days >= 1.0f && arrival_data.travel_days != 1) {
			state.world.army_set_arrival_time(army, state.current_date + (arrival_data.travel_days - 1));
			state.world.army_set_unused_travel_days(army, unused_travel_days - 1.0f);
		} else {
			state.world.army_set_arrival_time(army, state.current_date + arrival_data.travel_days);
		}
	}
	else {
		auto& unused_travel_days = state.world.navy_get_unused_travel_days(army);
		state.world.navy_set_unused_travel_days(army, unused_travel_days + arrival_data.unused_travel_days);
		if(unused_travel_days >= 1.0f && arrival_data.travel_days != 1) {
			state.world.navy_set_arrival_time(army, state.current_date + (arrival_data.travel_days - 1));
			state.world.navy_set_unused_travel_days(army, unused_travel_days - 1.0f);
		} else {
			state.world.navy_set_arrival_time(army, state.current_date + arrival_data.travel_days);
		}
	}
	
}
template void update_movement_arrival_days_on_unit<dcon::army_id>(sys::state& state, dcon::province_id to, dcon::province_id from, dcon::army_id army);
template void update_movement_arrival_days_on_unit<dcon::navy_id>(sys::state& state, dcon::province_id to, dcon::province_id from, dcon::navy_id army);


template<typename T>
void update_movement_arrival_days(sys::state& state, dcon::province_id to, dcon::province_id from, T army, float& unused_travel_days, sys::date& arrival_time) {
	auto arrival_data = military::arrival_time_to_in_days(state, army, to, from);
	unused_travel_days += arrival_data.unused_travel_days;
	if(unused_travel_days >= 1.0f && arrival_data.travel_days != 1) {
		arrival_time += (arrival_data.travel_days - 1);
		unused_travel_days -= 1.0f;
	} else {
		arrival_time += arrival_data.travel_days;
	}
}

template void update_movement_arrival_days<dcon::navy_id>(sys::state& state, dcon::province_id to, dcon::province_id from, dcon::navy_id army, float& unused_travel_days, sys::date& arrival_time);
template void update_movement_arrival_days<dcon::army_id>(sys::state& state, dcon::province_id to, dcon::province_id from, dcon::army_id army, float& unused_travel_days, sys::date& arrival_time);

float fractional_distance_covered(sys::state& state, dcon::army_id a) {
	auto date = state.world.army_get_arrival_time(a);
	if(!date)
		return 0.0f;
	auto p = state.world.army_get_path(a);
	if(p.size() == 0)
		return 0.0f;

	auto dest = *(p.end() - 1);
	auto full_time = arrival_time_to(state, a, dest);

	auto difference = full_time.arrival_time.value - state.current_date.value;
	auto covered = date.value - state.current_date.value;

	if(difference <= 0)
		return 1.0f;

	return 1.0f - float(covered) / float(difference);
}
float fractional_distance_covered(sys::state& state, dcon::navy_id a) {
	auto date = state.world.navy_get_arrival_time(a);
	if(!date)
		return 0.0f;
	auto p = state.world.navy_get_path(a);
	if(p.size() == 0)
		return 0.0f;

	auto dest = *(p.end() - 1);
	auto full_time = arrival_time_to(state, a, dest);

	auto difference = full_time.arrival_time.value - state.current_date.value;
	auto covered = date.value - state.current_date.value;

	if(difference <= 0)
		return 1.0f;

	return 1.0f - float(covered) / float(difference);
}

int32_t transport_capacity(sys::state& state, dcon::navy_id n) {
	int32_t total = 0;
	for(auto s : state.world.navy_get_navy_membership(n)) {
		if(state.military_definitions.unit_base_definitions[s.get_ship().get_type()].type == unit_type::transport)
			++total;
	}
	return total;
}
int32_t free_transport_capacity(sys::state& state, dcon::navy_id n) {
	int32_t used_total = 0;
	for(auto a : state.world.navy_get_army_transport(n)) {
		auto regs = a.get_army().get_army_membership();
		used_total += int32_t(regs.end() - regs.begin());
	}
	return transport_capacity(state, n) - used_total;
}

constexpr inline float siege_speed_mul = 1.0f / 37.5f;

void send_rebel_hunter_to_next_province(sys::state& state, dcon::army_id ar, dcon::province_id prov) {
	auto a = fatten(state.world, ar);
	auto controller = a.get_controller_from_army_control();
	static std::vector<rebel::impl::prov_str> rebel_provs;
	rebel_provs.clear();
	rebel::get_hunting_targets(state, controller, rebel_provs);
	rebel::sort_hunting_targets(state, rebel::impl::arm_str{ ar, ai::estimate_army_offensive_strength(state, ar) }, rebel_provs);

	for(auto& next_prov : rebel_provs) {
		if(prov == next_prov.p)
			continue;

		auto path = province::make_land_unit_path(state, prov, next_prov.p, controller, a);
		if(set_army_path(state, a, path, controller)) {
			break;
		}
	}
	if(!a.get_arrival_time()) {
		auto home = a.get_ai_province();
		if(home == prov)
			return;

		auto path = province::make_land_unit_path(state, prov, home, controller, a);
		set_army_path(state, a, path, controller);
	}
}

bool siege_potential(sys::state& state, dcon::nation_id army_controller, dcon::nation_id province_controller) {
	bool will_siege = false;
	if(!army_controller) {					 // rebel army
		will_siege = bool(province_controller); // siege anything not rebel controlled
	} else {
		if(!province_controller) {
			will_siege = true; // siege anything rebel controlled
		} else if(are_at_war(state, province_controller, army_controller)) {
			will_siege = true;
		}
	}

	return will_siege;
}

// US5AC2 Army siege
void update_siege_progress(sys::state& state) {
	static auto new_nation_controller = ve::vectorizable_buffer<dcon::nation_id, dcon::province_id>(uint32_t(1));
	static auto new_rebel_controller = ve::vectorizable_buffer<dcon::rebel_faction_id, dcon::province_id>(uint32_t(1));
	static uint32_t old_count = 1;
	auto new_count = state.world.province_size();
	if(new_count > old_count) {
		new_rebel_controller = ve::vectorizable_buffer<dcon::rebel_faction_id, dcon::province_id>(state.world.province_size());
		new_nation_controller = ve::vectorizable_buffer<dcon::nation_id, dcon::province_id>(state.world.province_size());
		old_count = new_count;
	}
	province::ve_for_each_land_province(state, [&](auto ids) {
		new_nation_controller.set(ids, dcon::nation_id{});
		new_rebel_controller.set(ids, dcon::rebel_faction_id{});
	});

	concurrency::parallel_for(0, state.province_definitions.first_sea_province.index(), [&](int32_t id) {
		dcon::province_id prov{ dcon::province_id::value_base_t(id) };

		auto controller = state.world.province_get_nation_from_province_control(prov);
		auto owner = state.world.province_get_nation_from_province_ownership(prov);

		if(!owner) // skip unowned provinces
			return;

		float max_siege_value = 0.0f;
		float strength_siege_units = 0.0f;
		float max_recon_value = 0.0f;
		float strength_recon_units = 0.0f;
		float total_sieging_strength = 0.0f;
		bool owner_involved = false;
		bool core_owner_involved = false;

		dcon::army_id first_army;

		for(auto ar : state.world.province_get_army_location(prov)) {
			// Only stationary, non black flagged regiments with at least 0.001 strength contribute to a siege.

			if(ar.get_army().get_battle_from_army_battle_participation() || ar.get_army().get_black_flag() ||
					ar.get_army().get_navy_from_army_transport() || ar.get_army().get_arrival_time()) {

				// skip -- blackflag or embarked or moving or fighting
			} else {
				auto army_controller = ar.get_army().get_controller_from_army_control();

				if(siege_potential(state, army_controller, controller)) {
					if(!first_army)
						first_army = ar.get_army();

					auto army_stats = army_controller ? army_controller : ar.get_army().get_army_rebel_control().get_controller().get_ruler_from_rebellion_within();

					owner_involved = owner_involved || owner == army_controller;
					core_owner_involved =
						core_owner_involved || bool(state.world.get_core_by_prov_tag_key(prov, state.world.nation_get_identity_from_identity_holder(army_controller)));

					for(auto r : ar.get_army().get_army_membership()) {
						auto reg_str = r.get_regiment().get_strength();
						if(reg_str > 0.001f) {
							auto type = r.get_regiment().get_type();
							auto& stats = state.world.nation_get_unit_stats(army_stats, type);

							total_sieging_strength += reg_str;

							if(stats.siege_or_torpedo_attack > 0.0f) {
								strength_siege_units += reg_str;
								max_siege_value = std::max(max_siege_value, stats.siege_or_torpedo_attack);
							}
							if(stats.reconnaissance_or_fire_range > 0.0f) {
								strength_recon_units += reg_str;
								max_recon_value = std::max(max_recon_value, stats.reconnaissance_or_fire_range);
							}
						}
					}
				}
			}
		}

		if(total_sieging_strength == 0.0f) {
			// Garrison recovers at 10% per day when not being sieged (to 100%)

			auto local_battles = state.world.province_get_land_battle_location(prov);
			if(local_battles.begin() != local_battles.end()) {
				// ongoing battle: do nothing
			} else {
				auto& progress = state.world.province_get_siege_progress(prov);
				set_siege_progress(state, prov, std::max(0.0f, progress - 0.1f));
			}
		} else {
			assert(bool(first_army));

			/*
			US101AC5 We find the effective level of the fort by subtracting: (rounding this value down to to the nearest integer)
			greatest-siege-value-present x
			((the ratio of the strength of regiments with siege present to the total strength of all regiments) ^
			define:ENGINEER_UNIT_RATIO) / define:ENGINEER_UNIT_RATIO, reducing it to a minimum of 0.
			*/

			int32_t effective_fort_level = get_effective_fort_level(state, prov, total_sieging_strength, strength_siege_units, max_siege_value);

			/*
			US101AC6. We calculate the siege speed modifier as: 1 + define:RECON_SIEGE_EFFECT x greatest-reconnaissance-value-present x ((the
			ratio of the strength of regiments with reconnaissance present to the total strength of all regiments) ^
			define:RECON_UNIT_RATIO) / define:RECON_UNIT_RATIO.
			*/

			float siege_speed_modifier =
				1.0f + state.defines.recon_siege_effect * max_recon_value *
				std::min(strength_recon_units / total_sieging_strength, state.defines.recon_unit_ratio) /
				state.defines.recon_unit_ratio;

			/*
			 We calculate the modifier for number of brigades: first we get the "number of brigades" as total-strength-of-regiments x
			1000 / define:POP_SIZE_PER_REGIMENT, and capping it to at most define:SIEGE_BRIGADES_MAX. Then we calculate the bonus as
			(number-of-brigades - define:SIEGE_BRIGADES_MIN) x define:SIEGE_BRIGADES_BONUS if number-of-brigades is greater the minimum,
			and as number-of-brigades / define:SIEGE_BRIGADES_MIN otherwise.
			*/

			float num_brigades =
				std::min(state.defines.siege_brigades_max, total_sieging_strength * 1000.0f / state.defines.pop_size_per_regiment);
			float num_brigades_modifier =
				num_brigades > state.defines.siege_brigades_min
				? 1.0f + (num_brigades - state.defines.siege_brigades_min) * state.defines.siege_brigades_bonus
				: num_brigades / state.defines.siege_brigades_min;

			/*
			Finally, the amount subtracted from the garrison each day is:
			siege-speed-modifier x number-of-brigades-modifier x Progress-Table\[random-int-from-0-to-9\] x (1.25 if the owner is
			sieging it back) x (1.1 if the sieger is not the owner but does have a core) / (effective_fort_level x define:ALICE_FORT_SIEGE_SLOWDOWN + 1.0)
			*/

			static constexpr float progress_table[] = { 0.0f, 0.2f, 0.5f, 0.75f, 0.75f, 1, 1.1f, 1.1f, 1.25f, 1.25f };

			float added_progress = siege_speed_modifier * num_brigades_modifier *
				progress_table[rng::get_random(state, uint32_t(prov.value)) % 10] *
				(owner_involved ? 1.25f : (core_owner_involved ? 1.1f : 1.0f)) / (effective_fort_level * state.defines.alice_fort_siege_slowdown + 1.0f); // US101AC2 Forts reduce siege speed by alice_fort_siege_slowdown factor (0.75 by default) per level.

			auto& progress = state.world.province_get_siege_progress(prov);
			set_siege_progress(state, prov, progress + siege_speed_mul * added_progress);

			if(progress >= 1.0f) {
				progress = 0.0f;

				/*
				The garrison returns to 100% immediately after the siege is complete and the controller changes. If your siege returns a
				province to its owner's control without the owner participating, you get +2.5 relations with the owner.
				*/

				// if siege won from rebels : divide by reduction_after_reoccupation define
				auto old_rf = state.world.province_get_rebel_faction_from_province_rebel_control(prov);
				if(old_rf) {
					for(auto pop : state.world.province_get_pop_location(prov)) {
						if(pop.get_pop().get_rebel_faction_from_pop_rebellion_membership() == old_rf) {
							auto mil = pop_demographics::get_militancy(state, pop.get_pop()) / state.defines.alice_rebel_reduction_after_reoccupation;
							pop_demographics::set_militancy(state, pop.get_pop().id, mil);
						}
					}
				}

				state.world.province_set_former_controller(prov, controller);
				state.world.province_set_former_rebel_controller(prov, old_rf);

				auto new_controller = state.world.army_get_controller_from_army_control(first_army);
				auto rebel_controller = state.world.army_get_controller_from_army_rebel_control(first_army);

				if((!new_controller && !rebel_controller) || (new_controller && !are_at_war(state, new_controller, owner))) {
					new_controller = owner;
				}

				new_nation_controller.set(prov, new_controller);
				new_rebel_controller.set(prov, rebel_controller);
			}
		}
	});

	province::for_each_land_province(state, [&](dcon::province_id prov) {
		if(auto nc = new_nation_controller.get(prov); nc) {
			province::set_province_controller(state, prov, nc);
			eject_ships(state, prov);

			auto cc = state.world.province_get_nation_from_province_control(prov);
			auto oc = state.world.province_get_former_controller(prov);

			if(cc || oc) {
				notification::post(state, notification::message{
					[prov, cc, oc,
						crc = state.world.province_get_rebel_faction_from_province_rebel_control(prov),
						orc = state.world.province_get_former_rebel_controller(prov)](sys::state& state, text::layout_base& contents) {

						text::add_line(state, contents, "msg_siegeover_1", text::variable_type::x, prov);
						if(oc)
							text::add_line(state, contents, "msg_siegeover_2", text::variable_type::x, oc);
						else
							text::add_line(state, contents, "msg_siegeover_3", text::variable_type::x, state.world.rebel_type_get_title(state.world.rebel_faction_get_type(orc)));
						if(cc)
							text::add_line(state, contents, "msg_siegeover_4", text::variable_type::x, cc);
						else
							text::add_line(state, contents, "msg_siegeover_5", text::variable_type::x, state.world.rebel_type_get_title(state.world.rebel_faction_get_type(crc)));
					},
					"msg_siegeover_title",
					cc, oc, dcon::nation_id{},
					sys::message_base_type::siegeover,
					dcon::province_id{ }
				});
			}

			for(auto ar : state.world.province_get_army_location(prov)) {
				auto a = ar.get_army();

				if(a.get_is_rebel_hunter()
					&& a.get_controller_from_army_control().get_is_player_controlled()
					&& !a.get_battle_from_army_battle_participation()
					&& !a.get_navy_from_army_transport()
					&& !a.get_arrival_time()) {

					send_rebel_hunter_to_next_province(state, a, prov);

				}
			}

			/*
			TODO: When a province controller changes as the result of a siege, and it does not go back to the owner a random,
			`on_siege_win` event is fired, subject to the conditions of the events being met.
			*/
			// is controler != owner ...
			// event::fire_fixed_event(state, );
		}
		if(auto nr = new_rebel_controller.get(prov); nr) {
			province::set_province_controller(state, prov, nr);
			eject_ships(state, prov);

			auto cc = state.world.province_get_nation_from_province_control(prov);
			auto oc = state.world.province_get_former_controller(prov);
			auto within = state.world.rebel_faction_get_ruler_from_rebellion_within(nr);
			auto t = state.world.rebel_faction_get_type(nr);
			if(trigger::evaluate(state, state.world.rebel_type_get_siege_won_trigger(t), trigger::to_generic(prov), trigger::to_generic(prov), trigger::to_generic(nr))) {
				effect::execute(state, state.world.rebel_type_get_siege_won_effect(t), trigger::to_generic(prov), trigger::to_generic(prov), trigger::to_generic(nr), uint32_t(state.current_date.value), uint32_t(within.index() ^ (nr.index() << 4)));
			}
		}
	});
}

void update_blackflag_status(sys::state& state, dcon::province_id p) {
	for(auto ar : state.world.province_get_army_location(p)) {
		if(!ar.get_army().get_battle_from_army_battle_participation() && !ar.get_army().get_navy_from_army_transport()) {
			auto controller = ar.get_army().get_controller_from_army_control();
			ar.get_army().set_black_flag(!province::has_access_to_province(state, controller, p));
		}
	}
}

void eject_ships(sys::state& state, dcon::province_id p) {
	auto sea_zone = state.world.province_get_port_to(p);

	if(!sea_zone)
		return;

	static std::vector<dcon::navy_id> to_eject;
	to_eject.clear();

	for(auto n : state.world.province_get_navy_location(p)) {
		if(!province::has_naval_access_to_province(state, n.get_navy().get_controller_from_navy_control(), p)) {
			to_eject.push_back(n.get_navy().id);
		}
	}
	for(auto n : to_eject) {
		navy_arrives_in_province(state, n, sea_zone, dcon::naval_battle_id{});

		for(auto a : state.world.navy_get_army_transport(n)) {
			army_arrives_in_province<apply_attrition_on_arrival::no>(state, a.get_army(), sea_zone, crossing_type::none);
			stop_army_movement(state, a.get_army());
		}
	}
}

void increase_dig_in(sys::state& state) {
	if(state.current_date.value % int32_t(state.defines.dig_in_increase_each_days) == 0) {
		for(auto ar : state.world.in_army) {
			if(ar.get_is_retreating() || ar.get_black_flag() || bool(ar.get_battle_from_army_battle_participation()) ||
					bool(ar.get_navy_from_army_transport()) || bool(ar.get_arrival_time())) {

				continue;
			}
			auto& current_dig_in = ar.get_dig_in();
			if(current_dig_in <
					int32_t(ar.get_controller_from_army_control().get_modifier_values(sys::national_mod_offsets::dig_in_cap))) {
				ar.set_dig_in(uint8_t(current_dig_in + 1));
			}
		}
	}
}

// Internal function which takes an accumulation functor to smooth over accumulating a large amount of units
// Signature of accumulator: void (dcom::commodity_id, float)
template<unit_consumption_type consume_type, concepts::military_unit unit_type, typename F>
void unit_get_last_required_goods_need(const sys::state& state, unit_type unit, F&& accumulator_func) {
	unit_for_each_subunit(state, unit, [&](auto subunit) {
		dcon::unit_type_id type = subunit_get_type(state, subunit);
		const economy::commodity_set& base_cost = unit_type_get_base_commodity_costs<consume_type>(state, type);

		float required_base_cost = [&]() -> float {
			if constexpr(consume_type == unit_consumption_type::supply) {
				return military::subunit_get_last_required_supply_percent_base_cost(state, subunit);
			}
			else if constexpr(consume_type == unit_consumption_type::reinforcement) {
				return military::subunit_get_last_required_reinforcement_percent_base_cost(state, subunit);
			}
		}();
		base_cost.for_each_valid_index([&](uint32_t idx) {
			dcon::commodity_id com_id = base_cost.commodity_type[idx];
			accumulator_func(com_id, base_cost.commodity_amounts[idx] * required_base_cost);
		});
	});
}

template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> unit_get_last_required_goods_need(const sys::state& state, unit_type unit) {

	tagged_vector<float, dcon::commodity_id> required_amounts(state.world.commodity_size());
	unit_get_last_required_goods_need<consume_type>(state, unit, [&](dcon::commodity_id id, float amount ) { required_amounts[id] += amount; });
	return required_amounts;
}
template tagged_vector<float, dcon::commodity_id> unit_get_last_required_goods_need<unit_consumption_type::supply>(const sys::state& state, dcon::army_id unit);
template tagged_vector<float, dcon::commodity_id> unit_get_last_required_goods_need<unit_consumption_type::reinforcement>(const sys::state& state, dcon::army_id unit);
template tagged_vector<float, dcon::commodity_id> unit_get_last_required_goods_need<unit_consumption_type::supply>(const sys::state& state, dcon::navy_id unit);
template tagged_vector<float, dcon::commodity_id> unit_get_last_required_goods_need<unit_consumption_type::reinforcement>(const sys::state& state, dcon::navy_id unit);

template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> nation_get_last_required_goods_need(const sys::state& state, dcon::nation_id nation) {

	tagged_vector<float, dcon::commodity_id> required_amounts(state.world.commodity_size());

	auto accumulate = [&](dcon::commodity_id id, float amount) { required_amounts[id] += amount;  };

	nations::nation_for_each_unit_by_type<unit_type>(state, nation, [&](unit_type unit) {
		unit_get_last_required_goods_need<consume_type>(state, unit, accumulate);
	});
	return required_amounts;
}
template tagged_vector<float, dcon::commodity_id> nation_get_last_required_goods_need<unit_consumption_type::supply, dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template tagged_vector<float, dcon::commodity_id> nation_get_last_required_goods_need<unit_consumption_type::reinforcement, dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template tagged_vector<float, dcon::commodity_id> nation_get_last_required_goods_need<unit_consumption_type::supply, dcon::navy_id>(const sys::state& state, dcon::nation_id nation);
template tagged_vector<float, dcon::commodity_id> nation_get_last_required_goods_need<unit_consumption_type::reinforcement, dcon::navy_id>(const sys::state& state, dcon::nation_id nation);

// Internal function which takes an accumulation functor to smooth over accumulating a large amount of units
// Signature of accumulator: void (dcom::commodity_id, float)
template<unit_consumption_type consume_type, concepts::military_unit unit_type, typename F>
static void unit_get_last_fufilled_goods_need(const sys::state& state, unit_type unit, float national_modifier, F&& accumulate_func) {

	auto routes = unit_get_supply_routes(state, unit);
	for(auto route : routes) {
		if (logistics::supply_route_is_active(state, route.id)) {
			float supply_loss = logistics::supply_route_get_supply_loss(state, route.id);
			if constexpr (consume_type == unit_consumption_type::supply) {
				state.world.for_each_unit_supply_commodity([&](dcon::unit_supply_commodity_id supply_com_id) {
					dcon::commodity_id base_commodity = economy::unit_commodity_get_base_commodity(state, supply_com_id);
					float com_supply_loss_mod = state.world.commodity_get_supply_loss_rate(base_commodity);
					float buffered_goods = route.get_buffered_supply_goods(supply_com_id);
					float loss_mult = logistics::supply_loss_to_loss_multiplier(state, supply_loss, com_supply_loss_mod);
					accumulate_func(base_commodity, buffered_goods * loss_mult * national_modifier * logistics::supply_route_get_throughput(state, route.id)); // take into account goods which will be lost to attrition and throughput
				});
			}
			else if constexpr (consume_type == unit_consumption_type::reinforcement) {
				state.world.for_each_unit_build_commodity([&](dcon::unit_build_commodity_id reinf_com_id) {
					dcon::commodity_id base_commodity = economy::unit_commodity_get_base_commodity(state, reinf_com_id);
					float com_supply_loss_mod = state.world.commodity_get_supply_loss_rate(base_commodity);
					float buffered_goods = route.get_buffered_reinforcement_goods(reinf_com_id);
					float loss_mult = logistics::supply_loss_to_loss_multiplier(state, supply_loss, com_supply_loss_mod);
					accumulate_func(base_commodity, buffered_goods * loss_mult * national_modifier * logistics::supply_route_get_throughput(state, route.id)); // take into account goods which will be lost to attrition and throughput
				});
			}
		}
	};
}

template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> unit_get_last_fufilled_goods_need(const sys::state& state, unit_type unit) {

	tagged_vector<float, dcon::commodity_id> fufilled_amounts(state.world.commodity_size());
	float national_penalty = [&]() {
		if constexpr(std::is_same_v<unit_type, dcon::navy_id>) {
			return military::get_over_naval_cap_penalty_modifier(state, unit_get_controller(state, unit));
		}
		else {
			return 1.0f;
		}
	}();
	unit_get_last_fufilled_goods_need<consume_type>(state, unit, national_penalty, [&](dcon::commodity_id id, float amount) { fufilled_amounts[id] += amount; });
	return fufilled_amounts;
}
template tagged_vector<float, dcon::commodity_id> unit_get_last_fufilled_goods_need<unit_consumption_type::supply>(const sys::state& state, dcon::army_id unit);
template tagged_vector<float, dcon::commodity_id> unit_get_last_fufilled_goods_need<unit_consumption_type::reinforcement>(const sys::state& state, dcon::army_id unit);
template tagged_vector<float, dcon::commodity_id> unit_get_last_fufilled_goods_need<unit_consumption_type::supply>(const sys::state& state, dcon::navy_id unit);
template tagged_vector<float, dcon::commodity_id> unit_get_last_fufilled_goods_need<unit_consumption_type::reinforcement>(const sys::state& state, dcon::navy_id unit);

template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> nation_get_last_fufilled_goods_need(const sys::state& state, dcon::nation_id nation) {

	tagged_vector<float, dcon::commodity_id> fufilled_amounts(state.world.commodity_size());

	auto accumulate = [&](dcon::commodity_id id, float amount) { fufilled_amounts[id] += amount;  };

	float national_penalty = [&]() {
		if constexpr(std::is_same_v<unit_type, dcon::navy_id>) {
			return military::get_over_naval_cap_penalty_modifier(state, nation);
		}
		else {
			return 1.0f;
		}
	}();

	nations::nation_for_each_unit_by_type<unit_type>(state, nation, [&](unit_type unit) {
		unit_get_last_fufilled_goods_need<consume_type>(state, unit, national_penalty, accumulate);
	});

	return fufilled_amounts;
}
template tagged_vector<float, dcon::commodity_id> nation_get_last_fufilled_goods_need<unit_consumption_type::supply, dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template tagged_vector<float, dcon::commodity_id> nation_get_last_fufilled_goods_need<unit_consumption_type::reinforcement, dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template tagged_vector<float, dcon::commodity_id> nation_get_last_fufilled_goods_need<unit_consumption_type::supply, dcon::navy_id>(const sys::state& state, dcon::nation_id nation);
template tagged_vector<float, dcon::commodity_id> nation_get_last_fufilled_goods_need<unit_consumption_type::reinforcement, dcon::navy_id>(const sys::state& state, dcon::nation_id nation);

template<unit_consumption_type consumption_type, concepts::military_unit unit_type>
float nation_average_military_satisfaction_by_type(const sys::state& state, dcon::nation_id nation) {

	float total_required = 0.0f;
	float total_fufilled = 0.0f;

	auto accumulate_required = [&](dcon::commodity_id, float amount) { total_required += amount;  };
	auto accumulate_fufilled = [&](dcon::commodity_id, float amount) { total_fufilled += amount;  };

	float national_penalty = [&]() {
		if constexpr(std::is_same_v<unit_type, dcon::navy_id>) {
			return military::get_over_naval_cap_penalty_modifier(state, nation);
		}
		else {
			return 1.0f;
		}
	}();

	nations::nation_for_each_unit_by_type<unit_type>(state, nation, [&](unit_type unit) {
		unit_get_last_required_goods_need<consumption_type>(state, unit, accumulate_required);
		unit_get_last_fufilled_goods_need<consumption_type>(state, unit, national_penalty, accumulate_fufilled);
	});

	return(total_required == 0.0f ? 1.0f : total_fufilled / total_required);

}
template float nation_average_military_satisfaction_by_type<unit_consumption_type::supply, dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template float nation_average_military_satisfaction_by_type<unit_consumption_type::reinforcement, dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template float nation_average_military_satisfaction_by_type<unit_consumption_type::supply, dcon::navy_id>(const sys::state& state, dcon::nation_id nation);
template float nation_average_military_satisfaction_by_type<unit_consumption_type::reinforcement, dcon::navy_id>(const sys::state& state, dcon::nation_id nation);

template<concepts::military_unit unit_type>
float nation_average_military_satisfaction_by_type(const sys::state& state, dcon::nation_id nation) {

	float total_required = 0.0f;
	float total_fufilled = 0.0f;

	auto accumulate_required = [&](dcon::commodity_id, float amount) { total_required += amount;  };
	auto accumulate_fufilled = [&](dcon::commodity_id, float amount) { total_fufilled += amount;  };

	float national_penalty = [&]() {
		if constexpr(std::is_same_v<unit_type, dcon::navy_id>) {
			return military::get_over_naval_cap_penalty_modifier(state, nation);
		}
		else {
			return 1.0f;
		}
	}();
	nations::nation_for_each_unit_by_type<unit_type>(state, nation, [&](unit_type unit) {
		unit_get_last_required_goods_need<unit_consumption_type::supply>(state, unit, accumulate_required);
		unit_get_last_required_goods_need<unit_consumption_type::reinforcement>(state, unit, accumulate_required);
		unit_get_last_fufilled_goods_need<unit_consumption_type::supply>(state, unit, national_penalty, accumulate_fufilled);
		unit_get_last_fufilled_goods_need<unit_consumption_type::reinforcement>(state, unit, national_penalty, accumulate_fufilled);
	});

	return(total_required == 0.0f ? 1.0f : total_fufilled / total_required);

}
template float nation_average_military_satisfaction_by_type<dcon::army_id>(const sys::state& state, dcon::nation_id nation);
template float nation_average_military_satisfaction_by_type<dcon::navy_id>(const sys::state& state, dcon::nation_id nation);


float get_over_naval_cap_penalty_modifier(const sys::state& state, dcon::nation_id nation) {
	float oversize_amount =
		state.world.nation_get_naval_supply_points(nation) > 0
		? std::min(float(state.world.nation_get_used_naval_supply_points(nation)) / float(state.world.nation_get_naval_supply_points(nation)), 1.75f)
		: 1.75f;
	float over_size_penalty = oversize_amount > 1.0f ? 2.0f - oversize_amount : 1.0f;
	return over_size_penalty;
}


float get_land_org_regain_modifiers(const sys::state& state, dcon::regiment_id regiment) {
	auto army = state.world.regiment_get_army_from_army_membership(regiment);
	auto tech_nation = tech_nation_for_army(state, army);
	auto owner_nation = state.world.army_get_controller_from_army_control(army);
	auto black_flag = state.world.army_get_black_flag(army);

	auto leader = state.world.army_get_general_from_army_leadership(army);
	auto leader_per = get_leader_personality_wrapper(state, leader);
	auto leader_bg = get_leader_background_wrapper(state, leader);
	float morale_modifiers = state.world.nation_get_modifier_values(tech_nation, sys::national_mod_offsets::org_regain)
		+ state.world.leader_trait_get_morale(leader_per) + state.world.leader_trait_get_morale(leader_bg) + 1.0f
		+ (state.world.leader_get_prestige(leader) * state.defines.leader_prestige_to_morale_factor);
	return morale_modifiers * !black_flag; // Blackflagged units get no org regain

}

float get_naval_org_regain_modifiers(const sys::state& state, dcon::ship_id ship) {
	auto navy = state.world.ship_get_navy_from_navy_membership(ship);
	auto owner_nation = state.world.navy_get_controller_from_navy_control(navy);

	auto leader = state.world.navy_get_admiral_from_navy_leadership(navy);
	auto leader_per = get_leader_personality_wrapper(state, leader);
	auto leader_bg = get_leader_background_wrapper(state, leader);
	auto morale_modifiers = state.world.nation_get_modifier_values(owner_nation, sys::national_mod_offsets::org_regain)
		+ state.world.leader_trait_get_morale(leader_per) + state.world.leader_trait_get_morale(leader_bg) + 1.0f
		+ (state.world.leader_get_prestige(leader) * state.defines.leader_prestige_to_morale_factor);
	return morale_modifiers;

}


// supply_type: Do we assume we have full supply, or do we scale it based on current satisfaction?
// cap_rule: Do we want the uncapped org regain above max strength?
template<supply_estimation supply_type, organization_cap cap_rule>
float calculate_regiment_org_regain(sys::state& state, dcon::regiment_id regiment, float supply_mods) {
	float supply_fufillment;

	if constexpr(supply_type == supply_estimation::based_on_satisfaction) {
		supply_fufillment = state.world.regiment_get_supply_satisfaction(regiment);
	}
	// full supply always
	else {
		supply_fufillment = 1.0f;
	}

	auto max_raw_org = unit_get_effective_default_org(state, regiment);
	float cur_org = state.world.regiment_get_org(regiment);
	auto current_raw_org = cur_org * max_raw_org;
	auto raw_org_gain = supply_fufillment * supply_mods / 5.0f;
	auto percentage_org_gain = raw_org_gain / max_raw_org;
	if constexpr(cap_rule == organization_cap::capped_at_max_org) {
		// US13AC7 Unfulfilled supply doesn't lower max org as it makes half the game unplayable
		// US13AC8 Unfilfilled supply doesn't prevent org regain as it makes half the game unplayable
		// US13AC6 Max organization of the regiment is 100% (1.0)
		float new_org = std::min(cur_org + percentage_org_gain, 1.0f);
		return new_org - cur_org;
	} else if constexpr(cap_rule == organization_cap::uncapped) {
		return percentage_org_gain;
	}
	else {
		static_assert(false, "Unknown enum");
	}

}

// supply_type: Do we assume we have full supply, or do we scale it based on current satisfaction?
// cap_rule: Do we want the uncapped org regain above max org?
template<supply_estimation supply_type, organization_cap cap_rule>
float calculate_regiment_org_regain(sys::state& state, dcon::regiment_id regiment) {
	auto mods = get_land_org_regain_modifiers(state, regiment);
	return calculate_regiment_org_regain<supply_type, cap_rule>(state, regiment, mods);

}

// supply_type: Do we assume we have full supply, or do we scale it based on current satisfaction?
// cap_rule: Do we want the uncapped org regain above max org?
template<supply_estimation supply_type, organization_cap cap_rule>
float calculate_ship_org_regain(sys::state& state, dcon::ship_id ship, float supply_mods) {
	float supply_fufillment;

	if constexpr(supply_type == supply_estimation::based_on_satisfaction) {
		supply_fufillment = state.world.ship_get_supply_satisfaction(ship);
	}
	// full supply always
	else {
		supply_fufillment = 1.0f;
	}

	auto max_raw_org = unit_get_effective_default_org(state, ship);
	float cur_org = state.world.ship_get_org(ship);
	auto current_raw_org = cur_org * max_raw_org;
	auto raw_org_gain = supply_fufillment * supply_mods / 5.0f;
	auto percentage_org_gain = raw_org_gain / max_raw_org;
	if constexpr(cap_rule == organization_cap::capped_at_max_org) {
		// US13AC7 Unfulfilled supply doesn't lower max org as it makes half the game unplayable
		// US13AC8 Unfilfilled supply doesn't prevent org regain as it makes half the game unplayable
		// US13AC6 Max organization of the regiment is 100% (1.0)
		float new_org = std::min(cur_org + percentage_org_gain, 1.0f);
		return new_org - cur_org;
	} else if constexpr(cap_rule == organization_cap::uncapped) {
		return percentage_org_gain;
	}
	else {
		static_assert(false, "Unknown enum");
	}

}

// supply_type: Do we assume we have full supply, or do we scale it based on current satisfaction?
// cap_rule: Do we want the uncapped org regain above max org?
template<supply_estimation supply_type, organization_cap cap_rule>
float calculate_ship_org_regain(sys::state& state, dcon::ship_id ship) {
	auto mods = get_naval_org_regain_modifiers(state, ship);
	return calculate_ship_org_regain<supply_type, cap_rule>(state, ship, mods);

}



void recover_land_org(sys::state& state) {
	/*
	- Units that are not on the frontline of a battle, and not embarked recover organization daily at: (national-organization-regeneration-modifier
	+ morale-from-tech + leader-morale-trait + 1) x the-unit's-supply-factor / 5 up to the maximum organization of 100%
	- Additionally, the prestige of the leader factors in morale as unit-morale
	+ (leader-prestige x defines:LEADER_PRESTIGE_TO_MORALE_FACTOR).
	- Similarly, unit-max-org + (leader-prestige x defines:LEADER_PRESTIGE_TO_MAX_ORG_FACTOR) allows for maximum org.
	*/
	state.world.for_each_regiment([&](dcon::regiment_id reg) {
		auto regiment = fatten(state.world, reg);
		auto org_regain = calculate_regiment_org_regain<supply_estimation::based_on_satisfaction, organization_cap::capped_at_max_org>(state, regiment);
		assert(std::isfinite(org_regain));
		regiment.set_org(regiment.get_org() + org_regain);
				
	});
			

}

void recover_naval_org(sys::state& state) {
	/*
	naval org works simiarly to land org above
	*/
	state.world.for_each_ship([&](dcon::ship_id shp) {
		auto ship = fatten(state.world, shp);
		auto org_regain = calculate_ship_org_regain<supply_estimation::based_on_satisfaction, organization_cap::capped_at_max_org>(state, ship);
		assert(std::isfinite(org_regain));
		ship.set_org(ship.get_org() + org_regain);

	});

}

// stops the unit movement completly and clears all other auxillary movement effects (arrival date, path etc)
void stop_army_movement(sys::state& state, dcon::army_id army) {
	assert(army);
	state.world.army_get_path(army).clear();
	state.world.army_set_arrival_time(army, sys::date{ });
	state.world.army_set_unused_travel_days(army, 0.0f);
}

// stops the unit movement completly and clears all other auxillary movement effects (arrival date, path etc)
void stop_navy_movement(sys::state& state, dcon::navy_id navy) {
	assert(navy);
	state.world.navy_get_path(navy).clear();
	state.world.navy_set_arrival_time(navy, sys::date{ });
	state.world.navy_set_unused_travel_days(navy, 0.0f);
}




// Just a wrapper for regiment_get_strength and ship_get_strength where unit is unknown
float unit_get_strength(sys::state& state, dcon::regiment_id regiment_id) {
	return state.world.regiment_get_strength(regiment_id);
}
// Just a wrapper for regiment_get_strength and ship_get_strength where unit is unknown
float unit_get_strength(sys::state& state, dcon::ship_id ship_id) {
	return state.world.ship_get_strength(ship_id);
}



/* === Army reinforcement === */

// calculates the raw amount of reinforcements one side of a battle can potentially receive every month, for display to the user
float calculate_battle_reinforcement(sys::state& state, dcon::land_battle_id b, bool attacker) {
	float total = 0;
	for(auto army : state.world.land_battle_get_army_battle_participation(b)) {
		bool battle_attacker = is_attacker_in_battle(state, army.get_army());
		if((battle_attacker && attacker) || (!battle_attacker && !attacker)) {
			for(auto reg : state.world.army_get_army_membership(army.get_army())) {
				total += estimate_reinforcement<military::interval_estimation::monthly, supply_estimation::based_on_satisfaction, reinforcement_cap::capped_at_max_strength>(state, reg.get_regiment()) * state.defines.pop_size_per_regiment;
			}
		}
	}
	return total;
}

void reinforce_regiments(sys::state& state) {
	/*
	A unit that is not retreating, not embarked, not in combat is reinforced (has its strength increased) by:
define:REINFORCE_SPEED x (technology-reinforcement-modifier + 1.0) x (2 if in owned province, 0.1 in an unowned port province, 1
in a controlled province, 0.5 if in a province adjacent to a province with a war ally, 0.25 in a hostile, unblockaded port,
and 0.1 in any other hostile province) x (national-reinforce-speed-modifier + 1) x army-supplies x (number of actual regiments /
max possible regiments (feels like a bug to me) or 0.5 if mobilized)
	*/

	for(auto regiment : state.world.in_regiment) {
		auto army = regiment.get_army_from_army_membership();
		auto in_nation = army.get_controller_from_army_control();
		//auto reinforcement = calculate_regiment_reinforcement<interval_estimation::monthly, supply_estimation::based_on_satisfaction, false>(state, regiment);
		auto reinforcement = std::min(regiment.get_total_pending_reinforcement(), 1.0f - regiment.get_strength()); // Clamp reinforcement to missing str
		assert(std::isfinite(reinforcement));
		assert(std::isfinite(regiment.get_strength()));
		regiment.set_strength(regiment.get_strength() + reinforcement);
		assert(regiment.get_strength() <= 1.0f);
		auto old_experience = regiment.get_experience();
		auto lost_xp = old_experience - (old_experience / (reinforcement / 3 + 1));
		adjust_regiment_experience(state, in_nation, regiment, -lost_xp);
		// Reset reinforcement buffer
		regiment.set_total_pending_reinforcement(regiment.get_total_pending_reinforcement() - reinforcement);
		assert(regiment.get_total_pending_reinforcement() >= 0.0f);
		
	}

}

/* === Navy reinforcement === */


void repair_ships(sys::state& state) {
	/*
	US18. A ship that is docked at a naval base is repaired (has its strength increase) by:
maximum-strength x (technology-repair-rate + provincial-modifier-to-repair-rate + 1) x (national-reinforce-speed-modifier + 1) x navy-supplies x DEFINE:REINFORCE_SPEED

	Each repair tick is distributed to be once per day. This is changed from vanilla where it is combined to tick once per month
	*/
	for(auto ship : state.world.in_ship) {
		auto navy = ship.get_navy_from_navy_membership();
		auto in_nation = navy.get_controller_from_navy_control();
		auto reinforcement = estimate_reinforcement<interval_estimation::daily, supply_estimation::based_on_satisfaction, reinforcement_cap::capped_at_max_strength>(state, ship);
		assert(std::isfinite(reinforcement));
		assert(std::isfinite(ship.get_strength()));
		ship.set_strength(ship.get_strength() + reinforcement);
		assert(ship.get_strength() <= 1.0f);
		auto old_experience = ship.get_experience();
		auto lost_xp = old_experience - (old_experience / (reinforcement / 3 + 1));
		adjust_ship_experience(state, in_nation, ship, -lost_xp);

	}
}
float get_national_supply_cost_modifiers(const sys::state& state, dcon::nation_id nation) {
	return state.world.nation_get_modifier_values(nation, sys::national_mod_offsets::supply_consumption);
}

float get_strength_supply_cost_modifier(const sys::state& state, dcon::nation_id owner, dcon::regiment_id regiment) {
	return state.world.regiment_get_strength(regiment);
}
float get_strength_supply_cost_modifier(const sys::state& state, dcon::nation_id owner, dcon::ship_id ship) {
	return state.world.ship_get_strength(ship);
}
float get_unit_tech_supply_cost_modifiers(const sys::state& state, dcon::nation_id owner, dcon::unit_type_id unit_type) {
	auto unit_supply_cost_mod = state.world.nation_get_unit_stats(owner, unit_type).supply_consumption;
	return unit_supply_cost_mod;
}

float get_supply_cost_modifiers(const sys::state& state, dcon::ship_id ship) {
	auto navy = state.world.ship_get_navy_from_navy_membership(ship);
	auto nation = state.world.navy_get_controller_from_navy_control(navy);
	auto type = state.world.ship_get_type(ship);
	float national_mod = get_national_supply_cost_modifiers(state, nation);
	float str_mod = get_strength_supply_cost_modifier(state, nation, ship);
	float unit_tech_mod = get_unit_tech_supply_cost_modifiers(state, nation, type);
	return std::max(national_mod + unit_tech_mod, 0.01f) * str_mod;
}

float get_supply_cost_modifiers(const sys::state& state, dcon::regiment_id regiment) {
	auto army = state.world.regiment_get_army_from_army_membership(regiment);
	bool black_flag = state.world.army_get_black_flag(army);
	auto nation = state.world.army_get_controller_from_army_control(army);
	auto type = state.world.regiment_get_type(regiment);
	float national_mod = get_national_supply_cost_modifiers(state, nation);
	float str_mod = get_strength_supply_cost_modifier(state, nation, regiment);
	float unit_tech_mod = get_unit_tech_supply_cost_modifiers(state, nation, type);
	return std::max(national_mod + unit_tech_mod, 0.01f) * str_mod * !black_flag; // blackflagged units can not receive supply
}


float get_national_reinforcement_modifiers(const sys::state& state, dcon::nation_id nation) {
	auto combined = state.defines.reinforce_speed * (1.0f + state.world.nation_get_modifier_values(nation, sys::national_mod_offsets::reinforce_speed)) * (1.0f + state.world.nation_get_modifier_values(nation, sys::national_mod_offsets::reinforce_rate));
	return combined;
}


float get_land_reinforcement_modifiers(const sys::state& state, dcon::army_id army) {
	auto nation = state.world.army_get_controller_from_army_control(army);
	bool blackflagged = state.world.army_get_black_flag(army);
	// No reinforcements if blackflagged
	auto combined = get_national_reinforcement_modifiers(state, nation) * !blackflagged;

	assert(std::isfinite(combined));
	return combined;

}

float get_naval_reinforcement_modifiers(const sys::state& state, dcon::navy_id navy) {
	auto nation = state.world.navy_get_controller_from_navy_control(navy);

	auto location = state.world.navy_get_location_from_navy_location(navy);
	auto naval_base_lvl = state.world.province_get_building_level(location, uint8_t(economy::province_building_type::naval_base));
	// Can't repair while moving or not being at a naval base
	if(state.world.navy_get_arrival_time(navy) || naval_base_lvl < 1) {
		return 0.0f;
	}
	auto repair_mod = state.world.province_get_modifier_values(location, sys::provincial_mod_offsets::local_repair) + 1.0f;
	auto main_mods = get_national_reinforcement_modifiers(state, nation);

	assert(std::isfinite(main_mods));
	return main_mods * repair_mod;

}


/* === Mobilization === */
void start_mobilization(sys::state& state, dcon::nation_id n) {
	if(state.world.nation_get_is_mobilized(n))
		return;

	state.world.nation_set_is_mobilized(n, true);
	/*
	At most, national-mobilization-impact-modifier x (define:MIN_MOBILIZE_LIMIT v nation's-number-of-regiments regiments may be
	created by mobilization).
	*/
	auto real_regs = std::max(int32_t(state.world.nation_get_active_regiments(n)), int32_t(state.defines.min_mobilize_limit));
	state.world.nation_set_mobilization_remaining(n,
			uint16_t(real_regs * state.world.nation_get_modifier_values(n, sys::national_mod_offsets::mobilization_impact)));

	auto schedule_array = state.world.nation_get_mobilization_schedule(n);
	schedule_array.clear();

	for(auto pr : state.world.nation_get_province_ownership(n)) {
		if(pr.get_province().get_is_colonial())
			continue;
		if(pr.get_province().get_nation_from_province_control() != n)
			continue;
		if(mobilized_regiments_possible_from_province(state, pr.get_province()) <= 0)
			continue;

		schedule_array.push_back(mobilization_order{ sys::date{}, pr.get_province().id });
	}

	std::sort(schedule_array.begin(), schedule_array.end(),
			[&, cap = state.world.nation_get_capital(n)](mobilization_order const& a, mobilization_order const& b) {
				auto a_dist = province::direct_distance(state, a.where, cap);
				auto b_dist = province::direct_distance(state, b.where, cap);
				if(a_dist != b_dist)
					return a_dist > b_dist;
				return a.where.value < b.where.value;
			});

	int32_t delay = 0;

	for(uint32_t count = schedule_array.size(); count-- > 0;) {
		/*
		Province by province, mobilization advances by define:MOBILIZATION_SPEED_BASE x (1 + define:MOBILIZATION_SPEED_RAILS_MULT x
		average-railroad-level-in-state / 5) until it reaches 1
		*/
		auto province_speed = state.defines.mobilization_speed_base *
			float(1.0f + state.defines.mobilization_speed_rails_mult *
											 (state.world.province_get_building_level(schedule_array[count].where, uint8_t(economy::province_building_type::railroad))) / 5.0f);
		auto days = std::max(1, int32_t(1.0f / province_speed));
		delay += days;
		schedule_array[count].when = state.current_date + delay;
	}

	/*
	Mobilizing increases crisis tension by define:CRISIS_TEMPERATURE_ON_MOBILIZE
	*/
	if(state.current_crisis_state == sys::crisis_state::heating_up) {
		for(auto& par : state.crisis_participants) {
			if(!par.id)
				break;
			if(par.id == n)
				state.crisis_temperature += state.defines.crisis_temperature_on_mobilize;
		}
	}

	notification::post(state, notification::message{ [n = n](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_mobilize_start_1", text::variable_type::x, n);
		},
		"msg_mobilize_start_title",
		n, dcon::nation_id{}, dcon::nation_id{},
		sys::message_base_type::mobilization_start,
		dcon::province_id{ }
	});
}
void end_mobilization(sys::state& state, dcon::nation_id n) {
	if(!state.world.nation_get_is_mobilized(n))
		return;

	state.world.nation_set_is_mobilized(n, false);
	state.world.nation_set_mobilization_remaining(n, 0);
	auto schedule_array = state.world.nation_get_mobilization_schedule(n);
	schedule_array.clear();

	std::vector<dcon::regiment_id> mobs_to_be_deleted;
	for(auto ar : state.world.nation_get_army_control(n)) {
		for(auto rg : ar.get_army().get_army_membership()) {
			auto pop = rg.get_regiment().get_pop_from_regiment_source();
			if(!pop || pop.get_poptype() != state.culture_definitions.soldiers) {
				mobs_to_be_deleted.push_back(rg.get_regiment().id);
			}
		}
	}
	for(auto regiment : mobs_to_be_deleted) {
		delete_regiment_safe_wrapper(state, regiment);
	}

	notification::post(state, notification::message{ [n = n](sys::state& state, text::layout_base& contents) {
			text::add_line(state, contents, "msg_mobilize_end_1", text::variable_type::x, n);
		},
		"msg_mobilize_end_title",
		n, dcon::nation_id{}, dcon::nation_id{},
		sys::message_base_type::mobilization_end,
		dcon::province_id{ }
	});
}
void advance_mobilizations(sys::state& state) {
	for(auto n : state.world.in_nation) {
		auto& to_mobilize = n.get_mobilization_remaining();
		if(to_mobilize > 0) {
			auto schedule = n.get_mobilization_schedule();
			auto s_size = schedule.size();
			if(s_size > 0) {
				auto back = schedule[s_size - 1];
				if(state.current_date == back.when) {
					schedule.pop_back();
					auto mob_infantry = military::get_best_infantry(state, n);

					// mobilize the province

					if(state.world.province_get_nation_from_province_control(back.where) ==
						state.world.province_get_nation_from_province_ownership(back.where)) { // only if un occupied
						/*
						In those provinces, mobilized regiments come from non-soldier, non-slave, poor-strata pops with a culture that is
						either the primary culture of the nation or an accepted culture.
						*/
						for(auto pop : state.world.province_get_pop_location(back.where)) {
							if(pop_eligible_for_mobilization(state, pop.get_pop())) {
								/*
								The number of regiments these pops can provide is determined by pop-size x mobilization-size /
								define:POP_SIZE_PER_REGIMENT.
								*/
								auto available = int32_t(pop.get_pop().get_size() * mobilization_size(state, n) / state.defines.pop_size_per_regiment);
								if(available > 0) {

									bool army_is_new = false;

									auto a = [&]() {
										for(auto ar : state.world.province_get_army_location(back.where)) {
											if(ar.get_army().get_controller_from_army_control() == n)
												return ar.get_army().id;
										}
										auto new_army = fatten(state.world, state.world.create_army());
										new_army.set_controller_from_army_control(n);
										new_army.set_is_ai_controlled(n.get_mobilized_is_ai_controlled()); //toggle

										army_is_new = true;
										return new_army.id;
										}();

									while(available > 0 && to_mobilize > 0 && mob_infantry) {
										auto new_reg = military::create_new_regiment(state, dcon::nation_id{}, mob_infantry);
										state.world.regiment_set_org(new_reg, 0.1f);
										state.world.regiment_set_experience(new_reg, std::clamp(state.world.nation_get_modifier_values(n, sys::national_mod_offsets::land_unit_start_experience), 0.f, 1.f));
										state.world.try_create_army_membership(new_reg, a);
										auto p = pop.get_pop();
										assert(p);
										state.world.try_create_regiment_source(new_reg, p);

										--available;
										n.set_mobilization_remaining(uint16_t(n.get_mobilization_remaining() - 1));
									}
									if(army_is_new) {
										military::army_arrives_in_province(state, a, back.where, military::crossing_type::none, dcon::land_battle_id{});
										military::move_land_to_merge(state, n, a, back.where, dcon::province_id{});
									}
								}
							}

							if(to_mobilize == 0)
								break;
						}
					}
				}
			} else {
				n.set_mobilization_remaining(uint16_t(0));
			}
		}
	}
}

bool is_battle_retreatable(sys::state& state, dcon::naval_battle_id battle, retreat_type retreat_type) {
	// only manual battle retreat requires the distance from center line to match
	if(retreat_type == retreat_type::manual) {
		return state.world.naval_battle_get_avg_distance_from_center_line(battle) <= required_avg_dist_to_center_for_retreat(state);
	}
	else {
		return true;
	}
}
bool is_battle_retreatable(sys::state& state, dcon::land_battle_id battle) {
	return (state.world.land_battle_get_start_date(battle) + days_before_retreat < state.current_date);
}

bool state_claimed_in_war(sys::state& state, dcon::war_id w, dcon::nation_id from, dcon::nation_id target, dcon::state_definition_id cb_state) {
	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if(wg.get_wargoal().get_target_nation() == target) {
			if(auto bits = wg.get_wargoal().get_type().get_type_bits(); (bits & (cb_flag::po_transfer_provinces | cb_flag::po_demand_state)) != 0) {
				if((bits & cb_flag::all_allowed_states) != 0) {
					auto state_filter = wg.get_wargoal().get_type().get_allowed_states();

					if((bits & cb_flag::po_transfer_provinces) != 0) {
						auto holder = state.world.national_identity_get_nation_from_identity_holder(wg.get_wargoal().get_associated_tag());

						if(state_filter) {
							for(auto si : state.world.nation_get_state_ownership(target)) {
								if(si.get_state().get_definition() == cb_state && trigger::evaluate(state, state_filter, trigger::to_generic(si.get_state().id), trigger::to_generic(from), trigger::to_generic(holder))) {
									return true;
								}
							}
						}
					} else if((bits & cb_flag::po_demand_state) != 0) {

						if(state_filter) {
							for(auto si : state.world.nation_get_state_ownership(target)) {
								if(si.get_state().get_definition() == cb_state && trigger::evaluate(state, state_filter, trigger::to_generic(si.get_state().id), trigger::to_generic(from), trigger::to_generic(from))) {
									return true;
								}
							}
						}
					}
				} else {
					if(wg.get_wargoal().get_associated_state() == cb_state)
						return true;
				}
			}
			if((wg.get_wargoal().get_type().get_type_bits() & cb_flag::po_annex) != 0) {
				return true;
			}
		}
	}

	return false;
}

bool war_goal_would_be_duplicate(sys::state& state, dcon::nation_id source, dcon::war_id w, dcon::nation_id target, dcon::cb_type_id cb_type, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation) {
	// handle case of invalid war gracefully to simplify some logic
	if(!w) {
		return false;
	}

	if(cb_state) { // ensure that the state will not be annexed, transferred, or liberated
		if(state_claimed_in_war(state, w, source, target, cb_state))
			return true;
	}

	// ensure no exact duplicate
	for(auto wg : state.world.war_get_wargoals_attached(w)) {
		if(wg.get_wargoal().get_type() == cb_type && wg.get_wargoal().get_associated_state() == cb_state && wg.get_wargoal().get_associated_tag() == cb_tag && wg.get_wargoal().get_secondary_nation() == cb_secondary_nation && wg.get_wargoal().get_target_nation() == target) {
			return true;
		}
	}

	// annexing a state... but we already added for annexing the whole nation
	if((state.world.cb_type_get_type_bits(cb_type) & cb_flag::po_demand_state) != 0) {
		for(auto wg : state.world.war_get_wargoals_attached(w)) {
			if((wg.get_wargoal().get_type().get_type_bits() & cb_flag::po_annex) != 0 && wg.get_wargoal().get_target_nation() == target) {
				return true;
			}
		}
	}

	// if all applicable states: ensure that at least one state affected will not be transferred, annexed, or liberated
	auto bits = state.world.cb_type_get_type_bits(cb_type);
	if((bits & cb_flag::po_annex) != 0) {
		for(auto si : state.world.nation_get_state_ownership(target)) {
			if(!state_claimed_in_war(state, w, source, target, si.get_state().get_definition()))
				return false;
		}
		return true;
	}
	if((bits & cb_flag::all_allowed_states) != 0) {
		auto state_filter = state.world.cb_type_get_allowed_states(cb_type);
		if((bits & cb_flag::po_transfer_provinces) != 0) {
			auto target_tag = state.world.nation_get_identity_from_identity_holder(target);
			auto holder = state.world.national_identity_get_nation_from_identity_holder(cb_tag);

			if(state_filter) {
				for(auto si : state.world.nation_get_state_ownership(target)) {
					if(trigger::evaluate(state, state_filter, trigger::to_generic(si.get_state().id), trigger::to_generic(source), trigger::to_generic(holder))
						&& !state_claimed_in_war(state, w, source, target, si.get_state().get_definition())) {

						return false;
					}
				}
				return true;
			}
		} else if((bits & cb_flag::po_demand_state) != 0) {
			auto target_tag = state.world.nation_get_identity_from_identity_holder(target);

			if(state_filter) {
				for(auto si : state.world.nation_get_state_ownership(target)) {
					if(trigger::evaluate(state, state_filter, trigger::to_generic(si.get_state().id), trigger::to_generic(source), trigger::to_generic(source))
						&& !state_claimed_in_war(state, w, source, target, si.get_state().get_definition())) {

						return false;
					}
				}
				return true;
			}
		}
	}

	return false;
}

unit_priority get_effective_unit_supply_priority(const sys::state& state, dcon::army_id army, dcon::nation_id owner) {
	bool in_battle = bool(state.world.army_get_battle_from_army_battle_participation(army));
	bool high_prio_in_battle = state.world.nation_get_armies_have_supply_prio_in_battle(owner);
	unit_priority local_prio = state.world.army_get_supply_priority(army);
	return (in_battle && high_prio_in_battle ? unit_priority::high_priority : local_prio);
}
unit_priority get_effective_unit_supply_priority(const sys::state& state, dcon::navy_id navy, dcon::nation_id owner) {
	bool in_battle = bool(state.world.navy_get_battle_from_navy_battle_participation(navy));
	bool high_prio_in_battle = state.world.nation_get_navies_have_supply_prio_in_battle(owner);
	unit_priority local_prio = state.world.navy_get_supply_priority(navy);
	return (in_battle && high_prio_in_battle ? unit_priority::high_priority : local_prio);
}


void update_blackflag_status(sys::state& state) {
	if(state.military_definitions.pending_blackflag_update) {
		state.military_definitions.pending_blackflag_update = false;

		for(auto a : state.world.in_army) {
			if(a.get_controller_from_army_control() && !a.get_navy_from_army_transport() && !province::has_access_to_province(state, a.get_controller_from_army_control(), a.get_location_from_army_location())) {
				a.set_black_flag(true);
			} else {
				a.set_black_flag(false);
			}
		}
	}
}

bool rebel_army_in_province(sys::state& state, dcon::province_id p) {
	for(auto ar : state.world.province_get_army_location(p)) {
		if(ar.get_army().get_controller_from_army_rebel_control())
			return true;
	}
	return false;
}
dcon::province_id find_land_rally_pt(sys::state& state, dcon::nation_id by, dcon::province_id start) {
	float distance = 2.0f;
	dcon::province_id closest;
	auto region = state.world.province_get_connected_region_id(start);

	for(auto p : state.world.nation_get_province_ownership(by)) {
		if(!p.get_province().get_land_rally_point())
			continue;
		if(p.get_province().get_connected_region_id() != region)
			continue;
		if(p.get_province().get_nation_from_province_control() != by)
			continue;
		if(auto dist = province::sorting_distance(state, start, p.get_province()); !closest || dist < distance) {
			distance = dist;
			closest = p.get_province();
		}
	}

	return closest;
}
dcon::province_id find_naval_rally_pt(sys::state& state, dcon::nation_id by, dcon::province_id start) {
	float distance = 2.0f;
	dcon::province_id closest;

	for(auto p : state.world.nation_get_province_ownership(by)) {
		if(!p.get_province().get_naval_rally_point())
			continue;
		if(p.get_province().get_nation_from_province_control() != by)
			continue;
		if(auto dist = province::sorting_distance(state, start, p.get_province()); !closest || dist < distance) {
			distance = dist;
			closest = p.get_province();
		}
	}

	return closest;
}
void move_land_to_merge(sys::state& state, dcon::nation_id by, dcon::army_id a, dcon::province_id start, dcon::province_id dest) {
	if(state.world.nation_get_is_player_controlled(by) == false)
		return; // AI doesn't use rally points or templates
	if(!dest)
		dest = find_land_rally_pt(state, by, start);
	if(!dest || state.world.province_get_nation_from_province_control(dest) != by)
		return;
	if(state.world.army_get_battle_from_army_battle_participation(a))
		return;

	if(dest == start) { // merge in place
		for(auto ar : state.world.province_get_army_location(start)) {
			if(ar.get_army().get_controller_from_army_control() == by && ar.get_army() != a) {
				auto regs = state.world.army_get_army_membership(a);
				while(regs.begin() != regs.end()) {
					(*regs.begin()).set_army(ar.get_army());
				}
				return;
			}
		}
	} else {
		auto path = province::make_land_unit_path(state, start, dest, by, a);
		if(set_army_path(state, a, path, by)) {
			state.world.army_set_moving_to_merge(a, true);
		}
	}
}
void append_path(dcon::dcon_vv_fat_id<dcon::province_id> existing_path, std::span<const dcon::province_id, std::dynamic_extent> to_append) {
	auto append_size = uint32_t(to_append.size());
	auto old_size = existing_path.size();
	auto new_size = old_size + append_size;
	existing_path.resize(new_size);

	for(uint32_t i = old_size; i-- > 0; ) {
		existing_path.at(append_size + i) = existing_path.at(i);
	}
	for(uint32_t i = 0; i < append_size; ++i) {
		existing_path.at(i) = to_append[i];
	}
}

bool set_navy_path(sys::state& state, dcon::navy_id navy, std::span<const dcon::province_id, std::dynamic_extent> naval_path, bool override_path) {
	if(naval_path.size() > 0) {
		auto existing_path = state.world.navy_get_path(navy);
		auto old_first_prov = existing_path.size() > 0 ? existing_path.at(existing_path.size() - 1) : dcon::province_id{};
		if(override_path) {
			existing_path.clear();
			existing_path.load_range(naval_path.data(), naval_path.data() + naval_path.size());
		}
		else {
			append_path(existing_path, naval_path);
		
		}
		if(existing_path.at(existing_path.size() - 1) != old_first_prov) {
			auto arrival_info = military::arrival_time_to(state, navy, naval_path.back());
			state.world.navy_set_arrival_time(navy, arrival_info.arrival_time);
			state.world.navy_set_unused_travel_days(navy, arrival_info.unused_travel_days);
		}
		return true;
	} else {
		return false;
	}
}

template<ai_path_length path_length_to_use>
bool move_navy_ai(sys::state& state, dcon::navy_id navy, dcon::province_id destination, bool reset) {
	if(reset || state.world.navy_get_path(navy).size() == 0) {
		auto naval_path = province::make_naval_unit_path(state, state.world.navy_get_location_from_navy_location(navy), destination, state.world.navy_get_controller_from_navy_control(navy));
		if constexpr(path_length_to_use.length != 0) {
			while(naval_path.size() > path_length_to_use.length) {
				naval_path.erase(naval_path.begin());
			}

		}
		return set_navy_path(state, navy, naval_path, reset);
	} else {
		auto from_prov = state.world.navy_get_path(navy).at(0);
		auto naval_path = province::make_naval_unit_path(state, from_prov, destination, state.world.navy_get_controller_from_navy_control(navy));
		if constexpr(path_length_to_use.length != 0) {
			while(naval_path.size() > path_length_to_use.length) {
				naval_path.erase(naval_path.begin());
			}

		}
		return set_navy_path(state, navy, naval_path, reset);
	}

}

template bool move_navy_ai < ai_path_length{ 4 } > (sys::state& state, dcon::navy_id navy, dcon::province_id destination, bool reset);
template bool move_navy_ai < ai_path_length{ 0 } > (sys::state& state, dcon::navy_id navy, dcon::province_id destination, bool reset);


bool set_army_path(sys::state& state, dcon::army_id army, std::span<const dcon::province_id, std::dynamic_extent> army_path, dcon::nation_id nation_as, bool override_path) {
	if(army_path.size() > 0) {
		auto existing_path = state.world.army_get_path(army);
		auto old_first_prov = existing_path.size() > 0 ? existing_path.at(existing_path.size() - 1) : dcon::province_id{};
		if(override_path) {
			existing_path.clear();
			existing_path.load_range(army_path.data(), army_path.data() + army_path.size());
			
		}
		else {
			append_path(existing_path, army_path);
		}

		if(existing_path.at(existing_path.size() - 1) != old_first_prov) {
			auto arrival_data = military::arrival_time_to(state, army, army_path.back());
			state.world.army_set_arrival_time(army, arrival_data.arrival_time);
			state.world.army_set_unused_travel_days(army, arrival_data.unused_travel_days);
		}

		state.world.army_set_dig_in(army, 0);
		return true;
	} else {
		return false;
	}
}

// Extracted as a separate function for the AI to use instead of command (remove redundancy in AI code)
template<ai_path_length path_length_to_use>
bool move_army_ai(sys::state& state, dcon::army_id army, dcon::province_id destination, dcon::nation_id nation_as, bool reset) {
	bool blackflag = state.world.army_get_black_flag(army);

	// When AI takes over the nation (on tag swaps, players leaving or not joining on savegame load), AI armies can have leftover special orders
	if(!state.world.nation_get_is_player_controlled(nation_as)) {
		state.world.army_set_special_order(army, (uint8_t)military::special_army_order::none);
	}

	if(reset || state.world.army_get_path(army).size() == 0) {
		auto army_path = province::make_land_unit_path(state, state.world.army_get_location_from_army_location(army), destination, nation_as, army);
		if constexpr(path_length_to_use.length != 0) {
			while(army_path.size() > path_length_to_use.length) {
				army_path.erase(army_path.begin());
			}

		}
		return set_army_path(state, army, army_path, nation_as, reset);

	} else {
		auto from_prov = state.world.army_get_path(army).at(0);
		auto army_path = province::make_land_unit_path(state, from_prov, destination, nation_as, army);
		if constexpr(path_length_to_use.length != 0) {
			while(army_path.size() > path_length_to_use.length) {
				army_path.erase(army_path.begin());
			}
		}
		return set_army_path(state, army, army_path, nation_as, reset);
	}
}

template bool move_army_ai<ai_path_length{ 4 }>(sys::state& state, dcon::army_id army, dcon::province_id destination, dcon::nation_id nation_as, bool reset);
template bool move_army_ai < ai_path_length{ 0 } > (sys::state& state, dcon::army_id army, dcon::province_id destination, dcon::nation_id nation_as, bool reset);

void move_navy_to_merge(sys::state& state, dcon::nation_id by, dcon::navy_id a, dcon::province_id start, dcon::province_id dest) {
	if(state.world.nation_get_is_player_controlled(by) == false)
		return; // AI doesn't use rally points or templates
	if(!dest)
		dest = find_naval_rally_pt(state, by, start);
	if(!dest || state.world.province_get_nation_from_province_control(dest) != by)
		return;

	if(dest == start) { // merge in place
		for(auto ar : state.world.province_get_navy_location(start)) {
			if(ar.get_navy().get_controller_from_navy_control() == by && ar.get_navy() != a) {
				auto regs = state.world.navy_get_navy_membership(a);
				while(regs.begin() != regs.end()) {
					(*regs.begin()).set_navy(ar.get_navy());
				}
				return;
			}
		}
	} else {
		auto path = province::make_naval_unit_path(state, start, dest, state.world.navy_get_controller_from_navy_control(a));
		if(!path.empty()) {
			military::set_navy_path(state, a, path);
			state.world.navy_set_moving_to_merge(a, true);
		}
	}
}


float unit_get_strength(const sys::state& state, dcon::navy_id navy) {
	float total = 0.0f;
	for(auto r : state.world.navy_get_navy_membership(navy)) {
		auto ship = r.get_ship();
		total += ship.get_strength();
	}
	return total;
}


float unit_get_strength(const sys::state& state, dcon::army_id army) {
	float total = 0.0f;
	for(auto r : state.world.army_get_army_membership(army)) {
		auto reg = r.get_regiment();
		total += reg.get_strength();
	}
	return total;
}


bool pop_eligible_for_mobilization(sys::state& state, dcon::pop_id p) {
	auto const pop = dcon::fatten(state.world, p);
	return pop.get_poptype() != state.culture_definitions.soldiers
		&& pop.get_poptype() != state.culture_definitions.slaves
		&& pop.get_is_primary_or_accepted_culture()
		&& pop.get_poptype().get_strata() == uint8_t(culture::pop_strata::poor);
}
template<regiment_dmg_source damage_source>
void disband_regiment_w_pop_death(sys::state& state, dcon::regiment_id reg_id) {
	auto base_pop = state.world.regiment_get_pop_from_regiment_source(reg_id);
	auto army = state.world.regiment_get_army_from_army_membership(reg_id);
	auto controller = state.world.army_get_controller_from_army_control(army);
	if(controller) {
		// give war exhaustion for the losses
		auto& current_war_ex = state.world.nation_get_war_exhaustion(controller);
		float extra_war_ex = get_war_exhaustion_from_land_losses<damage_source>(state, state.world.regiment_get_strength(reg_id), controller);
		state.world.nation_set_war_exhaustion(controller, std::min(current_war_ex + extra_war_ex, state.world.nation_get_modifier_values(controller, sys::national_mod_offsets::max_war_exhaustion)));

	}
	// Only modify the pop if there is a pop connected to the regiment
	if(base_pop) {
		if(!controller) {
			// When a rebel regiment is destroyed, divide the militancy of the backing pop by define:REDUCTION_AFTER_DEFEAT.
			auto mil = pop_demographics::get_militancy(state, base_pop) / state.defines.reduction_after_defeat;
			pop_demographics::set_militancy(state, base_pop, mil);
		}
		demographics::reduce_pop_size_safe(state, base_pop, int32_t(state.world.regiment_get_strength(reg_id) * state.defines.pop_size_per_regiment * state.defines.soldier_to_pop_damage));
	} 
	
	military::delete_regiment_safe_wrapper(state, reg_id);
}



military::unit_priority increment_priority(military::unit_priority priority) {
	switch(priority) {
	case military::unit_priority::high_priority:
		return military::unit_priority::low_priority;
	case military::unit_priority::low_priority:
		return military::unit_priority::normal_priority;
	case military::unit_priority::normal_priority:
		return military::unit_priority::high_priority;
	default:
		return military::unit_priority::normal_priority;
	}
}
military::unit_priority decrement_priority(military::unit_priority priority) {
	switch(priority) {
	case military::unit_priority::high_priority:
		return military::unit_priority::normal_priority;
	case military::unit_priority::low_priority:
		return military::unit_priority::high_priority;
	case military::unit_priority::normal_priority:
		return military::unit_priority::low_priority;
	default:
		return military::unit_priority::normal_priority;
	}

}



template<command::actor Actor>
bool can_set_army_supply_priority(const sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority) {
	if constexpr(Actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
	}
	dcon::nation_id controller = unit_get_controller(state, army);
	if(controller != source) {
		return false;
	}
	if(priority > unit_priority::high_priority || priority < unit_priority::low_priority) {
		return false;
	}
	return true;
}
template bool can_set_army_supply_priority<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority);
template bool can_set_army_supply_priority<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority);

template<command::actor Actor>
void set_army_supply_priority(sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority) {
	state.world.army_set_supply_priority(army, priority);
}
template void set_army_supply_priority<command::actor::ai>(sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority);
template void set_army_supply_priority<command::actor::player>(sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority);

template<command::actor Actor>
bool can_set_navy_supply_priority(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority) {
	if constexpr(Actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
	}
	dcon::nation_id controller = unit_get_controller(state, navy);
	if(controller != source) {
		return false;
	}
	if(priority > unit_priority::high_priority || priority < unit_priority::low_priority) {
		return false;
	}
	return true;
}
template bool can_set_navy_supply_priority<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority);
template bool can_set_navy_supply_priority<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority);

template<command::actor Actor>
void set_navy_supply_priority(sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority) {
	state.world.navy_set_supply_priority(navy, priority);
}
template void set_navy_supply_priority<command::actor::ai>(sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority);
template void set_navy_supply_priority<command::actor::player>(sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority);


template<command::actor Actor>
bool can_split_navy(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split) {
	if constexpr(Actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
		if(!state.world.navy_is_valid(navy)) {
			return false;
		}
		// AI does not need to do this check as the ai won't pass invalid ships or ones which arent part of the navy
		for(auto ship_to_split : ships_to_split) {
			if(!state.world.ship_is_valid(ship_to_split) || state.world.ship_get_navy_from_navy_membership(ship_to_split) != navy) {
				return false;
			}
		}
	}
	auto embarked = state.world.navy_get_army_transport(navy);
	return military::get_effective_unit_commander(state, navy) == source && !state.world.navy_get_is_retreating(navy) &&
		!bool(state.world.navy_get_battle_from_navy_battle_participation(navy)) && embarked.begin() == embarked.end();
}
template bool can_split_navy<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split);
template bool can_split_navy<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split);


template<command::actor Actor>
void split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split, fixed_bool_t select_both_navies) {

	if(ships_to_split.size() > 0) {
		auto new_u = fatten(state.world, state.world.create_navy());
		new_u.set_controller_from_navy_control(state.world.navy_get_controller_from_navy_control(navy));
		new_u.set_outside_naval_range_since(state.world.navy_get_outside_naval_range_since(navy));

		for(auto t : ships_to_split) {
			state.world.ship_set_navy_from_navy_membership(t, new_u);
		}
		navy_arrives_in_province(state, new_u, state.world.navy_get_location_from_navy_location(navy));
		if constexpr(Actor == command::actor::player) {
			if(source == state.local_player_nation) {
				state.ui_state.invoke_on_ui_thread([](sys::state& state, ui::ui_function_argument arg) {
					auto navy = arg.navy_pair_w_bool.navy_1;
					auto new_u = arg.navy_pair_w_bool.navy_2;
					auto select_both_navies = arg.navy_pair_w_bool.boolean;
					if(state.is_selected(navy)) {
						// deselect old army if parameter requires
						if(!select_both_navies) {
							state.deselect(navy);
						}
						state.select(new_u);
					}
				}, ui::ui_function_argument{ .navy_pair_w_bool = {navy, new_u.id, select_both_navies  } });

			}
		}

		auto old_regs = state.world.navy_get_navy_membership(navy);
		if(old_regs.begin() == old_regs.end()) {
			state.world.leader_set_navy_from_navy_leadership(state.world.navy_get_admiral_from_navy_leadership(navy), new_u);
			if constexpr(Actor == command::actor::player) {
				if(source == state.local_player_nation) {
					state.ui_state.invoke_on_ui_thread([](sys::state& state, ui::ui_function_argument arg) {
						state.deselect(arg.navy);
					}, ui::ui_function_argument{ .navy = navy });

				}
			}
			military::cleanup_navy(state, navy);
			
		}
	}
}
template void split_navy<command::actor::ai>(sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split, fixed_bool_t select_both_navies);
template void split_navy<command::actor::player>(sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split, fixed_bool_t select_both_navies);


template<command::actor Actor>
bool can_split_army(const sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split) {
	if constexpr(Actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
		if(!state.world.army_is_valid(army)) {
			return false;
		}
		// AI does not need to do this check as the ai won't pass invalid regiments or ones which arent part of the army
		for(auto regiment_to_split : regiments_to_split) {
			if(!state.world.regiment_is_valid(regiment_to_split) || state.world.regiment_get_army_from_army_membership(regiment_to_split) != army) {
				return false;
			}
		}
	}
	return military::get_effective_unit_commander(state, army) == source && !state.world.army_get_is_retreating(army) && !state.world.army_get_navy_from_army_transport(army) &&
		!bool(state.world.army_get_battle_from_army_battle_participation(army));
}

template bool can_split_army<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split);
template bool can_split_army<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split);

template<command::actor Actor>
void split_army(sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split, fixed_bool_t select_both_armies) {

	if(regiments_to_split.size() > 0) {
		auto new_u = fatten(state.world, state.world.create_army());
		new_u.set_controller_from_army_control(state.world.army_get_controller_from_army_control(army));
		new_u.set_black_flag(state.world.army_get_black_flag(army));
		new_u.set_dig_in(state.world.army_get_dig_in(army));

		for(auto t : regiments_to_split) {
			state.world.regiment_set_army_from_army_membership(t, new_u);
		}
		army_arrives_in_province<apply_attrition_on_arrival::no>(state, new_u, state.world.army_get_location_from_army_location(army), crossing_type::none);
		if constexpr(Actor == command::actor::player) {
			if(source == state.local_player_nation) {
				state.ui_state.invoke_on_ui_thread([](sys::state& state, ui::ui_function_argument arg) {
					auto army = arg.army_pair_w_bool.army_1;
					auto new_u = arg.army_pair_w_bool.army_2;
					auto select_both_armies = arg.army_pair_w_bool.boolean;
					if(state.is_selected(army)) {
						// deselect old army if parameter requires
						if(!select_both_armies) {
							state.deselect(army);
						}
						state.select(new_u);
					}
				}, ui::ui_function_argument{ .army_pair_w_bool = { army, new_u.id, select_both_armies } });
			}
		}
		

		auto old_regs = state.world.army_get_army_membership(army);
		if(old_regs.begin() == old_regs.end()) {
			state.world.leader_set_army_from_army_leadership(state.world.army_get_general_from_army_leadership(army), new_u);
			if constexpr(Actor == command::actor::player) {
				if(source == state.local_player_nation) {
					state.ui_state.invoke_on_ui_thread([](sys::state& state, ui::ui_function_argument arg) {
						state.deselect(arg.army);
					}, ui::ui_function_argument{ .army = army });
				}
			}
			military::cleanup_army(state, army);
		}
	}
}
template void split_army<command::actor::ai>(sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split, fixed_bool_t select_both_armies);
template void split_army<command::actor::player>(sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split, fixed_bool_t select_both_armies);

template<command::actor Actor>
bool can_change_land_unit_type_army_checks(const sys::state& state, dcon::nation_id source, dcon::army_id army, dcon::unit_type_id new_type) {


	if constexpr(Actor == command::actor::ai) {
		if(!ai::unit_on_ai_control(state, army)) {
			return false;
		}
	}

	if(state.world.army_get_controller_from_army_control(army) != source || state.world.army_get_is_retreating(army) || state.world.army_get_navy_from_army_transport(army) ||
	bool(state.world.army_get_battle_from_army_battle_participation(army))) {
		return false;
	}


	return true;
}
template bool can_change_land_unit_type_army_checks<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::army_id army, dcon::unit_type_id new_type);
template bool can_change_land_unit_type_army_checks<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::army_id army, dcon::unit_type_id new_type);


template<command::actor Actor>
bool can_change_land_unit_type_regiment_checks(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type) {
	if(!new_type || size_t(new_type.index()) >= state.military_definitions.unit_base_definitions.size()) {
		return false;
	}

	auto const& ut = state.military_definitions.unit_base_definitions[new_type];

	auto cur_unit_type = state.world.regiment_get_type(regiment);
	if(cur_unit_type == new_type) {
		return false;
	}

	if(!ut.is_land) {
		return false; // Sea unit used for land
	}


	if(!ut.active && !state.world.nation_get_active_unit(source, new_type)) {
		return false; // Unit is not yet unlocked
	}

	if(!state.world.regiment_is_valid(regiment)) {
		return false;
	}
	return true;
}
template bool can_change_land_unit_type_regiment_checks<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type);
template bool can_change_land_unit_type_regiment_checks<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type);

template<command::actor Actor>
bool can_change_land_unit_type(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type) {
	if constexpr(Actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
	}
	if(!can_change_land_unit_type_regiment_checks<Actor>(state, source, regiment, new_type)) {
		return false;
	}
	auto army = state.world.regiment_get_army_from_army_membership(regiment);
	if(!can_change_land_unit_type_army_checks<Actor>(state, source, army, new_type)) {
		return false;
	}
	return true;
	
}

template bool can_change_land_unit_type<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type);
template bool can_change_land_unit_type<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type);

template<command::actor Actor>
bool can_change_naval_unit_type_navy_checks(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, dcon::unit_type_id new_type) {
	if constexpr(Actor == command::actor::ai) {
		if(!ai::unit_on_ai_control(state, navy)) {
			return false;
		}
	}
	auto const& ut = state.military_definitions.unit_base_definitions[new_type];
	auto embarked = state.world.navy_get_army_transport(navy);

	if(state.world.navy_get_controller_from_navy_control(navy) != source || state.world.navy_get_is_retreating(navy) || embarked.begin() != embarked.end() ||
	bool(state.world.navy_get_battle_from_navy_battle_participation(navy))) {
		return false;
	}
	if(ut.min_port_level) {
		auto fnid = dcon::fatten(state.world, navy);

		auto loc = fnid.get_location_from_navy_location();
		//Ship requires naval base level for construction but province location doesn't have one
		if(loc.get_building_level(uint8_t(economy::province_building_type::naval_base)) < ut.min_port_level) {
			return false;
		}
	}
	return true;
}
template bool can_change_naval_unit_type_navy_checks<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, dcon::unit_type_id new_type);
template bool can_change_naval_unit_type_navy_checks<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, dcon::unit_type_id new_type);


template<command::actor Actor>
bool can_change_naval_unit_type_ship_checks(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type) {
	if(!new_type || size_t(new_type.index()) >= state.military_definitions.unit_base_definitions.size()) {
		return false;
	}

	auto const& ut = state.military_definitions.unit_base_definitions[new_type];
	auto cur_unit_type = state.world.ship_get_type(ship);
	if(cur_unit_type == new_type) {
		return false;
	}
	if(ut.is_land) {
		return false; // Land unit used for sea
	}

	if(!ut.active && !state.world.nation_get_active_unit(source, new_type)) {
		return false; // Unit is not yet unlocked
	}


	if(!state.world.ship_is_valid(ship)) {
		return false;
	}



	if(ut.type == military::unit_type::big_ship) {
		auto shiptype = state.world.ship_get_type(ship);
		auto st = state.military_definitions.unit_base_definitions[shiptype];
		if(st.type != military::unit_type::big_ship) {
			return false; // Small ships can't become big ships
		}

	}

	return true;
}
template bool can_change_naval_unit_type_ship_checks<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type);
template bool can_change_naval_unit_type_ship_checks<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type);

template<command::actor Actor>
bool can_change_naval_unit_type(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type) {

	if constexpr(Actor == command::actor::player) {
		if(!state.current_scene.game_in_progress) {
			return false;
		}
	}
	if(!can_change_naval_unit_type_ship_checks<Actor>(state, source, ship, new_type)) {
		return false;
	}
	auto navy = state.world.ship_get_navy_from_navy_membership(ship);
	if(!can_change_naval_unit_type_navy_checks<Actor>(state, source, navy, new_type)) {
		return false;
	}

	return true;
}
template bool can_change_naval_unit_type<command::actor::ai>(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type);
template bool can_change_naval_unit_type<command::actor::player>(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type);

template<bool VALIDATE>
bool can_attack(sys::state& state, dcon::nation_id n) {
	// nations without land are not supported yet
	if(state.world.nation_get_owned_province_count(n) == 0)
		return assertive_identity<VALIDATE>(false);

	return true;
}
template bool can_attack<true>(sys::state& state, dcon::nation_id n);
template bool can_attack<false>(sys::state& state, dcon::nation_id n);


// used by both functions
// attempts to be cheap...
template<bool VALIDATE>
bool can_attack_internal(sys::state& state, dcon::nation_id n, dcon::nation_id target) {	
	if(target == n)
		return assertive_identity<VALIDATE>(false);

	// can't declare war on nations without land currently
	if(state.world.nation_get_owned_province_count(target) == 0)
		return assertive_identity<VALIDATE>(false);

	// no decs against allies
	if(nations::are_allied(state, n, target))
		return assertive_identity<VALIDATE>(false);

	// cannot declare war on your own sphereling
	if(state.world.nation_get_in_sphere_of(target) == n)
		return assertive_identity<VALIDATE>(false);

	// when declaring a war, alliances with the spherelord are also checked
	if(nations::would_war_conflict_with_sphere_leader<nations::war_initiation::declare_war>(state, n, target)) {
		return assertive_identity<VALIDATE>(false);
	}
	// You CAN attack with a truce. Its called a trucebreak!
	//if(military::has_truce_with(state, n, target))
	//	return assertive_identity<VALIDATE>(false);

	// subjects check
	auto overlord_source = state.world.overlord_get_ruler(state.world.nation_get_overlord_as_subject(n));
	if(overlord_source && overlord_source != target && state.defines.alice_allow_subjects_declare_wars == 0.0)
		return assertive_identity<VALIDATE>(false);

	// the most expensive check
	if(nations::has_units_inside_other_nation(state, n, target)) {
		return assertive_identity<VALIDATE>(false);
	}

	return true;
}
template bool can_attack_internal<true>(sys::state& state, dcon::nation_id n, dcon::nation_id target);
template bool can_attack_internal<false>(sys::state& state, dcon::nation_id n, dcon::nation_id target);


// cheaper version: some checks could be more strict to be less computationally expensive
template<bool VALIDATE>
bool can_attack_ai(sys::state& state, dcon::nation_id n, dcon::nation_id target) {
	// we don't allow attacking war allies or war enemies
	// for AI we do it in a cheaper way:
	// don't declare war when you have war allies
	if(state.world.nation_get_is_at_war(n))
		return assertive_identity<VALIDATE>(false);
	auto overlord = state.world.overlord_get_ruler(state.world.nation_get_overlord_as_subject(target));
	// we do not check can_attack(state, source) because it is checked during iteration over source
	// common checks, both for player and AI
	if(!can_attack_internal<VALIDATE>(state, n, target)) {
		return assertive_identity<VALIDATE>(false);
	}
	if(overlord) {
		if(!can_attack_internal<VALIDATE>(state, n, overlord)) {
			return assertive_identity<VALIDATE>(false);
		}
	}

	// check existence of cb
	if(!military::can_use_cb_against<VALIDATE>(state, n, target))
		return assertive_identity<VALIDATE>(false);

	return true;
}
template bool can_attack_ai<true>(sys::state& state, dcon::nation_id n, dcon::nation_id target);
template bool can_attack_ai<false>(sys::state& state, dcon::nation_id n, dcon::nation_id target);

// we can allow expensive logic there
template<bool VALIDATE>
bool can_attack_expensive_checks(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	if(military::are_on_same_side_in_common_war(state, source, target) || military::are_at_war(state, source, target))
		return assertive_identity<VALIDATE>(false);
	return true;
}
template bool can_attack_expensive_checks<true>(sys::state& state, dcon::nation_id source, dcon::nation_id target);
template bool can_attack_expensive_checks<false>(sys::state& state, dcon::nation_id source, dcon::nation_id target);

template<bool VALIDATE>
bool can_attack(sys::state& state, dcon::nation_id source, dcon::nation_id target) {
	auto overlord = state.world.overlord_get_ruler(state.world.nation_get_overlord_as_subject(target));

	if(!can_attack<VALIDATE>(state, source)) {
		return assertive_identity<VALIDATE>(false);
	}

	if(!can_attack_internal<VALIDATE>(state, source, target)) {
		return assertive_identity<VALIDATE>(false);
	}
	if(!can_attack_expensive_checks<VALIDATE>(state, source, target)) {
		return assertive_identity<VALIDATE>(false);
	}
	if(overlord) {
		if(!can_attack_internal<VALIDATE>(state, source, overlord)) {
			return assertive_identity<VALIDATE>(false);
		}
		if(!can_attack_expensive_checks<VALIDATE>(state, source, overlord)) {
			return assertive_identity<VALIDATE>(false);
		}
	}

	// anti player bias
	if(state.world.nation_get_is_player_controlled(source) && state.world.nation_get_diplomatic_points(source) < state.defines.declarewar_diplomatic_cost)
		return assertive_identity<VALIDATE>(false);

	// have to check only against target
	if(!military::can_use_cb_against<VALIDATE>(state, source, target))
		return assertive_identity<VALIDATE>(false);

	return true;
}
template bool can_attack<true>(sys::state& state, dcon::nation_id source, dcon::nation_id target);
template bool can_attack<false>(sys::state& state, dcon::nation_id source, dcon::nation_id target);

template<command::actor Actor>
void set_supply_priority_for_armies_in_battle(sys::state& state, dcon::nation_id nation, fixed_bool_t setting) {
	state.world.nation_set_armies_have_supply_prio_in_battle(nation, setting);
}
template void set_supply_priority_for_armies_in_battle<command::actor::player>(sys::state& state, dcon::nation_id nation, fixed_bool_t setting);
template void set_supply_priority_for_armies_in_battle<command::actor::ai>(sys::state& state, dcon::nation_id nation, fixed_bool_t setting);

template<command::actor Actor>
void set_supply_priority_for_navies_in_battle(sys::state& state, dcon::nation_id nation, fixed_bool_t setting) {
	state.world.nation_set_navies_have_supply_prio_in_battle(nation, setting);
}
template void set_supply_priority_for_navies_in_battle<command::actor::player>(sys::state& state, dcon::nation_id nation, fixed_bool_t setting);
template void set_supply_priority_for_navies_in_battle<command::actor::ai>(sys::state& state, dcon::nation_id nation, fixed_bool_t setting);

} // namespace military
