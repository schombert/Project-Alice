-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_naval_construction_supply_route_is_valid(int32_t api_arg_0_id);
uint32_t alice_naval_construction_supply_route_size();
void alice_naval_construction_supply_route_resize(uint32_t api_arg_0_value);
uint8_t alice_naval_construction_supply_route_get_inactive_days(int32_t api_arg_0_id);
void alice_naval_construction_supply_route_set_inactive_days(int32_t api_arg_0_id, uint8_t api_arg_1_value);
bool alice_naval_construction_supply_route_get_is_active(int32_t api_arg_0_id);
void alice_naval_construction_supply_route_set_is_active(int32_t api_arg_0_id, bool api_arg_1_value);
int32_t alice_naval_construction_supply_route_get_construction(int32_t api_arg_0_id);
void alice_naval_construction_supply_route_set_construction(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_naval_construction_supply_route_try_set_construction(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_naval_construction_supply_route_get_origin(int32_t api_arg_0_id);
void alice_naval_construction_supply_route_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_naval_construction_supply_route_try_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_naval_construction_supply_route_get_naval_construction_route_path_as_route(int32_t api_arg_0_id);
int32_t alice_naval_construction_supply_route_get_naval_construction_route_path(int32_t api_arg_0_id);
int32_t alice_try_create_naval_construction_supply_route(int32_t p1, int32_t p2); 
int32_t alice_force_create_naval_construction_supply_route(int32_t p1, int32_t p2); 
]]
NAVAL_CONSTRUCTION_SUPPLY_ROUTE = {}
---@param id naval_construction_supply_route_id
---@return number
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.is_valid(id)
	return ffi.C.alice_naval_construction_supply_route_is_valid(id)
end
---@return number
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.size()
	return ffi.C.alice_naval_construction_supply_route_size()
end
---@param value number
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.resize(value)
	return ffi.C.alice_naval_construction_supply_route_resize(value)
end
---@param id naval_construction_supply_route_id
---@return number
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.get_inactive_days(id)
	return ffi.C.alice_naval_construction_supply_route_get_inactive_days(id)
end
---@param id naval_construction_supply_route_id
---@param value number
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.set_inactive_days(id, value)
	return ffi.C.alice_naval_construction_supply_route_set_inactive_days(id, value)
end
---@param id naval_construction_supply_route_id
---@return boolean
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.get_is_active(id)
	return ffi.C.alice_naval_construction_supply_route_get_is_active(id)
end
---@param id naval_construction_supply_route_id
---@param value boolean
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.set_is_active(id, value)
	return ffi.C.alice_naval_construction_supply_route_set_is_active(id, value)
end
---@param id naval_construction_supply_route_id
---@return province_naval_construction_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.get_construction(id)
	return ffi.C.alice_naval_construction_supply_route_get_construction(id)
end
---@param id naval_construction_supply_route_id
---@param linked_id province_naval_construction_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.set_construction(id, linked_id)
	return ffi.C.alice_naval_construction_supply_route_set_construction(id, linked_id)
end
---@param id naval_construction_supply_route_id
---@param linked_id province_naval_construction_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.try_set_construction(id, linked_id)
	return ffi.C.alice_naval_construction_supply_route_try_set_construction(id, linked_id)
end
---@param id naval_construction_supply_route_id
---@return market_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.get_origin(id)
	return ffi.C.alice_naval_construction_supply_route_get_origin(id)
end
---@param id naval_construction_supply_route_id
---@param linked_id market_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.set_origin(id, linked_id)
	return ffi.C.alice_naval_construction_supply_route_set_origin(id, linked_id)
end
---@param id naval_construction_supply_route_id
---@param linked_id market_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.try_set_origin(id, linked_id)
	return ffi.C.alice_naval_construction_supply_route_try_set_origin(id, linked_id)
end
---@param id naval_construction_supply_route_id
---@return naval_construction_route_path_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.get_naval_construction_route_path_as_route(id)
	return ffi.C.alice_naval_construction_supply_route_get_naval_construction_route_path_as_route(id)
end
---@param id naval_construction_supply_route_id
---@return naval_construction_route_path_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.get_naval_construction_route_path(id)
	return ffi.C.alice_naval_construction_supply_route_get_naval_construction_route_path(id)
end
---@param province_naval_construction_id_1 province_naval_construction_id
---@param market_id_2 market_id
---@return naval_construction_supply_route_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.try_create(province_naval_construction_id_1, market_id_2)
	return ffi.C.alice_try_create_naval_construction_supply_route(province_naval_construction_id_1, market_id_2)
end
---@param province_naval_construction_id_1 province_naval_construction_id
---@param market_id_2 market_id
---@return naval_construction_supply_route_id
function NAVAL_CONSTRUCTION_SUPPLY_ROUTE.force_create(province_naval_construction_id_1, market_id_2)
	return ffi.C.alice_force_create_naval_construction_supply_route(province_naval_construction_id_1, market_id_2)
end
