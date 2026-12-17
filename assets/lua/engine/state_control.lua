-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_state_control_is_valid(int32_t api_arg_0_id);
uint32_t alice_state_control_size();
void alice_state_control_resize(uint32_t api_arg_0_value);
int32_t alice_state_control_get_state(int32_t api_arg_0_id);
void alice_state_control_set_state(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_state_control_try_set_state(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_state_control_get_nation(int32_t api_arg_0_id);
void alice_state_control_set_nation(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_state_control_try_set_nation(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_state_control(int32_t p1, int32_t p2); 
int32_t alice_force_create_state_control(int32_t p1, int32_t p2); 
]]
STATE_CONTROL = {}
---@param id state_control_id
---@return number
function STATE_CONTROL.is_valid(id)
	return ffi.C.alice_state_control_is_valid(id)
end
---@return number
function STATE_CONTROL.size()
	return ffi.C.alice_state_control_size()
end
---@param value number
function STATE_CONTROL.resize(value)
	return ffi.C.alice_state_control_resize(value)
end
---@param id state_control_id
---@return state_instance_id
function STATE_CONTROL.get_state(id)
	return ffi.C.alice_state_control_get_state(id)
end
---@param id state_control_id
---@param linked_id state_instance_id
function STATE_CONTROL.set_state(id, linked_id)
	return ffi.C.alice_state_control_set_state(id, linked_id)
end
---@param id state_control_id
---@param linked_id state_instance_id
function STATE_CONTROL.try_set_state(id, linked_id)
	return ffi.C.alice_state_control_try_set_state(id, linked_id)
end
---@param id state_control_id
---@return nation_id
function STATE_CONTROL.get_nation(id)
	return ffi.C.alice_state_control_get_nation(id)
end
---@param id state_control_id
---@param linked_id nation_id
function STATE_CONTROL.set_nation(id, linked_id)
	return ffi.C.alice_state_control_set_nation(id, linked_id)
end
---@param id state_control_id
---@param linked_id nation_id
function STATE_CONTROL.try_set_nation(id, linked_id)
	return ffi.C.alice_state_control_try_set_nation(id, linked_id)
end
---@param state_instance_id_1 state_instance_id
---@param nation_id_2 nation_id
---@return state_control_id
function STATE_CONTROL.try_create(state_instance_id_1, nation_id_2)
	return ffi.C.alice_try_create_state_control(state_instance_id_1, nation_id_2)
end
---@param state_instance_id_1 state_instance_id
---@param nation_id_2 nation_id
---@return state_control_id
function STATE_CONTROL.force_create(state_instance_id_1, nation_id_2)
	return ffi.C.alice_force_create_state_control(state_instance_id_1, nation_id_2)
end
