#pragma once
#include <span>
#include "dcon_generated_ids.hpp"
#include "container_types_dcon.hpp"
#include "container_types.hpp"
#include "modifiers.hpp"
#include "military_constants.hpp"
#include "constants_dcon.hpp"
#include "commands_constants.hpp"
#include "concept_declarations.hpp"

namespace military {
namespace cb_flag {

inline constexpr uint32_t is_civil_war = 0x00000001;
inline constexpr uint32_t always = 0x00000002;
inline constexpr uint32_t is_triggered_only = 0x00000004;
inline constexpr uint32_t is_not_constructing_cb = 0x00000008;
inline constexpr uint32_t great_war_obligatory = 0x00000010;
inline constexpr uint32_t all_allowed_states = 0x00000020;
inline constexpr uint32_t not_in_crisis = 0x00000040;
inline constexpr uint32_t po_clear_union_sphere = 0x00000080;
inline constexpr uint32_t po_gunboat = 0x00000100;
inline constexpr uint32_t po_annex = 0x00000200;
inline constexpr uint32_t po_demand_state = 0x00000400;
inline constexpr uint32_t po_add_to_sphere = 0x00000800;
inline constexpr uint32_t po_disarmament = 0x00001000;
inline constexpr uint32_t po_reparations = 0x00002000;
inline constexpr uint32_t po_transfer_provinces = 0x00004000;
inline constexpr uint32_t po_remove_prestige = 0x00008000;
inline constexpr uint32_t po_make_puppet = 0x00010000;
inline constexpr uint32_t po_release_puppet = 0x00020000;
inline constexpr uint32_t po_status_quo = 0x00040000;
inline constexpr uint32_t po_install_communist_gov_type = 0x00080000;
inline constexpr uint32_t po_uninstall_communist_gov_type = 0x00100000;
inline constexpr uint32_t po_remove_cores = 0x00200000;
inline constexpr uint32_t po_colony = 0x00400000;
inline constexpr uint32_t po_destroy_forts = 0x00800000;
inline constexpr uint32_t po_destroy_naval_bases = 0x01000000;
inline constexpr uint32_t po_make_substate = 0x02000000;
inline constexpr uint32_t po_save_subjects = 0x04000000;
inline constexpr uint32_t po_unequal_treaty = 0x08000000;


} // namespace cb_flag




struct wg_summary {
	dcon::nation_id secondary_nation;
	dcon::national_identity_id wg_tag;
	dcon::state_definition_id state;
	dcon::cb_type_id cb;
};

struct naval_battle_report {
	float warscore_effect = 0.0f;
	float prestige_effect = 0.0f;

	uint16_t attacker_big_ships;
	uint16_t attacker_small_ships;
	uint16_t attacker_transport_ships;

	uint16_t attacker_big_losses;
	uint16_t attacker_small_losses;
	uint16_t attacker_transport_losses;

	uint16_t defender_big_ships;
	uint16_t defender_small_ships;
	uint16_t defender_transport_ships;

	uint16_t defender_big_losses;
	uint16_t defender_small_losses;
	uint16_t defender_transport_losses;

	dcon::leader_id attacking_admiral;
	dcon::leader_id defending_admiral;

	dcon::nation_id attacking_nation;
	dcon::nation_id defending_nation;

	dcon::province_id location;

	bool attacker_won;
	bool player_on_winning_side;
};

struct land_battle_report {
	float warscore_effect = 0.0f;
	float prestige_effect = 0.0f;

	float attacker_infantry;
	float attacker_cavalry;
	float attacker_support;

	float attacker_infantry_losses;
	float attacker_cavalry_losses;
	float attacker_support_losses;

	float defender_infantry;
	float defender_cavalry;
	float defender_support;

	float defender_infantry_losses;
	float defender_cavalry_losses;
	float defender_support_losses;

	dcon::leader_id attacking_general;
	dcon::leader_id defending_general;

	dcon::nation_id attacking_nation;
	dcon::nation_id defending_nation;

	dcon::province_id location;

