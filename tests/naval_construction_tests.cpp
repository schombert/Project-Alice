#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <filesystem>
#include "catch2/catch.hpp"
#include "ai.hpp"
#include "blake2.h"
#include "commands.hpp"
#include "construction.hpp"
#include "military.hpp"
#include "network.hpp"
#include "parsers.hpp"
#include "parsers_declarations.hpp"
#include "province.hpp"
#include "serialization.hpp"
#include "system_state.hpp"

namespace network {
bool process_server_outgoing_queue(sys::state& state);
}

namespace {

constexpr auto naval_base = uint8_t(economy::province_building_type::naval_base);

struct naval_construction_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::nation_id owner = state->world.create_nation();
	dcon::nation_id other = state->world.create_nation();
	std::array<dcon::province_id, 6> land;
	size_t next_land = 0;
	dcon::province_id sea;
	dcon::unit_type_id ship_type;
	dcon::unit_type_id other_type;

	naval_construction_fixture() {
		state->current_scene.game_in_progress = true;
		for(auto& province : land)
			province = state->world.create_province();
		sea = state->world.create_province();
		state->province_definitions.first_sea_province = sea;

		auto& defs = state->military_definitions.unit_base_definitions;
		defs.resize(2);
		military::unit_definition def;
		def.is_land = false;
		def.type = military::unit_type::big_ship;
		def.min_port_level = 2;
		def.limit_per_port = 1;
		def.supply_consumption_score = 1;
		ship_type = defs.emplace_back(def);
		other_type = defs.emplace_back(def);
		state->world.province_resize_building_level(economy::max_building_types);
		state->world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		state->world.nation_resize_active_unit(uint32_t(defs.size()));
		state->world.nation_resize_unit_stats(uint32_t(defs.size()));
	}

	dcon::province_id add_port(dcon::nation_id nation, uint8_t level) {
		REQUIRE(next_land < land.size());
		auto p = land[next_land++];
		state->world.province_set_nation_from_province_ownership(p, nation);
		state->world.province_set_nation_from_province_control(p, nation);
		state->world.province_set_is_coast(p, true);
		state->world.province_set_port_to(p, sea);
		state->world.province_set_building_level(p, naval_base, level);
		return p;
	}

	void connect_player() {
		state->local_player_id = state->world.create_mp_player();
		state->world.force_create_player_nation(owner, state->local_player_id);
	}

	void enqueue_order(dcon::province_id port) {
		REQUIRE(command::can_start_naval_unit_construction(*state, owner, port, ship_type));
		command::execute_start_naval_unit_construction(*state, owner, port, ship_type);
	}

	void cancel_order(dcon::province_id port) {
		command::cancel_naval_unit_construction(*state, owner, port, ship_type);
		auto* order = state->singleplayer_commands.front();
		REQUIRE(order);
		REQUIRE(command::try_execute_command(*state, *order));
		state->singleplayer_commands.pop();
	}

	void add_ship(dcon::nation_id nation, dcon::unit_type_id type) {
		auto navy = state->world.create_navy();
		auto ship = state->world.create_ship();
		state->world.navy_set_controller_from_navy_control(navy, nation);
		state->world.ship_set_type(ship, type);
		state->world.force_create_navy_membership(ship, navy);
	}
};

}

TEST_CASE("Naval construction limit survives parsing and scenario serialization", "[naval_construction]") {
	auto state = std::make_unique<sys::state>();
	parsers::scenario_building_context context{ *state };
	parsers::error_handler err("synthetic units");
	auto& defs = state->military_definitions.unit_base_definitions;
	for(auto input : { "type = naval }", "type = naval limit_per_port = -7 }", "type = naval limit_per_port = 0 }",
			"type = naval limit_per_port = 4 }" }) {
		parsers::token_generator gen(input, input + std::strlen(input));
		defs.emplace_back(parsers::parse_unit_definition(gen, err, context));
	}
	REQUIRE(err.accumulated_errors.empty());

	auto restored = std::make_unique<sys::state>();
	auto size = sys::sizeof_scenario_section(*state);
	std::vector<uint8_t> bytes(size.total_size);
	auto end = sys::write_scenario_section(bytes.data(), *state);
	REQUIRE(end == bytes.data() + bytes.size());
	REQUIRE(sys::read_scenario_section(bytes.data(), end, *restored) == end);
	auto const& restored_defs = restored->military_definitions.unit_base_definitions;
	REQUIRE(restored_defs.size() == size_t(4));
	CHECK(restored_defs[dcon::unit_type_id{ 0 }].limit_per_port == -1);
	CHECK(restored_defs[dcon::unit_type_id{ 1 }].limit_per_port == -7);
	CHECK(restored_defs[dcon::unit_type_id{ 2 }].limit_per_port == 0);
	CHECK(restored_defs[dcon::unit_type_id{ 3 }].limit_per_port == 4);
}

