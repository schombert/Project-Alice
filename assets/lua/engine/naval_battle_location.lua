-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_naval_battle_location_is_valid(int32_t api_arg_0_id);
uint32_t alice_naval_battle_location_size();
void alice_naval_battle_location_resize(uint32_t api_arg_0_value);
int32_t alice_naval_battle_location_get_battle(int32_t api_arg_0_id);
void alice_naval_battle_location_set_battle(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_naval_battle_location_try_set_battle(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_naval_battle_location_get_location(int32_t api_arg_0_id);
void alice_naval_battle_location_set_location(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_naval_battle_location_try_set_location(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_naval_battle_location(int32_t p1, int32_t p2); 
int32_t alice_force_create_naval_battle_location(int32_t p1, int32_t p2); 
]]
NAVAL_BATTLE_LOCATION = {}
---@param id naval_battle_location_id
---@return number
function NAVAL_BATTLE_LOCATION.is_valid(id)
	return ffi.C.alice_naval_battle_location_is_valid(id)
end
---@return number
function NAVAL_BATTLE_LOCATION.size()
	return ffi.C.alice_naval_battle_location_size()
end
---@param value number
function NAVAL_BATTLE_LOCATION.resize(value)
	return ffi.C.alice_naval_battle_location_resize(value)
end
---@param id naval_battle_location_id
---@return naval_battle_id
function NAVAL_BATTLE_LOCATION.get_battle(id)
	return ffi.C.alice_naval_battle_location_get_battle(id)
end
---@param id naval_battle_location_id
---@param linked_id naval_battle_id
function NAVAL_BATTLE_LOCATION.set_battle(id, linked_id)
	return ffi.C.alice_naval_battle_location_set_battle(id, linked_id)
end
---@param id naval_battle_location_id
---@param linked_id naval_battle_id
function NAVAL_BATTLE_LOCATION.try_set_battle(id, linked_id)
	return ffi.C.alice_naval_battle_location_try_set_battle(id, linked_id)
end
---@param id naval_battle_location_id
---@return province_id
function NAVAL_BATTLE_LOCATION.get_location(id)
	return ffi.C.alice_naval_battle_location_get_location(id)
end
---@param id naval_battle_location_id
---@param linked_id province_id
function NAVAL_BATTLE_LOCATION.set_location(id, linked_id)
	return ffi.C.alice_naval_battle_location_set_location(id, linked_id)
end
---@param id naval_battle_location_id
---@param linked_id province_id
function NAVAL_BATTLE_LOCATION.try_set_location(id, linked_id)
	return ffi.C.alice_naval_battle_location_try_set_location(id, linked_id)
end
---@param naval_battle_id_1 naval_battle_id
---@param province_id_2 province_id
---@return naval_battle_location_id
function NAVAL_BATTLE_LOCATION.try_create(naval_battle_id_1, province_id_2)
	return ffi.C.alice_try_create_naval_battle_location(naval_battle_id_1, province_id_2)
end
---@param naval_battle_id_1 naval_battle_id
---@param province_id_2 province_id
---@return naval_battle_location_id
function NAVAL_BATTLE_LOCATION.force_create(naval_battle_id_1, province_id_2)
	return ffi.C.alice_force_create_naval_battle_location(naval_battle_id_1, province_id_2)
end
