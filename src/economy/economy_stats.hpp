#pragma once

#include "dcon_generated_ids.hpp"
// #include "adaptive_ve.hpp"

namespace sys {
struct state;
}

namespace economy {

namespace labor {
inline constexpr int32_t no_education = 0; // labourer, farmers and slaves
inline constexpr int32_t basic_education = 1; // craftsmen
inline constexpr int32_t high_education = 2; // clerks, clergy and bureaucrats
inline constexpr int32_t guild_education = 3; // artisans
inline constexpr int32_t high_education_and_accepted = 4; // clerks, clergy and bureaucrats of accepted culture
inline constexpr int32_t total = 5;
}

namespace labor_constants {
inline constexpr int32_t construction_labor = labor::basic_education;
inline constexpr float labor_per_construction_unit = 10.f;
inline constexpr float construction_units_per_build_time_day = 1.f;
}

namespace pop_labor {
inline constexpr int32_t rgo_worker_no_education = 0;
inline constexpr int32_t primary_no_education = 1;
inline constexpr int32_t high_education_accepted_no_education = 2;
inline constexpr int32_t high_education_not_accepted_no_education = 3;

inline constexpr int32_t primary_basic_education = 4;
inline constexpr int32_t high_education_accepted_basic_education = 5;
inline constexpr int32_t high_education_not_accepted_basic_education = 6;

inline constexpr int32_t high_education_accepted_high_education = 7;
inline constexpr int32_t high_education_not_accepted_high_education = 8;

inline constexpr int32_t high_education_accepted_high_education_accepted = 9;

inline constexpr int32_t total = 10;
}

enum class economy_reason {
	pop, factory, rgo, artisan, construction, nation, stockpile, overseas_penalty, trade
};

ve::fp_vector ve_price(
	sys::state const& state,
	ve::contiguous_tags<dcon::market_id> s,
	dcon::commodity_id c
);
ve::fp_vector ve_price(
	sys::state const& state,
	ve::partial_contiguous_tags<dcon::market_id> s,
	dcon::commodity_id c
);
ve::fp_vector ve_price(
	sys::state const& state,
	ve::tagged_vector<dcon::market_id> s,
	dcon::commodity_id c
);

void register_demand(
	sys::state& state,
	dcon::market_id s,
	dcon::commodity_id commodity_type,
	float amount
	//economy_reason reason
);

void register_demand(
	sys::state& state,
	ve::contiguous_tags<dcon::market_id> s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount
	//economy_reason reason
);
void register_demand(
	sys::state& state,
	ve::partial_contiguous_tags<dcon::market_id> s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount
	//economy_reason reason
);
void register_demand(
	sys::state& state,
	ve::tagged_vector<dcon::market_id> s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount
	//economy_reason reason
);

void register_intermediate_demand(
	sys::state& state,
	ve::contiguous_tags<dcon::market_id> s,
	dcon::commodity_id c,
	ve::fp_vector amount
	//economy_reason reason
);
void register_intermediate_demand(
	sys::state& state,
	ve::partial_contiguous_tags<dcon::market_id> s,
	dcon::commodity_id c,
	ve::fp_vector amount
	//economy_reason reason
);
void register_intermediate_demand(
	sys::state& state,
	ve::tagged_vector<dcon::market_id> s,
	dcon::commodity_id c,
	ve::fp_vector amount
	//economy_reason reason
);

void register_intermediate_demand(
	sys::state& state,
	dcon::market_id s,
	dcon::commodity_id c,
	float amount
	//economy_reason reason
);

void register_domestic_supply(
	sys::state& state,
	dcon::market_id s,
	dcon::commodity_id commodity_type,
	float amount,
	economy_reason reason
);
void register_domestic_supply(
	sys::state& state,
	ve::contiguous_tags<dcon::market_id> s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount,
	economy_reason reason
);
void register_domestic_supply(
	sys::state& state,
	ve::partial_contiguous_tags<dcon::market_id> s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount,
	economy_reason reason
);
void register_domestic_supply(
	sys::state& state,
	ve::tagged_vector<dcon::market_id> s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount,
	economy_reason reason
);
void register_foreign_supply(
	sys::state& state,
	dcon::market_id s,
	dcon::commodity_id commodity_type,
	float amount,
	economy_reason reason
);

template<typename T>
void ve_register_domestic_supply(
	sys::state& state,
	T s,
	dcon::commodity_id commodity_type,
	ve::fp_vector amount,
	economy_reason reason
);

float trade_influx(sys::state const& state,
	dcon::market_id m,
	dcon::commodity_id c
);
float trade_outflux(sys::state const& state,
	dcon::market_id m,
	dcon::commodity_id c
);

float trade_supply(sys::state const& state,
	dcon::market_id m,
	dcon::commodity_id c
);

float trade_demand(sys::state const& state,
	dcon::market_id m,
	dcon::commodity_id c
);

float stockpile(sys::state const& state, dcon::nation_id n, dcon::commodity_id c);

float trade_supply(sys::state const& state,
	dcon::nation_id n,
	dcon::commodity_id c
);
float trade_demand(sys::state const& state,
	dcon::nation_id n,
	dcon::commodity_id c
);

float price_slow(
	sys::state const& state,
	dcon::state_instance_id s,
	dcon::commodity_id c
);

float price_slow(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
float price_slow(
	sys::state const& state,
	dcon::commodity_id c
);
float median_price_slow(
	sys::state const& state,
	dcon::commodity_id c
);
float median_price_slow(sys::state const& state, dcon::nation_id s, dcon::commodity_id c);

float price_slow(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);

float supply(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float supply(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
float supply(
	sys::state const& state,
	dcon::commodity_id c
);
float production(
	sys::state& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float production(
	sys::state& state,
	dcon::nation_id s,
	dcon::commodity_id c
);

float demand(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float demand(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
float demand(
	sys::state const& state,
	dcon::commodity_id c
);

float consumption(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float consumption(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
float consumption(
	sys::state const& state,
	dcon::commodity_id c
);

float demand_satisfaction(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float demand_satisfaction(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
float demand_satisfaction(
	sys::state const& state,
	dcon::commodity_id c
);

float market_pool(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float market_pool(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
float market_pool(
	sys::state const& state,
	dcon::commodity_id c
);
std::vector<float> trade_value_flow_all_to_nation(
	sys::state const& state,
	dcon::nation_id
);
std::vector<float> trade_value_flow_nation_to_all(
	sys::state const& state,
	dcon::nation_id
);
float trade_value_flow(
	sys::state const& state,
	dcon::market_id origin,
	dcon::market_id target
);
float trade_value_flow(
	sys::state const& state,
	dcon::nation_id origin,
	dcon::nation_id target
);
float export_value(
	sys::state const& state,
	dcon::market_id s
);
float export_value(
	sys::state const& state,
	dcon::nation_id s
);
float import_value(
	sys::state const& state,
	dcon::market_id s
);
float import_value(
	sys::state const& state,
	dcon::nation_id s
);


float export_volume(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float export_volume(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);

float domestic_trade_volume(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);


struct nation_enriched_float {
	float value;
	dcon::nation_id nation;
};

struct trade_volume_data_detailed {
	float volume;
	dcon::commodity_id commodity;
	nation_enriched_float targets[5];
};

trade_volume_data_detailed export_volume_detailed(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);

float import_volume(
	sys::state const& state,
	dcon::market_id s,
	dcon::commodity_id c
);
float import_volume(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);
trade_volume_data_detailed import_volume_detailed(
	sys::state const& state,
	dcon::nation_id s,
	dcon::commodity_id c
);

int32_t state_factory_count(sys::state const& state, dcon::state_instance_id sid, dcon::nation_id n);
float state_factory_level(sys::state const& state, dcon::state_instance_id sid, dcon::nation_id n);
int32_t province_factory_count(sys::state const& state, dcon::province_id sid);
float province_factory_level(sys::state const& state, dcon::province_id sid);

int32_t province_factory_cap(const sys::state& state, dcon::province_id prov);

float get_factory_level(sys::state const& state, dcon::factory_id f);

// checks existence of factory in province (could be under construction)
bool has_factory(sys::state const&, dcon::province_id);
// checks existence of factory in state (could be under construction)
bool has_factory(sys::state const&, dcon::state_instance_id);
// checks existence of factory in province (only constructed factories count)
bool has_constructed_factory(sys::state const& state, dcon::state_instance_id si, dcon::factory_type_id ft);
// checks existence of factory of given type in state (could be under construction)
bool has_factory(sys::state const& state, dcon::state_instance_id s, dcon::factory_type_id ft);


float effective_tariff_import_rate(sys::state const& state, dcon::nation_id n, dcon::market_id m);
float effective_tariff_export_rate(sys::state const& state, dcon::nation_id n, dcon::market_id m);

float estimate_probability_to_buy_after_demand_increase(sys::state const& state, dcon::market_id, dcon::commodity_id, float additional_demand);
float estimate_probability_to_sell_after_supply_increase(sys::state const& state, dcon::market_id m, dcon::commodity_id c, float additional_supply);
float estimate_probability_to_buy_after_supply_increase(sys::state const& state, dcon::market_id m, dcon::commodity_id c, float additional_supply);
float estimate_next_budget(sys::state const& state, dcon::nation_id n);

struct market_budget {
	float sold = 0.f;
	float bought = 0.f;
	float imports = 0.f;
	float exports = 0.f;
	float dividents = 0.f;
	float investments = 0.f;
	float wages_cut = 0.f;
	float services = 0.f;
	float arbitrage = 0.f;

	float estimated_change = 0.f;
};

market_budget breakdown_market_budget(sys::state const& state, dcon::market_id m);

struct nation_monetary_breakdown {
	float total = 0.f;
	float nation = 0.f;
	float bank = 0.f;
	float investment_pool = 0.f;
	float rgo = 0.f;
	float market = 0.f;
	float factory = 0.f;
	float pops = 0.f;

	float educators = 0.f;
	float ports = 0.f;
	float landlords = 0.f;
	float artisans = 0.f;

	float rgo_wages = 0.f;
	float rgo_sales = 0.f;

	float factories_to_pops_wages = 0.f;

	float pops_wages = 0.f;

	float pops_spending_life = 0.f;
	float pops_spending_everyday = 0.f;
	float pops_spending_luxury = 0.f;
	float pops_spending_categories = 0.f;
	float pops_spending_housing = 0.f;
	float pops_spending_education = 0.f;

	float pops_cashback_housing = 0.f;
	float pops_cashback_education = 0.f;
};

nation_monetary_breakdown breakdown_nation_monetary_structure(sys::state const& state, dcon::nation_id n);

}
