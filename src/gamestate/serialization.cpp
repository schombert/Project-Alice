#include "dcon_generated_ids.hpp"
#include "system_state.hpp"
#include "serialization.hpp"
#include <random>
#include <ctime>

#define ZSTD_STATIC_LINKING_ONLY
#define XXH_NAMESPACE ZSTD_

#include "blake2.h"
#include "zstd.h"

namespace sys {

uint8_t const* read_scenario_header(uint8_t const* ptr_in, scenario_header& header_out) {
	uint32_t length = 0;
	memcpy(&length, ptr_in, sizeof(uint32_t));
	memcpy(&header_out, ptr_in + sizeof(uint32_t), std::min(length, uint32_t(sizeof(scenario_header))));
	return ptr_in + sizeof(uint32_t) + length;
}

uint8_t const* read_save_header(uint8_t const* ptr_in, save_header& header_out) {
	uint32_t length = 0;
	memcpy(&length, ptr_in, sizeof(uint32_t));
	memcpy(&header_out, ptr_in + sizeof(uint32_t), std::min(length, uint32_t(sizeof(save_header))));
	return ptr_in + sizeof(uint32_t) + length;
}

uint8_t* write_scenario_header(uint8_t* ptr_in, scenario_header const& header_in) {
	uint32_t length = uint32_t(sizeof(scenario_header));
	memcpy(ptr_in, &length, sizeof(uint32_t));
	memcpy(ptr_in + sizeof(uint32_t), &header_in, sizeof(scenario_header));
	return ptr_in + sizeof_scenario_header(header_in);
}
uint8_t* write_save_header(uint8_t* ptr_in, save_header const& header_in) {
	uint32_t length = uint32_t(sizeof(save_header));
	memcpy(ptr_in, &length, sizeof(uint32_t));
	memcpy(ptr_in + sizeof(uint32_t), &header_in, sizeof(save_header));
	return ptr_in + sizeof_save_header(header_in);
}

size_t sizeof_scenario_header(scenario_header const& header_in) {
	return sizeof(uint32_t) + sizeof(scenario_header);
}

size_t sizeof_save_header(save_header const& header_in) {
	return sizeof(uint32_t) + sizeof(save_header);
}

void read_mod_path(uint8_t const* ptr_in, uint8_t const* lim, native_string& path_out) {
	uint32_t length = 0;
	if(size_t(lim - ptr_in) < sizeof(uint32_t))
		return;

	memcpy(&length, ptr_in, sizeof(uint32_t));
	ptr_in += sizeof(uint32_t);

	if(size_t(lim - ptr_in) < sizeof(uint32_t) + length * sizeof(char))
		return;

	const char* path_char_ptr = reinterpret_cast<const char*>(ptr_in);
	auto path_str = std::string{ path_char_ptr, length };
	path_out =  simple_fs::utf8_to_native(path_str);
}
uint8_t const* load_mod_path(uint8_t const* ptr_in, sys::state& state) {
	uint32_t length = 0;
	memcpy(&length, ptr_in, sizeof(uint32_t));
	ptr_in += sizeof(uint32_t);
	const char* path_char_ptr = reinterpret_cast<const char *>(ptr_in);
	auto path_str = std::string{ path_char_ptr, length };
	auto native_str = simple_fs::utf8_to_native(path_str);
	auto str_view = native_string_view{ native_str };

	simple_fs::restore_state(state.common_fs, str_view);
	return ptr_in + length * sizeof(char);
}
uint8_t* write_mod_path(uint8_t* ptr_in, native_string const& path_in) {
	auto uf8_path = simple_fs::native_to_utf8(path_in);
	uint32_t length = uint32_t(uf8_path.length());
	memcpy(ptr_in, &length, sizeof(uint32_t));
	ptr_in += sizeof(uint32_t);
	memcpy(ptr_in, uf8_path.c_str(), length * sizeof(char));
	ptr_in += length * sizeof(char);
	return ptr_in;
}
size_t sizeof_mod_path(native_string const& path_in) {
	auto uf8_path = simple_fs::native_to_utf8(path_in);
	size_t sz = 0;
	uint32_t length = uint32_t(uf8_path.length());
	sz += sizeof(uint32_t);
	sz += length * sizeof(char);
	return sz;
}

mod_identifier extract_mod_information(uint8_t const* ptr_in, uint64_t file_size) {
	scenario_header h;

	auto file_end = ptr_in + file_size;

	if(file_size > sizeof_scenario_header(h)) {
		ptr_in = read_scenario_header(ptr_in, h);
	}

	if(h.version != sys::scenario_file_version) {
		return mod_identifier{ native_string{}, 0, 0 };
	}

	native_string mod_path;
	read_mod_path(ptr_in, file_end, mod_path);

	return mod_identifier{ mod_path, h.timestamp, h.count };
}

uint8_t* write_compressed_section(uint8_t* ptr_out, uint8_t const* ptr_in, uint32_t uncompressed_size) {
	uint32_t decompressed_length = uncompressed_size;

	uint32_t section_length = uint32_t(ZSTD_compress(ptr_out + sizeof(uint32_t) * 2, ZSTD_compressBound(uncompressed_size), ptr_in,
		uncompressed_size, 0)); // write compressed data

	memcpy(ptr_out, &section_length, sizeof(uint32_t));
	memcpy(ptr_out + sizeof(uint32_t), &decompressed_length, sizeof(uint32_t));

	return ptr_out + sizeof(uint32_t) * 2 + section_length;
}

template<typename T>
uint8_t const* with_decompressed_section(uint8_t const* ptr_in, T const& function) {
	uint32_t section_length = 0;
	uint32_t decompressed_length = 0;
	memcpy(&section_length, ptr_in, sizeof(uint32_t));
	memcpy(&decompressed_length, ptr_in + sizeof(uint32_t), sizeof(uint32_t));

	uint8_t* temp_buffer = new uint8_t[decompressed_length];
	// TODO: allocate memory for decompression and decompress into it

	ZSTD_decompress(temp_buffer, decompressed_length, ptr_in + sizeof(uint32_t) * 2, section_length);

	// function(ptr_in + sizeof(uint32_t) * 2, decompressed_length);
	function(temp_buffer, decompressed_length);

	delete[] temp_buffer;
	return ptr_in + sizeof(uint32_t) * 2 + section_length;
}


uint8_t const* read_handwritten_scenario_section(uint8_t const* ptr_in, uint8_t const* section_end, sys::state& state, bool exclude_local_handwritten_fields = false) {
	// hand-written contribution
	{  // lua script
		ptr_in = deserialize(ptr_in, state.lua_combined_script);
		ptr_in = deserialize(ptr_in, state.lua_game_loop_script);
		ptr_in = deserialize(ptr_in, state.lua_ui_script);
	}
	{ // map
		ptr_in = memcpy_deserialize(ptr_in, state.map_state.map_data.size_x);
		ptr_in = memcpy_deserialize(ptr_in, state.map_state.map_data.size_y);
		ptr_in = memcpy_deserialize(ptr_in, state.map_state.map_data.world_circumference);
		if(!exclude_local_handwritten_fields) {
			ptr_in = deserialize(ptr_in, state.map_state.map_data.river_vertices);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.river_starts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.river_counts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.coastal_vertices);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.coastal_starts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.coastal_counts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.railroad_vertices);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.railroad_starts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.railroad_counts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.province_border_vertices);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.province_border_starts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.province_border_counts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.state_border_vertices);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.state_border_starts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.state_border_counts);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.border_edges);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.border_nodes);
			ptr_in = deserialize(ptr_in, state.map_state.map_data.adj_index_to_border_edge);
		}
		ptr_in = deserialize(ptr_in, state.map_state.map_data.terrain_id_map);
		ptr_in = deserialize(ptr_in, state.map_state.map_data.province_id_map);
		ptr_in = deserialize(ptr_in, state.map_state.map_data.province_area);
		ptr_in = deserialize(ptr_in, state.map_state.map_data.province_area_km2);
		ptr_in = deserialize(ptr_in, state.map_state.map_data.diagonal_borders);
	}
	{
		memcpy(&(state.defines), ptr_in, sizeof(parsing::defines));
		ptr_in += sizeof(parsing::defines);
	}
	{
		memcpy(&(state.economy_definitions), ptr_in, sizeof(economy::global_economy_state));
		ptr_in += sizeof(economy::global_economy_state);
	}
	{ // culture definitions
		ptr_in = deserialize(ptr_in, state.culture_definitions.party_issues);
		ptr_in = deserialize(ptr_in, state.culture_definitions.political_issues);
		ptr_in = deserialize(ptr_in, state.culture_definitions.social_issues);
		ptr_in = deserialize(ptr_in, state.culture_definitions.military_issues);
		ptr_in = deserialize(ptr_in, state.culture_definitions.economic_issues);
		ptr_in = deserialize(ptr_in, state.culture_definitions.tech_folders);
		ptr_in = deserialize(ptr_in, state.culture_definitions.crimes);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.artisans);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.capitalists);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.farmers);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.laborers);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.clergy);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.soldiers);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.officers);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.slaves);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.bureaucrat);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.aristocrat);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.primary_factory_worker);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.secondary_factory_worker);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.officer_leadership_points);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.bureaucrat_tax_efficiency);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.conservative);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.jingoism);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.promotion_chance);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.demotion_chance);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.migration_chance);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.colonialmigration_chance);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.emigration_chance);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.assimilation_chance);
		ptr_in = memcpy_deserialize(ptr_in, state.culture_definitions.conversion_chance);
	}
	{ // military definitions
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.first_background_trait);
		ptr_in = deserialize(ptr_in, state.military_definitions.unit_base_definitions);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.base_army_unit);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.base_naval_unit);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.standard_civil_war);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.standard_great_war);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.standard_status_quo);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.liberate);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.uninstall_communist_gov);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.crisis_colony);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.crisis_liberate);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.irregular);
	}
	{ // national definitions
		if(!exclude_local_handwritten_fields) {
			ptr_in = deserialize(ptr_in, state.national_definitions.flag_variable_names);
			ptr_in = deserialize(ptr_in, state.national_definitions.global_flag_variable_names);
			ptr_in = deserialize(ptr_in, state.national_definitions.variable_names);
		}
		ptr_in = deserialize(ptr_in, state.national_definitions.triggered_modifiers);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.rebel_id);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.very_easy_player);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.easy_player);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.hard_player);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.very_hard_player);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.very_easy_ai);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.easy_ai);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.hard_ai);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.very_hard_ai);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.overseas);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.coastal);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.non_coastal);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.coastal_sea);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.sea_zone);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.land_province);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.blockaded);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.no_adjacent_controlled);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.core);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.has_siege);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.occupied);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.nationalism);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.infrastructure);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.province_militancy);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.province_control);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.civilian_port);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.base_values);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.war);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.peace);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.disarming);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.war_exhaustion);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.badboy);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.debt_default_to);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.bad_debter);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.great_power);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.second_power);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.civ_nation);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.unciv_nation);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.average_literacy);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.plurality);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.generalised_debt_default);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.total_occupation);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.total_blockaded);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.in_bankrupcy);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.fastest_land_unit_speed);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.fastest_transport_unit_speed);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.province_base);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.nation_base);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.num_allocated_national_variables);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.num_allocated_national_flags);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.num_allocated_global_flags);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.flashpoint_focus);
		ptr_in = memcpy_deserialize(ptr_in, state.national_definitions.flashpoint_amount);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_yearly_pulse);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_quarterly_pulse);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_battle_won);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_battle_lost);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_surrender);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_new_great_nation);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_lost_great_nation);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_election_tick);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_colony_to_state);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_state_conquest);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_colony_to_state_free_slaves);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_debtor_default);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_debtor_default_small);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_debtor_default_second);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_civilize);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_my_factories_nationalized);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_crisis_declare_interest);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_election_started);
		ptr_in = deserialize(ptr_in, state.national_definitions.on_election_finished);
	}
	{ // provincial definitions
		ptr_in = deserialize(ptr_in, state.province_definitions.canals);
		ptr_in = deserialize(ptr_in, state.province_definitions.canal_provinces);
		if(!exclude_local_handwritten_fields) {
			ptr_in = deserialize(ptr_in, state.province_definitions.terrain_to_gfx_map);
		}
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.first_sea_province);
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.europe);
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.asia);
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.africa);
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.north_america);
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.south_america);
		ptr_in = memcpy_deserialize(ptr_in, state.province_definitions.oceania);
	}
	ptr_in = memcpy_deserialize(ptr_in, state.start_date);
	ptr_in = memcpy_deserialize(ptr_in, state.end_date);
	ptr_in = deserialize(ptr_in, state.trigger_data);
	ptr_in = deserialize(ptr_in, state.trigger_data_indices);
	ptr_in = deserialize(ptr_in, state.effect_data);
	ptr_in = deserialize(ptr_in, state.effect_data_indices);
	ptr_in = deserialize(ptr_in, state.value_modifier_segments);
	ptr_in = deserialize(ptr_in, state.value_modifiers);
	if(!exclude_local_handwritten_fields) {
		ptr_in = deserialize(ptr_in, state.key_data);
		simple_fs::fileseperators_from_standard_to_native(state.key_data);
		ptr_in = deserialize(ptr_in, state.untrans_key_to_text_sequence);
	}
	ptr_in = memcpy_deserialize(ptr_in, state.hardcoded_gamerules);

	if(!exclude_local_handwritten_fields){ // ui definitions
		ptr_in = deserialize(ptr_in, state.ui_defs.gfx);
		ptr_in = deserialize(ptr_in, state.ui_defs.textures);
		ptr_in = deserialize(ptr_in, state.ui_defs.gui);
		ptr_in = deserialize(ptr_in, state.font_collection.font_names);
		ptr_in = deserialize(ptr_in, state.ui_defs.extensions);
	}
	return ptr_in;
}

