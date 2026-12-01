#include "system_state.hpp"
#include "ai_economy.hpp"
#include "ai_campaign_values.hpp"
#include "economy_stats.hpp"
#include "economy_production.hpp"
#include "economy_government.hpp"
#include "national_budget.hpp"
#include "construction.hpp"
#include "demographics.hpp"
#include "prng.hpp"
#include "math_fns.hpp"
#include "economy.hpp"
#include "economy_factory_view.hpp"
#include "province.hpp"
#include "money.hpp"
#include "advanced_province_buildings.hpp"
#include "economy_constants.hpp"
#include "logistics.hpp"
#include "nations_templates.hpp"
#include "military_templates.hpp"

namespace ai {

// extra amount of supplies for ai to spend on navy above the required threshold
constexpr float ai_navy_supply_extra_spending = 0.05f;

void update_factory_types_priority(sys::state& state) {
	concurrency::parallel_for(uint32_t(0), state.world.nation_size(), [&](uint32_t id) {
		dcon::nation_id n{ dcon::nation_id::value_base_t(id) };

		if(state.world.nation_get_owned_province_count(n) == 0) {
			// skip -- do not need experience
			return;
		}
		// private research

		std::vector<float> employment;
		employment.resize(state.world.factory_type_size());

		state.world.nation_for_each_province_ownership_as_nation(n, [&](dcon::province_ownership_id province_ownership) {
			auto province = state.world.province_ownership_get_province(province_ownership);
			auto sid = state.world.province_get_state_membership(province);
			auto market = state.world.state_instance_get_market_from_local_market(sid);
			state.world.province_for_each_factory_location_as_province(province, [&](auto location) {
				auto factory = state.world.factory_location_get_factory(location);
				auto type = state.world.factory_get_building_type(factory);
				employment[type.id.index()] +=
					state.world.factory_get_primary_employment(factory)
					* economy::factory_type_input_cost(
						state, n, market, type
					);
			});
		});

		state.world.for_each_factory_type([&](dcon::factory_type_id factory_type_id) {

			if(
				!state.world.nation_get_active_building(n, factory_type_id)
				&& !state.world.factory_type_get_is_available_from_start(factory_type_id)
			) {
				state.world.nation_set_factory_type_experience_priority_private(n, factory_type_id, 0.f);
				return;
			}

			// capitalists want to minimise costs related to current factories
			// so they choose factory types
			// according to:
			// 1) current amount of workers in factories of a given type
			// 2) costs of inputs

			auto costs = employment[factory_type_id.index()];
			state.world.nation_set_factory_type_experience_priority_private(n, factory_type_id, costs);
		});

		if(state.world.nation_get_is_player_controlled(n)) {
			// todo: if priorities are not set manually, set them in some way
			// skip -- do not need AI
			return;
		}
		// national research

		std::vector<float> supply;
		supply.resize(state.world.commodity_size());

		state.world.for_each_commodity([&](dcon::commodity_id cid) {
			supply[cid.index()] = economy::supply(state, n, cid);
			state.world.nation_set_production_directive(n, production_directives::to_key(state, cid), false);
		});

		state.world.for_each_factory_type([&](dcon::factory_type_id factory_type_id) {
			if(
				!state.world.nation_get_active_building(n, factory_type_id)
				&& !state.world.factory_type_get_is_available_from_start(factory_type_id)
			) {
				state.world.nation_set_factory_type_experience_priority_private(n, factory_type_id, 0.f);
				return;
			}

			// auto priority = 0.5f + float(rng::get_random(state, uint32_t(id) ^ uint32_t(factory_type_id)) & 0xFFFF) / float(0xFFFF);

			auto& inputs = state.world.factory_type_get_inputs(factory_type_id);

			auto min_effective_supply = std::numeric_limits<float>::infinity();
			for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
				auto input = inputs.commodity_type[i];
				if(input) {
					min_effective_supply = std::min(supply[input.index()] / inputs.commodity_amounts[i], min_effective_supply);
				} else {
					break;
				}
			}

			//check if there are "rivals" which would push you away from the industry
			auto output_c = state.world.factory_type_get_output(factory_type_id);
			auto local_price = economy::price_slow(state, n, output_c);
			auto rival_price = local_price * 2.f;
			for(auto adj : state.world.nation_get_nation_adjacency(n)) {
				auto other = adj.get_connected_nations(0) != n ? adj.get_connected_nations(0) : adj.get_connected_nations(1);
				rival_price = std::min(rival_price, economy::price_slow(state, other, output_c));
			}

			auto rival_modifier = (rival_price + 0.01f) / (local_price + 0.01f);

			// we want this modifier to be really strong
			rival_modifier = (rival_modifier * rival_modifier) * (rival_modifier * rival_modifier) * rival_modifier;

			state.world.nation_set_factory_type_experience_priority_national(n, factory_type_id, min_effective_supply * rival_modifier);
			if(economy::priority_multiplier(state, factory_type_id, n) < 0.9f) {
				state.world.nation_set_production_directive(n, production_directives::to_key(state, output_c), true);
			}
		});
	});
}

