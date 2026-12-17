-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_attacking_admiral_is_valid(int32_t api_arg_0_id);
uint32_t alice_attacking_admiral_size();
void alice_attacking_admiral_resize(uint32_t api_arg_0_value);
int32_t alice_attacking_admiral_get_battle(int32_t api_arg_0_id);
void alice_attacking_admiral_set_battle(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_attacking_admiral_try_set_battle(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_attacking_admiral_get_admiral(int32_t api_arg_0_id);
void alice_attacking_admiral_set_admiral(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_attacking_admiral_try_set_admiral(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_attacking_admiral(int32_t p1, int32_t p2); 
int32_t alice_force_create_attacking_admiral(int32_t p1, int32_t p2); 
]]
ATTACKING_ADMIRAL = {}
---@param id attacking_admiral_id
---@return number
function ATTACKING_ADMIRAL.is_valid(id)
	return ffi.C.alice_attacking_admiral_is_valid(id)
end
---@return number
function ATTACKING_ADMIRAL.size()
	return ffi.C.alice_attacking_admiral_size()
end
---@param value number
function ATTACKING_ADMIRAL.resize(value)
	return ffi.C.alice_attacking_admiral_resize(value)
end
---@param id attacking_admiral_id
---@return naval_battle_id
function ATTACKING_ADMIRAL.get_battle(id)
	return ffi.C.alice_attacking_admiral_get_battle(id)
end
---@param id attacking_admiral_id
---@param linked_id naval_battle_id
function ATTACKING_ADMIRAL.set_battle(id, linked_id)
	return ffi.C.alice_attacking_admiral_set_battle(id, linked_id)
end
---@param id attacking_admiral_id
---@param linked_id naval_battle_id
function ATTACKING_ADMIRAL.try_set_battle(id, linked_id)
	return ffi.C.alice_attacking_admiral_try_set_battle(id, linked_id)
end
---@param id attacking_admiral_id
---@return leader_id
function ATTACKING_ADMIRAL.get_admiral(id)
	return ffi.C.alice_attacking_admiral_get_admiral(id)
end
---@param id attacking_admiral_id
---@param linked_id leader_id
function ATTACKING_ADMIRAL.set_admiral(id, linked_id)
	return ffi.C.alice_attacking_admiral_set_admiral(id, linked_id)
end
---@param id attacking_admiral_id
---@param linked_id leader_id
function ATTACKING_ADMIRAL.try_set_admiral(id, linked_id)
	return ffi.C.alice_attacking_admiral_try_set_admiral(id, linked_id)
end
---@param naval_battle_id_1 naval_battle_id
---@param leader_id_2 leader_id
---@return attacking_admiral_id
function ATTACKING_ADMIRAL.try_create(naval_battle_id_1, leader_id_2)
	return ffi.C.alice_try_create_attacking_admiral(naval_battle_id_1, leader_id_2)
end
---@param naval_battle_id_1 naval_battle_id
---@param leader_id_2 leader_id
---@return attacking_admiral_id
function ATTACKING_ADMIRAL.force_create(naval_battle_id_1, leader_id_2)
	return ffi.C.alice_force_create_attacking_admiral(naval_battle_id_1, leader_id_2)
end