uint8_t const* read_scenario_section(uint8_t const* ptr_in, uint8_t const* section_end, sys::state& state, bool exclude_local_handwritten_fields) {
	ptr_in = read_handwritten_scenario_section(ptr_in, section_end, state, exclude_local_handwritten_fields);

	// data container

	dcon::load_record loaded;
	std::byte const* start = reinterpret_cast<std::byte const*>(ptr_in);
	state.world.deserialize(start, reinterpret_cast<std::byte const*>(section_end), loaded);

	return section_end;
}


uint8_t* write_handwritten_scenario_section(uint8_t* ptr_in, sys::state& state, bool exclude_local_handwritten_fields = false) {
	// hand-written contribution
	{  // lua script
		ptr_in = serialize(ptr_in, state.lua_combined_script);
		ptr_in = serialize(ptr_in, state.lua_game_loop_script);
		ptr_in = serialize(ptr_in, state.lua_ui_script);
	}
	{ // map
		ptr_in = memcpy_serialize(ptr_in, state.map_state.map_data.size_x);
		ptr_in = memcpy_serialize(ptr_in, state.map_state.map_data.size_y);
		ptr_in = memcpy_serialize(ptr_in, state.map_state.map_data.world_circumference);
		if(!exclude_local_handwritten_fields) {
			ptr_in = serialize(ptr_in, state.map_state.map_data.river_vertices);
			ptr_in = serialize(ptr_in, state.map_state.map_data.river_starts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.river_counts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.coastal_vertices);
			ptr_in = serialize(ptr_in, state.map_state.map_data.coastal_starts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.coastal_counts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.railroad_vertices);
			ptr_in = serialize(ptr_in, state.map_state.map_data.railroad_starts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.railroad_counts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.province_border_vertices);
			ptr_in = serialize(ptr_in, state.map_state.map_data.province_border_starts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.province_border_counts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.state_border_vertices);
			ptr_in = serialize(ptr_in, state.map_state.map_data.state_border_starts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.state_border_counts);
			ptr_in = serialize(ptr_in, state.map_state.map_data.border_edges);
			ptr_in = serialize(ptr_in, state.map_state.map_data.border_nodes);
			ptr_in = serialize(ptr_in, state.map_state.map_data.adj_index_to_border_edge);
		}
		ptr_in = serialize(ptr_in, state.map_state.map_data.terrain_id_map);
		ptr_in = serialize(ptr_in, state.map_state.map_data.province_id_map);
		ptr_in = serialize(ptr_in, state.map_state.map_data.province_area);
		ptr_in = serialize(ptr_in, state.map_state.map_data.province_area_km2);
		ptr_in = serialize(ptr_in, state.map_state.map_data.diagonal_borders);
	}
	{
		memcpy(ptr_in, &(state.defines), sizeof(parsing::defines));
		ptr_in += sizeof(parsing::defines);
	}
	{
		memcpy(ptr_in, &(state.economy_definitions), sizeof(economy::global_economy_state));
		ptr_in += sizeof(economy::global_economy_state);
	}
	{ // culture definitions
		ptr_in = serialize(ptr_in, state.culture_definitions.party_issues);
		ptr_in = serialize(ptr_in, state.culture_definitions.political_issues);
		ptr_in = serialize(ptr_in, state.culture_definitions.social_issues);
		ptr_in = serialize(ptr_in, state.culture_definitions.military_issues);
		ptr_in = serialize(ptr_in, state.culture_definitions.economic_issues);
		ptr_in = serialize(ptr_in, state.culture_definitions.tech_folders);
		ptr_in = serialize(ptr_in, state.culture_definitions.crimes);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.artisans);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.capitalists);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.farmers);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.laborers);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.clergy);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.soldiers);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.officers);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.slaves);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.bureaucrat);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.aristocrat);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.primary_factory_worker);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.secondary_factory_worker);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.officer_leadership_points);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.bureaucrat_tax_efficiency);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.conservative);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.jingoism);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.promotion_chance);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.demotion_chance);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.migration_chance);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.colonialmigration_chance);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.emigration_chance);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.assimilation_chance);
		ptr_in = memcpy_serialize(ptr_in, state.culture_definitions.conversion_chance);
	}
	{ // military definitions
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.first_background_trait);
		ptr_in = serialize(ptr_in, state.military_definitions.unit_base_definitions);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.base_army_unit);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.base_naval_unit);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.standard_civil_war);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.standard_great_war);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.standard_status_quo);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.liberate);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.uninstall_communist_gov);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.crisis_colony);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.crisis_liberate);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.irregular);
	}
	{ // national definitions
		if(!exclude_local_handwritten_fields) {
			ptr_in = serialize(ptr_in, state.national_definitions.flag_variable_names);
			ptr_in = serialize(ptr_in, state.national_definitions.global_flag_variable_names);
			ptr_in = serialize(ptr_in, state.national_definitions.variable_names);
		}
		ptr_in = serialize(ptr_in, state.national_definitions.triggered_modifiers);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.rebel_id);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.very_easy_player);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.easy_player);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.hard_player);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.very_hard_player);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.very_easy_ai);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.easy_ai);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.hard_ai);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.very_hard_ai);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.overseas);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.coastal);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.non_coastal);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.coastal_sea);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.sea_zone);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.land_province);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.blockaded);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.no_adjacent_controlled);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.core);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.has_siege);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.occupied);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.nationalism);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.infrastructure);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.province_militancy);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.province_control);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.civilian_port);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.base_values);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.war);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.peace);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.disarming);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.war_exhaustion);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.badboy);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.debt_default_to);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.bad_debter);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.great_power);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.second_power);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.civ_nation);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.unciv_nation);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.average_literacy);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.plurality);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.generalised_debt_default);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.total_occupation);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.total_blockaded);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.in_bankrupcy);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.fastest_land_unit_speed);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.fastest_transport_unit_speed);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.province_base);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.nation_base);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.num_allocated_national_variables);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.num_allocated_national_flags);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.num_allocated_global_flags);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.flashpoint_focus);
		ptr_in = memcpy_serialize(ptr_in, state.national_definitions.flashpoint_amount);
		ptr_in = serialize(ptr_in, state.national_definitions.on_yearly_pulse);
		ptr_in = serialize(ptr_in, state.national_definitions.on_quarterly_pulse);
		ptr_in = serialize(ptr_in, state.national_definitions.on_battle_won);
		ptr_in = serialize(ptr_in, state.national_definitions.on_battle_lost);
		ptr_in = serialize(ptr_in, state.national_definitions.on_surrender);
		ptr_in = serialize(ptr_in, state.national_definitions.on_new_great_nation);
		ptr_in = serialize(ptr_in, state.national_definitions.on_lost_great_nation);
		ptr_in = serialize(ptr_in, state.national_definitions.on_election_tick);
		ptr_in = serialize(ptr_in, state.national_definitions.on_colony_to_state);
		ptr_in = serialize(ptr_in, state.national_definitions.on_state_conquest);
		ptr_in = serialize(ptr_in, state.national_definitions.on_colony_to_state_free_slaves);
		ptr_in = serialize(ptr_in, state.national_definitions.on_debtor_default);
		ptr_in = serialize(ptr_in, state.national_definitions.on_debtor_default_small);
		ptr_in = serialize(ptr_in, state.national_definitions.on_debtor_default_second);
		ptr_in = serialize(ptr_in, state.national_definitions.on_civilize);
		ptr_in = serialize(ptr_in, state.national_definitions.on_my_factories_nationalized);
		ptr_in = serialize(ptr_in, state.national_definitions.on_crisis_declare_interest);
		ptr_in = serialize(ptr_in, state.national_definitions.on_election_started);
		ptr_in = serialize(ptr_in, state.national_definitions.on_election_finished);
	}
	{ // provincial definitions
		ptr_in = serialize(ptr_in, state.province_definitions.canals);
		ptr_in = serialize(ptr_in, state.province_definitions.canal_provinces);
		if(!exclude_local_handwritten_fields) {
			ptr_in = serialize(ptr_in, state.province_definitions.terrain_to_gfx_map);
		}
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.first_sea_province);
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.europe);
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.asia);
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.africa);
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.north_america);
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.south_america);
		ptr_in = memcpy_serialize(ptr_in, state.province_definitions.oceania);
	}
	ptr_in = memcpy_serialize(ptr_in, state.start_date);
	ptr_in = memcpy_serialize(ptr_in, state.end_date);
	ptr_in = serialize(ptr_in, state.trigger_data);
	ptr_in = serialize(ptr_in, state.trigger_data_indices);
	ptr_in = serialize(ptr_in, state.effect_data);
	ptr_in = serialize(ptr_in, state.effect_data_indices);
	ptr_in = serialize(ptr_in, state.value_modifier_segments);
	ptr_in = serialize(ptr_in, state.value_modifiers);
	if(!exclude_local_handwritten_fields) {
		ptr_in = serialize(ptr_in, simple_fs::fileseperators_from_native_to_standard_copy(state.key_data));
		ptr_in = serialize(ptr_in, state.untrans_key_to_text_sequence);
	}
	ptr_in = memcpy_serialize(ptr_in, state.hardcoded_gamerules);

	if(!exclude_local_handwritten_fields){ // ui definitions
		ptr_in = serialize(ptr_in, state.ui_defs.gfx);
		ptr_in = serialize(ptr_in, state.ui_defs.textures);
		ptr_in = serialize(ptr_in, state.ui_defs.gui);
		ptr_in = serialize(ptr_in, state.font_collection.font_names);
		ptr_in = serialize(ptr_in, state.ui_defs.extensions);
	}
	return ptr_in;
}