	bool attacker_won;
	bool player_on_winning_side;
};

struct arrival_time_info {
	sys::date arrival_time;
	float unused_travel_days;
};
struct arrival_time_info_raw {
	int32_t travel_days;
	float unused_travel_days;
};


struct naval_range_display_data {
	dcon::province_id closest_port;
	float distance;
	sys::date timestamp;
};


struct ai_path_length {
	uint32_t length = 0;
	bool operator==(const ai_path_length& other) const = default;
	bool operator!=(const ai_path_length& other) const = default;

};


dcon::province_id unit_get_location(const sys::state& state, dcon::army_id unit);
dcon::province_id unit_get_location(const sys::state& state, dcon::navy_id unit);

dcon::internal::const_iterator_army_foreach_army_supply_route_as_army_generator unit_get_supply_routes(const sys::state& state, dcon::army_id unit);
dcon::internal::iterator_army_foreach_army_supply_route_as_army_generator unit_get_supply_routes(sys::state& state, dcon::army_id unit);
dcon::internal::const_iterator_navy_foreach_navy_supply_route_as_navy_generator unit_get_supply_routes(const sys::state& state, dcon::navy_id unit);
dcon::internal::iterator_navy_foreach_navy_supply_route_as_navy_generator unit_get_supply_routes(sys::state& state, dcon::navy_id unit);

dcon::internal::const_iterator_army_foreach_army_membership_as_army_generator unit_get_membership(const sys::state& state, dcon::army_id unit);
dcon::internal::iterator_army_foreach_army_membership_as_army_generator unit_get_membership(sys::state& state, dcon::army_id unit);
dcon::internal::const_iterator_navy_foreach_navy_membership_as_navy_generator unit_get_membership(const sys::state& state, dcon::navy_id unit);
dcon::internal::iterator_navy_foreach_navy_membership_as_navy_generator unit_get_membership(sys::state& state, dcon::navy_id unit);

dcon::army_id subunit_get_membership(const sys::state& state, dcon::regiment_id unit);
dcon::navy_id subunit_get_membership(const sys::state& state, dcon::ship_id unit);

dcon::nation_id unit_get_controller(const sys::state& state, dcon::army_id unit);
dcon::nation_id unit_get_controller(const sys::state& state, dcon::navy_id unit);

dcon::unit_type_id subunit_get_type(const sys::state& state, dcon::regiment_id subunit);
dcon::unit_type_id subunit_get_type(const sys::state& state, dcon::ship_id subunit);

template<concepts::military_subunit subunit_type>
float subunit_get_last_required_reinforcement_percent_base_cost(const sys::state& state, subunit_type unit);

float subunit_get_last_required_supply_percent_base_cost(const sys::state& state, dcon::regiment_id unit);
float subunit_get_last_required_supply_percent_base_cost(const sys::state& state, dcon::ship_id unit);

void subunit_set_last_required_reinforcement_percent_base_cost(sys::state& state, dcon::regiment_id unit, float val);
void subunit_set_last_required_reinforcement_percent_base_cost(sys::state& state, dcon::ship_id unit, float val);

float subunit_get_last_required_reinforcement_percent_base_cost(const sys::state& state, dcon::regiment_id unit);
float subunit_get_last_required_reinforcement_percent_base_cost(const sys::state& state, dcon::ship_id unit);

void subunit_set_last_required_supply_percent_base_cost(sys::state& state, dcon::regiment_id unit, float val);
void subunit_set_last_required_supply_percent_base_cost(sys::state& state, dcon::ship_id unit, float val);

template<unit_consumption_type consumption_type>
const economy::commodity_set& unit_type_get_base_commodity_costs(const sys::state& state, dcon::unit_type_id type);

//template<unit_consumption_type consumption_type>
//economy::commodity_set& unit_type_get_base_commodity_costs(sys::state& state, dcon::unit_type_id type);



crossing_type get_crossing_type(const sys::state& state, dcon::province_adjacency_id adj);
void reset_unit_stats(sys::state& state);
void apply_base_unit_stat_modifiers(sys::state& state);
void restore_unsaved_values(sys::state& state); // must run after determining connectivity

bool is_infantry_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given);
bool is_artillery_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given);
bool is_cavalry_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given);
bool is_transport_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given);
bool is_light_ship_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given);
bool is_big_ship_better(sys::state& state, dcon::nation_id n, dcon::unit_type_id best, dcon::unit_type_id given);

dcon::unit_type_id get_best_infantry(sys::state& state, dcon::nation_id n, bool primary_culture = false, bool evaluate_shortages = true);
dcon::unit_type_id get_best_artillery(sys::state& state, dcon::nation_id n, bool primary_culture = false, bool evaluate_shortages = true);
dcon::unit_type_id get_best_cavalry(sys::state& state, dcon::nation_id n, bool primary_culture = false, bool evaluate_shortages = true);
dcon::unit_type_id get_best_transport(sys::state& state, dcon::nation_id n, bool primary_culture = false, bool evaluate_shortages = true);
dcon::unit_type_id get_best_light_ship(sys::state& state, dcon::nation_id n, bool primary_culture = false, bool evaluate_shortages = true);
dcon::unit_type_id get_best_big_ship(sys::state& state, dcon::nation_id n, bool primary_culture = false, bool evaluate_shortages = true);

bool are_enemies(sys::state const& state, dcon::nation_id a, dcon::nation_id b);
bool are_at_war(sys::state const& state, dcon::nation_id a, dcon::nation_id b);
bool are_on_same_side_in_common_war(sys::state const& state, dcon::nation_id a, dcon::nation_id b);
bool are_in_common_war(sys::state const& state, dcon::nation_id a, dcon::nation_id b);
void remove_from_common_allied_wars(sys::state& state, dcon::nation_id a, dcon::nation_id b);
dcon::war_id find_war_between(sys::state const& state, dcon::nation_id a, dcon::nation_id b);
bool has_truce_with(sys::state& state, dcon::nation_id attacker, dcon::nation_id target);
sys::date truce_end_date(sys::state& state, dcon::nation_id attacker, dcon::nation_id target);
template <bool VALIDATE>
bool can_use_cb_against(sys::state& state, dcon::nation_id from, dcon::nation_id target);
bool leader_is_in_combat(sys::state& state, dcon::leader_id l);
dcon::leader_id make_new_leader(sys::state& state, dcon::nation_id n, bool is_general);
void kill_leader(sys::state& state, dcon::leader_id l);

void give_back_units(sys::state& state, dcon::nation_id target);