TEST_CASE_METHOD(naval_construction_fixture, "Scenario file checksum includes configured naval limits", "[naval_construction]") {
	constexpr auto filename = NATIVE("scenario.bin");
	auto path = std::filesystem::temp_directory_path() / ("alice-naval-checksum-" +
		std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
	REQUIRE(std::filesystem::create_directory(path));
	struct scenario_output {
		std::filesystem::path dir;
		std::filesystem::path file;
		~scenario_output() {
			std::error_code error;
			std::filesystem::remove(file, error);
			std::filesystem::remove(dir, error);
		}
	} output{ path, path / filename };
	simple_fs::directory directory{ nullptr, path.native() };

	auto expected_size = sys::sizeof_scenario_section(*state);
	std::vector<uint8_t> original(expected_size.total_size);
	REQUIRE(sys::write_scenario_section(original.data(), *state) == original.data() + original.size());
	auto original_world = original.data() + expected_size.checksum_offset;
	sys::checksum_key legacy_checksum;
	REQUIRE(blake2b(&legacy_checksum, sizeof(legacy_checksum), original_world,
		original.size() - expected_size.checksum_offset, nullptr, 0) == 0);

	auto write_and_read_checksum = [&] {
		sys::write_scenario_file(*state, filename, 1, directory);
		auto file = simple_fs::open_file(directory, filename);
		REQUIRE(file.has_value());
		auto bytes = simple_fs::view_contents(*file);
		sys::scenario_header header;
		REQUIRE(bytes.file_size >= sys::sizeof_scenario_header(header));
		sys::read_scenario_header(reinterpret_cast<uint8_t const*>(bytes.data), header);
		CHECK(header.version == sys::scenario_file_version);
		CHECK(header.checksum.is_equal(state->scenario_checksum));
		return header.checksum;
	};

	auto capped_checksum = write_and_read_checksum();
	auto& def = state->military_definitions.unit_base_definitions[ship_type];
	def.limit_per_port = 2;
	auto changed_size = sys::sizeof_scenario_section(*state);
	REQUIRE(changed_size.total_size == expected_size.total_size);
	REQUIRE(changed_size.checksum_offset == expected_size.checksum_offset);
	std::vector<uint8_t> changed(changed_size.total_size);
	REQUIRE(sys::write_scenario_section(changed.data(), *state) == changed.data() + changed.size());
	auto changed_world = changed.data() + changed_size.checksum_offset;
	CHECK_FALSE(std::equal(original.data(), original_world, changed.data()));
	CHECK(std::equal(original_world, original.data() + original.size(), changed_world));
	CHECK_FALSE(capped_checksum.is_equal(write_and_read_checksum()));
	def.limit_per_port = 1;
	++def.min_port_level;
	CHECK_FALSE(capped_checksum.is_equal(write_and_read_checksum()));

	auto& other_def = state->military_definitions.unit_base_definitions[other_type];
	other_def.limit_per_port = -1;
	def.limit_per_port = 0;
	CHECK_FALSE(legacy_checksum.is_equal(write_and_read_checksum()));
	def.limit_per_port = -1;
	CHECK(legacy_checksum.is_equal(write_and_read_checksum()));
	def.limit_per_port = -7;
	CHECK(legacy_checksum.is_equal(write_and_read_checksum()));
	def.limit_per_port = 1;
	def.is_land = true;
	CHECK(legacy_checksum.is_equal(write_and_read_checksum()));
}

TEST_CASE("National ship limit tooltip is localized in shipbuilding menus", "[naval_construction]") {
	auto state = std::make_unique<sys::state>();
	add_root(state->common_fs, NATIVE_M(PROJECT_ROOT));
	for(auto locale : { "en-US", "ko-SK", "zh-CN" }) {
		CAPTURE(locale);
		state->reset_locale_pool();
		state->load_locale_strings(locale);
		CHECK(state->key_is_localized("unit_naval_construction_limit"));
	}
}

TEST_CASE_METHOD(naval_construction_fixture, "Naval capacity depends on owned ports and exact ship class", "[naval_construction]") {
	auto capacity = [&](dcon::nation_id nation, dcon::unit_type_id type) {
		return military::get_naval_construction_limit(*state, nation, type).capacity;
	};
	auto build_port = add_port(owner, 1);
	CHECK(capacity(owner, ship_type) == 0);
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, build_port, ship_type));
	state->world.province_set_building_level(build_port, naval_base, 2);
	state->world.nation_set_capital(owner, build_port);
	auto occupied = add_port(owner, 3);
	state->world.province_set_nation_from_province_control(occupied, other);
	auto overseas = add_port(owner, 2);
	state->world.province_set_continent(overseas, state->world.create_modifier());
	state->world.province_set_connected_region_id(overseas, 1);
	state->military_definitions.unit_base_definitions[ship_type].can_build_overseas = false;
	auto coast_without_port = add_port(owner, 3);
	state->world.province_set_port_to(coast_without_port, {});

	CHECK(capacity(owner, ship_type) == 3);
	CHECK(capacity(other, ship_type) == 0);
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, occupied, ship_type));
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, overseas, ship_type));
	CHECK(command::can_start_naval_unit_construction(*state, owner, build_port, ship_type));

	enqueue_order(build_port);
	state->world.province_set_nation_from_province_control(occupied, owner);
	enqueue_order(occupied);
	state->world.province_set_nation_from_province_control(occupied, other);
	auto definition = state->world.create_state_definition();
	state->world.force_create_abstract_state_membership(occupied, definition);
	auto target_state = state->world.create_state_instance();
	state->world.state_instance_set_definition(target_state, definition);
	state->world.state_instance_set_capital(target_state, occupied);
	state->world.force_create_state_ownership(target_state, other);
	state->world.force_create_local_market(state->world.create_market(), target_state);
	state->world.nation_set_owned_province_count(owner, 4);
	province::change_province_owner(*state, occupied, other);
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).used == 1);
	CHECK(military::get_naval_construction_limit(*state, other, ship_type).used == 0);
	CHECK(capacity(owner, ship_type) == 2);
	CHECK(capacity(other, ship_type) == 1);
	auto& other_def = state->military_definitions.unit_base_definitions[other_type];
	other_def.min_port_level = 0;
	other_def.limit_per_port = 2;
	add_port(owner, 0);
	CHECK(capacity(owner, other_type) == 6);
	other_def.min_port_level = -1;
	CHECK(capacity(owner, other_type) == 0);
}

