-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_navy_supply_route_is_valid(int32_t api_arg_0_id);
uint32_t alice_navy_supply_route_size();
void alice_navy_supply_route_resize(uint32_t api_arg_0_value);
uint8_t alice_navy_supply_route_get_inactive_days(int32_t api_arg_0_id);
void alice_navy_supply_route_set_inactive_days(int32_t api_arg_0_id, uint8_t api_arg_1_value);
bool alice_navy_supply_route_get_is_active(int32_t api_arg_0_id);
void alice_navy_supply_route_set_is_active(int32_t api_arg_0_id, bool api_arg_1_value);
float alice_navy_supply_route_get_buffered_supply_goods(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_navy_supply_route_set_buffered_supply_goods(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_navy_supply_route_get_buffered_supply_goods_size();
void alice_navy_supply_route_resize_buffered_supply_goods(uint32_t api_arg_0_value);
float alice_navy_supply_route_get_buffered_reinforcement_goods(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_navy_supply_route_set_buffered_reinforcement_goods(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_navy_supply_route_get_buffered_reinforcement_goods_size();
void alice_navy_supply_route_resize_buffered_reinforcement_goods(uint32_t api_arg_0_value);
int32_t alice_navy_supply_route_get_navy(int32_t api_arg_0_id);
void alice_navy_supply_route_set_navy(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_navy_supply_route_try_set_navy(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_navy_supply_route_get_origin(int32_t api_arg_0_id);
void alice_navy_supply_route_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_navy_supply_route_try_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_navy_supply_route_get_navy_route_path_as_route(int32_t api_arg_0_id);
int32_t alice_navy_supply_route_get_navy_route_path(int32_t api_arg_0_id);
int32_t alice_try_create_navy_supply_route(int32_t p1, int32_t p2); 
int32_t alice_force_create_navy_supply_route(int32_t p1, int32_t p2); 
]]
NAVY_SUPPLY_ROUTE = {}
---@param id navy_supply_route_id
---@return number
function NAVY_SUPPLY_ROUTE.is_valid(id)
	return ffi.C.alice_navy_supply_route_is_valid(id)
end
---@return number
function NAVY_SUPPLY_ROUTE.size()
	return ffi.C.alice_navy_supply_route_size()
end
---@param value number
function NAVY_SUPPLY_ROUTE.resize(value)
	return ffi.C.alice_navy_supply_route_resize(value)
end
---@param id navy_supply_route_id
---@return number
function NAVY_SUPPLY_ROUTE.get_inactive_days(id)
	return ffi.C.alice_navy_supply_route_get_inactive_days(id)
end
---@param id navy_supply_route_id
---@param value number
function NAVY_SUPPLY_ROUTE.set_inactive_days(id, value)
	return ffi.C.alice_navy_supply_route_set_inactive_days(id, value)
end
---@param id navy_supply_route_id
---@return boolean
function NAVY_SUPPLY_ROUTE.get_is_active(id)
	return ffi.C.alice_navy_supply_route_get_is_active(id)
end
---@param id navy_supply_route_id
---@param value boolean
function NAVY_SUPPLY_ROUTE.set_is_active(id, value)
	return ffi.C.alice_navy_supply_route_set_is_active(id, value)
end
---@param id navy_supply_route_id
---@param index unit_supply_commodity_id
---@return number
function NAVY_SUPPLY_ROUTE.get_buffered_supply_goods(id, index)
	return ffi.C.alice_navy_supply_route_get_buffered_supply_goods(id, index)
end
---@param id navy_supply_route_id
---@param index unit_supply_commodity_id
---@param value number
function NAVY_SUPPLY_ROUTE.set_buffered_supply_goods(id, index, value)
	return ffi.C.alice_navy_supply_route_set_buffered_supply_goods(id, index, value)
end
---@return number
function NAVY_SUPPLY_ROUTE.get_buffered_supply_goods_size()
	return ffi.C.alice_navy_supply_route_get_buffered_supply_goods_size()
end
---@param value number
function NAVY_SUPPLY_ROUTE.resize_buffered_supply_goods(value)
	return ffi.C.alice_navy_supply_route_resize_buffered_supply_goods(value)
end
---@param id navy_supply_route_id
---@param index unit_build_commodity_id
---@return number
function NAVY_SUPPLY_ROUTE.get_buffered_reinforcement_goods(id, index)
	return ffi.C.alice_navy_supply_route_get_buffered_reinforcement_goods(id, index)
end
---@param id navy_supply_route_id
---@param index unit_build_commodity_id
---@param value number
function NAVY_SUPPLY_ROUTE.set_buffered_reinforcement_goods(id, index, value)
	return ffi.C.alice_navy_supply_route_set_buffered_reinforcement_goods(id, index, value)
end
---@return number
function NAVY_SUPPLY_ROUTE.get_buffered_reinforcement_goods_size()
	return ffi.C.alice_navy_supply_route_get_buffered_reinforcement_goods_size()
end
---@param value number
function NAVY_SUPPLY_ROUTE.resize_buffered_reinforcement_goods(value)
	return ffi.C.alice_navy_supply_route_resize_buffered_reinforcement_goods(value)
end
---@param id navy_supply_route_id
---@return navy_id
function NAVY_SUPPLY_ROUTE.get_navy(id)
	return ffi.C.alice_navy_supply_route_get_navy(id)
end
---@param id navy_supply_route_id
---@param linked_id navy_id
function NAVY_SUPPLY_ROUTE.set_navy(id, linked_id)
	return ffi.C.alice_navy_supply_route_set_navy(id, linked_id)
end
---@param id navy_supply_route_id
---@param linked_id navy_id
function NAVY_SUPPLY_ROUTE.try_set_navy(id, linked_id)
	return ffi.C.alice_navy_supply_route_try_set_navy(id, linked_id)
end
---@param id navy_supply_route_id
---@return market_id
function NAVY_SUPPLY_ROUTE.get_origin(id)
	return ffi.C.alice_navy_supply_route_get_origin(id)
end
---@param id navy_supply_route_id
---@param linked_id market_id
function NAVY_SUPPLY_ROUTE.set_origin(id, linked_id)
	return ffi.C.alice_navy_supply_route_set_origin(id, linked_id)
end
---@param id navy_supply_route_id
---@param linked_id market_id
function NAVY_SUPPLY_ROUTE.try_set_origin(id, linked_id)
	return ffi.C.alice_navy_supply_route_try_set_origin(id, linked_id)
end
---@param id navy_supply_route_id
---@return navy_route_path_id
function NAVY_SUPPLY_ROUTE.get_navy_route_path_as_route(id)
	return ffi.C.alice_navy_supply_route_get_navy_route_path_as_route(id)
end
---@param id navy_supply_route_id
---@return navy_route_path_id
function NAVY_SUPPLY_ROUTE.get_navy_route_path(id)
	return ffi.C.alice_navy_supply_route_get_navy_route_path(id)
end
---@param navy_id_1 navy_id
---@param market_id_2 market_id
---@return navy_supply_route_id
function NAVY_SUPPLY_ROUTE.try_create(navy_id_1, market_id_2)
	return ffi.C.alice_try_create_navy_supply_route(navy_id_1, market_id_2)
end
---@param navy_id_1 navy_id
---@param market_id_2 market_id
---@return navy_supply_route_id
function NAVY_SUPPLY_ROUTE.force_create(navy_id_1, market_id_2)
	return ffi.C.alice_force_create_navy_supply_route(navy_id_1, market_id_2)
end