// tests whether joining the war would violate the constraint that you can't both be in a war with and
// fighting against the same nation or fighting against them twice
bool joining_war_does_not_violate_constraints(sys::state const& state, dcon::nation_id a, dcon::war_id w, bool as_attacker);

bool is_civil_war(sys::state const& state, dcon::war_id w);
bool standard_war_joining_is_possible(sys::state& state, dcon::war_id wfor, dcon::nation_id n, bool as_attacker);
bool joining_as_attacker_would_break_truce(sys::state& state, dcon::nation_id a, dcon::war_id w);
bool defenders_have_non_status_quo_wargoal(sys::state const& state, dcon::war_id w);
bool defenders_have_status_quo_wargoal(sys::state const& state, dcon::war_id w);
bool attackers_have_status_quo_wargoal(sys::state const& state, dcon::war_id w);
bool can_add_always_cb_to_war(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb, dcon::war_id w);
bool is_attacker(sys::state& state, dcon::war_id w, dcon::nation_id n);
bool war_goal_would_be_duplicate(sys::state& state, dcon::nation_id source, dcon::war_id w, dcon::nation_id target, dcon::cb_type_id cb_type, dcon::state_definition_id cb_state, dcon::national_identity_id cb_tag, dcon::nation_id cb_secondary_nation);
bool state_claimed_in_war(sys::state& state, dcon::war_id w, dcon::nation_id from, dcon::nation_id target, dcon::state_definition_id cb_state);
void set_initial_leaders(sys::state& state);
std::string get_war_name(sys::state& state, dcon::war_id war);

// war score from the perspective of the primary attacker offering a peace deal to the primary defender; -100 to 100
float primary_warscore(sys::state& state, dcon::war_id w);
float primary_warscore_from_occupation(sys::state& state, dcon::war_id w);
float primary_warscore_from_battles(sys::state& state, dcon::war_id w);
float primary_warscore_from_war_goals(sys::state& state, dcon::war_id w);
float primary_warscore_from_blockades(sys::state& state, dcon::war_id w);

// war score from the perspective of the primary nation offering peace to the secondary nation; 0 to 100
// DO NOT use this when calculating the overall score of the war or when looking at a peace deal between primary attacker and
// defender
float directed_warscore(sys::state& state, dcon::war_id w, dcon::nation_id primary, dcon::nation_id secondary);

// Goes though checks to see if the war shall be force peaced when a peaceoffer is sent, and force peaces the war if applicable. Returns true if the war was force-peaced, false if not.
bool try_force_peace(sys::state& state, dcon::nation_id source, dcon::nation_id target, dcon::war_id in_war, dcon::peace_offer_id pending_offer);

bool is_defender_wargoal(sys::state const& state, dcon::war_id w, dcon::wargoal_id wg);

enum class war_role {
	none, attacker, defender
};
war_role get_role(sys::state const& state, dcon::war_id w, dcon::nation_id n);

bool province_is_blockaded(sys::state const& state, dcon::province_id ids);
bool province_is_under_siege(sys::state const& state, dcon::province_id ids);
void update_blockade_status(sys::state& state);

float recruited_pop_fraction(sys::state const& state, dcon::nation_id n);
bool state_has_naval_base(sys::state const& state, dcon::state_instance_id si);
uint32_t state_naval_base_level(sys::state const& state, dcon::state_instance_id si);
uint32_t state_railroad_level(sys::state const& state, dcon::state_instance_id si);

int32_t supply_limit_in_province(sys::state& state, dcon::nation_id n, dcon::province_id p);
int32_t regiments_possible_from_pop(sys::state& state, dcon::pop_id p);
int32_t regiments_created_from_province(sys::state& state, dcon::province_id p); // does not include mobilized regiments
int32_t regiments_max_possible_from_province(sys::state& state, dcon::province_id p);
int32_t main_culture_regiments_created_from_province(sys::state& state, dcon::province_id p);
int32_t main_culture_regiments_max_possible_from_province(sys::state& state, dcon::province_id p);
int32_t regiments_under_construction_in_province(sys::state& state, dcon::province_id p);
int32_t main_culture_regiments_under_construction_in_province(sys::state& state, dcon::province_id p);
int32_t mobilized_regiments_created_from_province(sys::state& state, dcon::province_id p);
int32_t mobilized_regiments_possible_from_province(sys::state& state, dcon::province_id p);
dcon::pop_id find_available_soldier(sys::state& state, dcon::province_id p, dcon::culture_id pop_culture);

// finds an available soldier pop for a regiment with the specific unit type anywhere in the nation
dcon::pop_id find_available_soldier_anywhere(sys::state& state, dcon::nation_id nation, dcon::unit_type_id type);

int32_t mobilized_regiments_pop_limit(sys::state& state, dcon::nation_id n);
uint8_t make_dice_rolls(sys::state& state, uint32_t seed);

//implementation function for deciding if a specific pop with the given divisor can form another regiment. Should not be called directly except in the find_available_soldier calls
bool can_pop_form_regiment(sys::state& state, dcon::pop_id pop, float divisor);

int32_t total_regiments(sys::state& state, dcon::nation_id n);
int32_t total_ships(sys::state& state, dcon::nation_id n);

