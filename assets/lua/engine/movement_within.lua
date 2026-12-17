-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_movement_within_is_valid(int32_t api_arg_0_id);
uint32_t alice_movement_within_size();
void alice_movement_within_resize(uint32_t api_arg_0_value);
int32_t alice_movement_within_get_movement(int32_t api_arg_0_id);
void alice_movement_within_set_movement(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_movement_within_try_set_movement(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_movement_within_get_nation(int32_t api_arg_0_id);
void alice_movement_within_set_nation(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_movement_within_try_set_nation(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_movement_within(int32_t p1, int32_t p2); 
int32_t alice_force_create_movement_within(int32_t p1, int32_t p2); 
]]
MOVEMENT_WITHIN = {}
---@param id movement_within_id
---@return number
function MOVEMENT_WITHIN.is_valid(id)
	return ffi.C.alice_movement_within_is_valid(id)
end
---@return number
function MOVEMENT_WITHIN.size()
	return ffi.C.alice_movement_within_size()
end
---@param value number
function MOVEMENT_WITHIN.resize(value)
	return ffi.C.alice_movement_within_resize(value)
end
---@param id movement_within_id
---@return movement_id
function MOVEMENT_WITHIN.get_movement(id)
	return ffi.C.alice_movement_within_get_movement(id)
end
---@param id movement_within_id
---@param linked_id movement_id
function MOVEMENT_WITHIN.set_movement(id, linked_id)
	return ffi.C.alice_movement_within_set_movement(id, linked_id)
end
---@param id movement_within_id
---@param linked_id movement_id
function MOVEMENT_WITHIN.try_set_movement(id, linked_id)
	return ffi.C.alice_movement_within_try_set_movement(id, linked_id)
end
---@param id movement_within_id
---@return nation_id
function MOVEMENT_WITHIN.get_nation(id)
	return ffi.C.alice_movement_within_get_nation(id)
end
---@param id movement_within_id
---@param linked_id nation_id
function MOVEMENT_WITHIN.set_nation(id, linked_id)
	return ffi.C.alice_movement_within_set_nation(id, linked_id)
end
---@param id movement_within_id
---@param linked_id nation_id
function MOVEMENT_WITHIN.try_set_nation(id, linked_id)
	return ffi.C.alice_movement_within_try_set_nation(id, linked_id)
end
---@param movement_id_1 movement_id
---@param nation_id_2 nation_id
---@return movement_within_id
function MOVEMENT_WITHIN.try_create(movement_id_1, nation_id_2)
	return ffi.C.alice_try_create_movement_within(movement_id_1, nation_id_2)
end
---@param movement_id_1 movement_id
---@param nation_id_2 nation_id
---@return movement_within_id
function MOVEMENT_WITHIN.force_create(movement_id_1, nation_id_2)
	return ffi.C.alice_force_create_movement_within(movement_id_1, nation_id_2)
end
