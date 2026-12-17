-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_ideology_group_membership_is_valid(int32_t api_arg_0_id);
uint32_t alice_ideology_group_membership_size();
void alice_ideology_group_membership_resize(uint32_t api_arg_0_value);
int32_t alice_ideology_group_membership_get_ideology(int32_t api_arg_0_id);
void alice_ideology_group_membership_set_ideology(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_ideology_group_membership_try_set_ideology(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_ideology_group_membership_get_ideology_group(int32_t api_arg_0_id);
void alice_ideology_group_membership_set_ideology_group(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_ideology_group_membership_try_set_ideology_group(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_ideology_group_membership(int32_t p1, int32_t p2); 
int32_t alice_force_create_ideology_group_membership(int32_t p1, int32_t p2); 
]]
IDEOLOGY_GROUP_MEMBERSHIP = {}
---@param id ideology_group_membership_id
---@return number
function IDEOLOGY_GROUP_MEMBERSHIP.is_valid(id)
	return ffi.C.alice_ideology_group_membership_is_valid(id)
end
---@return number
function IDEOLOGY_GROUP_MEMBERSHIP.size()
	return ffi.C.alice_ideology_group_membership_size()
end
---@param value number
function IDEOLOGY_GROUP_MEMBERSHIP.resize(value)
	return ffi.C.alice_ideology_group_membership_resize(value)
end
---@param id ideology_group_membership_id
---@return ideology_id
function IDEOLOGY_GROUP_MEMBERSHIP.get_ideology(id)
	return ffi.C.alice_ideology_group_membership_get_ideology(id)
end
---@param id ideology_group_membership_id
---@param linked_id ideology_id
function IDEOLOGY_GROUP_MEMBERSHIP.set_ideology(id, linked_id)
	return ffi.C.alice_ideology_group_membership_set_ideology(id, linked_id)
end
---@param id ideology_group_membership_id
---@param linked_id ideology_id
function IDEOLOGY_GROUP_MEMBERSHIP.try_set_ideology(id, linked_id)
	return ffi.C.alice_ideology_group_membership_try_set_ideology(id, linked_id)
end
---@param id ideology_group_membership_id
---@return ideology_group_id
function IDEOLOGY_GROUP_MEMBERSHIP.get_ideology_group(id)
	return ffi.C.alice_ideology_group_membership_get_ideology_group(id)
end
---@param id ideology_group_membership_id
---@param linked_id ideology_group_id
function IDEOLOGY_GROUP_MEMBERSHIP.set_ideology_group(id, linked_id)
	return ffi.C.alice_ideology_group_membership_set_ideology_group(id, linked_id)
end
---@param id ideology_group_membership_id
---@param linked_id ideology_group_id
function IDEOLOGY_GROUP_MEMBERSHIP.try_set_ideology_group(id, linked_id)
	return ffi.C.alice_ideology_group_membership_try_set_ideology_group(id, linked_id)
end
---@param ideology_id_1 ideology_id
---@param ideology_group_id_2 ideology_group_id
---@return ideology_group_membership_id
function IDEOLOGY_GROUP_MEMBERSHIP.try_create(ideology_id_1, ideology_group_id_2)
	return ffi.C.alice_try_create_ideology_group_membership(ideology_id_1, ideology_group_id_2)
end
---@param ideology_id_1 ideology_id
---@param ideology_group_id_2 ideology_group_id
---@return ideology_group_membership_id
function IDEOLOGY_GROUP_MEMBERSHIP.force_create(ideology_id_1, ideology_group_id_2)
	return ffi.C.alice_force_create_ideology_group_membership(ideology_id_1, ideology_group_id_2)
end