uint8_t* write_scenario_section(uint8_t* ptr_in, sys::state& state, bool exclude_local_handwritten_fields) {
	ptr_in = write_handwritten_scenario_section(ptr_in, state, exclude_local_handwritten_fields);

	dcon::load_record result = state.world.make_serialize_record_store_scenario();
	std::byte* start = reinterpret_cast<std::byte*>(ptr_in);
	state.world.serialize(start, result);

	return reinterpret_cast<uint8_t*>(start);
}

size_t sizeof_handwritten_scenario_section(sys::state& state, bool exclude_local_handwritten_fields = false) {
	size_t sz = 0;

	// hand-written contribution
	{
		sz += serialize_size(state.lua_combined_script);
		sz += serialize_size(state.lua_game_loop_script);
		sz += serialize_size(state.lua_ui_script);
	}
	{ // map
		sz += sizeof(state.map_state.map_data.size_x);
		sz += sizeof(state.map_state.map_data.size_y);
		sz += sizeof(state.map_state.map_data.world_circumference);
		if(!exclude_local_handwritten_fields) {
			sz += serialize_size(state.map_state.map_data.river_vertices);
			sz += serialize_size(state.map_state.map_data.river_starts);
			sz += serialize_size(state.map_state.map_data.river_counts);
			sz += serialize_size(state.map_state.map_data.coastal_vertices);
			sz += serialize_size(state.map_state.map_data.coastal_starts);
			sz += serialize_size(state.map_state.map_data.coastal_counts);
			sz += serialize_size(state.map_state.map_data.railroad_vertices);
			sz += serialize_size(state.map_state.map_data.railroad_starts);
			sz += serialize_size(state.map_state.map_data.railroad_counts);
			sz += serialize_size(state.map_state.map_data.province_border_vertices);
			sz += serialize_size(state.map_state.map_data.province_border_starts);
			sz += serialize_size(state.map_state.map_data.province_border_counts);
			sz += serialize_size(state.map_state.map_data.state_border_vertices);
			sz += serialize_size(state.map_state.map_data.state_border_starts);
			sz += serialize_size(state.map_state.map_data.state_border_counts);
			sz += serialize_size(state.map_state.map_data.border_edges);
			sz += serialize_size(state.map_state.map_data.border_nodes);
			sz += serialize_size(state.map_state.map_data.adj_index_to_border_edge);
		}
		sz += serialize_size(state.map_state.map_data.terrain_id_map);
		sz += serialize_size(state.map_state.map_data.province_id_map);
		sz += serialize_size(state.map_state.map_data.province_area);
		sz += serialize_size(state.map_state.map_data.province_area_km2);
		sz += serialize_size(state.map_state.map_data.diagonal_borders);
	}
	{
		sz += sizeof(parsing::defines);
	}
	{
		sz += sizeof(economy::global_economy_state);
	}
	{ // culture definitions
		sz += serialize_size(state.culture_definitions.party_issues);
		sz += serialize_size(state.culture_definitions.political_issues);
		sz += serialize_size(state.culture_definitions.social_issues);
		sz += serialize_size(state.culture_definitions.military_issues);
		sz += serialize_size(state.culture_definitions.economic_issues);
		sz += serialize_size(state.culture_definitions.tech_folders);
		sz += serialize_size(state.culture_definitions.crimes);
		sz += sizeof(state.culture_definitions.artisans);
		sz += sizeof(state.culture_definitions.capitalists);
		sz += sizeof(state.culture_definitions.farmers);
		sz += sizeof(state.culture_definitions.laborers);
		sz += sizeof(state.culture_definitions.clergy);
		sz += sizeof(state.culture_definitions.soldiers);
		sz += sizeof(state.culture_definitions.officers);
		sz += sizeof(state.culture_definitions.slaves);
		sz += sizeof(state.culture_definitions.bureaucrat);
		sz += sizeof(state.culture_definitions.aristocrat);
		sz += sizeof(state.culture_definitions.primary_factory_worker);
		sz += sizeof(state.culture_definitions.secondary_factory_worker);
		sz += sizeof(state.culture_definitions.officer_leadership_points);
		sz += sizeof(state.culture_definitions.bureaucrat_tax_efficiency);
		sz += sizeof(state.culture_definitions.conservative);
		sz += sizeof(state.culture_definitions.jingoism);
		sz += sizeof(state.culture_definitions.promotion_chance);
		sz += sizeof(state.culture_definitions.demotion_chance);
		sz += sizeof(state.culture_definitions.migration_chance);
		sz += sizeof(state.culture_definitions.colonialmigration_chance);
		sz += sizeof(state.culture_definitions.emigration_chance);
		sz += sizeof(state.culture_definitions.assimilation_chance);
		sz += sizeof(state.culture_definitions.conversion_chance);
	}
	{ // military definitions
		sz += sizeof(state.military_definitions.first_background_trait);
		sz += serialize_size(state.military_definitions.unit_base_definitions);
		sz += sizeof(state.military_definitions.base_army_unit);
		sz += sizeof(state.military_definitions.base_naval_unit);
		sz += sizeof(state.military_definitions.standard_civil_war);
		sz += sizeof(state.military_definitions.standard_great_war);
		sz += sizeof(state.military_definitions.standard_status_quo);
		sz += sizeof(state.military_definitions.liberate);
		sz += sizeof(state.military_definitions.uninstall_communist_gov);
		sz += sizeof(state.military_definitions.crisis_colony);
		sz += sizeof(state.military_definitions.crisis_liberate);
		sz += sizeof(state.military_definitions.irregular);
	}
	{ // national definitions
		if(!exclude_local_handwritten_fields) {
			sz += serialize_size(state.national_definitions.flag_variable_names);
			sz += serialize_size(state.national_definitions.global_flag_variable_names);
			sz += serialize_size(state.national_definitions.variable_names);
		}
		sz += serialize_size(state.national_definitions.triggered_modifiers);
		sz += sizeof(state.national_definitions.rebel_id);
		sz += sizeof(state.national_definitions.very_easy_player);
		sz += sizeof(state.national_definitions.easy_player);
		sz += sizeof(state.national_definitions.hard_player);
		sz += sizeof(state.national_definitions.very_hard_player);
		sz += sizeof(state.national_definitions.very_easy_ai);
		sz += sizeof(state.national_definitions.easy_ai);
		sz += sizeof(state.national_definitions.hard_ai);
		sz += sizeof(state.national_definitions.very_hard_ai);
		sz += sizeof(state.national_definitions.overseas);
		sz += sizeof(state.national_definitions.coastal);
		sz += sizeof(state.national_definitions.non_coastal);
		sz += sizeof(state.national_definitions.coastal_sea);
		sz += sizeof(state.national_definitions.sea_zone);
		sz += sizeof(state.national_definitions.land_province);
		sz += sizeof(state.national_definitions.blockaded);
		sz += sizeof(state.national_definitions.no_adjacent_controlled);
		sz += sizeof(state.national_definitions.core);
		sz += sizeof(state.national_definitions.has_siege);
		sz += sizeof(state.national_definitions.occupied);
		sz += sizeof(state.national_definitions.nationalism);
		sz += sizeof(state.national_definitions.infrastructure);
		sz += sizeof(state.national_definitions.province_militancy);
		sz += sizeof(state.national_definitions.province_control);
		sz += sizeof(state.national_definitions.civilian_port);
		sz += sizeof(state.national_definitions.base_values);
		sz += sizeof(state.national_definitions.war);
		sz += sizeof(state.national_definitions.peace);
		sz += sizeof(state.national_definitions.disarming);
		sz += sizeof(state.national_definitions.war_exhaustion);
		sz += sizeof(state.national_definitions.badboy);
		sz += sizeof(state.national_definitions.debt_default_to);
		sz += sizeof(state.national_definitions.bad_debter);
		sz += sizeof(state.national_definitions.great_power);
		sz += sizeof(state.national_definitions.second_power);
		sz += sizeof(state.national_definitions.civ_nation);
		sz += sizeof(state.national_definitions.unciv_nation);
		sz += sizeof(state.national_definitions.average_literacy);
		sz += sizeof(state.national_definitions.plurality);
		sz += sizeof(state.national_definitions.generalised_debt_default);
		sz += sizeof(state.national_definitions.total_occupation);
		sz += sizeof(state.national_definitions.total_blockaded);
		sz += sizeof(state.national_definitions.in_bankrupcy);
		sz += sizeof(state.national_definitions.fastest_land_unit_speed);
		sz += sizeof(state.national_definitions.fastest_transport_unit_speed);
		sz += sizeof(state.national_definitions.province_base);
		sz += sizeof(state.national_definitions.nation_base);
		sz += sizeof(state.national_definitions.num_allocated_national_variables);
		sz += sizeof(state.national_definitions.num_allocated_national_flags);
		sz += sizeof(state.national_definitions.num_allocated_global_flags);
		sz += sizeof(state.national_definitions.flashpoint_focus);
		sz += sizeof(state.national_definitions.flashpoint_amount);
		sz += serialize_size(state.national_definitions.on_yearly_pulse);
		sz += serialize_size(state.national_definitions.on_quarterly_pulse);
		sz += serialize_size(state.national_definitions.on_battle_won);
		sz += serialize_size(state.national_definitions.on_battle_lost);
		sz += serialize_size(state.national_definitions.on_surrender);
		sz += serialize_size(state.national_definitions.on_new_great_nation);
		sz += serialize_size(state.national_definitions.on_lost_great_nation);
		sz += serialize_size(state.national_definitions.on_election_tick);
		sz += serialize_size(state.national_definitions.on_colony_to_state);
		sz += serialize_size(state.national_definitions.on_state_conquest);
		sz += serialize_size(state.national_definitions.on_colony_to_state_free_slaves);
		sz += serialize_size(state.national_definitions.on_debtor_default);
		sz += serialize_size(state.national_definitions.on_debtor_default_small);
		sz += serialize_size(state.national_definitions.on_debtor_default_second);
		sz += serialize_size(state.national_definitions.on_civilize);
		sz += serialize_size(state.national_definitions.on_my_factories_nationalized);
		sz += serialize_size(state.national_definitions.on_crisis_declare_interest);
		sz += serialize_size(state.national_definitions.on_election_started);
		sz += serialize_size(state.national_definitions.on_election_finished);
	}
	{ // provincial definitions
		sz += serialize_size(state.province_definitions.canals);
		sz += serialize_size(state.province_definitions.canal_provinces);
		if(!exclude_local_handwritten_fields) {
			sz += serialize_size(state.province_definitions.terrain_to_gfx_map);
		}
		sz += sizeof(state.province_definitions.first_sea_province);
		sz += sizeof(state.province_definitions.europe);
		sz += sizeof(state.province_definitions.asia);
		sz += sizeof(state.province_definitions.africa);
		sz += sizeof(state.province_definitions.north_america);
		sz += sizeof(state.province_definitions.south_america);
		sz += sizeof(state.province_definitions.oceania);
	}
	sz += sizeof(state.start_date);
	sz += sizeof(state.end_date);
	sz += serialize_size(state.trigger_data);
	sz += serialize_size(state.trigger_data_indices);
	sz += serialize_size(state.effect_data);
	sz += serialize_size(state.effect_data_indices);
	sz += serialize_size(state.value_modifier_segments);
	sz += serialize_size(state.value_modifiers);
	if(!exclude_local_handwritten_fields) {
		sz += serialize_size(state.key_data);
		sz += serialize_size(state.untrans_key_to_text_sequence);
	}
	sz += sizeof(state.hardcoded_gamerules);

	if(!exclude_local_handwritten_fields){ // ui definitions
		sz += serialize_size(state.ui_defs.gfx);
		sz += serialize_size(state.ui_defs.textures);
		sz += serialize_size(state.ui_defs.gui);
		sz += serialize_size(state.font_collection.font_names);
		sz += serialize_size(state.ui_defs.extensions);
	}
	return sz;

}

