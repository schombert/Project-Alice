-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_unit_supply_and_build_commodity_is_valid(int32_t api_arg_0_id);
uint32_t alice_unit_supply_and_build_commodity_size();
void alice_unit_supply_and_build_commodity_resize(uint32_t api_arg_0_value);
int32_t alice_unit_supply_and_build_commodity_get_base_commodity(int32_t api_arg_0_id);
void alice_unit_supply_and_build_commodity_set_base_commodity(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_unit_supply_and_build_commodity_get_supply_commodity(int32_t api_arg_0_id);
void alice_unit_supply_and_build_commodity_set_supply_commodity(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_unit_supply_and_build_commodity_get_build_commodity(int32_t api_arg_0_id);
void alice_unit_supply_and_build_commodity_set_build_commodity(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_create_unit_supply_and_build_commodity();
]]
UNIT_SUPPLY_AND_BUILD_COMMODITY = {}
---@param id unit_supply_and_build_commodity_id
---@return number
function UNIT_SUPPLY_AND_BUILD_COMMODITY.is_valid(id)
	return ffi.C.alice_unit_supply_and_build_commodity_is_valid(id)
end
---@return number
function UNIT_SUPPLY_AND_BUILD_COMMODITY.size()
	return ffi.C.alice_unit_supply_and_build_commodity_size()
end
---@param value number
function UNIT_SUPPLY_AND_BUILD_COMMODITY.resize(value)
	return ffi.C.alice_unit_supply_and_build_commodity_resize(value)
end
---@param id unit_supply_and_build_commodity_id
---@return commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.get_base_commodity(id)
	return ffi.C.alice_unit_supply_and_build_commodity_get_base_commodity(id)
end
---@param id unit_supply_and_build_commodity_id
---@param value commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.set_base_commodity(id, value)
	return ffi.C.alice_unit_supply_and_build_commodity_set_base_commodity(id, value)
end
---@param id unit_supply_and_build_commodity_id
---@return unit_supply_commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.get_supply_commodity(id)
	return ffi.C.alice_unit_supply_and_build_commodity_get_supply_commodity(id)
end
---@param id unit_supply_and_build_commodity_id
---@param value unit_supply_commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.set_supply_commodity(id, value)
	return ffi.C.alice_unit_supply_and_build_commodity_set_supply_commodity(id, value)
end
---@param id unit_supply_and_build_commodity_id
---@return unit_build_commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.get_build_commodity(id)
	return ffi.C.alice_unit_supply_and_build_commodity_get_build_commodity(id)
end
---@param id unit_supply_and_build_commodity_id
---@param value unit_build_commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.set_build_commodity(id, value)
	return ffi.C.alice_unit_supply_and_build_commodity_set_build_commodity(id, value)
end
---@return unit_supply_and_build_commodity_id
function UNIT_SUPPLY_AND_BUILD_COMMODITY.create()
	return ffi.C.alice_create_unit_supply_and_build_commodity()
end