dcon::regiment_id create_new_regiment(sys::state& state, dcon::nation_id n, dcon::unit_type_id t);
dcon::ship_id create_new_ship(sys::state& state, dcon::nation_id n, dcon::unit_type_id t);

void update_recruitable_regiments(sys::state& state, dcon::nation_id n);
void update_all_recruitable_regiments(sys::state& state);
void regenerate_total_regiment_counts(sys::state& state);

void regenerate_land_unit_average(sys::state& state);
void regenerate_ship_scores(sys::state& state);

struct naval_construction_limit {
	int64_t capacity = -1;
	int32_t used = 0;

	bool can_build() const {
		return capacity < 0 || used < capacity;
	}

	uint32_t available_slots(uint32_t requested) const;
};

naval_construction_limit get_naval_construction_limit(sys::state const& state, dcon::nation_id nation, dcon::unit_type_id type);

int32_t naval_supply_points(sys::state& state, dcon::nation_id n);
int32_t naval_supply_points_used(sys::state& state, dcon::nation_id n);

float mobilization_size(sys::state const& state, dcon::nation_id n);
float mobilization_impact(sys::state const& state, dcon::nation_id n);
ve::fp_vector ve_mobilization_impact(sys::state const& state, ve::tagged_vector<dcon::nation_id> nations);

float get_ship_combat_score(sys::state& state, dcon::ship_id ship);

naval_range_display_data closest_naval_range_port_with_distance(sys::state& state, dcon::province_id prov, dcon::nation_id nation);

uint32_t naval_supply_from_naval_base(sys::state& state, dcon::province_id prov, dcon::nation_id nation);
void update_naval_supply_points(sys::state& state); // must run after determining connectivity
void update_cbs(sys::state& state);
float calculate_monthly_leadership_points(sys::state& state, dcon::nation_id nation);
void monthly_leaders_update(sys::state& state);
void daily_leaders_update(sys::state& state);

bool cb_conditions_satisfied(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb);
template<bool VALIDATE>
bool cb_instance_conditions_satisfied(sys::state& state, dcon::nation_id actor, dcon::nation_id target, dcon::cb_type_id cb, dcon::state_definition_id st, dcon::national_identity_id tag, dcon::nation_id secondary);
void add_cb(sys::state& state, dcon::nation_id n, dcon::cb_type_id cb, dcon::nation_id target, dcon::state_definition_id target_state); // do not call this function directly unless you know what you are doing
void execute_cb_discovery(sys::state& state, dcon::nation_id n);

dcon::nation_id get_effective_unit_commander(const sys::state& state, dcon::army_id unit);
dcon::nation_id get_effective_unit_commander(const sys::state& state, dcon::navy_id unit);

void give_military_access(sys::state& state, dcon::nation_id accessing_nation, dcon::nation_id target);
void remove_military_access(sys::state& state, dcon::nation_id accessing_nation, dcon::nation_id target);
void end_wars_between(sys::state& state, dcon::nation_id a, dcon::nation_id b);

dcon::war_id create_war(sys::state& state, dcon::nation_id primary_attacker, dcon::nation_id primary_defender,
		dcon::cb_type_id primary_wargoal, dcon::state_definition_id primary_wargoal_state,
		dcon::national_identity_id primary_wargoal_tag, dcon::nation_id primary_wargoal_secondary);
void call_defender_allies(sys::state& state, dcon::war_id wfor);
void call_attacker_allies(sys::state& state, dcon::war_id wfor);
void add_wargoal(sys::state& state, dcon::war_id wfor, dcon::nation_id added_by, dcon::nation_id target, dcon::cb_type_id type,
		dcon::state_definition_id sd, dcon::national_identity_id tag, dcon::nation_id secondary_nation);
void add_to_war(sys::state& state, dcon::war_id w, dcon::nation_id n, bool as_attacker, bool on_war_creation = false);

float truce_break_cb_prestige_cost(sys::state& state, dcon::cb_type_id type);
float truce_break_cb_militancy(sys::state& state, dcon::cb_type_id type);
float truce_break_cb_infamy(sys::state& state, dcon::cb_type_id type, dcon::nation_id target, dcon::state_definition_id cb_state = dcon::state_definition_id{});


int32_t province_point_cost(sys::state& state, dcon::province_id p, dcon::nation_id n);
int32_t peace_cost(sys::state& state, dcon::war_id war, dcon::cb_type_id wargoal, dcon::nation_id from, dcon::nation_id target,
		dcon::nation_id secondary_nation, dcon::state_definition_id wargoal_state, dcon::national_identity_id wargoal_t);
int32_t cost_of_peace_offer(sys::state& state, dcon::peace_offer_id offer);
int32_t peace_offer_truce_months(sys::state& state, dcon::peace_offer_id offer);
int32_t attacker_peace_cost(sys::state& state, dcon::war_id war);
int32_t defender_peace_cost(sys::state& state, dcon::war_id war);

float successful_cb_prestige(sys::state& state, dcon::cb_type_id type, dcon::nation_id actor);
float cb_infamy(sys::state& state, dcon::cb_type_id t, dcon::nation_id target, dcon::state_definition_id cb_state = dcon::state_definition_id{}); // the fabrication cost in infamy

float war_declaration_infamy_cost(sys::state& state, dcon::cb_type_id type, dcon::nation_id from,
		dcon::nation_id target, dcon::state_definition_id cb_state = dcon::state_definition_id{ }); // the cost of starting a war with a CB -- does NOT check if the CB is valid to add
