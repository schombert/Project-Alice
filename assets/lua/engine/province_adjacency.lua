-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_province_adjacency_is_valid(int32_t api_arg_0_id);
uint32_t alice_province_adjacency_size();
void alice_province_adjacency_resize(uint32_t api_arg_0_value);
float alice_province_adjacency_get_distance(int32_t api_arg_0_id);
void alice_province_adjacency_set_distance(int32_t api_arg_0_id, float api_arg_1_value);
float alice_province_adjacency_get_distance_km(int32_t api_arg_0_id);
void alice_province_adjacency_set_distance_km(int32_t api_arg_0_id, float api_arg_1_value);
float alice_province_adjacency_get_used_supply_throughput(int32_t api_arg_0_id);
void alice_province_adjacency_set_used_supply_throughput(int32_t api_arg_0_id, float api_arg_1_value);
uint8_t alice_province_adjacency_get_type(int32_t api_arg_0_id);
void alice_province_adjacency_set_type(int32_t api_arg_0_id, uint8_t api_arg_1_value);
int32_t alice_province_adjacency_get_connected_provinces(int32_t api_arg_0_id, int32_t api_arg_1_value);
void alice_province_adjacency_set_connected_provinces(int32_t api_arg_0_id, int32_t api_arg_1_value, int32_t api_arg_2_id);
void alice_province_adjacency_try_set_connected_provinces(int32_t api_arg_0_id, int32_t api_arg_1_value, int32_t api_arg_2_id);
int32_t alice_province_adjacency_get_blocking_prov(int32_t api_arg_0_id);
void alice_province_adjacency_set_blocking_prov(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_province_adjacency_try_set_blocking_prov(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_try_create_province_adjacency(int32_t p1, int32_t p2, int32_t p3); 
int32_t alice_force_create_province_adjacency(int32_t p1, int32_t p2, int32_t p3); 
]]
PROVINCE_ADJACENCY = {}
---@param id province_adjacency_id
---@return number
function PROVINCE_ADJACENCY.is_valid(id)
	return ffi.C.alice_province_adjacency_is_valid(id)
end
---@return number
function PROVINCE_ADJACENCY.size()
	return ffi.C.alice_province_adjacency_size()
end
---@param value number
function PROVINCE_ADJACENCY.resize(value)
	return ffi.C.alice_province_adjacency_resize(value)
end
---@param id province_adjacency_id
---@return number
function PROVINCE_ADJACENCY.get_distance(id)
	return ffi.C.alice_province_adjacency_get_distance(id)
end
---@param id province_adjacency_id
---@param value number
function PROVINCE_ADJACENCY.set_distance(id, value)
	return ffi.C.alice_province_adjacency_set_distance(id, value)
end
---@param id province_adjacency_id
---@return number
function PROVINCE_ADJACENCY.get_distance_km(id)
	return ffi.C.alice_province_adjacency_get_distance_km(id)
end
---@param id province_adjacency_id
---@param value number
function PROVINCE_ADJACENCY.set_distance_km(id, value)
	return ffi.C.alice_province_adjacency_set_distance_km(id, value)
end
---@param id province_adjacency_id
---@return number
function PROVINCE_ADJACENCY.get_used_supply_throughput(id)
	return ffi.C.alice_province_adjacency_get_used_supply_throughput(id)
end
---@param id province_adjacency_id
---@param value number
function PROVINCE_ADJACENCY.set_used_supply_throughput(id, value)
	return ffi.C.alice_province_adjacency_set_used_supply_throughput(id, value)
end
---@param id province_adjacency_id
---@return number
function PROVINCE_ADJACENCY.get_type(id)
	return ffi.C.alice_province_adjacency_get_type(id)
end
---@param id province_adjacency_id
---@param value number
function PROVINCE_ADJACENCY.set_type(id, value)
	return ffi.C.alice_province_adjacency_set_type(id, value)
end
---@param id province_adjacency_id
---@param value number
---@return province_id
function PROVINCE_ADJACENCY.get_connected_provinces(id, value)
	return ffi.C.alice_province_adjacency_get_connected_provinces(id, value)
end
---@param id province_adjacency_id
---@param value number
---@param linked_id province_id
function PROVINCE_ADJACENCY.set_connected_provinces(id, value, linked_id)
	return ffi.C.alice_province_adjacency_set_connected_provinces(id, value, linked_id)
end
---@param id province_adjacency_id
---@param value number
---@param linked_id province_id
function PROVINCE_ADJACENCY.try_set_connected_provinces(id, value, linked_id)
	return ffi.C.alice_province_adjacency_try_set_connected_provinces(id, value, linked_id)
end
---@param id province_adjacency_id
---@return province_id
function PROVINCE_ADJACENCY.get_blocking_prov(id)
	return ffi.C.alice_province_adjacency_get_blocking_prov(id)
end
---@param id province_adjacency_id
---@param linked_id province_id
function PROVINCE_ADJACENCY.set_blocking_prov(id, linked_id)
	return ffi.C.alice_province_adjacency_set_blocking_prov(id, linked_id)
end
---@param id province_adjacency_id
---@param linked_id province_id
function PROVINCE_ADJACENCY.try_set_blocking_prov(id, linked_id)
	return ffi.C.alice_province_adjacency_try_set_blocking_prov(id, linked_id)
end
---@param province_id_2 province_id
---@param province_id_3 province_id
---@return province_adjacency_id
function PROVINCE_ADJACENCY.try_create(province_id_2, province_id_3)
	return ffi.C.alice_try_create_province_adjacency(province_id_2, province_id_3)
end
---@param province_id_2 province_id
---@param province_id_3 province_id
---@return province_adjacency_id
function PROVINCE_ADJACENCY.force_create(province_id_2, province_id_3)
	return ffi.C.alice_force_create_province_adjacency(province_id_2, province_id_3)
end