void filter_factories_disjunctive(
	sys::state& state,
	dcon::nation_id nid,
	dcon::market_id mid,
	dcon::province_id pid,
	bool pop_project,
	std::vector<dcon::factory_type_id>& desired_types,
	float filter_profitability,
	float filter_output_probability_to_buy,
	float filter_payback_time,
	float effective_profit
) {
	assert(desired_types.empty());

	auto n = dcon::fatten(state.world, nid);
	auto wage = state.world.province_get_labor_price(pid, economy::labor::basic_education) * 2.f;

	if(!desired_types.empty()) {
		return;
	}

	for(auto type : state.world.in_factory_type) {
		if(!state.world.nation_get_active_building(nid, type) && !type.get_is_available_from_start()) {
			continue;
		}
		// Is particular factory type allowed to be built in colony
		if(!economy::can_build_factory_type_in_colony(state, pid, type)) {
			continue;
		}

		auto estimated_probability_to_buy_output = economy::estimate_probability_to_buy_after_supply_increase(
			state,
			mid,
			state.world.factory_type_get_output(type),
			state.world.factory_type_get_output_amount(type) * 0.1f
		);
		bool output_is_in_demand = estimated_probability_to_buy_output < filter_output_probability_to_buy;

		float cost = economy::factory_type_build_cost(state, n, pid, type, pop_project) + 0.1f;
		// we add a probability to make a mistake:
		// if output is equal to 1, then we can underestimate it to be 0.75 or overestimate it to be equal to 1.25 at most
		// it provides a quite wide range of potential mistakes which makes the process a bit more interesting
		float output = economy::factory_type_output_cost(state, n, mid, type) * effective_profit * (1.f + std::remainder(rng::get_random(state, n.id.value * pid.value * type.id.value) / 100.f, 0.5f) - 0.25f);
		float input = economy::factory_type_input_cost(state, n, mid, type) + 0.1f;
		float profitability = (output - input - wage * type.get_base_workforce()) / input;
		float payback_time = cost / std::max(0.00001f, (output - input - wage * type.get_base_workforce()));

		if(
			output_is_in_demand
			|| profitability > filter_profitability
			|| payback_time < filter_payback_time
		) {
			desired_types.push_back(type.id);
		}
	}
}

void get_craved_factory_types(sys::state& state, dcon::nation_id nid, dcon::market_id mid, dcon::province_id pid, std::vector<dcon::factory_type_id>& desired_types, bool pop_project) {
	assert(desired_types.empty());
	assert(economy::can_build_factory_in_colony(state, pid)); // Do not call this function if building in state is impossible in principle

	auto const tax_eff = economy::tax_collection_rate(state, nid, pid);
	auto const rich_effect = (1.0f - tax_eff * float(state.world.nation_get_rich_tax(nid)) / 100.0f);

	return filter_factories_disjunctive(
		state, nid, mid, pid, pop_project, desired_types,
		2.f, 0.f, 40.f, rich_effect
	);
}


void get_desired_factory_types(sys::state& state, dcon::nation_id nid, dcon::market_id mid, dcon::province_id pid, std::vector<dcon::factory_type_id>& desired_types, bool pop_project) {
	assert(desired_types.empty());
	assert(economy::can_build_factory_in_colony(state, pid)); // Do not call this function if building in state is impossible in principle
	auto n = dcon::fatten(state.world, nid);
	auto m = dcon::fatten(state.world, mid);
	auto sid = m.get_zone_from_local_market();

	auto const tax_eff = economy::tax_collection_rate(state, nid, pid);
	auto const rich_effect = (1.0f - tax_eff * float(state.world.nation_get_rich_tax(n)) / 100.0f);

	return filter_factories_disjunctive(
		state, nid, mid, pid, pop_project, desired_types,
		0.3f, 0.5f, 365.f, rich_effect
	);
}

void retrieve_list_of_provinces_for_national_construction(sys::state& state, dcon::nation_id n, std::vector<dcon::province_id>& data) {
	for(auto p : state.world.nation_get_province_ownership(n)) {
		// Is building in colonies is impossible in principle: don't let these provinces slip into provinces list
		// However, we check if particular factory type is allowed to be built in colony we check later
		if(economy::can_build_factory_in_colony(state, p.get_province().get_state_membership().get_capital())) {
			data.push_back(p.get_province());
		}
	}
	std::sort(data.begin(), data.end(), [&](auto a, auto b) {
		auto apop = state.world.province_get_demographics(a, demographics::total);
		auto bpop = state.world.province_get_demographics(b, demographics::total);
		auto acontrol = state.world.province_get_control_ratio(a);
		auto bcontrol = state.world.province_get_control_ratio(b);
		if(apop * acontrol != bpop * bcontrol)
			return apop * acontrol > bpop * bcontrol;
		else
			return a.index() < b.index();
	});
}

bool province_has_available_workers(sys::state& state, dcon::province_id p) {
	return state.world.province_get_labor_expected_probability_to_sell(p, economy::labor::no_education) <= 0.95f;
}

bool province_has_workers(sys::state& state, dcon::province_id p) {
	return state.world.province_get_labor_supply(p, economy::labor::no_education) > 5000.f;
}