scenario_size sizeof_scenario_section(sys::state& state, bool exclude_local_handwritten_fields) {
	size_t sz = 0;

	// hand-written contribution
	sz += sizeof_handwritten_scenario_section(state, exclude_local_handwritten_fields);

	// data container contribution
	dcon::load_record loaded = state.world.make_serialize_record_store_scenario();
	// dcon::load_record loaded;
	auto szb = state.world.serialize_size(loaded);

	return scenario_size{ sz + szb, sz };
}

uint8_t const* read_handwritten_save_section(uint8_t const* ptr_in, uint8_t const* section_end, sys::state& state, bool exclude_local_handwritten_fields = false) {
	// hand-written contribution
	if(!exclude_local_handwritten_fields) {
		ptr_in = deserialize(ptr_in, state.unit_names);
		ptr_in = deserialize(ptr_in, state.unit_names_indices);
		ptr_in = memcpy_deserialize(ptr_in, state.local_player_nation);
	}
	ptr_in = memcpy_deserialize(ptr_in, state.current_date);
	ptr_in = memcpy_deserialize(ptr_in, state.game_seed);
	ptr_in = memcpy_deserialize(ptr_in, state.current_crisis_state);
	ptr_in = deserialize(ptr_in, state.crisis_participants);
	ptr_in = memcpy_deserialize(ptr_in, state.crisis_temperature);
	ptr_in = memcpy_deserialize(ptr_in, state.crisis_attacker);
	ptr_in = memcpy_deserialize(ptr_in, state.crisis_defender);
	ptr_in = memcpy_deserialize(ptr_in, state.primary_crisis_attacker);
	ptr_in = memcpy_deserialize(ptr_in, state.primary_crisis_defender);
	ptr_in = memcpy_deserialize(ptr_in, state.crisis_state_instance);
	ptr_in = memcpy_deserialize(ptr_in, state.crisis_last_checked_gp);
	ptr_in = memcpy_deserialize(ptr_in, state.crisis_war);
	ptr_in = memcpy_deserialize(ptr_in, state.last_crisis_end_date);
	ptr_in = deserialize(ptr_in, state.crisis_defender_wargoals);
	ptr_in = deserialize(ptr_in, state.crisis_attacker_wargoals);
	ptr_in = memcpy_deserialize(ptr_in, state.inflation);
	ptr_in = deserialize(ptr_in, state.great_nations);
	ptr_in = deserialize(ptr_in, state.pending_n_event);
	ptr_in = deserialize(ptr_in, state.pending_f_n_event);
	ptr_in = deserialize(ptr_in, state.pending_p_event);
	ptr_in = deserialize(ptr_in, state.pending_f_p_event);
	ptr_in = memcpy_deserialize(ptr_in, state.pending_messages);
	if(!exclude_local_handwritten_fields) {
		ptr_in = deserialize(ptr_in, state.player_data_cache);
	}
	ptr_in = deserialize(ptr_in, state.future_n_event);
	ptr_in = deserialize(ptr_in, state.future_p_event);

	{ // national definitions
		ptr_in = deserialize(ptr_in, state.national_definitions.global_flag_variables);
	}

	{ // military definitions
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.great_wars_enabled);
		ptr_in = memcpy_deserialize(ptr_in, state.military_definitions.world_wars_enabled);
	}
	return ptr_in;
}