float cb_addition_infamy_cost(sys::state& state, dcon::war_id war, dcon::cb_type_id type, dcon::nation_id from,
		dcon::nation_id target, dcon::state_definition_id cb_state = dcon::state_definition_id{ }); // the cost of adding a particular cb to the war -- does NOT check if the CB is valid to add
float crisis_cb_addition_infamy_cost(sys::state& state, dcon::cb_type_id type, dcon::nation_id from, dcon::nation_id target, dcon::state_definition_id cb_state);

bool cb_requires_selection_of_a_valid_nation(sys::state const& state, dcon::cb_type_id t);
bool cb_requires_selection_of_a_liberatable_tag(sys::state const& state, dcon::cb_type_id t);
bool cb_requires_selection_of_a_state(sys::state const& state, dcon::cb_type_id t);

void remove_from_war(sys::state& state, dcon::war_id w, dcon::nation_id n, bool as_loss);
enum class war_result {
	draw, attacker_won, defender_won
};
void cleanup_war(sys::state& state, dcon::war_id w, war_result result);

void cleanup_army(sys::state& state, dcon::army_id n);
void cleanup_navy(sys::state& state, dcon::navy_id n);

void merge_navies_impl(sys::state& state, dcon::navy_id a, dcon::navy_id b);

void implement_war_goal(sys::state& state, dcon::war_id war, dcon::cb_type_id wargoal, dcon::nation_id from,
		dcon::nation_id target, dcon::nation_id secondary_nation, dcon::state_definition_id wargoal_state,
		dcon::national_identity_id wargoal_t);
void implement_peace_offer(sys::state& state, dcon::peace_offer_id offer);
void reject_peace_offer(sys::state& state, dcon::peace_offer_id offer);
void add_truce(sys::state& state, dcon::nation_id a, dcon::nation_id b, int32_t days);

void update_ticking_war_score(sys::state& state);

void start_mobilization(sys::state& state, dcon::nation_id n);
void end_mobilization(sys::state& state, dcon::nation_id n);
void advance_mobilizations(sys::state& state);

int32_t transport_capacity(sys::state& state, dcon::navy_id n);
int32_t free_transport_capacity(sys::state& state, dcon::navy_id n);

void upgrade_ship(sys::state& state, dcon::ship_id ship, dcon::unit_type_id new_type);
void upgrade_regiment(sys::state& state, dcon::regiment_id ship, dcon::unit_type_id new_type);

bool can_embark_onto_sea_tile(sys::state& state, dcon::nation_id n, dcon::province_id p, dcon::army_id a);
dcon::navy_id find_embark_target(sys::state& state, dcon::nation_id from, dcon::province_id p, dcon::army_id a);
float effective_army_speed(sys::state& state, dcon::army_id a);
float effective_navy_speed(sys::state& state, dcon::navy_id n);
bool will_recieve_attrition(sys::state& state, dcon::navy_id a);
bool will_recieve_attrition(sys::state& state, dcon::army_id a);
float attrition_amount(sys::state& state, dcon::navy_id a);
float attrition_amount(sys::state& state, dcon::army_id a);
float relative_monthly_attrition_amount(const sys::state& state, dcon::navy_id a, dcon::province_id prov);
float relative_monthly_attrition_amount(sys::state& state, dcon::army_id a, dcon::province_id prov, float additional_army_weight = 0.0f);
float relative_monthly_attrition_amount(sys::state& state, dcon::army_id a, dcon::province_id prov, const std::vector<dcon::army_id>& extra_armies);
float ship_attrition_modifiers(const sys::state& state, dcon::ship_id ship);
float navy_attrition_modifiers(const sys::state& state, dcon::navy_id a, dcon::province_id prov);

float local_army_weight(sys::state& state, dcon::province_id prov);
float local_army_weight_max(sys::state& state, dcon::province_id prov);
float local_enemy_army_weight_max(sys::state& state, dcon::province_id prov, dcon::nation_id nation);
float peacetime_attrition_limit(sys::state& state, dcon::nation_id n, dcon::province_id prov);


// reduces strength of regiment by value and handles if value is greater than the total strength. Returns the actual reduction performed
float reduce_regiment_strength_safe(sys::state& state, dcon::regiment_id reg, float value);
float reduce_ship_strength_safe(sys::state& state, dcon::ship_id reg, float value);

void land_battle_process_line_damage(sys::state& state, dcon::land_battle_id battle);
void land_battle_clear_dead_regiments_from_battle_slots(sys::state& state, dcon::land_battle_id battle);
void land_battle_compact_battle_slots(sys::state& state, dcon::land_battle_id battle);
void land_battle_deploy_reserves_to_battle_slots(sys::state& state, dcon::land_battle_id battle);

// Applies damage to a regiment. Returns the actual amount of strength subtracted from it
template<regiment_dmg_source damage_source>
float regiment_take_str_damage(sys::state& state, dcon::regiment_id reg, float value);