bool can_build(sys::state& state, dcon::province_id p, dcon::factory_type_id ftid) {
	if(state.world.factory_type_get_is_coastal(ftid) && !state.world.province_get_port_to(p))
		return false;

	// check if there is already a construction like this
	for(auto fc : state.world.province_get_factory_construction(p)) {
		if(fc.get_type() == ftid)
			return false;
	}

	return true;
}

bool factory_can_be_upgraded(sys::state& state, dcon::nation_id n, dcon::province_id p, dcon::factory_type_id ftid) {
	return economy::do_resource_potentials_allow_upgrade(state, n, p, ftid);
}

bool have_available_slots(sys::state& state, dcon::nation_id n, dcon::province_id p, dcon::factory_type_id ftid) {
	auto num_factories = economy::province_factory_count(state, p);
	auto urbanisation = state.world.province_get_advanced_province_building_max_private_size(p, advanced_province_buildings::list::local_cities_and_towns);

	return
		num_factories < int32_t(state.defines.factories_per_state * urbanisation / economy::factories_per_state_required_city_size)
		&& economy::do_resource_potentials_allow_construction(state, n, p, ftid);
}

dcon::factory_id retrieve_existing_factory(sys::state& state, dcon::province_id p, dcon::factory_type_id ftid) {
	for(auto fac : state.world.province_get_factory_location(p)) {
		auto type = fac.get_factory().get_building_type();
		if(ftid == type) {
			return fac.get_factory().id;
		}
	}
	return dcon::factory_id{ };
}

inline bool upgrade_is_desired(sys::state& state, dcon::factory_id fac) {
	return economy::factory_total_employment_score(state, fac) > 0.9f && state.world.factory_get_size(fac) > 5000.f;
}

inline void new_national_construction(sys::state& state, dcon::nation_id n, dcon::province_id p, dcon::factory_type_id ftid) {
	auto new_up = fatten(state.world, state.world.force_create_factory_construction(p, n));
	new_up.set_is_pop_project(false);
	new_up.set_is_upgrade(false);
	new_up.set_type(ftid);
	const auto& base_cost = state.world.factory_type_get_construction_costs(ftid);
}

inline void new_national_upgrade(sys::state& state, dcon::nation_id n, dcon::province_id p, dcon::factory_type_id ftid) {
	auto new_up = fatten(state.world, state.world.force_create_factory_construction(p, n));
	new_up.set_is_pop_project(false);
	new_up.set_is_upgrade(true);
	new_up.set_type(ftid);
	const auto& base_cost = state.world.factory_type_get_construction_costs(ftid);
}

void build_or_upgrade_desired_factories(
	sys::state& state,
	dcon::nation_id n,
	std::vector<dcon::province_id>& province_priority,
	float budget, float& expenses_accumulator,
	float filter_profitability,
	float filter_output_demand_satisfaction,
	float filter_payback_time
) {
	float days_prepaid = 0.5f;
	static std::vector<dcon::factory_type_id> craved_types;

	for(auto p : province_priority) {
		auto sid = state.world.province_get_state_membership(p);
		auto market = state.world.state_instance_get_market_from_local_market(sid);

		if(budget - expenses_accumulator <= 0.f)
			return;

		craved_types.clear();
		filter_factories_disjunctive(
			state, n, market, p, false, craved_types,
			filter_profitability, filter_output_demand_satisfaction, filter_payback_time, 1.f
		);

		if(craved_types.empty()) {
			continue; // no craved factories
		}
		if(!province_has_workers(state, p)) { 
			continue; // no labor at all
		}

		auto type_selection = craved_types[rng::get_random(state, uint32_t(n.index() + int32_t(budget))) % craved_types.size()];
		assert(type_selection);

		if(!can_build(state, p, type_selection))
			continue;

		auto present_factory = retrieve_existing_factory(state, p, type_selection);
		auto time = state.world.factory_type_get_construction_time(type_selection);
		auto expected_item_cost = economy::factory_type_build_cost(state, n, p, type_selection, false) / time * days_prepaid;
		if(budget - expenses_accumulator - expected_item_cost <= 0.f)
			continue;

		if(present_factory) {
			if(!upgrade_is_desired(state, present_factory)) {
				continue;
			}
			if(factory_can_be_upgraded(state, n, p, type_selection)) {
				new_national_upgrade(state, n, p, type_selection);
				expenses_accumulator += expected_item_cost;
			}
			continue;
		} else {
			// else -- try to build -- must have room

			if(have_available_slots(state, n, p, type_selection)) {
				new_national_construction(state, n, p, type_selection);
				expenses_accumulator += expected_item_cost;
				continue;
			} else {
				// TODO: try to delete a factory here
			}
		}
	}
}