uint8_t const* read_save_section(uint8_t const* ptr_in, uint8_t const* section_end, sys::state& state, bool exclude_local_handwritten_fields) {
	ptr_in = read_handwritten_save_section(ptr_in, section_end, state, exclude_local_handwritten_fields);

	// data container contribution

	dcon::load_record loaded;

	if(state.network_mode == sys::network_mode_type::single_player) {
		std::byte const* start = reinterpret_cast<std::byte const*>(ptr_in);
		state.world.deserialize(start, reinterpret_cast<std::byte const*>(section_end), loaded);
	} else {
		dcon::load_record loadmask = state.world.make_serialize_record_store_save();
		std::byte const* start = reinterpret_cast<std::byte const*>(ptr_in);
		state.world.deserialize(start, reinterpret_cast<std::byte const*>(section_end), loaded, loadmask);
	}
	return section_end;
}

uint8_t* write_handwritten_save_section(uint8_t* ptr_in, sys::state& state, bool exclude_local_handwritten_fields = false) {
	// hand-written contribution
	ptr_in = serialize(ptr_in, state.unit_names);
	ptr_in = serialize(ptr_in, state.unit_names_indices);
	if(!exclude_local_handwritten_fields) {
		ptr_in = memcpy_serialize(ptr_in, state.local_player_nation);
	}
	ptr_in = memcpy_serialize(ptr_in, state.current_date);
	ptr_in = memcpy_serialize(ptr_in, state.game_seed);
	ptr_in = memcpy_serialize(ptr_in, state.current_crisis_state);
	ptr_in = serialize(ptr_in, state.crisis_participants);
	ptr_in = memcpy_serialize(ptr_in, state.crisis_temperature);
	ptr_in = memcpy_serialize(ptr_in, state.crisis_attacker);
	ptr_in = memcpy_serialize(ptr_in, state.crisis_defender);
	ptr_in = memcpy_serialize(ptr_in, state.primary_crisis_attacker);
	ptr_in = memcpy_serialize(ptr_in, state.primary_crisis_defender);
	ptr_in = memcpy_serialize(ptr_in, state.crisis_state_instance);
	ptr_in = memcpy_serialize(ptr_in, state.crisis_last_checked_gp);
	ptr_in = memcpy_serialize(ptr_in, state.crisis_war);
	ptr_in = memcpy_serialize(ptr_in, state.last_crisis_end_date);
	ptr_in = serialize(ptr_in, state.crisis_defender_wargoals);
	ptr_in = serialize(ptr_in, state.crisis_attacker_wargoals);
	ptr_in = memcpy_serialize(ptr_in, state.inflation);
	ptr_in = serialize(ptr_in, state.great_nations);
	ptr_in = serialize(ptr_in, state.pending_n_event);
	ptr_in = serialize(ptr_in, state.pending_f_n_event);
	ptr_in = serialize(ptr_in, state.pending_p_event);
	ptr_in = serialize(ptr_in, state.pending_f_p_event);
	ptr_in = memcpy_serialize(ptr_in, state.pending_messages);
	if(!exclude_local_handwritten_fields) {
		ptr_in = serialize(ptr_in, state.player_data_cache);
	}
	ptr_in = serialize(ptr_in, state.future_n_event);
	ptr_in = serialize(ptr_in, state.future_p_event);

	{ // national definitions
		ptr_in = serialize(ptr_in, state.national_definitions.global_flag_variables);
	}
	{ // military definitions
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.great_wars_enabled);
		ptr_in = memcpy_serialize(ptr_in, state.military_definitions.world_wars_enabled);
	}
	return ptr_in;
}