float movement_time_from_to(sys::state& state, dcon::army_id a, dcon::province_id from, dcon::province_id to);
float movement_time_from_to(sys::state& state, dcon::navy_id n, dcon::province_id from, dcon::province_id to);
// Computes the effective military distance between two provinces by taking movement cost modifiers into account
float effective_military_distance(sys::state& state, dcon::nation_id as_nation, dcon::province_id from, dcon::province_id to);
// Calculates the avg movement cost modifier between two provinces as a specific nation
float get_avg_movement_cost_modifier(const sys::state& state, dcon::nation_id as_nation, dcon::province_id prov_a, dcon::province_id prov_b);
// Calculates the avg movement cost modifier between two provinces as unowned (ie blackflagged)
float get_avg_movement_cost_modifier_unowned(sys::state& state, dcon::province_id prov_a, dcon::province_id prov_b);
arrival_time_info arrival_time_to(sys::state& state, dcon::army_id a, dcon::province_id p);
arrival_time_info arrival_time_to(sys::state& state, dcon::navy_id n, dcon::province_id p);
arrival_time_info_raw arrival_time_to_in_days(sys::state& state, dcon::army_id a, dcon::province_id to, dcon::province_id from);
arrival_time_info_raw arrival_time_to_in_days(sys::state& state, dcon::navy_id n, dcon::province_id to, dcon::province_id from);
float fractional_distance_covered(sys::state& state, dcon::army_id a);
float fractional_distance_covered(sys::state& state, dcon::navy_id a);

template<typename T>
void update_movement_arrival_days(sys::state& state, dcon::province_id to, dcon::province_id from, T army, float& unused_travel_days, sys::date& arrival_time);

template<typename T>
void update_movement_arrival_days_on_unit(sys::state& state, dcon::province_id to, dcon::province_id from, T army);


struct naval_battle_last_retreat {
	dcon::nation_id last_retreat_attacker;
	dcon::nation_id last_retreat_defender;
};

template <apply_attrition_on_arrival attrition_tick = apply_attrition_on_arrival::no>
void army_arrives_in_province(sys::state& state, dcon::army_id a, dcon::province_id p, crossing_type crossing, dcon::land_battle_id from = dcon::land_battle_id{}); // only for land provinces
void navy_arrives_in_province(sys::state& state, dcon::navy_id n, dcon::province_id p, dcon::naval_battle_id from = dcon::naval_battle_id{}); // only for sea provinces

std::vector<dcon::nation_id> get_one_side_war_participants(sys::state& state, dcon::war_id war, bool attackers);

template<battle_is_ending battle_state>
bool try_retreat(sys::state& state, dcon::navy_id n, retreat_type retreat_type);

void retreat(sys::state& state, dcon::army_id n, const std::vector<dcon::province_id>& retreat_path, bool end_finished_battle);

void end_battle(sys::state& state, dcon::naval_battle_id b, battle_result result, dcon::nation_id lead_attacker = dcon::nation_id{ }, dcon::nation_id lead_defender = dcon::nation_id{ });
void end_battle(sys::state& state, dcon::land_battle_id b, battle_result result, dcon::nation_id extra_notify = dcon::nation_id{ });

void invalidate_unowned_wargoals(sys::state& state);
void update_blackflag_status(sys::state& state, dcon::province_id p);
void eject_ships(sys::state& state, dcon::province_id p);
void update_movement(sys::state& state);
bool siege_potential(sys::state& state, dcon::nation_id army_controller, dcon::nation_id province_controller);
void set_siege_progress(sys::state& state, dcon::province_id prov, float new_val);
void update_siege_progress(sys::state& state);
void single_ship_start_retreat(sys::state& state, ship_in_battle& ship, dcon::naval_battle_id battle);

float get_over_naval_cap_penalty_modifier(const sys::state& state, dcon::nation_id nation);

unit_priority get_effective_unit_supply_priority(const sys::state& state, dcon::army_id army, dcon::nation_id owner);
unit_priority get_effective_unit_supply_priority(const sys::state& state, dcon::navy_id navy, dcon::nation_id owner);


// stackwipes the given navy, sinks all of the ships currently in a battle, and removes all ships from the navy. The empty navy will still exist in a retreating state, but will be cleaned up by GC later
void stackwipe_navy(sys::state& state, dcon::navy_id navy);
float required_avg_dist_to_center_for_retreat(sys::state& state);
int32_t get_regiment_crossing_modifier(battle_regiment battle_reg);
void update_naval_battles(sys::state& state);
void update_land_battles(sys::state& state);
void apply_regiment_damage(sys::state& state);
uint16_t unit_type_to_battle_regiment_type(unit_type utype);
float naval_battle_get_coordination_penalty(sys::state& state, uint32_t friendly_ships, uint32_t enemy_ships);
float naval_battle_get_coordination_bonus(sys::state& state, uint32_t friendly_ships, uint32_t enemy_ships);
uint32_t get_reserves_count_by_side(sys::state& state, dcon::land_battle_id b, bool attacker);
float get_damage_reduction_stacking_penalty(sys::state& state, uint32_t friendly_ships, uint32_t enemy_ships);
bool is_regiment_in_reserve(const sys::state& state, dcon::regiment_id reg);
void sort_reserves_by_deployment_order(sys::state& state, dcon::dcon_vv_fat_id<battle_regiment> reserves);
// calculates the effective dig-in of a battle regiment with the given amount of recon being opposed to it
uint8_t get_effective_regiment_dig_in(const sys::state& state, battle_regiment bat_regiment, float recon);
// calculates the effective recon value of the attacking side in a battle
float get_effective_battle_attacker_recon(const sys::state& state, dcon::land_battle_id battle);
float get_army_recon_eff(sys::state& state, dcon::army_id army);
float get_army_siege_eff(sys::state& state, dcon::army_id army);
dcon::nation_id tech_nation_for_army(const sys::state& state, dcon::army_id army);

