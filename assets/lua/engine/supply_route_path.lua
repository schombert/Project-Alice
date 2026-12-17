-- GENERATED FILE: DO NOT EDIT --
--   PROVIDES FFI DECLARATIONS --
local ffi = require("ffi")

ffi.cdef[[
bool alice_supply_route_path_is_valid(int32_t api_arg_0_id);
uint32_t alice_supply_route_path_size();
void alice_supply_route_path_resize(uint32_t api_arg_0_value);
bool alice_supply_route_path_get_path_out_of_date(int32_t api_arg_0_id);
void alice_supply_route_path_set_path_out_of_date(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_supply_route_path_get_valid_path(int32_t api_arg_0_id);
void alice_supply_route_path_set_valid_path(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_supply_route_path_get_is_active(int32_t api_arg_0_id);
void alice_supply_route_path_set_is_active(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_supply_route_path_get_attempting_to_route(int32_t api_arg_0_id);
void alice_supply_route_path_set_attempting_to_route(int32_t api_arg_0_id, bool api_arg_1_value);
bool alice_supply_route_path_get_recently_created(int32_t api_arg_0_id);
void alice_supply_route_path_set_recently_created(int32_t api_arg_0_id, bool api_arg_1_value);
uint8_t alice_supply_route_path_get_inactive_days(int32_t api_arg_0_id);
void alice_supply_route_path_set_inactive_days(int32_t api_arg_0_id, uint8_t api_arg_1_value);
uint8_t alice_supply_route_path_get_active_days(int32_t api_arg_0_id);
void alice_supply_route_path_set_active_days(int32_t api_arg_0_id, uint8_t api_arg_1_value);
float alice_supply_route_path_get_supply_loss(int32_t api_arg_0_id);
void alice_supply_route_path_set_supply_loss(int32_t api_arg_0_id, float api_arg_1_value);
float alice_supply_route_path_get_throughput(int32_t api_arg_0_id);
void alice_supply_route_path_set_throughput(int32_t api_arg_0_id, float api_arg_1_value);
float alice_supply_route_path_get_volume(int32_t api_arg_0_id);
void alice_supply_route_path_set_volume(int32_t api_arg_0_id, float api_arg_1_value);
float alice_supply_route_path_get_expected_throughput(int32_t api_arg_0_id);
void alice_supply_route_path_set_expected_throughput(int32_t api_arg_0_id, float api_arg_1_value);
int32_t alice_supply_route_path_get_destination(int32_t api_arg_0_id);
void alice_supply_route_path_set_destination(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_supply_route_path_try_set_destination(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_supply_route_path_get_origin(int32_t api_arg_0_id);
void alice_supply_route_path_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
void alice_supply_route_path_try_set_origin(int32_t api_arg_0_id, int32_t api_arg_1_id);
int32_t alice_supply_route_path_get_range_army_route_path_as_path(int32_t i);
int32_t alice_supply_route_path_get_index_army_route_path_as_path(int32_t i, int32_t subindex);
int32_t alice_supply_route_path_get_range_navy_route_path_as_path(int32_t i);
int32_t alice_supply_route_path_get_index_navy_route_path_as_path(int32_t i, int32_t subindex);
int32_t alice_supply_route_path_get_range_land_construction_route_path_as_path(int32_t i);
int32_t alice_supply_route_path_get_index_land_construction_route_path_as_path(int32_t i, int32_t subindex);
int32_t alice_supply_route_path_get_range_naval_construction_route_path_as_path(int32_t i);
int32_t alice_supply_route_path_get_index_naval_construction_route_path_as_path(int32_t i, int32_t subindex);
int32_t alice_supply_route_path_get_range_factory_construction_route_path_as_path(int32_t i);
int32_t alice_supply_route_path_get_index_factory_construction_route_path_as_path(int32_t i, int32_t subindex);
int32_t alice_supply_route_path_get_range_building_construction_route_path_as_path(int32_t i);
int32_t alice_supply_route_path_get_index_building_construction_route_path_as_path(int32_t i, int32_t subindex);
int32_t alice_try_create_supply_route_path(int32_t p1, int32_t p2); 
int32_t alice_force_create_supply_route_path(int32_t p1, int32_t p2); 
]]
SUPPLY_ROUTE_PATH = {}
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.is_valid(id)
	return ffi.C.alice_supply_route_path_is_valid(id)
end
---@return number
function SUPPLY_ROUTE_PATH.size()
	return ffi.C.alice_supply_route_path_size()
end
---@param value number
function SUPPLY_ROUTE_PATH.resize(value)
	return ffi.C.alice_supply_route_path_resize(value)
end
---@param id supply_route_path_id
---@return boolean
function SUPPLY_ROUTE_PATH.get_path_out_of_date(id)
	return ffi.C.alice_supply_route_path_get_path_out_of_date(id)
end
---@param id supply_route_path_id
---@param value boolean
function SUPPLY_ROUTE_PATH.set_path_out_of_date(id, value)
	return ffi.C.alice_supply_route_path_set_path_out_of_date(id, value)
end
---@param id supply_route_path_id
---@return boolean
function SUPPLY_ROUTE_PATH.get_valid_path(id)
	return ffi.C.alice_supply_route_path_get_valid_path(id)
end
---@param id supply_route_path_id
---@param value boolean
function SUPPLY_ROUTE_PATH.set_valid_path(id, value)
	return ffi.C.alice_supply_route_path_set_valid_path(id, value)
end
---@param id supply_route_path_id
---@return boolean
function SUPPLY_ROUTE_PATH.get_is_active(id)
	return ffi.C.alice_supply_route_path_get_is_active(id)
end
---@param id supply_route_path_id
---@param value boolean
function SUPPLY_ROUTE_PATH.set_is_active(id, value)
	return ffi.C.alice_supply_route_path_set_is_active(id, value)
end
---@param id supply_route_path_id
---@return boolean
function SUPPLY_ROUTE_PATH.get_attempting_to_route(id)
	return ffi.C.alice_supply_route_path_get_attempting_to_route(id)
end
---@param id supply_route_path_id
---@param value boolean
function SUPPLY_ROUTE_PATH.set_attempting_to_route(id, value)
	return ffi.C.alice_supply_route_path_set_attempting_to_route(id, value)
end
---@param id supply_route_path_id
---@return boolean
function SUPPLY_ROUTE_PATH.get_recently_created(id)
	return ffi.C.alice_supply_route_path_get_recently_created(id)
end
---@param id supply_route_path_id
---@param value boolean
function SUPPLY_ROUTE_PATH.set_recently_created(id, value)
	return ffi.C.alice_supply_route_path_set_recently_created(id, value)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_inactive_days(id)
	return ffi.C.alice_supply_route_path_get_inactive_days(id)
end
---@param id supply_route_path_id
---@param value number
function SUPPLY_ROUTE_PATH.set_inactive_days(id, value)
	return ffi.C.alice_supply_route_path_set_inactive_days(id, value)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_active_days(id)
	return ffi.C.alice_supply_route_path_get_active_days(id)
end
---@param id supply_route_path_id
---@param value number
function SUPPLY_ROUTE_PATH.set_active_days(id, value)
	return ffi.C.alice_supply_route_path_set_active_days(id, value)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_supply_loss(id)
	return ffi.C.alice_supply_route_path_get_supply_loss(id)
end
---@param id supply_route_path_id
---@param value number
function SUPPLY_ROUTE_PATH.set_supply_loss(id, value)
	return ffi.C.alice_supply_route_path_set_supply_loss(id, value)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_throughput(id)
	return ffi.C.alice_supply_route_path_get_throughput(id)
end
---@param id supply_route_path_id
---@param value number
function SUPPLY_ROUTE_PATH.set_throughput(id, value)
	return ffi.C.alice_supply_route_path_set_throughput(id, value)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_volume(id)
	return ffi.C.alice_supply_route_path_get_volume(id)
end
---@param id supply_route_path_id
---@param value number
function SUPPLY_ROUTE_PATH.set_volume(id, value)
	return ffi.C.alice_supply_route_path_set_volume(id, value)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_expected_throughput(id)
	return ffi.C.alice_supply_route_path_get_expected_throughput(id)
end
---@param id supply_route_path_id
---@param value number
function SUPPLY_ROUTE_PATH.set_expected_throughput(id, value)
	return ffi.C.alice_supply_route_path_set_expected_throughput(id, value)
end
---@param id supply_route_path_id
---@return province_id
function SUPPLY_ROUTE_PATH.get_destination(id)
	return ffi.C.alice_supply_route_path_get_destination(id)
end
---@param id supply_route_path_id
---@param linked_id province_id
function SUPPLY_ROUTE_PATH.set_destination(id, linked_id)
	return ffi.C.alice_supply_route_path_set_destination(id, linked_id)
end
---@param id supply_route_path_id
---@param linked_id province_id
function SUPPLY_ROUTE_PATH.try_set_destination(id, linked_id)
	return ffi.C.alice_supply_route_path_try_set_destination(id, linked_id)
end
---@param id supply_route_path_id
---@return market_id
function SUPPLY_ROUTE_PATH.get_origin(id)
	return ffi.C.alice_supply_route_path_get_origin(id)
end
---@param id supply_route_path_id
---@param linked_id market_id
function SUPPLY_ROUTE_PATH.set_origin(id, linked_id)
	return ffi.C.alice_supply_route_path_set_origin(id, linked_id)
end
---@param id supply_route_path_id
---@param linked_id market_id
function SUPPLY_ROUTE_PATH.try_set_origin(id, linked_id)
	return ffi.C.alice_supply_route_path_try_set_origin(id, linked_id)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_range_length_army_route_path(id)
	return ffi.C.alice_supply_route_path_get_range_army_route_path_as_path(id)
end
---@param id supply_route_path_id
---@param index number
---@return army_route_path_id
function SUPPLY_ROUTE_PATH.get_item_from_range_army_route_path(id, index)
	return ffi.C.alice_supply_route_path_get_index_army_route_path_as_path(id, index)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_range_length_navy_route_path(id)
	return ffi.C.alice_supply_route_path_get_range_navy_route_path_as_path(id)
end
---@param id supply_route_path_id
---@param index number
---@return navy_route_path_id
function SUPPLY_ROUTE_PATH.get_item_from_range_navy_route_path(id, index)
	return ffi.C.alice_supply_route_path_get_index_navy_route_path_as_path(id, index)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_range_length_land_construction_route_path(id)
	return ffi.C.alice_supply_route_path_get_range_land_construction_route_path_as_path(id)
end
---@param id supply_route_path_id
---@param index number
---@return land_construction_route_path_id
function SUPPLY_ROUTE_PATH.get_item_from_range_land_construction_route_path(id, index)
	return ffi.C.alice_supply_route_path_get_index_land_construction_route_path_as_path(id, index)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_range_length_naval_construction_route_path(id)
	return ffi.C.alice_supply_route_path_get_range_naval_construction_route_path_as_path(id)
end
---@param id supply_route_path_id
---@param index number
---@return naval_construction_route_path_id
function SUPPLY_ROUTE_PATH.get_item_from_range_naval_construction_route_path(id, index)
	return ffi.C.alice_supply_route_path_get_index_naval_construction_route_path_as_path(id, index)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_range_length_factory_construction_route_path(id)
	return ffi.C.alice_supply_route_path_get_range_factory_construction_route_path_as_path(id)
end
---@param id supply_route_path_id
---@param index number
---@return factory_construction_route_path_id
function SUPPLY_ROUTE_PATH.get_item_from_range_factory_construction_route_path(id, index)
	return ffi.C.alice_supply_route_path_get_index_factory_construction_route_path_as_path(id, index)
end
---@param id supply_route_path_id
---@return number
function SUPPLY_ROUTE_PATH.get_range_length_building_construction_route_path(id)
	return ffi.C.alice_supply_route_path_get_range_building_construction_route_path_as_path(id)
end
---@param id supply_route_path_id
---@param index number
---@return building_construction_route_path_id
function SUPPLY_ROUTE_PATH.get_item_from_range_building_construction_route_path(id, index)
	return ffi.C.alice_supply_route_path_get_index_building_construction_route_path_as_path(id, index)
end
---@param province_id_1 province_id
---@param market_id_2 market_id
---@return supply_route_path_id
function SUPPLY_ROUTE_PATH.try_create(province_id_1, market_id_2)
	return ffi.C.alice_try_create_supply_route_path(province_id_1, market_id_2)
end
---@param province_id_1 province_id
---@param market_id_2 market_id
---@return supply_route_path_id
function SUPPLY_ROUTE_PATH.force_create(province_id_1, market_id_2)
	return ffi.C.alice_force_create_supply_route_path(province_id_1, market_id_2)
end