uint8_t* write_save_section(uint8_t* ptr_in, sys::state& state, bool exclude_local_handwritten_fields) {
	ptr_in = write_handwritten_save_section(ptr_in, state, exclude_local_handwritten_fields);

	// data container contribution
	dcon::load_record loaded = state.world.make_serialize_record_store_save();
	std::byte* start = reinterpret_cast<std::byte*>(ptr_in);
	state.world.serialize(start, loaded);

	return reinterpret_cast<uint8_t*>(start);
}

size_t sizeof_handwritten_save_section(sys::state& state, bool exclude_local_handwritten_fields = false) {
	size_t sz = 0;

	// hand-written contribution

	sz += serialize_size(state.unit_names);
	sz += serialize_size(state.unit_names_indices);
	if(!exclude_local_handwritten_fields) {
		sz += sizeof(state.local_player_nation);
	}
	sz += sizeof(state.current_date);
	sz += sizeof(state.game_seed);
	sz += sizeof(state.current_crisis_state);
	sz += serialize_size(state.crisis_participants);
	sz += sizeof(state.crisis_temperature);
	sz += sizeof(state.crisis_attacker);
	sz += sizeof(state.crisis_defender);
	sz += sizeof(state.primary_crisis_attacker);
	sz += sizeof(state.primary_crisis_defender);
	sz += sizeof(state.crisis_state_instance);
	sz += sizeof(state.crisis_last_checked_gp);
	sz += sizeof(state.crisis_war);
	sz += sizeof(state.last_crisis_end_date);
	sz += serialize_size(state.crisis_defender_wargoals);
	sz += serialize_size(state.crisis_attacker_wargoals);
	sz += sizeof(state.inflation);
	sz += serialize_size(state.great_nations);
	sz += serialize_size(state.pending_n_event);
	sz += serialize_size(state.pending_f_n_event);
	sz += serialize_size(state.pending_p_event);
	sz += serialize_size(state.pending_f_p_event);
	sz += sizeof(state.pending_messages);
	if(!exclude_local_handwritten_fields) {
		sz += serialize_size(state.player_data_cache);
	}
	sz += serialize_size(state.future_n_event);
	sz += serialize_size(state.future_p_event);

	{ // national definitions
		sz += serialize_size(state.national_definitions.global_flag_variables);
	}
	{ // military definitions
		sz += sizeof(state.military_definitions.great_wars_enabled);
		sz += sizeof(state.military_definitions.world_wars_enabled);
	}
	return sz;
}

size_t sizeof_save_section(sys::state& state, bool exclude_local_handwritten_fields) {
	size_t sz = 0;

	sz += sizeof_handwritten_save_section(state, exclude_local_handwritten_fields);

	// data container contribution
	dcon::load_record loaded = state.world.make_serialize_record_store_save();
	sz += state.world.serialize_size(loaded);

	return sz;
}

uint8_t const* read_entire_mp_state(uint8_t const* ptr_in, uint8_t const* section_end, sys::state& state, bool exclude_local_handwritten_fields) {

	ptr_in = read_handwritten_scenario_section(ptr_in, section_end, state, exclude_local_handwritten_fields);
	ptr_in = read_handwritten_save_section(ptr_in, section_end, state, exclude_local_handwritten_fields);
	dcon::load_record loaded;
	std::byte const* start = reinterpret_cast<std::byte const*>(ptr_in);
	state.world.deserialize(start, reinterpret_cast<std::byte const*>(section_end), loaded);
	return section_end;
}
uint8_t* write_entire_mp_state(uint8_t* ptr_in, sys::state& state, bool exclude_local_handwritten_fields) {
	ptr_in = write_handwritten_scenario_section(ptr_in, state, exclude_local_handwritten_fields);
	ptr_in = write_handwritten_save_section(ptr_in, state, exclude_local_handwritten_fields);


	dcon::load_record result = state.world.make_serialize_record_store_mp_checksum_excluded();
	std::byte* start = reinterpret_cast<std::byte*>(ptr_in);
	state.world.serialize(start, result);

	return reinterpret_cast<uint8_t*>(start);
}
size_t sizeof_entire_mp_state(sys::state& state, bool exclude_local_handwritten_fields) {
	size_t sz = 0;
	sz += sizeof_handwritten_scenario_section(state, exclude_local_handwritten_fields);
	sz += sizeof_handwritten_save_section(state, exclude_local_handwritten_fields);
	dcon::load_record loaded = state.world.make_serialize_record_store_mp_checksum_excluded();
	sz += state.world.serialize_size(loaded);

	return sz;
}


size_t sizeof_mp_data(sys::state& state) {
	size_t sz = 0;

	// data container contribution
	dcon::load_record loaded = state.world.make_serialize_record_store_mp_data();
	sz += state.world.serialize_size(loaded);

	return sz;
}


uint8_t* write_mp_data(uint8_t* ptr_in, sys::state& state) {

	// data container contribution
	dcon::load_record loaded = state.world.make_serialize_record_store_mp_data();
	std::byte* start = reinterpret_cast<std::byte*>(ptr_in);
	state.world.serialize(start, loaded);

	return reinterpret_cast<uint8_t*>(start);
}

uint8_t const* read_mp_data(uint8_t const* ptr_in, uint8_t const* section_end, sys::state& state) {
	dcon::load_record loaded;
	std::byte const* start = reinterpret_cast<std::byte const*>(ptr_in);
	state.world.deserialize(start, reinterpret_cast<std::byte const*>(section_end), loaded);

	return section_end;
}







void combine_load_records(dcon::load_record& affected_record, const dcon::load_record& other_record) {

	uint8_t* write_ptr = reinterpret_cast<uint8_t*>(&affected_record);
	const uint8_t* read_ptr = reinterpret_cast<const uint8_t*>(&other_record);
	for(uint32_t i = 0; i < sizeof(dcon::load_record); i++) {
		write_ptr[i] = write_ptr[i] | read_ptr[i];
	}

}