void update_navies_outside_range(sys::state& state);

// Deletes the ship and removes it from any battle it may be in
void delete_ship_safe(sys::state& state, dcon::ship_id ship);
// Deletes the ship and deletes&damages any regiments on transport if it resulted in negative transport capacity. This will remove the ship from battle if it is in one
void delete_ship_safe_w_army_transport_loss(sys::state& state, dcon::ship_id ship);
// Finds the closest regiment from a position with a given max offset in the provided combat slots. Returns an invalid regiment ID if none found
battle_regiment get_regiment_at_offset_in_combat_slots(int32_t position, uint32_t max_offset, const std::array<battle_regiment, max_combat_width>& combat_slots);
battle_regiment get_land_combat_target(const sys::state& state, dcon::regiment_id damage_dealer, int32_t position, const std::array<battle_regiment, max_combat_width>& opposing_line);
void apply_monthly_attrition_to_army(sys::state& state, dcon::army_id army);
void apply_monthly_attrition(sys::state& state);
void apply_daily_attrition(sys::state& state);
void increase_dig_in(sys::state& state);

// Get the last days' required goods need for a unit. Either reinforcement need or supply need depending on template param
template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> unit_get_last_required_goods_need(const sys::state& state, unit_type unit);

// Get the last days' required goods need for a nation for a specific unit type (army or navy). Either reinforcement need or supply need depending on template param
template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> nation_get_last_required_goods_need(const sys::state& state, dcon::nation_id nation);

// Get the last days' fufilled goods need for a unit. Either reinforcement need or supply need depending on template param
template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> unit_get_last_fufilled_goods_need(const sys::state& state, unit_type unit);
// Get the last days' fufilled goods need for a nation for a specific unit type (army or navy). Either reinforcement need or supply need depending on template param
template<unit_consumption_type consume_type, concepts::military_unit unit_type>
tagged_vector<float, dcon::commodity_id> nation_get_last_fufilled_goods_need(const sys::state& state, dcon::nation_id nation);

// Gets average statisfaction of either armies or navies on either supply or reinforcement satisfaction, decided by template params
template<unit_consumption_type consumption_type, concepts::military_unit unit_type>
float nation_average_military_satisfaction_by_type(const sys::state& state, dcon::nation_id nation);
// Gets average statisfaction of either armies or navies on BOTH supply and reinforcement satisfaction combined. Army or navy is decided by template param
template<concepts::military_unit unit_type>
float nation_average_military_satisfaction_by_type(const sys::state& state, dcon::nation_id nation);

void recover_land_org(sys::state& state);
void recover_naval_org(sys::state& state);

float unit_get_strength(sys::state& state, dcon::regiment_id regiment_id);
float unit_get_strength(sys::state& state, dcon::ship_id ship_id);
// stops the unit movement completly and clears all other auxillary movement effects (arrival date, path etc)
void stop_navy_movement(sys::state& state, dcon::navy_id navy);
// stops the unit movement completly and clears all other auxillary movement effects (arrival date, path etc)
void stop_army_movement(sys::state& state, dcon::army_id army);

float calculate_battle_reinforcement(sys::state& state, dcon::land_battle_id b, bool attacker);


void reinforce_regiments(sys::state& state);
void repair_ships(sys::state& state);
void run_gc(sys::state& state);
void update_blackflag_status(sys::state& state);
void send_rebel_hunter_to_next_province(sys::state& state, dcon::army_id ar, dcon::province_id prov);

// Gets the net total supply cost modifier for the naval unit,with all modifiers included
float get_supply_cost_modifiers(const sys::state& state, dcon::ship_id ship);

// Gets the net total supply cost modifier for the land unit, with all modifiers included
float get_supply_cost_modifiers(const sys::state& state, dcon::regiment_id regiment);


float get_land_reinforcement_modifiers(const sys::state& state, dcon::army_id regiment);
float get_naval_reinforcement_modifiers(const sys::state& state, dcon::navy_id navy);

bool is_battle_retreatable(sys::state& state, dcon::naval_battle_id battle, retreat_type retreat_type);
bool is_battle_retreatable(sys::state& state, dcon::land_battle_id battle);

dcon::nation_id get_land_battle_lead_attacker(sys::state& state, dcon::land_battle_id b);
dcon::nation_id get_land_battle_lead_defender(sys::state& state, dcon::land_battle_id b);
dcon::nation_id get_naval_battle_lead_defender(sys::state& state, dcon::naval_battle_id b);
dcon::nation_id get_naval_battle_lead_attacker(sys::state& state, dcon::naval_battle_id b);