void update_ai_econ_construction(sys::state& state) {
	constexpr float days_prepaid = 0.5f;

	constexpr float insanely_good_profitability = 20.f;
	constexpr float insanely_good_demand_supply_disbalance = 0.1f;
	constexpr float insanely_good_payback_time = 20.f;

	constexpr float good_profitability = 0.5f;
	constexpr float good_demand_supply_disbalance = 0.8f;
	constexpr float good_payback_time = 365.f * 4.f;

	for(auto n : state.world.in_nation) {
		// skip over: non ais, dead nations, and nations that aren't making money
		if(n.get_owned_province_count() == 0 || !n.get_is_civilized())
			continue;

		if(n.get_is_player_controlled()) {
			// to handle the logic of player building automation later
			continue;
		}

		/*
		if(n.get_spending_level() < 1.0f || n.get_last_treasury() >= n.get_stockpiles(economy::money))
			continue;
		*/

		// treasury is out budget
		float treasury = n.get_treasury();
		//Note for later parallelization: This function may read from markets which the nation do not own (but does control)!
		float estimated_construction_costs = economy::estimate_construction_stockpile_spending_after_refund(state, n, std::max(treasury, 1'000'000'000'000.f));

		//if our army is too small, ignore buildings:
		if(calculate_desired_army_size(state, n) * 0.4f > n.get_active_regiments())
			continue;

		float budget = treasury * (float)state.world.nation_get_construction_spending(n) / 100.f - estimated_construction_costs * 0.7f;
		float additional_expenses = 0.f;
		
		auto rules = n.get_combined_issue_rules();
		// Try to build to expand the economy even without a positive budget (since spendings are scaled down)
		if(budget < 0.f && state.world.nation_get_construction_spending(n) >= 1.0f) {
			continue;
		}

		if((rules & issue_rule::expand_factory) != 0 || (rules & issue_rule::build_factory) != 0) {
			// prepare a list of states
			static std::vector<dcon::province_id> ordered_provinces;
			ordered_provinces.clear();
			retrieve_list_of_provinces_for_national_construction(state, n, ordered_provinces);

			// try to build insanely good factories
			if((rules & issue_rule::build_factory) != 0) { // -- i.e. if building is possible
				build_or_upgrade_desired_factories(
					state, n, ordered_provinces, budget, additional_expenses,
					insanely_good_profitability, insanely_good_demand_supply_disbalance, insanely_good_payback_time
				);
			}

			// try to upgrade factories
			if((rules & issue_rule::expand_factory) != 0) { // can upgrade
				for(auto pid : ordered_provinces) {

					auto sid = state.world.province_get_state_membership(pid);
					auto market = state.world.state_instance_get_market_from_local_market(sid);

					if(budget - additional_expenses <= 0.f)
						break;

					for(auto fac : state.world.province_get_factory_location(pid)) {
						auto type = fac.get_factory().get_building_type();


						auto unprofitable = fac.get_factory().get_unprofitable();

						if(!unprofitable && economy::factory_total_employment_score(state, fac.get_factory()) >= 0.9f) {
							// test if factory is already upgrading
							auto ug_in_progress = false;
							for(auto c : state.world.province_get_factory_construction(pid)) {
								if(c.get_type() == type) {
									ug_in_progress = true;
									break;
								}
							}

							auto expected_item_cost = 0.f;
							auto& costs = state.world.factory_type_get_construction_costs(type);
							auto& time = state.world.factory_type_get_construction_time(type);
							for(uint32_t i = 0; i < costs.set_size; ++i) {
								if(costs.commodity_type[i]) {
									expected_item_cost +=
										costs.commodity_amounts[i]
										* state.world.market_get_price(market, costs.commodity_type[i])
										/ float(time)
										* days_prepaid;
								} else {
									break;
								}
							}

							if(budget - additional_expenses - expected_item_cost <= 0.f)
								continue;

							if(!ug_in_progress && economy::do_resource_potentials_allow_upgrade(state, n, pid, type) && upgrade_is_desired(state, fac.get_factory())) {
								new_national_upgrade(state, n, pid, type);
								additional_expenses += expected_item_cost;
							}
						}
					}
				}
			}

			// try to build good factories
			if((rules & issue_rule::build_factory) != 0) { // -- i.e. if building is possible
				build_or_upgrade_desired_factories(
					state, n, ordered_provinces, budget, additional_expenses,
					good_profitability, good_demand_supply_disbalance, good_payback_time
				);
			}
		} // END  if((rules & issue_rule::expand_factory) != 0 || (rules & issue_rule::build_factory) != 0)

		// AI has smarter desired army size, this check stops economic devt.
		//if(0.9f * n.get_recruitable_regiments() > n.get_active_regiments())
		//	continue;

		static std::vector<dcon::province_id> project_provs;
		project_provs.clear();

		// try naval bases
		if(budget - additional_expenses >= 0.f) {
			project_provs.clear();
			for(auto o : n.get_province_ownership()) {
				if(!o.get_province().get_is_coast())
					continue;
				if(n != o.get_province().get_nation_from_province_control())
					continue;

				if(military::province_is_under_siege(state, o.get_province()))
					continue;
				if(o.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)) == 0 && o.get_province().get_state_membership().get_naval_base_is_taken())
					continue;

				int32_t current_lvl = o.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base));
				int32_t max_local_lvl = n.get_max_building_level(uint8_t(economy::province_building_type::naval_base));
				int32_t min_build = int32_t(o.get_province().get_modifier_values(sys::provincial_mod_offsets::min_build_naval_base));

				if(max_local_lvl - current_lvl - min_build <= 0)
					continue;

				if(!province::has_naval_base_being_built(state, o.get_province())) {
					project_provs.push_back(o.get_province().id);
				}
			}

			auto cap = n.get_capital();
			std::sort(project_provs.begin(), project_provs.end(), [&](dcon::province_id a, dcon::province_id b) {
				auto a_dist = province::sorting_distance(state, a, cap);
				auto b_dist = province::sorting_distance(state, b, cap);
				if(a_dist != b_dist)
					return a_dist < b_dist;
				else
					return a.index() < b.index();
			});
			if(!project_provs.empty()) {
				auto si = state.world.province_get_state_membership(project_provs[0]);
				auto market = state.world.state_instance_get_market_from_local_market(si);

				// avoid overbuilding!

				auto expected_item_cost = 0.f;
				auto& costs = state.economy_definitions.building_definitions[int32_t(economy::province_building_type::naval_base)].cost;
				auto& time = state.economy_definitions.building_definitions[int32_t(economy::province_building_type::naval_base)].time;
				for(uint32_t i = 0; i < costs.set_size; ++i) {
					if(costs.commodity_type[i]) {
						expected_item_cost +=
							costs.commodity_amounts[i]
							* state.world.market_get_price(market, costs.commodity_type[i])
							/ float(time)
							* days_prepaid;
					} else {
						break;
					}
				}

				if(budget - additional_expenses - expected_item_cost <= 0.f)
					continue;

				if(si)
					si.set_naval_base_is_taken(true);
				auto new_rr = fatten(state.world, state.world.force_create_province_building_construction(project_provs[0], n));
				new_rr.set_is_pop_project(false);
				new_rr.set_type(uint8_t(economy::province_building_type::naval_base));
				additional_expenses += expected_item_cost;
			}
		}

		// try railroads
		const struct {
			bool buildable;
			economy::province_building_type type;
			dcon::provincial_modifier_value mod;
		} econ_buildable[3] = {
			{ (rules & issue_rule::build_railway) != 0, economy::province_building_type::railroad, sys::provincial_mod_offsets::min_build_railroad },
			{ (rules & issue_rule::build_bank) != 0 && state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::bank)].defined, economy::province_building_type::bank, sys::provincial_mod_offsets::min_build_bank },
			{ (rules & issue_rule::build_university) != 0 && state.economy_definitions.building_definitions[uint32_t(economy::province_building_type::university)].defined, economy::province_building_type::university, sys::provincial_mod_offsets::min_build_university }
		};
		for(auto i = 0; i < 3; i++) {
			if(econ_buildable[i].buildable && budget - additional_expenses > 0) {
				project_provs.clear();
				for(auto o : n.get_province_ownership()) {
					if(n != o.get_province().get_nation_from_province_control())
						continue;
					if(military::province_is_under_siege(state, o.get_province()))
						continue;
					int32_t current_lvl = state.world.province_get_building_level(o.get_province(), uint8_t(econ_buildable[i].type));
					int32_t max_local_lvl = state.world.nation_get_max_building_level(n, uint8_t(econ_buildable[i].type));
					int32_t min_build = int32_t(state.world.province_get_modifier_values(o.get_province(), econ_buildable[i].mod));
					if(max_local_lvl - current_lvl - min_build <= 0)
						continue;
					if(!province::has_province_building_being_built(state, o.get_province(), econ_buildable[i].type)) {
						project_provs.push_back(o.get_province().id);
					}
				}
				auto cap = n.get_capital();
				std::sort(project_provs.begin(), project_provs.end(), [&](dcon::province_id a, dcon::province_id b) {
					auto a_dist = province::sorting_distance(state, a, cap);
					auto b_dist = province::sorting_distance(state, b, cap);
					if(a_dist != b_dist)
						return a_dist < b_dist;
					else
						return a.index() < b.index();
				});
				for(uint32_t j = 0; j < project_provs.size() && budget - additional_expenses > 0; ++j) {
					auto sid = state.world.province_get_state_membership(project_provs[j]);
					auto market = state.world.state_instance_get_market_from_local_market(sid);

					// avoid overbuilding!

					auto expected_item_cost = 0.f;
					auto& costs = state.economy_definitions.building_definitions[uint8_t(econ_buildable[i].type)].cost;
					auto& time = state.economy_definitions.building_definitions[uint8_t(econ_buildable[i].type)].time;
					for(uint32_t k = 0; k < costs.set_size; ++k) {
						if(costs.commodity_type[k]) {
							expected_item_cost +=
								costs.commodity_amounts[k]
								* state.world.market_get_price(market, costs.commodity_type[k])
								/ float(time)
								* days_prepaid;
						} else {
							break;
						}
					}

					if(budget - additional_expenses - expected_item_cost <= 0.f)
						continue;

					auto new_proj = fatten(state.world, state.world.force_create_province_building_construction(project_provs[j], n));
					new_proj.set_is_pop_project(false);
					new_proj.set_type(uint8_t(econ_buildable[i].type));
					additional_expenses += expected_item_cost;
				}
			}
		}

		// AI has smarter desired army size, this check stops economic devt.
		//if(0.95f * n.get_recruitable_regiments() > n.get_active_regiments())
		//	continue;

		// try forts
		if(budget - additional_expenses > 0.f) {
			project_provs.clear();

			for(auto o : n.get_province_ownership()) {
				if(n != o.get_province().get_nation_from_province_control())
					continue;

				if(military::province_is_under_siege(state, o.get_province()))
					continue;

				int32_t current_lvl = state.world.province_get_building_level(o.get_province(), uint8_t(economy::province_building_type::fort));
				int32_t max_local_lvl = state.world.nation_get_max_building_level(n, uint8_t(economy::province_building_type::fort));
				int32_t min_build = int32_t(state.world.province_get_modifier_values(o.get_province(), sys::provincial_mod_offsets::min_build_fort));

				if(max_local_lvl - current_lvl - min_build <= 0)
					continue;

				if(!province::has_fort_being_built(state, o.get_province())) {
					project_provs.push_back(o.get_province().id);
				}
			}

			auto cap = n.get_capital();
			std::sort(project_provs.begin(), project_provs.end(), [&](dcon::province_id a, dcon::province_id b) {
				auto a_dist = province::sorting_distance(state, a, cap);
				auto b_dist = province::sorting_distance(state, b, cap);
				if(a_dist != b_dist)
					return a_dist < b_dist;
				else
					return a.index() < b.index();
			});

			for(uint32_t i = 0; i < project_provs.size() && budget - additional_expenses > 0.f; ++i) {

				auto sid = state.world.province_get_state_membership(project_provs[i]);
				auto market = state.world.state_instance_get_market_from_local_market(sid.id);

				// avoid overbuilding!

				auto expected_item_cost = 0.f;
				auto& costs = state.economy_definitions.building_definitions[uint8_t(economy::province_building_type::fort)].cost;
				auto& time = state.economy_definitions.building_definitions[uint8_t(economy::province_building_type::fort)].time;
				for(uint32_t k = 0; k < costs.set_size; ++k) {
					if(costs.commodity_type[k]) {
						expected_item_cost +=
							costs.commodity_amounts[k]
							* state.world.market_get_price(market, costs.commodity_type[k])
							* days_prepaid
							* 100000.f;
						// forts are very bad investment and demand volatile goods,
						// so build them if AI is really rich and has no idea where how to spend money
					} else {
						break;
					}
				}

				if(budget - additional_expenses - expected_item_cost <= 0.f)
					continue;

				auto new_rr = fatten(state.world, state.world.force_create_province_building_construction(project_provs[i], n));
				new_rr.set_is_pop_project(false);
				new_rr.set_type(uint8_t(economy::province_building_type::fort));
				additional_expenses += expected_item_cost;
			}
		}
	}
}