static checksum_key calculate_scenario_checksum(sys::state const& state, uint8_t const* world_data, size_t world_size) {
	checksum_key checksum;
	blake2b_state hash;
	blake2b_init(&hash, sizeof(checksum));
	blake2b_update(&hash, world_data, world_size);
	// The scenario file hashes from checksum_offset, after the handwritten unit definitions.
	// Add only active naval limits to preserve the legacy checksum for uncapped scenarios.
	auto const& defs = state.military_definitions.unit_base_definitions;
	for(uint32_t i = 0; i < defs.size(); ++i) {
		auto const& def = defs[dcon::unit_type_id(dcon::unit_type_id::value_base_t(i))];
		if(!def.is_land && def.limit_per_port >= 0) {
			int32_t const entry[] = { int32_t(i), def.limit_per_port, def.min_port_level };
			blake2b_update(&hash, entry, sizeof(entry));
		}
	}
	blake2b_final(&hash, &checksum, sizeof(checksum));
	return checksum;
}

void write_scenario_file(sys::state& state, native_string_view name, uint32_t count) {
	write_scenario_file(state, name, count, simple_fs::get_or_create_scenario_directory());
}

void write_scenario_file(sys::state& state, native_string_view name, uint32_t count, simple_fs::directory const& directory) {
	scenario_header header;
	header.count = count;
	header.timestamp = uint64_t(std::time(nullptr));
	std::string save_dir_utf8 = simple_fs::native_to_utf8(state.mod_save_dir);
	memcpy(header.mod_save_dir, save_dir_utf8.data(), std::min(save_dir_utf8.length(), sizeof(header.mod_save_dir)));
	// Set last character to null incase the mod dir was 128 characters or more, to create the null-terminated string
	header.mod_save_dir[127] = 0;

	auto scenario_space = sizeof_scenario_section(state);
	size_t save_space = sizeof_save_section(state);

	state.scenario_counter = count;
	state.scenario_time_stamp = header.timestamp;


	// this is an upper bound, since compacting the data may require less space
	size_t total_size =
			sizeof_scenario_header(header) + sizeof_mod_path(simple_fs::extract_state(state.common_fs)) + ZSTD_compressBound(scenario_space.total_size) + ZSTD_compressBound(save_space) + sizeof(uint32_t) * 4;

	uint8_t* temp_buffer = new uint8_t[total_size];
	uint8_t* buffer_position = temp_buffer;

	buffer_position = write_scenario_header(buffer_position, header);
	buffer_position = write_mod_path(buffer_position, simple_fs::extract_state(state.common_fs));

	uint8_t* temp_scenario_buffer = new uint8_t[scenario_space.total_size];
	auto last_written = write_scenario_section(temp_scenario_buffer, state);
	auto last_written_count = last_written - temp_scenario_buffer;
	assert(size_t(last_written_count) == scenario_space.total_size);
	// calculate checksum
	checksum_key* checksum = &reinterpret_cast<scenario_header*>(temp_buffer + sizeof(uint32_t))->checksum;
	*checksum = calculate_scenario_checksum(state, temp_scenario_buffer + scenario_space.checksum_offset, scenario_space.total_size - scenario_space.checksum_offset);
	state.scenario_checksum = *checksum;

	buffer_position = write_compressed_section(buffer_position, temp_scenario_buffer, uint32_t(scenario_space.total_size));
	delete[] temp_scenario_buffer;

	uint8_t* temp_save_buffer = new uint8_t[save_space];
	auto last_save_written = write_save_section(temp_save_buffer, state);
	auto last_save_written_count = last_save_written - temp_save_buffer;
	assert(size_t(last_save_written_count) == save_space);
	buffer_position = write_compressed_section(buffer_position, temp_save_buffer, uint32_t(save_space));
	delete[] temp_save_buffer;

	auto total_size_used = buffer_position - temp_buffer;

	simple_fs::write_file(directory, name, reinterpret_cast<char*>(temp_buffer),
			uint32_t(total_size_used));

	delete[] temp_buffer;
}
bool try_read_scenario_file(sys::state& state, native_string_view name) {
	auto dir = simple_fs::get_or_create_scenario_directory();
	auto save_file = open_file(dir, name);
	if(save_file) {
		scenario_header header;
		header.version = 0;

		auto contents = simple_fs::view_contents(*save_file);
		uint8_t const* buffer_pos = reinterpret_cast<uint8_t const*>(contents.data);
		auto file_end = buffer_pos + contents.file_size;

		if(contents.file_size > sizeof_scenario_header(header)) {
			buffer_pos = read_scenario_header(buffer_pos, header);
		}

		if(header.version != sys::scenario_file_version) {
			return false;
		}

		state.scenario_counter = header.count;
		state.scenario_time_stamp = header.timestamp;
		state.scenario_checksum = header.checksum;
		state.mod_save_dir = simple_fs::utf8_to_native( std::string( header.mod_save_dir));
		state.loaded_save_file = NATIVE("");
		state.loaded_scenario_file = name;

		buffer_pos = load_mod_path(buffer_pos, state);

		buffer_pos = with_decompressed_section(buffer_pos,
				[&](uint8_t const* ptr_in, uint32_t length) { read_scenario_section(ptr_in, ptr_in + length, state); });

		state.on_scenario_load();

		return true;
	} else {
		return false;
	}
}

bool try_read_scenario_and_save_file(sys::state& state, native_string_view name, std::optional<uint32_t> seed) {
	auto dir = simple_fs::get_or_create_scenario_directory();
	auto save_file = open_file(dir, name);
	if(save_file) {
		scenario_header header;
		header.version = 0;

		auto contents = simple_fs::view_contents(*save_file);
		uint8_t const* buffer_pos = reinterpret_cast<uint8_t const*>(contents.data);
		auto file_end = buffer_pos + contents.file_size;

		if(contents.file_size > sizeof_scenario_header(header)) {
			buffer_pos = read_scenario_header(buffer_pos, header);
		}

		if(header.version != sys::scenario_file_version) {
			return false;
		}

		state.scenario_counter = header.count;
		state.scenario_time_stamp = header.timestamp;
		state.scenario_checksum = header.checksum;
		state.mod_save_dir = simple_fs::utf8_to_native(std::string(header.mod_save_dir));

		state.loaded_save_file = NATIVE("");
		state.loaded_scenario_file = name;

		buffer_pos = load_mod_path(buffer_pos, state);

		buffer_pos = with_decompressed_section(buffer_pos,
				[&](uint8_t const* ptr_in, uint32_t length) { read_scenario_section(ptr_in, ptr_in + length, state); });
		buffer_pos = with_decompressed_section(buffer_pos,
				[&](uint8_t const* ptr_in, uint32_t length) { read_save_section(ptr_in, ptr_in + length, state); });

		state.game_seed = seed ? *seed : uint32_t(std::random_device()());

		state.on_scenario_load();

		// only load gamerule settings if host or singleplayer. A client would have to load the host' settings anyway
		if(state.network_mode == sys::network_mode_type::host || state.network_mode == sys::network_mode_type::single_player) {
			state.load_gamerule_settings();
		}

		return true;
	} else {
		return false;
	}
}

bool try_read_scenario_as_save_file(sys::state& state, native_string_view name) {
	auto dir = simple_fs::get_or_create_scenario_directory();
	auto save_file = open_file(dir, name);
	if(save_file) {
		scenario_header header;
		header.version = 0;

		auto contents = simple_fs::view_contents(*save_file);
		uint8_t const* buffer_pos = reinterpret_cast<uint8_t const*>(contents.data);
		auto file_end = buffer_pos + contents.file_size;

		if(contents.file_size > sizeof_scenario_header(header)) {
			buffer_pos = read_scenario_header(buffer_pos, header);
		}

		if(header.version != sys::scenario_file_version) {
			return false;
		}

		if(!state.scenario_checksum.is_equal(header.checksum))
			return false;

		state.loaded_save_file = NATIVE("");

		buffer_pos = load_mod_path(buffer_pos, state);

		buffer_pos = with_decompressed_section(buffer_pos,
			[&](uint8_t const* ptr_in, uint32_t length) {
				// DO NOTHING -- this skips over reading the scenario section
			});
		buffer_pos = with_decompressed_section(buffer_pos,
			[&](uint8_t const* ptr_in, uint32_t length) {
				read_save_section(ptr_in, ptr_in + length, state);
			});

		state.game_seed = uint32_t(std::random_device()());


		// only load gamerule settings if host or singleplayer. A client would have to load the host' settings anyway
		if(state.network_mode == sys::network_mode_type::host || state.network_mode == sys::network_mode_type::single_player) {
			state.load_gamerule_settings();
		}


		return true;
	} else {
		return false;
	}
}

