-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_market_is_valid(int32_t api_arg_0_id);
uint32_t alice_market_size();
void alice_market_resize(uint32_t api_arg_0_value);
float alice_market_get_total_earn(int32_t api_arg_0_id);
void alice_market_set_total_earn(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_total_paid(int32_t api_arg_0_id);
void alice_market_set_total_paid(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_gdp(int32_t api_arg_0_id);
void alice_market_set_gdp(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_income_scale(int32_t api_arg_0_id);
void alice_market_set_income_scale(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_supply(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_supply(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_supply_size();
void alice_market_resize_supply(uint32_t api_arg_0_value);
float alice_market_get_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_demand_size();
void alice_market_resize_demand(uint32_t api_arg_0_value);
float alice_market_get_intermediate_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_intermediate_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_intermediate_demand_size();
void alice_market_resize_intermediate_demand(uint32_t api_arg_0_value);
float alice_market_get_consumption(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_consumption(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_consumption_size();
void alice_market_resize_consumption(uint32_t api_arg_0_value);
float alice_market_get_stockpile(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_stockpile(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_stockpile_size();
void alice_market_resize_stockpile(uint32_t api_arg_0_value);
float alice_market_get_government_stockpile(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_government_stockpile(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_government_stockpile_size();
void alice_market_resize_government_stockpile(uint32_t api_arg_0_value);
float alice_market_get_government_stockpile_demand_weights(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_government_stockpile_demand_weights(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_government_stockpile_demand_weights_size();
void alice_market_resize_government_stockpile_demand_weights(uint32_t api_arg_0_value);
float alice_market_get_stockpile_sales(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_stockpile_sales(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_stockpile_sales_size();
void alice_market_resize_stockpile_sales(uint32_t api_arg_0_value);
float alice_market_get_wealth(int32_t api_arg_0_id);
void alice_market_set_wealth(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_import_spending(int32_t api_arg_0_id);
void alice_market_set_import_spending(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_export_cut(int32_t api_arg_0_id);
void alice_market_set_export_cut(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_arbitrage(int32_t api_arg_0_id);
void alice_market_set_arbitrage(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_pop_investments(int32_t api_arg_0_id);
void alice_market_set_pop_investments(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_pop_dividends(int32_t api_arg_0_id);
void alice_market_set_pop_dividends(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_last_pop_dividends(int32_t api_arg_0_id);
void alice_market_set_last_pop_dividends(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_pop_dividends_national(int32_t api_arg_0_id);
void alice_market_set_pop_dividends_national(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_last_pop_dividends_national(int32_t api_arg_0_id);
void alice_market_set_last_pop_dividends_national(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_total_port_capacity_supply(int32_t api_arg_0_id);
void alice_market_set_total_port_capacity_supply(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_total_port_capacity(int32_t api_arg_0_id);
void alice_market_set_total_port_capacity(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_total_port_capacity_demand(int32_t api_arg_0_id);
void alice_market_set_total_port_capacity_demand(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_weighted_port_price_cost(int32_t api_arg_0_id);
void alice_market_set_weighted_port_price_cost(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_total_port_capacity_weight(int32_t api_arg_0_id);
void alice_market_set_total_port_capacity_weight(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_sales(int32_t api_arg_0_id);
void alice_market_set_sales(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_shipbuilding_refund(int32_t api_arg_0_id);
void alice_market_set_shipbuilding_refund(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_shipbuilding_spending_ratio(int32_t api_arg_0_id);
void alice_market_set_shipbuilding_spending_ratio(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_ships_maintenance_spending_ratio(int32_t api_arg_0_id);
void alice_market_set_ships_maintenance_spending_ratio(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_port_services_weighted_price(int32_t api_arg_0_id);
void alice_market_set_port_services_weighted_price(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_port_services_demand(int32_t api_arg_0_id);
void alice_market_set_port_services_demand(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_port_services_demand_satisfaction(int32_t api_arg_0_id);
void alice_market_set_port_services_demand_satisfaction(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_purchases(int32_t api_arg_0_id);
void alice_market_set_purchases(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_trade_house_budget(int32_t api_arg_0_id);
void alice_market_set_trade_house_budget(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_trade_house_budget_scale(int32_t api_arg_0_id);
void alice_market_set_trade_house_budget_scale(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_trade_house_budget_import_scale(int32_t api_arg_0_id);
void alice_market_set_trade_house_budget_import_scale(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_naval_transportation_supply(int32_t api_arg_0_id);
void alice_market_set_naval_transportation_supply(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_naval_transportation_demand(int32_t api_arg_0_id);
void alice_market_set_naval_transportation_demand(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_naval_transportation_demand_satisfaction(int32_t api_arg_0_id);
void alice_market_set_naval_transportation_demand_satisfaction(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_naval_transportation_price(int32_t api_arg_0_id);
void alice_market_set_naval_transportation_price(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_land_transportation_supply(int32_t api_arg_0_id);
void alice_market_set_land_transportation_supply(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_land_transportation_demand(int32_t api_arg_0_id);
void alice_market_set_land_transportation_demand(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_land_transportation_demand_satisfaction(int32_t api_arg_0_id);
void alice_market_set_land_transportation_demand_satisfaction(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_land_transportation_price(int32_t api_arg_0_id);
void alice_market_set_land_transportation_price(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_land_transportation_total_weight(int32_t api_arg_0_id);
void alice_market_set_land_transportation_total_weight(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_naval_transportation_total_weight(int32_t api_arg_0_id);
void alice_market_set_naval_transportation_total_weight(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_owned_ships(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_owned_ships(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_owned_ships_size();
void alice_market_resize_owned_ships(uint32_t api_arg_0_value);
float alice_market_get_price(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_price(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_price_size();
void alice_market_resize_price(uint32_t api_arg_0_value);
float alice_market_get_price_confidence(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_price_confidence(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_price_confidence_size();
void alice_market_resize_price_confidence(uint32_t api_arg_0_value);
float alice_market_get_army_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_army_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_army_demand_size();
void alice_market_resize_army_demand(uint32_t api_arg_0_value);
float alice_market_get_navy_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_navy_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_navy_demand_size();
void alice_market_resize_navy_demand(uint32_t api_arg_0_value);
float alice_market_get_government_stockpile_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_government_stockpile_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_government_stockpile_demand_size();
void alice_market_resize_government_stockpile_demand(uint32_t api_arg_0_value);
float alice_market_get_government_construction_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_government_construction_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_government_construction_demand_size();
void alice_market_resize_government_construction_demand(uint32_t api_arg_0_value);
float alice_market_get_private_construction_demand(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_private_construction_demand(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_private_construction_demand_size();
void alice_market_resize_private_construction_demand(uint32_t api_arg_0_value);
float alice_market_get_aggregated_demand_history(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_aggregated_demand_history(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_aggregated_demand_history_size();
void alice_market_resize_aggregated_demand_history(uint32_t api_arg_0_value);
float alice_market_get_aggregated_supply_history(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_aggregated_supply_history(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_aggregated_supply_history_size();
void alice_market_resize_aggregated_supply_history(uint32_t api_arg_0_value);
float alice_market_get_expected_probability_to_buy(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_expected_probability_to_buy(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_expected_probability_to_buy_size();
void alice_market_resize_expected_probability_to_buy(uint32_t api_arg_0_value);
float alice_market_get_actual_probability_to_buy(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_actual_probability_to_buy(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_actual_probability_to_buy_size();
void alice_market_resize_actual_probability_to_buy(uint32_t api_arg_0_value);
float alice_market_get_expected_probability_to_sell(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_expected_probability_to_sell(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_expected_probability_to_sell_size();
void alice_market_resize_expected_probability_to_sell(uint32_t api_arg_0_value);
float alice_market_get_actual_probability_to_sell(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_actual_probability_to_sell(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_actual_probability_to_sell_size();
void alice_market_resize_actual_probability_to_sell(uint32_t api_arg_0_value);
float alice_market_get_life_needs_costs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_life_needs_costs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_life_needs_costs_size();
void alice_market_resize_life_needs_costs(uint32_t api_arg_0_value);
float alice_market_get_everyday_needs_costs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_everyday_needs_costs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_everyday_needs_costs_size();
void alice_market_resize_everyday_needs_costs(uint32_t api_arg_0_value);
float alice_market_get_luxury_needs_costs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_luxury_needs_costs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_luxury_needs_costs_size();
void alice_market_resize_luxury_needs_costs(uint32_t api_arg_0_value);
float alice_market_get_life_needs_scale(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_life_needs_scale(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_life_needs_scale_size();
void alice_market_resize_life_needs_scale(uint32_t api_arg_0_value);
float alice_market_get_everyday_needs_scale(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_everyday_needs_scale(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_everyday_needs_scale_size();
void alice_market_resize_everyday_needs_scale(uint32_t api_arg_0_value);
float alice_market_get_luxury_needs_scale(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_luxury_needs_scale(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_luxury_needs_scale_size();
void alice_market_resize_luxury_needs_scale(uint32_t api_arg_0_value);
float alice_market_get_satisfied_ratio_of_max_life_needs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_ratio_of_max_life_needs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_ratio_of_max_life_needs_size();
void alice_market_resize_satisfied_ratio_of_max_life_needs(uint32_t api_arg_0_value);
float alice_market_get_satisfied_ratio_of_max_everyday_needs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_ratio_of_max_everyday_needs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_ratio_of_max_everyday_needs_size();
void alice_market_resize_satisfied_ratio_of_max_everyday_needs(uint32_t api_arg_0_value);
float alice_market_get_satisfied_ratio_of_max_luxury_needs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_ratio_of_max_luxury_needs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_ratio_of_max_luxury_needs_size();
void alice_market_resize_satisfied_ratio_of_max_luxury_needs(uint32_t api_arg_0_value);
float alice_market_get_satisfied_ratio_of_demanded_life_needs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_ratio_of_demanded_life_needs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_ratio_of_demanded_life_needs_size();
void alice_market_resize_satisfied_ratio_of_demanded_life_needs(uint32_t api_arg_0_value);
float alice_market_get_satisfied_ratio_of_demanded_everyday_needs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_ratio_of_demanded_everyday_needs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_ratio_of_demanded_everyday_needs_size();
void alice_market_resize_satisfied_ratio_of_demanded_everyday_needs(uint32_t api_arg_0_value);
float alice_market_get_satisfied_ratio_of_demanded_luxury_needs(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_ratio_of_demanded_luxury_needs(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_ratio_of_demanded_luxury_needs_size();
void alice_market_resize_satisfied_ratio_of_demanded_luxury_needs(uint32_t api_arg_0_value);
float alice_market_get_life_needs_weights(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_life_needs_weights(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_life_needs_weights_size();
void alice_market_resize_life_needs_weights(uint32_t api_arg_0_value);
float alice_market_get_everyday_needs_weights(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_everyday_needs_weights(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_everyday_needs_weights_size();
void alice_market_resize_everyday_needs_weights(uint32_t api_arg_0_value);
float alice_market_get_luxury_needs_weights(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_luxury_needs_weights(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_luxury_needs_weights_size();
void alice_market_resize_luxury_needs_weights(uint32_t api_arg_0_value);
float alice_market_get_import(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_import(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_import_size();
void alice_market_resize_import(uint32_t api_arg_0_value);
float alice_market_get_export(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_export(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_export_size();
void alice_market_resize_export(uint32_t api_arg_0_value);
float alice_market_get_tariff_collected(int32_t api_arg_0_id);
void alice_market_set_tariff_collected(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_max_throughput(int32_t api_arg_0_id);
void alice_market_set_max_throughput(int32_t api_arg_0_id, float api_arg_1_value);
float alice_market_get_local_consumption_weights(int32_t api_arg_0_id, int32_t api_arg_1_value);
void alice_market_set_local_consumption_weights(int32_t api_arg_0_id, int32_t api_arg_1_value, float api_arg_2_value);
uint32_t alice_market_get_local_consumption_weights_size();
void alice_market_resize_local_consumption_weights(uint32_t api_arg_0_value);
float alice_market_get_demand_per_consumption_category(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_demand_per_consumption_category(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_demand_per_consumption_category_size();
void alice_market_resize_demand_per_consumption_category(uint32_t api_arg_0_value);
float alice_market_get_cost_per_consumption_category(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_cost_per_consumption_category(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_cost_per_consumption_category_size();
void alice_market_resize_cost_per_consumption_category(uint32_t api_arg_0_value);
float alice_market_get_satisfied_demand_ratio_per_consumption_category(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_satisfied_demand_ratio_per_consumption_category(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_satisfied_demand_ratio_per_consumption_category_size();
void alice_market_resize_satisfied_demand_ratio_per_consumption_category(uint32_t api_arg_0_value);
float alice_market_get_commodity_float_buffer_1(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_market_set_commodity_float_buffer_1(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_market_get_commodity_float_buffer_1_size();
void alice_market_resize_commodity_float_buffer_1(uint32_t api_arg_0_value);
int32_t alice_market_get_local_market_as_market(int32_t api_arg_0_id);
int32_t alice_market_get_local_market(int32_t api_arg_0_id);
int32_t alice_market_get_range_supply_route_path_as_origin(int32_t i);
int32_t alice_market_get_index_supply_route_path_as_origin(int32_t i, int32_t subindex);
int32_t alice_market_get_range_army_supply_route_as_origin(int32_t i);
int32_t alice_market_get_index_army_supply_route_as_origin(int32_t i, int32_t subindex);
int32_t alice_market_get_range_navy_supply_route_as_origin(int32_t i);
int32_t alice_market_get_index_navy_supply_route_as_origin(int32_t i, int32_t subindex);
int32_t alice_market_get_range_land_construction_supply_route_as_origin(int32_t i);
int32_t alice_market_get_index_land_construction_supply_route_as_origin(int32_t i, int32_t subindex);
int32_t alice_market_get_range_naval_construction_supply_route_as_origin(int32_t i);
int32_t alice_market_get_index_naval_construction_supply_route_as_origin(int32_t i, int32_t subindex);
int32_t alice_market_get_range_factory_construction_supply_route_as_origin(int32_t i);
int32_t alice_market_get_index_factory_construction_supply_route_as_origin(int32_t i, int32_t subindex);
int32_t alice_market_get_range_building_construction_supply_route_as_origin(int32_t i);
int32_t alice_market_get_index_building_construction_supply_route_as_origin(int32_t i, int32_t subindex);
int32_t alice_create_market();
]]
MARKET = {}
---@param id market_id
---@return number
function MARKET.is_valid(id)
	return ffi.C.alice_market_is_valid(id)
end
---@return number
function MARKET.size()
	return ffi.C.alice_market_size()
end
---@param value number
function MARKET.resize(value)
	return ffi.C.alice_market_resize(value)
end
---@param id market_id
---@return number
function MARKET.get_total_earn(id)
	return ffi.C.alice_market_get_total_earn(id)
end
---@param id market_id
---@param value number
function MARKET.set_total_earn(id, value)
	return ffi.C.alice_market_set_total_earn(id, value)
end
---@param id market_id
---@return number
function MARKET.get_total_paid(id)
	return ffi.C.alice_market_get_total_paid(id)
end
---@param id market_id
---@param value number
function MARKET.set_total_paid(id, value)
	return ffi.C.alice_market_set_total_paid(id, value)
end
---@param id market_id
---@return number
function MARKET.get_gdp(id)
	return ffi.C.alice_market_get_gdp(id)
end
---@param id market_id
---@param value number
function MARKET.set_gdp(id, value)
	return ffi.C.alice_market_set_gdp(id, value)
end
---@param id market_id
---@return number
function MARKET.get_income_scale(id)
	return ffi.C.alice_market_get_income_scale(id)
end
---@param id market_id
---@param value number
function MARKET.set_income_scale(id, value)
	return ffi.C.alice_market_set_income_scale(id, value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_supply(id, index)
	return ffi.C.alice_market_get_supply(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_supply(id, index, value)
	return ffi.C.alice_market_set_supply(id, index, value)
end
---@return number
function MARKET.get_supply_size()
	return ffi.C.alice_market_get_supply_size()
end
---@param value number
function MARKET.resize_supply(value)
	return ffi.C.alice_market_resize_supply(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_demand(id, index)
	return ffi.C.alice_market_get_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_demand(id, index, value)
	return ffi.C.alice_market_set_demand(id, index, value)
end
---@return number
function MARKET.get_demand_size()
	return ffi.C.alice_market_get_demand_size()
end
---@param value number
function MARKET.resize_demand(value)
	return ffi.C.alice_market_resize_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_intermediate_demand(id, index)
	return ffi.C.alice_market_get_intermediate_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_intermediate_demand(id, index, value)
	return ffi.C.alice_market_set_intermediate_demand(id, index, value)
end
---@return number
function MARKET.get_intermediate_demand_size()
	return ffi.C.alice_market_get_intermediate_demand_size()
end
---@param value number
function MARKET.resize_intermediate_demand(value)
	return ffi.C.alice_market_resize_intermediate_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_consumption(id, index)
	return ffi.C.alice_market_get_consumption(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_consumption(id, index, value)
	return ffi.C.alice_market_set_consumption(id, index, value)
end
---@return number
function MARKET.get_consumption_size()
	return ffi.C.alice_market_get_consumption_size()
end
---@param value number
function MARKET.resize_consumption(value)
	return ffi.C.alice_market_resize_consumption(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_stockpile(id, index)
	return ffi.C.alice_market_get_stockpile(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_stockpile(id, index, value)
	return ffi.C.alice_market_set_stockpile(id, index, value)
end
---@return number
function MARKET.get_stockpile_size()
	return ffi.C.alice_market_get_stockpile_size()
end
---@param value number
function MARKET.resize_stockpile(value)
	return ffi.C.alice_market_resize_stockpile(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_government_stockpile(id, index)
	return ffi.C.alice_market_get_government_stockpile(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_government_stockpile(id, index, value)
	return ffi.C.alice_market_set_government_stockpile(id, index, value)
end
---@return number
function MARKET.get_government_stockpile_size()
	return ffi.C.alice_market_get_government_stockpile_size()
end
---@param value number
function MARKET.resize_government_stockpile(value)
	return ffi.C.alice_market_resize_government_stockpile(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_government_stockpile_demand_weights(id, index)
	return ffi.C.alice_market_get_government_stockpile_demand_weights(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_government_stockpile_demand_weights(id, index, value)
	return ffi.C.alice_market_set_government_stockpile_demand_weights(id, index, value)
end
---@return number
function MARKET.get_government_stockpile_demand_weights_size()
	return ffi.C.alice_market_get_government_stockpile_demand_weights_size()
end
---@param value number
function MARKET.resize_government_stockpile_demand_weights(value)
	return ffi.C.alice_market_resize_government_stockpile_demand_weights(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_stockpile_sales(id, index)
	return ffi.C.alice_market_get_stockpile_sales(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_stockpile_sales(id, index, value)
	return ffi.C.alice_market_set_stockpile_sales(id, index, value)
end
---@return number
function MARKET.get_stockpile_sales_size()
	return ffi.C.alice_market_get_stockpile_sales_size()
end
---@param value number
function MARKET.resize_stockpile_sales(value)
	return ffi.C.alice_market_resize_stockpile_sales(value)
end
---@param id market_id
---@return number
function MARKET.get_wealth(id)
	return ffi.C.alice_market_get_wealth(id)
end
---@param id market_id
---@param value number
function MARKET.set_wealth(id, value)
	return ffi.C.alice_market_set_wealth(id, value)
end
---@param id market_id
---@return number
function MARKET.get_import_spending(id)
	return ffi.C.alice_market_get_import_spending(id)
end
---@param id market_id
---@param value number
function MARKET.set_import_spending(id, value)
	return ffi.C.alice_market_set_import_spending(id, value)
end
---@param id market_id
---@return number
function MARKET.get_export_cut(id)
	return ffi.C.alice_market_get_export_cut(id)
end
---@param id market_id
---@param value number
function MARKET.set_export_cut(id, value)
	return ffi.C.alice_market_set_export_cut(id, value)
end
---@param id market_id
---@return number
function MARKET.get_arbitrage(id)
	return ffi.C.alice_market_get_arbitrage(id)
end
---@param id market_id
---@param value number
function MARKET.set_arbitrage(id, value)
	return ffi.C.alice_market_set_arbitrage(id, value)
end
---@param id market_id
---@return number
function MARKET.get_pop_investments(id)
	return ffi.C.alice_market_get_pop_investments(id)
end
---@param id market_id
---@param value number
function MARKET.set_pop_investments(id, value)
	return ffi.C.alice_market_set_pop_investments(id, value)
end
---@param id market_id
---@return number
function MARKET.get_pop_dividends(id)
	return ffi.C.alice_market_get_pop_dividends(id)
end
---@param id market_id
---@param value number
function MARKET.set_pop_dividends(id, value)
	return ffi.C.alice_market_set_pop_dividends(id, value)
end
---@param id market_id
---@return number
function MARKET.get_last_pop_dividends(id)
	return ffi.C.alice_market_get_last_pop_dividends(id)
end
---@param id market_id
---@param value number
function MARKET.set_last_pop_dividends(id, value)
	return ffi.C.alice_market_set_last_pop_dividends(id, value)
end
---@param id market_id
---@return number
function MARKET.get_pop_dividends_national(id)
	return ffi.C.alice_market_get_pop_dividends_national(id)
end
---@param id market_id
---@param value number
function MARKET.set_pop_dividends_national(id, value)
	return ffi.C.alice_market_set_pop_dividends_national(id, value)
end
---@param id market_id
---@return number
function MARKET.get_last_pop_dividends_national(id)
	return ffi.C.alice_market_get_last_pop_dividends_national(id)
end
---@param id market_id
---@param value number
function MARKET.set_last_pop_dividends_national(id, value)
	return ffi.C.alice_market_set_last_pop_dividends_national(id, value)
end
---@param id market_id
---@return number
function MARKET.get_total_port_capacity_supply(id)
	return ffi.C.alice_market_get_total_port_capacity_supply(id)
end
---@param id market_id
---@param value number
function MARKET.set_total_port_capacity_supply(id, value)
	return ffi.C.alice_market_set_total_port_capacity_supply(id, value)
end
---@param id market_id
---@return number
function MARKET.get_total_port_capacity(id)
	return ffi.C.alice_market_get_total_port_capacity(id)
end
---@param id market_id
---@param value number
function MARKET.set_total_port_capacity(id, value)
	return ffi.C.alice_market_set_total_port_capacity(id, value)
end
---@param id market_id
---@return number
function MARKET.get_total_port_capacity_demand(id)
	return ffi.C.alice_market_get_total_port_capacity_demand(id)
end
---@param id market_id
---@param value number
function MARKET.set_total_port_capacity_demand(id, value)
	return ffi.C.alice_market_set_total_port_capacity_demand(id, value)
end
---@param id market_id
---@return number
function MARKET.get_weighted_port_price_cost(id)
	return ffi.C.alice_market_get_weighted_port_price_cost(id)
end
---@param id market_id
---@param value number
function MARKET.set_weighted_port_price_cost(id, value)
	return ffi.C.alice_market_set_weighted_port_price_cost(id, value)
end
---@param id market_id
---@return number
function MARKET.get_total_port_capacity_weight(id)
	return ffi.C.alice_market_get_total_port_capacity_weight(id)
end
---@param id market_id
---@param value number
function MARKET.set_total_port_capacity_weight(id, value)
	return ffi.C.alice_market_set_total_port_capacity_weight(id, value)
end
---@param id market_id
---@return number
function MARKET.get_sales(id)
	return ffi.C.alice_market_get_sales(id)
end
---@param id market_id
---@param value number
function MARKET.set_sales(id, value)
	return ffi.C.alice_market_set_sales(id, value)
end
---@param id market_id
---@return number
function MARKET.get_shipbuilding_refund(id)
	return ffi.C.alice_market_get_shipbuilding_refund(id)
end
---@param id market_id
---@param value number
function MARKET.set_shipbuilding_refund(id, value)
	return ffi.C.alice_market_set_shipbuilding_refund(id, value)
end
---@param id market_id
---@return number
function MARKET.get_shipbuilding_spending_ratio(id)
	return ffi.C.alice_market_get_shipbuilding_spending_ratio(id)
end
---@param id market_id
---@param value number
function MARKET.set_shipbuilding_spending_ratio(id, value)
	return ffi.C.alice_market_set_shipbuilding_spending_ratio(id, value)
end
---@param id market_id
---@return number
function MARKET.get_ships_maintenance_spending_ratio(id)
	return ffi.C.alice_market_get_ships_maintenance_spending_ratio(id)
end
---@param id market_id
---@param value number
function MARKET.set_ships_maintenance_spending_ratio(id, value)
	return ffi.C.alice_market_set_ships_maintenance_spending_ratio(id, value)
end
---@param id market_id
---@return number
function MARKET.get_port_services_weighted_price(id)
	return ffi.C.alice_market_get_port_services_weighted_price(id)
end
---@param id market_id
---@param value number
function MARKET.set_port_services_weighted_price(id, value)
	return ffi.C.alice_market_set_port_services_weighted_price(id, value)
end
---@param id market_id
---@return number
function MARKET.get_port_services_demand(id)
	return ffi.C.alice_market_get_port_services_demand(id)
end
---@param id market_id
---@param value number
function MARKET.set_port_services_demand(id, value)
	return ffi.C.alice_market_set_port_services_demand(id, value)
end
---@param id market_id
---@return number
function MARKET.get_port_services_demand_satisfaction(id)
	return ffi.C.alice_market_get_port_services_demand_satisfaction(id)
end
---@param id market_id
---@param value number
function MARKET.set_port_services_demand_satisfaction(id, value)
	return ffi.C.alice_market_set_port_services_demand_satisfaction(id, value)
end
---@param id market_id
---@return number
function MARKET.get_purchases(id)
	return ffi.C.alice_market_get_purchases(id)
end
---@param id market_id
---@param value number
function MARKET.set_purchases(id, value)
	return ffi.C.alice_market_set_purchases(id, value)
end
---@param id market_id
---@return number
function MARKET.get_trade_house_budget(id)
	return ffi.C.alice_market_get_trade_house_budget(id)
end
---@param id market_id
---@param value number
function MARKET.set_trade_house_budget(id, value)
	return ffi.C.alice_market_set_trade_house_budget(id, value)
end
---@param id market_id
---@return number
function MARKET.get_trade_house_budget_scale(id)
	return ffi.C.alice_market_get_trade_house_budget_scale(id)
end
---@param id market_id
---@param value number
function MARKET.set_trade_house_budget_scale(id, value)
	return ffi.C.alice_market_set_trade_house_budget_scale(id, value)
end
---@param id market_id
---@return number
function MARKET.get_trade_house_budget_import_scale(id)
	return ffi.C.alice_market_get_trade_house_budget_import_scale(id)
end
---@param id market_id
---@param value number
function MARKET.set_trade_house_budget_import_scale(id, value)
	return ffi.C.alice_market_set_trade_house_budget_import_scale(id, value)
end
---@param id market_id
---@return number
function MARKET.get_naval_transportation_supply(id)
	return ffi.C.alice_market_get_naval_transportation_supply(id)
end
---@param id market_id
---@param value number
function MARKET.set_naval_transportation_supply(id, value)
	return ffi.C.alice_market_set_naval_transportation_supply(id, value)
end
---@param id market_id
---@return number
function MARKET.get_naval_transportation_demand(id)
	return ffi.C.alice_market_get_naval_transportation_demand(id)
end
---@param id market_id
---@param value number
function MARKET.set_naval_transportation_demand(id, value)
	return ffi.C.alice_market_set_naval_transportation_demand(id, value)
end
---@param id market_id
---@return number
function MARKET.get_naval_transportation_demand_satisfaction(id)
	return ffi.C.alice_market_get_naval_transportation_demand_satisfaction(id)
end
---@param id market_id
---@param value number
function MARKET.set_naval_transportation_demand_satisfaction(id, value)
	return ffi.C.alice_market_set_naval_transportation_demand_satisfaction(id, value)
end
---@param id market_id
---@return number
function MARKET.get_naval_transportation_price(id)
	return ffi.C.alice_market_get_naval_transportation_price(id)
end
---@param id market_id
---@param value number
function MARKET.set_naval_transportation_price(id, value)
	return ffi.C.alice_market_set_naval_transportation_price(id, value)
end
---@param id market_id
---@return number
function MARKET.get_land_transportation_supply(id)
	return ffi.C.alice_market_get_land_transportation_supply(id)
end
---@param id market_id
---@param value number
function MARKET.set_land_transportation_supply(id, value)
	return ffi.C.alice_market_set_land_transportation_supply(id, value)
end
---@param id market_id
---@return number
function MARKET.get_land_transportation_demand(id)
	return ffi.C.alice_market_get_land_transportation_demand(id)
end
---@param id market_id
---@param value number
function MARKET.set_land_transportation_demand(id, value)
	return ffi.C.alice_market_set_land_transportation_demand(id, value)
end
---@param id market_id
---@return number
function MARKET.get_land_transportation_demand_satisfaction(id)
	return ffi.C.alice_market_get_land_transportation_demand_satisfaction(id)
end
---@param id market_id
---@param value number
function MARKET.set_land_transportation_demand_satisfaction(id, value)
	return ffi.C.alice_market_set_land_transportation_demand_satisfaction(id, value)
end
---@param id market_id
---@return number
function MARKET.get_land_transportation_price(id)
	return ffi.C.alice_market_get_land_transportation_price(id)
end
---@param id market_id
---@param value number
function MARKET.set_land_transportation_price(id, value)
	return ffi.C.alice_market_set_land_transportation_price(id, value)
end
---@param id market_id
---@return number
function MARKET.get_land_transportation_total_weight(id)
	return ffi.C.alice_market_get_land_transportation_total_weight(id)
end
---@param id market_id
---@param value number
function MARKET.set_land_transportation_total_weight(id, value)
	return ffi.C.alice_market_set_land_transportation_total_weight(id, value)
end
---@param id market_id
---@return number
function MARKET.get_naval_transportation_total_weight(id)
	return ffi.C.alice_market_get_naval_transportation_total_weight(id)
end
---@param id market_id
---@param value number
function MARKET.set_naval_transportation_total_weight(id, value)
	return ffi.C.alice_market_set_naval_transportation_total_weight(id, value)
end
---@param id market_id
---@param index unit_type_id
---@return number
function MARKET.get_owned_ships(id, index)
	return ffi.C.alice_market_get_owned_ships(id, index)
end
---@param id market_id
---@param index unit_type_id
---@param value number
function MARKET.set_owned_ships(id, index, value)
	return ffi.C.alice_market_set_owned_ships(id, index, value)
end
---@return number
function MARKET.get_owned_ships_size()
	return ffi.C.alice_market_get_owned_ships_size()
end
---@param value number
function MARKET.resize_owned_ships(value)
	return ffi.C.alice_market_resize_owned_ships(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_price(id, index)
	return ffi.C.alice_market_get_price(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_price(id, index, value)
	return ffi.C.alice_market_set_price(id, index, value)
end
---@return number
function MARKET.get_price_size()
	return ffi.C.alice_market_get_price_size()
end
---@param value number
function MARKET.resize_price(value)
	return ffi.C.alice_market_resize_price(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_price_confidence(id, index)
	return ffi.C.alice_market_get_price_confidence(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_price_confidence(id, index, value)
	return ffi.C.alice_market_set_price_confidence(id, index, value)
end
---@return number
function MARKET.get_price_confidence_size()
	return ffi.C.alice_market_get_price_confidence_size()
end
---@param value number
function MARKET.resize_price_confidence(value)
	return ffi.C.alice_market_resize_price_confidence(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_army_demand(id, index)
	return ffi.C.alice_market_get_army_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_army_demand(id, index, value)
	return ffi.C.alice_market_set_army_demand(id, index, value)
end
---@return number
function MARKET.get_army_demand_size()
	return ffi.C.alice_market_get_army_demand_size()
end
---@param value number
function MARKET.resize_army_demand(value)
	return ffi.C.alice_market_resize_army_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_navy_demand(id, index)
	return ffi.C.alice_market_get_navy_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_navy_demand(id, index, value)
	return ffi.C.alice_market_set_navy_demand(id, index, value)
end
---@return number
function MARKET.get_navy_demand_size()
	return ffi.C.alice_market_get_navy_demand_size()
end
---@param value number
function MARKET.resize_navy_demand(value)
	return ffi.C.alice_market_resize_navy_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_government_stockpile_demand(id, index)
	return ffi.C.alice_market_get_government_stockpile_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_government_stockpile_demand(id, index, value)
	return ffi.C.alice_market_set_government_stockpile_demand(id, index, value)
end
---@return number
function MARKET.get_government_stockpile_demand_size()
	return ffi.C.alice_market_get_government_stockpile_demand_size()
end
---@param value number
function MARKET.resize_government_stockpile_demand(value)
	return ffi.C.alice_market_resize_government_stockpile_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_government_construction_demand(id, index)
	return ffi.C.alice_market_get_government_construction_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_government_construction_demand(id, index, value)
	return ffi.C.alice_market_set_government_construction_demand(id, index, value)
end
---@return number
function MARKET.get_government_construction_demand_size()
	return ffi.C.alice_market_get_government_construction_demand_size()
end
---@param value number
function MARKET.resize_government_construction_demand(value)
	return ffi.C.alice_market_resize_government_construction_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_private_construction_demand(id, index)
	return ffi.C.alice_market_get_private_construction_demand(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_private_construction_demand(id, index, value)
	return ffi.C.alice_market_set_private_construction_demand(id, index, value)
end
---@return number
function MARKET.get_private_construction_demand_size()
	return ffi.C.alice_market_get_private_construction_demand_size()
end
---@param value number
function MARKET.resize_private_construction_demand(value)
	return ffi.C.alice_market_resize_private_construction_demand(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_aggregated_demand_history(id, index)
	return ffi.C.alice_market_get_aggregated_demand_history(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_aggregated_demand_history(id, index, value)
	return ffi.C.alice_market_set_aggregated_demand_history(id, index, value)
end
---@return number
function MARKET.get_aggregated_demand_history_size()
	return ffi.C.alice_market_get_aggregated_demand_history_size()
end
---@param value number
function MARKET.resize_aggregated_demand_history(value)
	return ffi.C.alice_market_resize_aggregated_demand_history(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_aggregated_supply_history(id, index)
	return ffi.C.alice_market_get_aggregated_supply_history(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_aggregated_supply_history(id, index, value)
	return ffi.C.alice_market_set_aggregated_supply_history(id, index, value)
end
---@return number
function MARKET.get_aggregated_supply_history_size()
	return ffi.C.alice_market_get_aggregated_supply_history_size()
end
---@param value number
function MARKET.resize_aggregated_supply_history(value)
	return ffi.C.alice_market_resize_aggregated_supply_history(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_expected_probability_to_buy(id, index)
	return ffi.C.alice_market_get_expected_probability_to_buy(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_expected_probability_to_buy(id, index, value)
	return ffi.C.alice_market_set_expected_probability_to_buy(id, index, value)
end
---@return number
function MARKET.get_expected_probability_to_buy_size()
	return ffi.C.alice_market_get_expected_probability_to_buy_size()
end
---@param value number
function MARKET.resize_expected_probability_to_buy(value)
	return ffi.C.alice_market_resize_expected_probability_to_buy(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_actual_probability_to_buy(id, index)
	return ffi.C.alice_market_get_actual_probability_to_buy(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_actual_probability_to_buy(id, index, value)
	return ffi.C.alice_market_set_actual_probability_to_buy(id, index, value)
end
---@return number
function MARKET.get_actual_probability_to_buy_size()
	return ffi.C.alice_market_get_actual_probability_to_buy_size()
end
---@param value number
function MARKET.resize_actual_probability_to_buy(value)
	return ffi.C.alice_market_resize_actual_probability_to_buy(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_expected_probability_to_sell(id, index)
	return ffi.C.alice_market_get_expected_probability_to_sell(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_expected_probability_to_sell(id, index, value)
	return ffi.C.alice_market_set_expected_probability_to_sell(id, index, value)
end
---@return number
function MARKET.get_expected_probability_to_sell_size()
	return ffi.C.alice_market_get_expected_probability_to_sell_size()
end
---@param value number
function MARKET.resize_expected_probability_to_sell(value)
	return ffi.C.alice_market_resize_expected_probability_to_sell(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_actual_probability_to_sell(id, index)
	return ffi.C.alice_market_get_actual_probability_to_sell(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_actual_probability_to_sell(id, index, value)
	return ffi.C.alice_market_set_actual_probability_to_sell(id, index, value)
end
---@return number
function MARKET.get_actual_probability_to_sell_size()
	return ffi.C.alice_market_get_actual_probability_to_sell_size()
end
---@param value number
function MARKET.resize_actual_probability_to_sell(value)
	return ffi.C.alice_market_resize_actual_probability_to_sell(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_life_needs_costs(id, index)
	return ffi.C.alice_market_get_life_needs_costs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_life_needs_costs(id, index, value)
	return ffi.C.alice_market_set_life_needs_costs(id, index, value)
end
---@return number
function MARKET.get_life_needs_costs_size()
	return ffi.C.alice_market_get_life_needs_costs_size()
end
---@param value number
function MARKET.resize_life_needs_costs(value)
	return ffi.C.alice_market_resize_life_needs_costs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_everyday_needs_costs(id, index)
	return ffi.C.alice_market_get_everyday_needs_costs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_everyday_needs_costs(id, index, value)
	return ffi.C.alice_market_set_everyday_needs_costs(id, index, value)
end
---@return number
function MARKET.get_everyday_needs_costs_size()
	return ffi.C.alice_market_get_everyday_needs_costs_size()
end
---@param value number
function MARKET.resize_everyday_needs_costs(value)
	return ffi.C.alice_market_resize_everyday_needs_costs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_luxury_needs_costs(id, index)
	return ffi.C.alice_market_get_luxury_needs_costs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_luxury_needs_costs(id, index, value)
	return ffi.C.alice_market_set_luxury_needs_costs(id, index, value)
end
---@return number
function MARKET.get_luxury_needs_costs_size()
	return ffi.C.alice_market_get_luxury_needs_costs_size()
end
---@param value number
function MARKET.resize_luxury_needs_costs(value)
	return ffi.C.alice_market_resize_luxury_needs_costs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_life_needs_scale(id, index)
	return ffi.C.alice_market_get_life_needs_scale(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_life_needs_scale(id, index, value)
	return ffi.C.alice_market_set_life_needs_scale(id, index, value)
end
---@return number
function MARKET.get_life_needs_scale_size()
	return ffi.C.alice_market_get_life_needs_scale_size()
end
---@param value number
function MARKET.resize_life_needs_scale(value)
	return ffi.C.alice_market_resize_life_needs_scale(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_everyday_needs_scale(id, index)
	return ffi.C.alice_market_get_everyday_needs_scale(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_everyday_needs_scale(id, index, value)
	return ffi.C.alice_market_set_everyday_needs_scale(id, index, value)
end
---@return number
function MARKET.get_everyday_needs_scale_size()
	return ffi.C.alice_market_get_everyday_needs_scale_size()
end
---@param value number
function MARKET.resize_everyday_needs_scale(value)
	return ffi.C.alice_market_resize_everyday_needs_scale(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_luxury_needs_scale(id, index)
	return ffi.C.alice_market_get_luxury_needs_scale(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_luxury_needs_scale(id, index, value)
	return ffi.C.alice_market_set_luxury_needs_scale(id, index, value)
end
---@return number
function MARKET.get_luxury_needs_scale_size()
	return ffi.C.alice_market_get_luxury_needs_scale_size()
end
---@param value number
function MARKET.resize_luxury_needs_scale(value)
	return ffi.C.alice_market_resize_luxury_needs_scale(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_satisfied_ratio_of_max_life_needs(id, index)
	return ffi.C.alice_market_get_satisfied_ratio_of_max_life_needs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_satisfied_ratio_of_max_life_needs(id, index, value)
	return ffi.C.alice_market_set_satisfied_ratio_of_max_life_needs(id, index, value)
end
---@return number
function MARKET.get_satisfied_ratio_of_max_life_needs_size()
	return ffi.C.alice_market_get_satisfied_ratio_of_max_life_needs_size()
end
---@param value number
function MARKET.resize_satisfied_ratio_of_max_life_needs(value)
	return ffi.C.alice_market_resize_satisfied_ratio_of_max_life_needs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_satisfied_ratio_of_max_everyday_needs(id, index)
	return ffi.C.alice_market_get_satisfied_ratio_of_max_everyday_needs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_satisfied_ratio_of_max_everyday_needs(id, index, value)
	return ffi.C.alice_market_set_satisfied_ratio_of_max_everyday_needs(id, index, value)
end
---@return number
function MARKET.get_satisfied_ratio_of_max_everyday_needs_size()
	return ffi.C.alice_market_get_satisfied_ratio_of_max_everyday_needs_size()
end
---@param value number
function MARKET.resize_satisfied_ratio_of_max_everyday_needs(value)
	return ffi.C.alice_market_resize_satisfied_ratio_of_max_everyday_needs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_satisfied_ratio_of_max_luxury_needs(id, index)
	return ffi.C.alice_market_get_satisfied_ratio_of_max_luxury_needs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_satisfied_ratio_of_max_luxury_needs(id, index, value)
	return ffi.C.alice_market_set_satisfied_ratio_of_max_luxury_needs(id, index, value)
end
---@return number
function MARKET.get_satisfied_ratio_of_max_luxury_needs_size()
	return ffi.C.alice_market_get_satisfied_ratio_of_max_luxury_needs_size()
end
---@param value number
function MARKET.resize_satisfied_ratio_of_max_luxury_needs(value)
	return ffi.C.alice_market_resize_satisfied_ratio_of_max_luxury_needs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_satisfied_ratio_of_demanded_life_needs(id, index)
	return ffi.C.alice_market_get_satisfied_ratio_of_demanded_life_needs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_satisfied_ratio_of_demanded_life_needs(id, index, value)
	return ffi.C.alice_market_set_satisfied_ratio_of_demanded_life_needs(id, index, value)
end
---@return number
function MARKET.get_satisfied_ratio_of_demanded_life_needs_size()
	return ffi.C.alice_market_get_satisfied_ratio_of_demanded_life_needs_size()
end
---@param value number
function MARKET.resize_satisfied_ratio_of_demanded_life_needs(value)
	return ffi.C.alice_market_resize_satisfied_ratio_of_demanded_life_needs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_satisfied_ratio_of_demanded_everyday_needs(id, index)
	return ffi.C.alice_market_get_satisfied_ratio_of_demanded_everyday_needs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_satisfied_ratio_of_demanded_everyday_needs(id, index, value)
	return ffi.C.alice_market_set_satisfied_ratio_of_demanded_everyday_needs(id, index, value)
end
---@return number
function MARKET.get_satisfied_ratio_of_demanded_everyday_needs_size()
	return ffi.C.alice_market_get_satisfied_ratio_of_demanded_everyday_needs_size()
end
---@param value number
function MARKET.resize_satisfied_ratio_of_demanded_everyday_needs(value)
	return ffi.C.alice_market_resize_satisfied_ratio_of_demanded_everyday_needs(value)
end
---@param id market_id
---@param index pop_type_id
---@return number
function MARKET.get_satisfied_ratio_of_demanded_luxury_needs(id, index)
	return ffi.C.alice_market_get_satisfied_ratio_of_demanded_luxury_needs(id, index)
end
---@param id market_id
---@param index pop_type_id
---@param value number
function MARKET.set_satisfied_ratio_of_demanded_luxury_needs(id, index, value)
	return ffi.C.alice_market_set_satisfied_ratio_of_demanded_luxury_needs(id, index, value)
end
---@return number
function MARKET.get_satisfied_ratio_of_demanded_luxury_needs_size()
	return ffi.C.alice_market_get_satisfied_ratio_of_demanded_luxury_needs_size()
end
---@param value number
function MARKET.resize_satisfied_ratio_of_demanded_luxury_needs(value)
	return ffi.C.alice_market_resize_satisfied_ratio_of_demanded_luxury_needs(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_life_needs_weights(id, index)
	return ffi.C.alice_market_get_life_needs_weights(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_life_needs_weights(id, index, value)
	return ffi.C.alice_market_set_life_needs_weights(id, index, value)
end
---@return number
function MARKET.get_life_needs_weights_size()
	return ffi.C.alice_market_get_life_needs_weights_size()
end
---@param value number
function MARKET.resize_life_needs_weights(value)
	return ffi.C.alice_market_resize_life_needs_weights(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_everyday_needs_weights(id, index)
	return ffi.C.alice_market_get_everyday_needs_weights(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_everyday_needs_weights(id, index, value)
	return ffi.C.alice_market_set_everyday_needs_weights(id, index, value)
end
---@return number
function MARKET.get_everyday_needs_weights_size()
	return ffi.C.alice_market_get_everyday_needs_weights_size()
end
---@param value number
function MARKET.resize_everyday_needs_weights(value)
	return ffi.C.alice_market_resize_everyday_needs_weights(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_luxury_needs_weights(id, index)
	return ffi.C.alice_market_get_luxury_needs_weights(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_luxury_needs_weights(id, index, value)
	return ffi.C.alice_market_set_luxury_needs_weights(id, index, value)
end
---@return number
function MARKET.get_luxury_needs_weights_size()
	return ffi.C.alice_market_get_luxury_needs_weights_size()
end
---@param value number
function MARKET.resize_luxury_needs_weights(value)
	return ffi.C.alice_market_resize_luxury_needs_weights(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_import(id, index)
	return ffi.C.alice_market_get_import(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_import(id, index, value)
	return ffi.C.alice_market_set_import(id, index, value)
end
---@return number
function MARKET.get_import_size()
	return ffi.C.alice_market_get_import_size()
end
---@param value number
function MARKET.resize_import(value)
	return ffi.C.alice_market_resize_import(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_export(id, index)
	return ffi.C.alice_market_get_export(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_export(id, index, value)
	return ffi.C.alice_market_set_export(id, index, value)
end
---@return number
function MARKET.get_export_size()
	return ffi.C.alice_market_get_export_size()
end
---@param value number
function MARKET.resize_export(value)
	return ffi.C.alice_market_resize_export(value)
end
---@param id market_id
---@return number
function MARKET.get_tariff_collected(id)
	return ffi.C.alice_market_get_tariff_collected(id)
end
---@param id market_id
---@param value number
function MARKET.set_tariff_collected(id, value)
	return ffi.C.alice_market_set_tariff_collected(id, value)
end
---@param id market_id
---@return number
function MARKET.get_max_throughput(id)
	return ffi.C.alice_market_get_max_throughput(id)
end
---@param id market_id
---@param value number
function MARKET.set_max_throughput(id, value)
	return ffi.C.alice_market_set_max_throughput(id, value)
end
---@param id market_id
---@param index number
---@return number
function MARKET.get_local_consumption_weights(id, index)
	return ffi.C.alice_market_get_local_consumption_weights(id, index)
end
---@param id market_id
---@param index number
---@param value number
function MARKET.set_local_consumption_weights(id, index, value)
	return ffi.C.alice_market_set_local_consumption_weights(id, index, value)
end
---@return number
function MARKET.get_local_consumption_weights_size()
	return ffi.C.alice_market_get_local_consumption_weights_size()
end
---@param value number
function MARKET.resize_local_consumption_weights(value)
	return ffi.C.alice_market_resize_local_consumption_weights(value)
end
---@param id market_id
---@param index consumption_category_id
---@return number
function MARKET.get_demand_per_consumption_category(id, index)
	return ffi.C.alice_market_get_demand_per_consumption_category(id, index)
end
---@param id market_id
---@param index consumption_category_id
---@param value number
function MARKET.set_demand_per_consumption_category(id, index, value)
	return ffi.C.alice_market_set_demand_per_consumption_category(id, index, value)
end
---@return number
function MARKET.get_demand_per_consumption_category_size()
	return ffi.C.alice_market_get_demand_per_consumption_category_size()
end
---@param value number
function MARKET.resize_demand_per_consumption_category(value)
	return ffi.C.alice_market_resize_demand_per_consumption_category(value)
end
---@param id market_id
---@param index consumption_category_id
---@return number
function MARKET.get_cost_per_consumption_category(id, index)
	return ffi.C.alice_market_get_cost_per_consumption_category(id, index)
end
---@param id market_id
---@param index consumption_category_id
---@param value number
function MARKET.set_cost_per_consumption_category(id, index, value)
	return ffi.C.alice_market_set_cost_per_consumption_category(id, index, value)
end
---@return number
function MARKET.get_cost_per_consumption_category_size()
	return ffi.C.alice_market_get_cost_per_consumption_category_size()
end
---@param value number
function MARKET.resize_cost_per_consumption_category(value)
	return ffi.C.alice_market_resize_cost_per_consumption_category(value)
end
---@param id market_id
---@param index consumption_category_id
---@return number
function MARKET.get_satisfied_demand_ratio_per_consumption_category(id, index)
	return ffi.C.alice_market_get_satisfied_demand_ratio_per_consumption_category(id, index)
end
---@param id market_id
---@param index consumption_category_id
---@param value number
function MARKET.set_satisfied_demand_ratio_per_consumption_category(id, index, value)
	return ffi.C.alice_market_set_satisfied_demand_ratio_per_consumption_category(id, index, value)
end
---@return number
function MARKET.get_satisfied_demand_ratio_per_consumption_category_size()
	return ffi.C.alice_market_get_satisfied_demand_ratio_per_consumption_category_size()
end
---@param value number
function MARKET.resize_satisfied_demand_ratio_per_consumption_category(value)
	return ffi.C.alice_market_resize_satisfied_demand_ratio_per_consumption_category(value)
end
---@param id market_id
---@param index commodity_id
---@return number
function MARKET.get_commodity_float_buffer_1(id, index)
	return ffi.C.alice_market_get_commodity_float_buffer_1(id, index)
end
---@param id market_id
---@param index commodity_id
---@param value number
function MARKET.set_commodity_float_buffer_1(id, index, value)
	return ffi.C.alice_market_set_commodity_float_buffer_1(id, index, value)
end
---@return number
function MARKET.get_commodity_float_buffer_1_size()
	return ffi.C.alice_market_get_commodity_float_buffer_1_size()
end
---@param value number
function MARKET.resize_commodity_float_buffer_1(value)
	return ffi.C.alice_market_resize_commodity_float_buffer_1(value)
end
---@param id market_id
---@return local_market_id
function MARKET.get_local_market_as_market(id)
	return ffi.C.alice_market_get_local_market_as_market(id)
end
---@param id market_id
---@return local_market_id
function MARKET.get_local_market(id)
	return ffi.C.alice_market_get_local_market(id)
end
---@param id market_id
---@return number
function MARKET.get_range_length_supply_route_path(id)
	return ffi.C.alice_market_get_range_supply_route_path_as_origin(id)
end
---@param id market_id
---@param index number
---@return supply_route_path_id
function MARKET.get_item_from_range_supply_route_path(id, index)
	return ffi.C.alice_market_get_index_supply_route_path_as_origin(id, index)
end
---@param id market_id
---@return number
function MARKET.get_range_length_army_supply_route(id)
	return ffi.C.alice_market_get_range_army_supply_route_as_origin(id)
end
---@param id market_id
---@param index number
---@return army_supply_route_id
function MARKET.get_item_from_range_army_supply_route(id, index)
	return ffi.C.alice_market_get_index_army_supply_route_as_origin(id, index)
end
---@param id market_id
---@return number
function MARKET.get_range_length_navy_supply_route(id)
	return ffi.C.alice_market_get_range_navy_supply_route_as_origin(id)
end
---@param id market_id
---@param index number
---@return navy_supply_route_id
function MARKET.get_item_from_range_navy_supply_route(id, index)
	return ffi.C.alice_market_get_index_navy_supply_route_as_origin(id, index)
end
---@param id market_id
---@return number
function MARKET.get_range_length_land_construction_supply_route(id)
	return ffi.C.alice_market_get_range_land_construction_supply_route_as_origin(id)
end
---@param id market_id
---@param index number
---@return land_construction_supply_route_id
function MARKET.get_item_from_range_land_construction_supply_route(id, index)
	return ffi.C.alice_market_get_index_land_construction_supply_route_as_origin(id, index)
end
---@param id market_id
---@return number
function MARKET.get_range_length_naval_construction_supply_route(id)
	return ffi.C.alice_market_get_range_naval_construction_supply_route_as_origin(id)
end
---@param id market_id
---@param index number
---@return naval_construction_supply_route_id
function MARKET.get_item_from_range_naval_construction_supply_route(id, index)
	return ffi.C.alice_market_get_index_naval_construction_supply_route_as_origin(id, index)
end
---@param id market_id
---@return number
function MARKET.get_range_length_factory_construction_supply_route(id)
	return ffi.C.alice_market_get_range_factory_construction_supply_route_as_origin(id)
end
---@param id market_id
---@param index number
---@return factory_construction_supply_route_id
function MARKET.get_item_from_range_factory_construction_supply_route(id, index)
	return ffi.C.alice_market_get_index_factory_construction_supply_route_as_origin(id, index)
end
---@param id market_id
---@return number
function MARKET.get_range_length_building_construction_supply_route(id)
	return ffi.C.alice_market_get_range_building_construction_supply_route_as_origin(id)
end
---@param id market_id
---@param index number
---@return building_construction_supply_route_id
function MARKET.get_item_from_range_building_construction_supply_route(id, index)
	return ffi.C.alice_market_get_index_building_construction_supply_route_as_origin(id, index)
end
---@return market_id
function MARKET.create()
	return ffi.C.alice_create_market()
end
