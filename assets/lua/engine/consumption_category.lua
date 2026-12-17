-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_consumption_category_is_valid(int32_t api_arg_0_id);
uint32_t alice_consumption_category_size();
void alice_consumption_category_resize(uint32_t api_arg_0_value);
int32_t alice_consumption_category_get_name(int32_t api_arg_0_id);
void alice_consumption_category_set_name(int32_t api_arg_0_id, int32_t api_arg_1_id);
float alice_consumption_category_get_satisfaction_score(int32_t api_arg_0_id);
void alice_consumption_category_set_satisfaction_score(int32_t api_arg_0_id, float api_arg_1_value);
float alice_consumption_category_get_weights(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_consumption_category_set_weights(int32_t api_arg_0_id, int32_t api_arg_1_id, float api_arg_2_value);
uint32_t alice_consumption_category_get_weights_size();
void alice_consumption_category_resize_weights(uint32_t api_arg_0_value);
float alice_consumption_category_get_base_pressure(int32_t api_arg_0_id);
void alice_consumption_category_set_base_pressure(int32_t api_arg_0_id, float api_arg_1_value);
float alice_consumption_category_get_price_pressure(int32_t api_arg_0_id);
void alice_consumption_category_set_price_pressure(int32_t api_arg_0_id, float api_arg_1_value);
float alice_consumption_category_get_availability_pressure(int32_t api_arg_0_id);
void alice_consumption_category_set_availability_pressure(int32_t api_arg_0_id, float api_arg_1_value);
int32_t alice_consumption_category_get_buy_after(int32_t api_arg_0_id);
void alice_consumption_category_set_buy_after(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_consumption_category_get_scale_with(int32_t api_arg_0_id);
void alice_consumption_category_set_scale_with(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_create_consumption_category();
]]
CONSUMPTION_CATEGORY = {}
---@param id consumption_category_id
---@return number
function CONSUMPTION_CATEGORY.is_valid(id)
	return ffi.C.alice_consumption_category_is_valid(id)
end
---@return number
function CONSUMPTION_CATEGORY.size()
	return ffi.C.alice_consumption_category_size()
end
---@param value number
function CONSUMPTION_CATEGORY.resize(value)
	return ffi.C.alice_consumption_category_resize(value)
end
---@param id consumption_category_id
---@return text_key
function CONSUMPTION_CATEGORY.get_name(id)
	return ffi.C.alice_consumption_category_get_name(id)
end
---@param id consumption_category_id
---@param value text_key
function CONSUMPTION_CATEGORY.set_name(id, value)
	return ffi.C.alice_consumption_category_set_name(id, value)
end
---@param id consumption_category_id
---@return number
function CONSUMPTION_CATEGORY.get_satisfaction_score(id)
	return ffi.C.alice_consumption_category_get_satisfaction_score(id)
end
---@param id consumption_category_id
---@param value number
function CONSUMPTION_CATEGORY.set_satisfaction_score(id, value)
	return ffi.C.alice_consumption_category_set_satisfaction_score(id, value)
end
---@param id consumption_category_id
---@param index commodity_id
---@return number
function CONSUMPTION_CATEGORY.get_weights(id, index)
	return ffi.C.alice_consumption_category_get_weights(id, index)
end
---@param id consumption_category_id
---@param index commodity_id
---@param value number
function CONSUMPTION_CATEGORY.set_weights(id, index, value)
	return ffi.C.alice_consumption_category_set_weights(id, index, value)
end
---@return number
function CONSUMPTION_CATEGORY.get_weights_size()
	return ffi.C.alice_consumption_category_get_weights_size()
end
---@param value number
function CONSUMPTION_CATEGORY.resize_weights(value)
	return ffi.C.alice_consumption_category_resize_weights(value)
end
---@param id consumption_category_id
---@return number
function CONSUMPTION_CATEGORY.get_base_pressure(id)
	return ffi.C.alice_consumption_category_get_base_pressure(id)
end
---@param id consumption_category_id
---@param value number
function CONSUMPTION_CATEGORY.set_base_pressure(id, value)
	return ffi.C.alice_consumption_category_set_base_pressure(id, value)
end
---@param id consumption_category_id
---@return number
function CONSUMPTION_CATEGORY.get_price_pressure(id)
	return ffi.C.alice_consumption_category_get_price_pressure(id)
end
---@param id consumption_category_id
---@param value number
function CONSUMPTION_CATEGORY.set_price_pressure(id, value)
	return ffi.C.alice_consumption_category_set_price_pressure(id, value)
end
---@param id consumption_category_id
---@return number
function CONSUMPTION_CATEGORY.get_availability_pressure(id)
	return ffi.C.alice_consumption_category_get_availability_pressure(id)
end
---@param id consumption_category_id
---@param value number
function CONSUMPTION_CATEGORY.set_availability_pressure(id, value)
	return ffi.C.alice_consumption_category_set_availability_pressure(id, value)
end
---@param id consumption_category_id
---@return consumption_category_id
function CONSUMPTION_CATEGORY.get_buy_after(id)
	return ffi.C.alice_consumption_category_get_buy_after(id)
end
---@param id consumption_category_id
---@param value consumption_category_id
function CONSUMPTION_CATEGORY.set_buy_after(id, value)
	return ffi.C.alice_consumption_category_set_buy_after(id, value)
end
---@param id consumption_category_id
---@return commodity_id
function CONSUMPTION_CATEGORY.get_scale_with(id)
	return ffi.C.alice_consumption_category_get_scale_with(id)
end
---@param id consumption_category_id
---@param value commodity_id
function CONSUMPTION_CATEGORY.set_scale_with(id, value)
	return ffi.C.alice_consumption_category_set_scale_with(id, value)
end
---@return consumption_category_id
function CONSUMPTION_CATEGORY.create()
	return ffi.C.alice_create_consumption_category()
end