std::string make_time_string(uint64_t value) {
	std::string result;
	for(int32_t i = 64 / 4; i --> 0; ) {
		result += char('a' + (0x0F & (value >> (i * 4))));
	}
	return result;
}

std::string get_default_save_name(sys::state& state, save_type type) {
	auto ymd_date = state.current_date.to_ymd(state.start_date);
	if(type == sys::save_type::autosave) {
		return "autosave_" + std::to_string(state.autosave_counter) + ".bin";
	}
	else if(type == sys::save_type::bookmark) {
		return  "bookmark_" + make_time_string(uint64_t(std::time(nullptr))) + "-" + std::to_string(ymd_date.year) + "-" + std::to_string(ymd_date.month) + "-" + std::to_string(ymd_date.day) + ".bin";
	}
	else {
		auto tag = state.world.nation_get_identity_from_identity_holder(state.local_player_nation);
		return make_time_string(uint64_t(std::time(nullptr))) + "-" + nations::int_to_tag(state.world.national_identity_get_identifying_int(tag)) + "-" + std::to_string(ymd_date.year) + "-" + std::to_string(ymd_date.month) + "-" + std::to_string(ymd_date.day) + ".bin";
	}
}

void write_save_file(sys::state& state, save_type type, std::string const& name, const std::string& file_name) {
	save_header header;
	header.count = state.scenario_counter;
	//header.timestamp = state.scenario_time_stamp;
	auto time_stamp = std::time(nullptr);
	header.timestamp = int64_t(time_stamp);
	header.checksum = state.scenario_checksum;
	header.tag = state.world.nation_get_identity_from_identity_holder(state.local_player_nation);
	header.cgov = state.world.nation_get_government_type(state.local_player_nation);
	header.d = state.current_date;

	auto default_save_name = get_default_save_name(state, type);

	if(!name.empty()) {
		memcpy(header.save_name, name.c_str(), std::min(name.length(), size_t(63)));
		if(name.length() < 63) {
			header.save_name[name.length()] = 0;
		} else {
			header.save_name[63] = 0;
		}
	}
	else {
		memcpy(header.save_name, default_save_name.c_str(), std::min(default_save_name.length(), size_t(63)));
		if(default_save_name.length() < 63) {
			header.save_name[default_save_name.length()] = 0;
		} else {
			header.save_name[63] = 0;
		}
	}


	size_t save_space = sizeof_save_section(state);

	// this is an upper bound, since compacting the data may require less space
	size_t total_size = sizeof_save_header(header) + ZSTD_compressBound(save_space) + sizeof(uint32_t) * 2;

	uint8_t* temp_buffer = new uint8_t[total_size];
	uint8_t* buffer_position = temp_buffer;

	buffer_position = write_save_header(buffer_position, header);

	uint8_t* temp_save_buffer = new uint8_t[save_space];
	write_save_section(temp_save_buffer, state);

	buffer_position = write_compressed_section(buffer_position, temp_save_buffer, uint32_t(save_space));
	delete[] temp_save_buffer;

	auto total_size_used = buffer_position - temp_buffer;

	auto sdir = simple_fs::get_or_create_save_game_directory(state.mod_save_dir);

	if(type == sys::save_type::autosave) {
		simple_fs::write_file(sdir, simple_fs::utf8_to_native(default_save_name), reinterpret_cast<char*>(temp_buffer), uint32_t(total_size_used));
		state.autosave_counter = (state.autosave_counter + 1) % sys::max_autosaves;
	} else if(type == sys::save_type::bookmark) {
		simple_fs::write_file(sdir, simple_fs::utf8_to_native( default_save_name), reinterpret_cast<char*>(temp_buffer), uint32_t(total_size_used));
	} else {
		if(!file_name.empty()) {
			auto base_str = file_name + ".bin";
			simple_fs::write_file(sdir, simple_fs::utf8_to_native(base_str), reinterpret_cast<char*>(temp_buffer), uint32_t(total_size_used));
		}
		else {
			simple_fs::write_file(sdir, simple_fs::utf8_to_native(default_save_name), reinterpret_cast<char*>(temp_buffer), uint32_t(total_size_used));
		}
	}
	delete[] temp_buffer;

	state.save_list_updated.store(true, std::memory_order::release); // update for ui

	/*
	// log count of pressed wargoals
	// can be used as a simple measure of how well AI expands during tests of AI changes
	{
		auto data_dumps_directory = simple_fs::get_or_create_data_dumps_directory();
		auto data = (std::to_string(state.pressed_wargoals) + "\n");
		simple_fs::append_file(
			data_dumps_directory,
			NATIVE("diplomacy_stats.txt"),
			data.c_str(),
			uint32_t(data.size())
		);
	}
	*/


	if(state.cheat_data.ecodump) {
		auto data_dumps_directory = simple_fs::get_or_create_data_dumps_directory();

		simple_fs::append_file(
			data_dumps_directory,
			NATIVE("economy_dump.txt"),
			state.cheat_data.national_economy_dump_buffer.c_str(),
			uint32_t(state.cheat_data.national_economy_dump_buffer.size())
		);
		state.cheat_data.national_economy_dump_buffer.clear();
		simple_fs::append_file(
			data_dumps_directory,
			NATIVE("savings_dump.txt"),
			state.cheat_data.savings_buffer.c_str(),
			uint32_t(state.cheat_data.savings_buffer.size())
		);
		state.cheat_data.savings_buffer.clear();
		simple_fs::append_file(
			data_dumps_directory,
			NATIVE("prices_dump.txt"),
			state.cheat_data.prices_dump_buffer.c_str(),
			uint32_t(state.cheat_data.prices_dump_buffer.size())
		);
		state.cheat_data.prices_dump_buffer.clear();
		simple_fs::append_file(
			data_dumps_directory,
			NATIVE("demand_dump.txt"),
			state.cheat_data.demand_dump_buffer.c_str(),
			uint32_t(state.cheat_data.demand_dump_buffer.size())
		);
		state.cheat_data.demand_dump_buffer.clear();
		simple_fs::append_file(
			data_dumps_directory,
			NATIVE("supply_dump.txt"),
			state.cheat_data.supply_dump_buffer.c_str(),
			uint32_t(state.cheat_data.supply_dump_buffer.size())
		);
		state.cheat_data.supply_dump_buffer.clear();
	}
}
bool try_read_save_file(sys::state& state, native_string_view name, bool ignore_checksum) {
	auto dir = simple_fs::get_or_create_save_game_directory(state.mod_save_dir);
	auto save_file = open_file(dir, name);
	if(save_file) {
		save_header header;
		header.version = 0;

		auto contents = simple_fs::view_contents(*save_file);
		uint8_t const* buffer_pos = reinterpret_cast<uint8_t const*>(contents.data);
		auto file_end = buffer_pos + contents.file_size;

		if(contents.file_size > sizeof_save_header(header)) {
			buffer_pos = read_save_header(buffer_pos, header);
		}

		if(header.version != sys::save_file_version) {
			return false;
		}

		//if(state.scenario_counter != header.count)
		//	return false;
		//if(state.scenario_time_stamp != header.timestamp)
		//	return false;
		// 
		// check the checksum if we dont want to ignore it, and refuse to load if it mismatches
		if(!ignore_checksum) {
			if(!state.scenario_checksum.is_equal(header.checksum))
				return false;
		}
		

		state.loaded_save_file = name;

		buffer_pos = with_decompressed_section(buffer_pos,
				[&](uint8_t const* ptr_in, uint32_t length) { read_save_section(ptr_in, ptr_in + length, state); });

		return true;
	} else {
		return false;
	}
}

} // namespace sys