// Will try to stockpile up to thsis amount of days of the daily army/navy consumption
constexpr uint32_t days_of_reserve_military_goods = 365 * 3;

void update_stockpile_targets(sys::state& state) {
	// This buffer should be unused at this time
	auto set_army_navy_consumption = [&](auto nation, dcon::unit_supply_and_build_commodity_id com_id, auto val) {
		state.world.nation_set_unit_supply_and_build_commodity_float_buffer_1(nation, com_id, val);
	};
	auto get_army_navy_consumption = [&](auto nation, dcon::unit_supply_and_build_commodity_id com_id) {
		return state.world.nation_get_unit_supply_and_build_commodity_float_buffer_1(nation, com_id);
	};
	nations::parallel_for_each_existing_nation(state, [&](dcon::nation_id nid) {
		if(state.world.nation_get_is_player_controlled(nid)) {
			return;
		}
		auto accumulate = [&](dcon::commodity_id base_com_id, float amount) {
			auto com_id = state.world.commodity_get_unit_supply_and_build_commodity(base_com_id);
			assert(com_id);
			set_army_navy_consumption(nid, com_id, get_army_navy_consumption(nid, com_id) + amount);
		};
		state.world.for_each_unit_supply_and_build_commodity([&](dcon::unit_supply_and_build_commodity_id id) { set_army_navy_consumption(nid, id, 0.0f);  });
		for(auto a : state.world.nation_get_army_control(nid)) {
			for(auto r : a.get_army().get_army_membership()) {
				military::accumulate_subunit_daily_goods_requirements<military::unit_consumption_type::supply>(state, nid, r.get_regiment().id, accumulate);
				military::accumulate_subunit_daily_goods_requirements<military::unit_consumption_type::reinforcement>(state, nid, r.get_regiment().id, accumulate);
			}
		}
		for(auto a : state.world.nation_get_navy_control(nid)) {
			for(auto r : a.get_navy().get_navy_membership()) {
				military::accumulate_subunit_daily_goods_requirements<military::unit_consumption_type::supply>(state, nid, r.get_ship().id, accumulate);
				military::accumulate_subunit_daily_goods_requirements<military::unit_consumption_type::reinforcement>(state, nid, r.get_ship().id, accumulate);
			}
		}
		state.world.for_each_unit_supply_and_build_commodity([&](dcon::unit_supply_and_build_commodity_id com_id) {
			auto base_com_id = economy::unit_commodity_get_base_commodity(state, com_id);
			float expected_consume = get_army_navy_consumption(nid, com_id);
			state.world.nation_set_stockpile_targets(nid, base_com_id, expected_consume * days_of_reserve_military_goods);
		});
	});
}

