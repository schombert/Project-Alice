-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_building_construction_route_path_is_valid(int32_t api_arg_0_id);
uint32_t alice_building_construction_route_path_size();
void alice_building_construction_route_path_resize(uint32_t api_arg_0_value);
int32_t alice_building_construction_route_path_get_route(int32_t api_arg_0_id);
void alice_building_construction_route_path_set_route(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_building_construction_route_path_try_set_route(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_building_construction_route_path_get_path(int32_t api_arg_0_id);
void alice_building_construction_route_path_set_path(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_building_construction_route_path_try_set_path(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_building_construction_route_path(int32_t p1, int32_t p2); 
int32_t alice_force_create_building_construction_route_path(int32_t p1, int32_t p2); 
]]
BUILDING_CONSTRUCTION_ROUTE_PATH = {}
---@param id building_construction_route_path_id
---@return number
function BUILDING_CONSTRUCTION_ROUTE_PATH.is_valid(id)
	return ffi.C.alice_building_construction_route_path_is_valid(id)
end
---@return number
function BUILDING_CONSTRUCTION_ROUTE_PATH.size()
	return ffi.C.alice_building_construction_route_path_size()
end
---@param value number
function BUILDING_CONSTRUCTION_ROUTE_PATH.resize(value)
	return ffi.C.alice_building_construction_route_path_resize(value)
end
---@param id building_construction_route_path_id
---@return building_construction_supply_route_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.get_route(id)
	return ffi.C.alice_building_construction_route_path_get_route(id)
end
---@param id building_construction_route_path_id
---@param linked_id building_construction_supply_route_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.set_route(id, linked_id)
	return ffi.C.alice_building_construction_route_path_set_route(id, linked_id)
end
---@param id building_construction_route_path_id
---@param linked_id building_construction_supply_route_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.try_set_route(id, linked_id)
	return ffi.C.alice_building_construction_route_path_try_set_route(id, linked_id)
end
---@param id building_construction_route_path_id
---@return supply_route_path_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.get_path(id)
	return ffi.C.alice_building_construction_route_path_get_path(id)
end
---@param id building_construction_route_path_id
---@param linked_id supply_route_path_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.set_path(id, linked_id)
	return ffi.C.alice_building_construction_route_path_set_path(id, linked_id)
end
---@param id building_construction_route_path_id
---@param linked_id supply_route_path_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.try_set_path(id, linked_id)
	return ffi.C.alice_building_construction_route_path_try_set_path(id, linked_id)
end
---@param building_construction_supply_route_id_1 building_construction_supply_route_id
---@param supply_route_path_id_2 supply_route_path_id
---@return building_construction_route_path_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.try_create(building_construction_supply_route_id_1, supply_route_path_id_2)
	return ffi.C.alice_try_create_building_construction_route_path(building_construction_supply_route_id_1, supply_route_path_id_2)
end
---@param building_construction_supply_route_id_1 building_construction_supply_route_id
---@param supply_route_path_id_2 supply_route_path_id
---@return building_construction_route_path_id
function BUILDING_CONSTRUCTION_ROUTE_PATH.force_create(building_construction_supply_route_id_1, supply_route_path_id_2)
	return ffi.C.alice_force_create_building_construction_route_path(building_construction_supply_route_id_1, supply_route_path_id_2)
end