TEST_CASE_METHOD(naval_construction_fixture, "National ship limits count queues, completions and existing fleets", "[naval_construction]") {
	auto port = add_port(owner, 2);
	auto extra_port = add_port(owner, 3);
	auto rival_port = add_port(other, 2);
	auto& def = state->military_definitions.unit_base_definitions[ship_type];
	def.limit_per_port = 0;
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, port, ship_type));
	def.limit_per_port = 1;
	add_ship(owner, ship_type);
	add_ship(other, ship_type);
	add_ship(owner, other_type);

	CHECK(command::can_start_naval_unit_construction(*state, owner, port, ship_type));
	CHECK(command::can_start_naval_unit_construction(*state, owner, extra_port, ship_type));
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).available_slots(2) == 1);
	enqueue_order(port);
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, extra_port, ship_type));
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, other, rival_port, ship_type));
	CHECK(command::can_start_naval_unit_construction(*state, owner, port, other_type));
	connect_player();
	cancel_order(port);
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).used == 1);
	enqueue_order(port);

	state->world.province_set_building_level(extra_port, naval_base, 1);
	auto limit = military::get_naval_construction_limit(*state, owner, ship_type);
	CHECK(limit.capacity == 1);
	CHECK(limit.used == 2);
	CHECK(limit.available_slots(2) == 0);
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, port, ship_type));

	state->world.nation_set_is_player_controlled(owner, true);
	state->cheat_data.instant_navy = true;
	economy::resolve_constructions(*state);
	auto queue = state->world.nation_get_province_naval_construction(owner);
	CHECK(queue.begin() == queue.end());
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).used == 2);
	CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, port, ship_type));

	def.limit_per_port = -7;
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).available_slots(2) == 2);
	enqueue_order(port);
	enqueue_order(port);
	auto unlimited_orders = state->world.nation_get_province_naval_construction(owner);
	CHECK(unlimited_orders.end() - unlimited_orders.begin() == 2);
}