void update_budget(sys::state& state, bool presim) {
	concurrency::parallel_for(uint32_t(0), state.world.nation_size(), [&](uint32_t i) {
		dcon::nation_id nid{ dcon::nation_id::value_base_t(i) };
		auto n = fatten(state.world, nid);
		if(n.get_is_player_controlled() || n.get_owned_province_count() == 0)
			return;

		// current stockpiles roughly correspond to current income
		// and calculation of actual prediction is insanely expensive
		float base_income = n.get_treasury();

		// they don't have to add up to 1.f
		// the reason they are there is to slow down AI spendings,
		// make them more or less balanced
		// and stabilize economy faster
		// not to allow it to hoard money

		float land_budget_ratio = 0.1f;
		float sea_budget_ratio = 0.1f;
		float land_supply_consumption = 0.1f;
		float land_reinf_consumption = 0.4f;
		// consume as much as is required to avoid attrition, plus abit of extra slack
		float naval_supply_consumption =  std::min(state.defines.naval_low_supply_damage_supply_status + ai_navy_supply_extra_spending, 1.0f);;
		float naval_reinf_consumption = 0.4f;

		float education_budget_ratio = 0.15f;
		float investments_budget_ratio = 0.15f;
		float soldiers_budget_ratio = 0.1f;
		float construction_budget_ratio = 0.45f;
		float stockpile_budget_ratio = 0.1f;
		float overseas_maintenance_budget_ratio = 0.10f;

		if (presim) {
			// set military supply sliders high in presim to simulate demand for military goods
			land_budget_ratio = 0.3f;
			sea_budget_ratio = 0.3f;
		}
		else if(n.get_is_at_war()) {
			land_budget_ratio *= 3.0f;
			sea_budget_ratio *= 3.0f;
			education_budget_ratio *= 0.75f;
			overseas_maintenance_budget_ratio *= 0.15f;
			stockpile_budget_ratio *= 0.4f; // stockpile less cos we are spending more on military for use immediately

			land_supply_consumption *= 9.0f;
			land_reinf_consumption *= 2.0f;
			naval_supply_consumption *= 6.0f;
			naval_reinf_consumption *= 2.0f;


		} else if(n.get_ai_is_threatened()) {
			land_budget_ratio *= 1.5f;
			sea_budget_ratio *= 1.5f;
			overseas_maintenance_budget_ratio *= 0.75f;
			stockpile_budget_ratio *= 1.2f; // stockpile abit more cos we are threatened

			land_supply_consumption *= 3.0f;
			land_reinf_consumption *= 1.5f;
			naval_supply_consumption *= 1.5f;
			naval_reinf_consumption *= 1.5f;
			
		}
		else if(future_rebels_in_nation(state, n) > 0) {

			land_budget_ratio *= 1.4f;

			land_supply_consumption *= 2.5f;
			land_reinf_consumption *= 2.5f;
		}
		else {
			// spend some money on stockpiling important goods in peacetime
			stockpile_budget_ratio *= 1.1f;
		}

		float soldiers_budget = soldiers_budget_ratio * base_income;
		float overseas_budget = overseas_maintenance_budget_ratio * base_income;

		float max_soldiers_budget = 1.f + economy::national_budget::estimate_pop_payouts_by_income_type(state, n, culture::income_type::military);
		float max_overseas_budget = 1.f + economy::estimate_overseas_penalty_spending_before_refund(state, n);

		// If State can build factories - why subsidize capitalists
		// answer: because nation has different priorities
		// and investments of capitalists are easy way
		// to build consumer-oriented industry
		// without writing additional layer of logic for national ai
		auto rules = n.get_combined_issue_rules();
		if(n.get_is_civilized()) {
			if((rules & issue_rule::build_factory) == 0) {
				n.set_domestic_investment_spending(int8_t(investments_budget_ratio * 100.f));
			} else {
				n.set_domestic_investment_spending(int8_t(investments_budget_ratio * 50.f));
			}
		} else {
			n.set_domestic_investment_spending(int8_t(0));
		}

		float soldiers_max_ratio = 100.f * soldiers_budget / max_soldiers_budget;
		soldiers_max_ratio = std::clamp(soldiers_max_ratio, 0.f, 100.f);

		float overseas_max_ratio = std::clamp(100.f * overseas_budget / max_overseas_budget, 0.f, 100.f);

		n.set_tariffs_import(int8_t(10));
		n.set_tariffs_export(int8_t(10));

		float poor_militancy = (state.world.nation_get_demographics(n, demographics::poor_militancy) / std::max(1.0f, state.world.nation_get_demographics(n, demographics::poor_total))) / 10.f;
		float mid_militancy = (state.world.nation_get_demographics(n, demographics::middle_militancy) / std::max(1.0f, state.world.nation_get_demographics(n, demographics::middle_total))) / 10.f;
		float rich_militancy = (state.world.nation_get_demographics(n, demographics::rich_militancy) / std::max(1.0f, state.world.nation_get_demographics(n, demographics::rich_total))) / 10.f;

		// don't tax pops too much
		if((rules & issue_rule::expand_factory) != 0 || (rules & issue_rule::build_factory) != 0) {
			// Non-lf prioritize poor people
			int max_poor_tax = int(10.f + 25.f * (1.f - poor_militancy));
			int max_mid_tax = int(10.f + 35.f * (1.f - mid_militancy));
			int max_rich_tax = int(10.f + 50.f * (1.f - rich_militancy));
			int max_social = int(100.f * poor_militancy);

			// if we are not able to control capital, our taxes are not enough
			bool enough_tax = n.get_capital().get_control_ratio() > 0.95f;

			if(n.get_spending_level() < 1.0f || n.get_last_treasury() >= n.get_treasury() || !enough_tax) { // losing money
				n.set_social_spending(1);

				n.set_poor_tax(int8_t(std::clamp(n.get_poor_tax() + 2, 10, std::max(10, max_poor_tax))));
				n.set_middle_tax(int8_t(std::clamp(n.get_middle_tax() + 3, 10, std::max(10, max_mid_tax))));
				n.set_rich_tax(int8_t(std::clamp(n.get_rich_tax() + 5, 10, std::max(10, max_rich_tax))));
			} else if(n.get_last_treasury() < n.get_treasury()) { // gaining money
				n.set_social_spending(3);

				if(enough_tax) {
					n.set_poor_tax(int8_t(std::clamp(n.get_poor_tax() - 2, 10, std::max(10, max_poor_tax))));
					n.set_middle_tax(int8_t(std::clamp(n.get_middle_tax() - 3, 10, std::max(10, max_mid_tax))));
					n.set_rich_tax(int8_t(std::clamp(n.get_rich_tax() - 5, 10, std::max(10, max_rich_tax))));
				}
			}
		} else {
			int max_poor_tax = int(10.f + 30.f * (1.f - poor_militancy));
			int max_mid_tax = int(10.f + 30.f * (1.f - mid_militancy));
			int max_rich_tax = int(10.f + 10.f * (1.f - rich_militancy));
			int max_social = int(20.f * poor_militancy);

			// enough tax?
			bool enough_tax = n.get_capital().get_control_ratio() > 0.95f;

			// Laissez faire prioritize tax free capitalists
			if(n.get_spending_level() < 1.0f || n.get_last_treasury() >= n.get_treasury() || !enough_tax) { // losing money
				n.set_social_spending(int8_t(max_social / 2));

				n.set_poor_tax(int8_t(std::clamp(n.get_poor_tax() + 5, 10, std::max(10, max_poor_tax))));
				n.set_middle_tax(int8_t(std::clamp(n.get_middle_tax() + 3, 10, std::max(10, max_mid_tax))));
				n.set_rich_tax(int8_t(std::clamp(n.get_rich_tax() + 2, 10, std::max(10, max_rich_tax))));
			} else if(n.get_last_treasury() < n.get_treasury()) { // gaining money
				n.set_social_spending(int8_t(max_social));

				if(enough_tax) {
					n.set_poor_tax(int8_t(std::clamp(n.get_poor_tax() - 5, 10, std::max(10, max_poor_tax))));
					n.set_middle_tax(int8_t(std::clamp(n.get_middle_tax() - 3, 10, std::max(10, max_mid_tax))));
					n.set_rich_tax(int8_t(std::clamp(n.get_rich_tax() - 2, 10, std::max(10, max_rich_tax))));
				}
			}
		}

		n.set_land_supply_consumption(int8_t(std::clamp(land_supply_consumption * 100.0f, float(logistics::army_supply_setting_min(state, n)), float(logistics::army_supply_setting_max(state, n)))));
		n.set_land_reinforcement_consumption(int8_t(std::clamp(land_reinf_consumption * 100.0f, float(logistics::army_reinforcement_setting_min(state, n)), float(logistics::army_reinforcement_setting_max(state, n)))));
		n.set_army_construction_consumption(int8_t(100));
		n.set_navy_construction_consumption(int8_t(100));
		n.set_factory_construction_consumption(int8_t(100));
		n.set_building_construction_consumption(int8_t(100));

		n.set_naval_supply_consumption(int8_t(std::clamp(naval_supply_consumption * 100.0f, float(logistics::navy_supply_setting_min(state, n)), float(logistics::navy_supply_setting_max(state, n)))));
		n.set_naval_reinforcement_consumption(int8_t(std::clamp(naval_reinf_consumption * 100.0f, float(logistics::navy_reinforcement_setting_min(state, n)), float(logistics::navy_reinforcement_setting_max(state, n)))));

		n.set_naval_spending(int8_t(sea_budget_ratio * 100.0f));
		n.set_land_spending(int8_t(land_budget_ratio * 100.0f));
		n.set_administrative_spending(15);
		n.set_subsidies_spending(3);
		n.set_education_spending(int8_t(education_budget_ratio * 100.f));
		n.set_construction_spending(int8_t(construction_budget_ratio * 100.f));
		n.set_stockpile_spending(int8_t(stockpile_budget_ratio * 100.f));

		n.set_military_spending(int8_t(soldiers_max_ratio));
		n.set_overseas_spending(int8_t(overseas_max_ratio));



		economy::bound_budget_settings(state, n);
	});
}

}
