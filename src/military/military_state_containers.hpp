#pragma once

#include "dcon_generated_ids.hpp"
#include "container_types_dcon.hpp"
#include "container_types.hpp"
#include "military_constants.hpp"
#include <bitset>
#include <limits>

namespace military {

struct supply_values {
	float max_thoughput;
	float total_attrition;
	std::vector<dcon::province_id> supply_path;
	constexpr supply_values() {

	}
	constexpr supply_values(float _max_thoughput, float _total_attrition, std::vector<dcon::province_id>&& _supply_path) : max_thoughput(_max_thoughput), total_attrition(_total_attrition)
	{
		supply_path = std::move(_supply_path);
	}
};



struct unit_definition : public sys::unit_variable_stats {
	economy::commodity_set build_cost;
	economy::commodity_set supply_cost;

	int32_t colonial_points = 0;
	int32_t min_port_level = 0;
	int32_t supply_consumption_score = 0;

	int32_t icon = 0;
	int32_t naval_icon = 0;

	dcon::text_key name;

	bool is_land = true;
	bool capital = false;
	bool can_build_overseas = true;
	bool primary_culture = false;
	bool active = true;

	unit_type type = unit_type::infantry;
	uint16_t padding = 0;

	unit_definition() {
	}
};
static_assert(sizeof(unit_definition) ==
	sizeof(sys::unit_variable_stats)
	+ sizeof(unit_definition::build_cost)
	+ sizeof(unit_definition::supply_cost)
	+ sizeof(unit_definition::colonial_points)
	+ sizeof(unit_definition::min_port_level)
	+ sizeof(unit_definition::supply_consumption_score)
	+ sizeof(unit_definition::icon)
	+ sizeof(unit_definition::naval_icon)
	+ sizeof(unit_definition::name)
	+ sizeof(unit_definition::is_land)
	+ sizeof(unit_definition::capital)
	+ sizeof(unit_definition::can_build_overseas)
	+ sizeof(unit_definition::primary_culture)
	+ sizeof(unit_definition::active)
	+ sizeof(unit_definition::type)
	+ sizeof(unit_definition::padding));

// Derived construction preferences. These are local to the game state and
// excluded from both the scenario and save sections.
struct naval_preference_cache {
	using activation_set = std::bitset<std::numeric_limits<dcon::unit_type_id::value_base_t>::max()>;
	struct rating {
		dcon::unit_type_id id;
		unit_type category;
		float hull;
		int32_t supply;
		bool operator==(rating const&) const = default;
	};
	struct category {
		dcon::unit_type_id preferred;
		int32_t cheapest_unlocked_cost = std::numeric_limits<int32_t>::max();
	};
	struct national_choices {
		activation_set unlocked;
		category transports;
		category light_ships;
		category big_ships;
	};
	std::vector<rating> ratings;
	tagged_vector<national_choices, dcon::nation_id> nations;
};

struct global_military_state {
	naval_preference_cache naval_preferences;
	tagged_vector<unit_definition, dcon::unit_type_id> unit_base_definitions;

	dcon::leader_trait_id first_background_trait;

	bool great_wars_enabled = false;
	bool world_wars_enabled = false;

	dcon::unit_type_id base_army_unit;
	dcon::unit_type_id base_naval_unit;

	dcon::cb_type_id standard_civil_war;
	dcon::cb_type_id standard_great_war;

	dcon::cb_type_id standard_status_quo;

	dcon::cb_type_id liberate;
	dcon::cb_type_id uninstall_communist_gov;

	// CB type used to resolve crisis over colonizing the same state. Both parties have this WG.
	dcon::cb_type_id crisis_colony;
	/*
	CB type used to liberate a tag from the target in the liberation crisis.
	In vanilla - free_peoples.
	po_transfer_provinces = yes
	*/
	dcon::cb_type_id crisis_liberate;
	/* This type of a wargoal will be used for annex nation crises (restore order cb for example) */
	dcon::cb_type_id crisis_annex;

	dcon::unit_type_id irregular;
	//dcon::unit_type_id infantry;
	dcon::unit_type_id artillery;

	bool pending_blackflag_update = false;

};

}
