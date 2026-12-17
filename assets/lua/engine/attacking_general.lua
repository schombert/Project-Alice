-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_attacking_general_is_valid(int32_t api_arg_0_id);
uint32_t alice_attacking_general_size();
void alice_attacking_general_resize(uint32_t api_arg_0_value);
int32_t alice_attacking_general_get_battle(int32_t api_arg_0_id);
void alice_attacking_general_set_battle(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_attacking_general_try_set_battle(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_attacking_general_get_general(int32_t api_arg_0_id);
void alice_attacking_general_set_general(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_attacking_general_try_set_general(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_attacking_general(int32_t p1, int32_t p2); 
int32_t alice_force_create_attacking_general(int32_t p1, int32_t p2); 
]]
ATTACKING_GENERAL = {}
---@param id attacking_general_id
---@return number
function ATTACKING_GENERAL.is_valid(id)
	return ffi.C.alice_attacking_general_is_valid(id)
end
---@return number
function ATTACKING_GENERAL.size()
	return ffi.C.alice_attacking_general_size()
end
---@param value number
function ATTACKING_GENERAL.resize(value)
	return ffi.C.alice_attacking_general_resize(value)
end
---@param id attacking_general_id
---@return land_battle_id
function ATTACKING_GENERAL.get_battle(id)
	return ffi.C.alice_attacking_general_get_battle(id)
end
---@param id attacking_general_id
---@param linked_id land_battle_id
function ATTACKING_GENERAL.set_battle(id, linked_id)
	return ffi.C.alice_attacking_general_set_battle(id, linked_id)
end
---@param id attacking_general_id
---@param linked_id land_battle_id
function ATTACKING_GENERAL.try_set_battle(id, linked_id)
	return ffi.C.alice_attacking_general_try_set_battle(id, linked_id)
end
---@param id attacking_general_id
---@return leader_id
function ATTACKING_GENERAL.get_general(id)
	return ffi.C.alice_attacking_general_get_general(id)
end
---@param id attacking_general_id
---@param linked_id leader_id
function ATTACKING_GENERAL.set_general(id, linked_id)
	return ffi.C.alice_attacking_general_set_general(id, linked_id)
end
---@param id attacking_general_id
---@param linked_id leader_id
function ATTACKING_GENERAL.try_set_general(id, linked_id)
	return ffi.C.alice_attacking_general_try_set_general(id, linked_id)
end
---@param land_battle_id_1 land_battle_id
---@param leader_id_2 leader_id
---@return attacking_general_id
function ATTACKING_GENERAL.try_create(land_battle_id_1, leader_id_2)
	return ffi.C.alice_try_create_attacking_general(land_battle_id_1, leader_id_2)
end
---@param land_battle_id_1 land_battle_id
---@param leader_id_2 leader_id
---@return attacking_general_id
function ATTACKING_GENERAL.force_create(land_battle_id_1, leader_id_2)
	return ffi.C.alice_force_create_attacking_general(land_battle_id_1, leader_id_2)
end
