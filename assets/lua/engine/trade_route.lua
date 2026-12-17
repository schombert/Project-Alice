-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_trade_route_is_valid(int32_t api_arg_0_id);
uint32_t alice_trade_route_size();
void alice_trade_route_resize(uint32_t api_arg_0_value);
int32_t alice_trade_route_get_owner(int32_t api_arg_0_id);
void alice_trade_route_set_owner(int32_t api_arg_0_id, int32_t api_arg_1_id);
float alice_trade_route_get_origin_earn(int32_t api_arg_0_id);
void alice_trade_route_set_origin_earn(int32_t api_arg_0_id, float api_arg_1_value);
float alice_trade_route_get_target_pay(int32_t api_arg_0_id);
void alice_trade_route_set_target_pay(int32_t api_arg_0_id, float api_arg_1_value);
float alice_trade_route_get_origin_cut_rate(int32_t api_arg_0_id);
void alice_trade_route_set_origin_cut_rate(int32_t api_arg_0_id, float api_arg_1_value);
float alice_trade_route_get_owner_balance(int32_t api_arg_0_id);
void alice_trade_route_set_owner_balance(int32_t api_arg_0_id, float api_arg_1_value);
float alice_trade_route_get_distance_km(int32_t api_arg_0_id);
void alice_trade_route_set_distance_km(int32_t api_arg_0_id, float api_arg_1_value);
bool alice_trade_route_get_is_sea_route(int32_t api_arg_0_id);
void alice_trade_route_set_is_sea_route(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_trade_route_get_is_trade_forbidden(int32_t api_arg_0_id);
void alice_trade_route_set_is_trade_forbidden(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_trade_route_get_is_tariff_applied_origin(int32_t api_arg_0_id);
void alice_trade_route_set_is_tariff_applied_origin(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_trade_route_get_is_tariff_applied_target(int32_t api_arg_0_id);
void alice_trade_route_set_is_tariff_applied_target(int32_t api_arg_0_id, bool api_arg_1_value);
float alice_trade_route_get_volume(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_trade_route_set_volume(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_trade_route_get_volume_size();
void alice_trade_route_resize_volume(uint32_t api_arg_0_value);
int32_t alice_trade_route_get_origin(int32_t api_arg_0_id);
void alice_trade_route_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_trade_route_try_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_trade_route_get_target(int32_t api_arg_0_id);
void alice_trade_route_set_target(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_trade_route_try_set_target(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_trade_route(int32_t p1, int32_t p2); 
int32_t alice_force_create_trade_route(int32_t p1, int32_t p2); 
]]
TRADE_ROUTE = {}
---@param id trade_route_id
---@return number
function TRADE_ROUTE.is_valid(id)
	return ffi.C.alice_trade_route_is_valid(id)
end
---@return number
function TRADE_ROUTE.size()
	return ffi.C.alice_trade_route_size()
end
---@param value number
function TRADE_ROUTE.resize(value)
	return ffi.C.alice_trade_route_resize(value)
end
---@param id trade_route_id
---@return market_id
function TRADE_ROUTE.get_owner(id)
	return ffi.C.alice_trade_route_get_owner(id)
end
---@param id trade_route_id
---@param value market_id
function TRADE_ROUTE.set_owner(id, value)
	return ffi.C.alice_trade_route_set_owner(id, value)
end
---@param id trade_route_id
---@return number
function TRADE_ROUTE.get_origin_earn(id)
	return ffi.C.alice_trade_route_get_origin_earn(id)
end
---@param id trade_route_id
---@param value number
function TRADE_ROUTE.set_origin_earn(id, value)
	return ffi.C.alice_trade_route_set_origin_earn(id, value)
end
---@param id trade_route_id
---@return number
function TRADE_ROUTE.get_target_pay(id)
	return ffi.C.alice_trade_route_get_target_pay(id)
end
---@param id trade_route_id
---@param value number
function TRADE_ROUTE.set_target_pay(id, value)
	return ffi.C.alice_trade_route_set_target_pay(id, value)
end
---@param id trade_route_id
---@return number
function TRADE_ROUTE.get_origin_cut_rate(id)
	return ffi.C.alice_trade_route_get_origin_cut_rate(id)
end
---@param id trade_route_id
---@param value number
function TRADE_ROUTE.set_origin_cut_rate(id, value)
	return ffi.C.alice_trade_route_set_origin_cut_rate(id, value)
end
---@param id trade_route_id
---@return number
function TRADE_ROUTE.get_owner_balance(id)
	return ffi.C.alice_trade_route_get_owner_balance(id)
end
---@param id trade_route_id
---@param value number
function TRADE_ROUTE.set_owner_balance(id, value)
	return ffi.C.alice_trade_route_set_owner_balance(id, value)
end
---@param id trade_route_id
---@return number
function TRADE_ROUTE.get_distance_km(id)
	return ffi.C.alice_trade_route_get_distance_km(id)
end
---@param id trade_route_id
---@param value number
function TRADE_ROUTE.set_distance_km(id, value)
	return ffi.C.alice_trade_route_set_distance_km(id, value)
end
---@param id trade_route_id
---@return boolean
function TRADE_ROUTE.get_is_sea_route(id)
	return ffi.C.alice_trade_route_get_is_sea_route(id)
end
---@param id trade_route_id
---@param value boolean
function TRADE_ROUTE.set_is_sea_route(id, value)
	return ffi.C.alice_trade_route_set_is_sea_route(id, value)
end
---@param id trade_route_id
---@return boolean
function TRADE_ROUTE.get_is_trade_forbidden(id)
	return ffi.C.alice_trade_route_get_is_trade_forbidden(id)
end
---@param id trade_route_id
---@param value boolean
function TRADE_ROUTE.set_is_trade_forbidden(id, value)
	return ffi.C.alice_trade_route_set_is_trade_forbidden(id, value)
end
---@param id trade_route_id
---@return boolean
function TRADE_ROUTE.get_is_tariff_applied_origin(id)
	return ffi.C.alice_trade_route_get_is_tariff_applied_origin(id)
end
---@param id trade_route_id
---@param value boolean
function TRADE_ROUTE.set_is_tariff_applied_origin(id, value)
	return ffi.C.alice_trade_route_set_is_tariff_applied_origin(id, value)
end
---@param id trade_route_id
---@return boolean
function TRADE_ROUTE.get_is_tariff_applied_target(id)
	return ffi.C.alice_trade_route_get_is_tariff_applied_target(id)
end
---@param id trade_route_id
---@param value boolean
function TRADE_ROUTE.set_is_tariff_applied_target(id, value)
	return ffi.C.alice_trade_route_set_is_tariff_applied_target(id, value)
end
---@param id trade_route_id
---@param index commodity_id
---@return number
function TRADE_ROUTE.get_volume(id, index)
	return ffi.C.alice_trade_route_get_volume(id, index)
end
---@param id trade_route_id
---@param index commodity_id
---@param value number
function TRADE_ROUTE.set_volume(id, index, value)
	return ffi.C.alice_trade_route_set_volume(id, index, value)
end
---@return number
function TRADE_ROUTE.get_volume_size()
	return ffi.C.alice_trade_route_get_volume_size()
end
---@param value number
function TRADE_ROUTE.resize_volume(value)
	return ffi.C.alice_trade_route_resize_volume(value)
end
---@param id trade_route_id
---@return market_id
function TRADE_ROUTE.get_origin(id)
	return ffi.C.alice_trade_route_get_origin(id)
end
---@param id trade_route_id
---@param linked_id market_id
function TRADE_ROUTE.set_origin(id, linked_id)
	return ffi.C.alice_trade_route_set_origin(id, linked_id)
end
---@param id trade_route_id
---@param linked_id market_id
function TRADE_ROUTE.try_set_origin(id, linked_id)
	return ffi.C.alice_trade_route_try_set_origin(id, linked_id)
end
---@param id trade_route_id
---@return market_id
function TRADE_ROUTE.get_target(id)
	return ffi.C.alice_trade_route_get_target(id)
end
---@param id trade_route_id
---@param linked_id market_id
function TRADE_ROUTE.set_target(id, linked_id)
	return ffi.C.alice_trade_route_set_target(id, linked_id)
end
---@param id trade_route_id
---@param linked_id market_id
function TRADE_ROUTE.try_set_target(id, linked_id)
	return ffi.C.alice_trade_route_try_set_target(id, linked_id)
end
---@param market_id_1 market_id
---@param market_id_2 market_id
---@return trade_route_id
function TRADE_ROUTE.try_create(market_id_1, market_id_2)
	return ffi.C.alice_try_create_trade_route(market_id_1, market_id_2)
end
---@param market_id_1 market_id
---@param market_id_2 market_id
---@return trade_route_id
function TRADE_ROUTE.force_create(market_id_1, market_id_2)
	return ffi.C.alice_force_create_trade_route(market_id_1, market_id_2)
end
