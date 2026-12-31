#pragma once

#include "culture_constants.hpp"

namespace economy {

constexpr inline float factories_per_state_required_city_size = 60'000.f;

constexpr float stockpile_targets_demand_mult = 0.05f; // Stockpile targets demand will be multplied with this amount
constexpr float max_army_required_spend = 1.5f; // Max percentage of current required army supplies the army budget will attempt to buy (1.5 = 150% of current required army supplies)
constexpr float max_navy_required_spend = 1.5f; // Max percentage of current required navy supplies the army budget will attempt to buy (1.5 = 150% of current required navy supplies)
constexpr float max_con_required_spend = 1.5f; // Max percentage of current required military construction supplies the mil. construction budget will attempt to buy (1.5 = 150% of current required mil. construction supplies)


enum class price_estimation : uint8_t {
	theoretical_max,
	capped_by_availability
};

namespace numerical {
namespace commodity_unit {
inline constexpr float epsilon = 0.0001f;
}
namespace employment_unit {
inline constexpr float epsilon = 0.1f;
}
}

inline constexpr float factory_closed_threshold = 0.0001f;
inline constexpr uint32_t price_history_length = 256;
inline constexpr uint32_t gdp_history_length = 128;

// descides the divisor for the army demand from reinforcements. It is set to 28 to spread out the reinforcement demand over 28 days, as reinforce ticks only happen once a month
constexpr inline float unit_reinforcement_demand_divisor = 28.0f;


inline constexpr float merchant_cut_foreign = 0.05f;
inline constexpr float merchant_cut_domestic = 0.001f;
inline constexpr float effect_of_transportation_scale = 0.0005f;
inline constexpr float trade_distance_covered_by_pair_of_workers_per_unit_of_good = 10.f;
// Huge values could cause massive spikes of demand for transportation labor
inline constexpr float invalid_trade_route_distance = 0.01f;
// Assume 1% of goods is destroyed when shipping from London to NY
inline constexpr float trade_goods_lost_per_km = 0.01f / 6000.f;
inline constexpr float trade_base_multiplicative_decay = 0.0002f;
inline constexpr float trade_base_additive_decay = 0.1f;
inline constexpr float min_trade_expansion_multiplier = 0.15f;
inline constexpr float trade_demand_satisfaction_cutoff = 0.7f;

float constexpr inline base_qol = 0.75f;
constexpr inline uint32_t build_factory = issue_rule::pop_build_factory;
constexpr inline uint32_t expand_factory = issue_rule::pop_expand_factory;
constexpr inline uint32_t can_invest = expand_factory | build_factory;

// stockpile related things:
inline constexpr float stockpile_to_supply = 1.f / 365.f / 3.f;
inline constexpr float stockpile_spoilage = 1.f / 3650.f;
inline constexpr float stockpile_expected_spending_per_commodity = 1'000.f;
inline constexpr float market_savings_target = 1'000'000.f;
inline constexpr float trade_transaction_soft_limit = 1'000.f;

// base subsistence
inline constexpr float subsistence_factor = 5.0f;
inline constexpr float subsistence_score_life = 30.0f;
inline constexpr float subsistence_score_total = subsistence_score_life;

// move to defines later
inline constexpr float payouts_spending_multiplier = 1.1f;

inline constexpr float investment_pool_investment_per_day = 0.25f;

// greed drives incomes of corresponding pops up
// while making life worse on average
// profit cuts change distribution of incomes
inline constexpr float aristocrats_greed = 0.1f;
inline constexpr float artisans_greed = 0.1f;
inline constexpr float labor_greed_life = 0.1f;
inline constexpr float capitalists_greed = 0.1f;

constexpr float factory_industry_score_mult = 4.0f;

inline constexpr float government_stockpile_spoilage = 0.001f; // Decay is 10x larger for govt stockpiles compared to market ones for balance, and to have some constant demand when stockpiling

}