// The select score for battles, taking only attack/defence into account
float get_leader_battle_select_score(sys::state& state, dcon::leader_id l, bool is_attacking);
// The more general select score algorithm. Takes all stats of the general into account
float get_leader_select_score(sys::state& state, dcon::leader_id l);
bool is_attacker_in_battle(const sys::state& state, dcon::army_id a);
bool is_attacker_in_battle(sys::state& state, dcon::navy_id a);
dcon::leader_trait_id get_leader_background_wrapper(const sys::state& state, dcon::leader_id id);
dcon::leader_trait_id get_leader_personality_wrapper(const sys::state& state, dcon::leader_id id);
void update_battle_leaders(sys::state& state, dcon::land_battle_id b);
void update_battle_leaders(sys::state& state, dcon::naval_battle_id b);

void delete_regiment_safe_wrapper(sys::state& state, dcon::regiment_id reg); // safely deletes the regiment even if the army is currently in a battle
bool rebel_army_in_province(sys::state& state, dcon::province_id p);
dcon::province_id find_land_rally_pt(sys::state& state, dcon::nation_id by, dcon::province_id start);
dcon::province_id find_naval_rally_pt(sys::state& state, dcon::nation_id by, dcon::province_id start);
void move_land_to_merge(sys::state& state, dcon::nation_id by, dcon::army_id a, dcon::province_id start, dcon::province_id dest);
void move_navy_to_merge(sys::state& state, dcon::nation_id by, dcon::navy_id a, dcon::province_id start, dcon::province_id dest);

void update_fastest_units(sys::state& state);

// Sets a navy to have the specific path. If override_path is true it will clear the path first, if false it will append to the existing path
bool set_navy_path(sys::state& state, dcon::navy_id navy, std::span<const dcon::province_id, std::dynamic_extent> naval_path, bool override_path = true);

// shortcut function for moving navies. skips most player-movement checks and assumes the move command is legitimate. Will return false if there is no valid path and no movement has happend..
// if path_length_to_use is 0, use the entire path. Otherwise, it will only use said length of the path
template<ai_path_length path_length_to_use = ai_path_length{ 0 } >
bool move_navy_ai(sys::state& state, dcon::navy_id navy, dcon::province_id destination, bool reset = true);

// Sets a army to have the specific path. If override_path is true it will clear the path first, if false it will append to the existing path
bool set_army_path(sys::state& state, dcon::army_id army, std::span<const dcon::province_id, std::dynamic_extent> army_path, dcon::nation_id nation_as, bool override_path = true);

// shortcut function for moving armies. skips most player-movement checks and assumes the move command is legitimate. Will return false if there is no valid path and no movement has happend..
// if path_length_to_use is 0, use the entire path. Otherwise, it will only use said length of the path
template<ai_path_length path_length_to_use = ai_path_length{ 0 } >
bool move_army_ai(sys::state& state, dcon::army_id army, dcon::province_id destination, dcon::nation_id nation_as, bool reset = true);

bool pop_eligible_for_mobilization(sys::state& state, dcon::pop_id p);

float unit_get_strength(const sys::state& state, dcon::navy_id navy);
float unit_get_strength(const sys::state& state, dcon::army_id army);

template<regiment_dmg_source damage_source>
void disband_regiment_w_pop_death(sys::state& state, dcon::regiment_id reg_id);

// Does not add a +1 as it is expected that will be by caller
float get_national_supply_cost_modifiers(const sys::state& state, dcon::nation_id nation);


military::unit_priority increment_priority(military::unit_priority priority);
military::unit_priority decrement_priority(military::unit_priority priority);


template<command::actor Actor>
bool can_set_army_supply_priority(const sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority);
template<command::actor Actor>
void set_army_supply_priority(sys::state& state, dcon::nation_id source, dcon::army_id army, military::unit_priority priority);
template<command::actor Actor>
bool can_set_navy_supply_priority(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority);
template<command::actor Actor>
void set_navy_supply_priority(sys::state& state, dcon::nation_id source, dcon::navy_id navy, military::unit_priority priority);


template <bool VALIDATE>
bool can_attack(sys::state& state, dcon::nation_id n);
template <bool VALIDATE>
bool can_attack_ai(sys::state& state, dcon::nation_id source, dcon::nation_id target);
template <bool VALIDATE>
bool can_attack(sys::state& state, dcon::nation_id source, dcon::nation_id target);

template<command::actor Actor>
bool can_change_land_unit_type(const sys::state& state, dcon::nation_id source, dcon::regiment_id regiment, dcon::unit_type_id new_type);

template<command::actor Actor>
bool can_change_naval_unit_type(const sys::state& state, dcon::nation_id source, dcon::ship_id ship, dcon::unit_type_id new_type);

template<command::actor Actor>
bool can_split_army(const sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split);
template<command::actor Actor>
void split_army(sys::state& state, dcon::nation_id source, dcon::army_id army, std::span<const dcon::regiment_id> regiments_to_split, fixed_bool_t select_both_armies = false);

template<command::actor Actor>
bool can_split_navy(const sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split);
template<command::actor Actor>
void split_navy(sys::state& state, dcon::nation_id source, dcon::navy_id navy, std::span<const dcon::ship_id> ships_to_split, fixed_bool_t select_both_navies = false);

template<command::actor Actor>
void set_supply_priority_for_armies_in_battle(sys::state& state, dcon::nation_id nation, fixed_bool_t setting);
template<command::actor Actor>
void set_supply_priority_for_navies_in_battle(sys::state& state, dcon::nation_id nation, fixed_bool_t setting);


} // namespace military
