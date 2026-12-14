#pragma once

#include "script_constants.hpp"
#include "dcon_generated_ids.hpp"
#include "container_types.hpp"

namespace effect {

void execute(sys::state& state, dcon::effect_key key, int32_t primary, int32_t this_slot, int32_t from_slot, uint32_t r_lo,
		uint32_t r_hi);
void execute(sys::state& state, uint16_t const* data, int32_t primary, int32_t this_slot, int32_t from_slot, uint32_t r_lo,
		uint32_t r_hi);

struct naval_sub_unit {
	dcon::unit_type_id type;
	int32_t province_slot = -1;
};
naval_sub_unit decode_naval_sub_unit(sys::state const& state, uint16_t const* data, int32_t primary, int32_t this_slot,
		int32_t from_slot);

std::vector<dcon::province_id> country_get_province_adjacency(sys::state& state, dcon::nation_id nat_id);

} // namespace effect