TEST_CASE_METHOD(naval_construction_fixture, "Naval capacity is reconstructed from scenario and save data", "[naval_construction]") {
	auto port = add_port(owner, 2);
	add_port(owner, 2);
	add_ship(owner, ship_type);
	enqueue_order(port);

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
	auto scenario_end = sys::write_scenario_section(scenario.data(), *state);
	sys::read_scenario_section(scenario.data(), scenario_end, *restored);
	std::vector<uint8_t> save(sys::sizeof_save_section(*state));
	auto save_end = sys::write_save_section(save.data(), *state);
	sys::read_save_section(save.data(), save_end, *restored);

	auto limit = military::get_naval_construction_limit(*restored, owner, ship_type);
	CHECK(limit.capacity == 2);
	CHECK(limit.used == 2);
	CHECK_FALSE(limit.can_build());
}

TEST_CASE_METHOD(naval_construction_fixture, "Naval command batches enforce the cap with template orders", "[naval_construction]") {
	auto port = add_port(owner, 2);
	connect_player();
	state->local_player_nation = owner;

	command::start_naval_unit_construction(*state, owner, port, ship_type, port);
	command::start_naval_unit_construction(*state, owner, port, ship_type, port);
	auto* first = state->singleplayer_commands.front();
	REQUIRE(first);
	REQUIRE(command::try_execute_command(*state, *first));
	state->singleplayer_commands.pop();
	auto* second = state->singleplayer_commands.front();
	REQUIRE(second);
	CHECK_FALSE(command::try_execute_command(*state, *second));
	state->singleplayer_commands.pop();

	auto orders = state->world.nation_get_province_naval_construction(owner);
	REQUIRE(orders.begin() != orders.end());
	CHECK((*orders.begin()).get_template_province() == port);
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).used == 1);

	cancel_order(port);
	state->network_mode = sys::network_mode_type::host;
	command::start_naval_unit_construction(*state, owner, port, ship_type, port);
	command::start_naval_unit_construction(*state, owner, port, ship_type, port);
	REQUIRE(network::process_server_outgoing_queue(*state));
	CHECK(military::get_naval_construction_limit(*state, owner, ship_type).used == 1);
}

TEST_CASE_METHOD(naval_construction_fixture, "AI cannot exceed national ship limits in a single construction cycle", "[naval_construction]") {
	auto home = add_port(owner, 2);
	add_port(owner, 2);
	add_port(owner, 2);
	state->world.nation_set_capital(owner, home);
	state->world.nation_set_naval_supply_points(owner, 100);
	auto& def = state->military_definitions.unit_base_definitions[ship_type];
	def.defence_or_hull = 10.f;
	state->military_definitions.unit_base_definitions[other_type].active = false;
	add_ship(owner, ship_type);
	add_ship(owner, ship_type);

	int32_t expected_orders = 1;
	SECTION("big ships") {}
	SECTION("light ships") {
		def.type = military::unit_type::light_ship;
	}
	SECTION("transports below the supply target") {
		def.type = military::unit_type::transport;
	}
	SECTION("transports below the minimum fleet count") {
		def.type = military::unit_type::transport;
		def.supply_consumption_score = 20;
	}
	SECTION("unlimited ships") {
		def.limit_per_port = -1;
		expected_orders = 3;
	}

	ai::build_ships(*state);
	auto orders = state->world.nation_get_province_naval_construction(owner);
	CHECK(orders.end() - orders.begin() == expected_orders);
	for(auto order : orders)
		CHECK(order.get_type() == ship_type);
}
