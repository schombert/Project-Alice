#include "catch2/catch.hpp"
#include "ai.hpp"
#include "commands.hpp"
#include "culture.hpp"
#include "military.hpp"
#include "province.hpp"
#include "system_state.hpp"

namespace {

struct naval_ai_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::nation_id owner = state->world.create_nation();
	dcon::province_id capital = state->world.create_province();

	naval_ai_fixture() {
		state->current_scene.game_in_progress = true;
		state->world.province_resize_building_level(economy::max_building_types);
		state->world.nation_set_capital(owner, capital);
		state->world.province_set_mid_point_b(capital, { 1.f, 0.f, 0.f });
		state->world.nation_set_naval_supply_points(owner, 30);
		state->military_definitions.unit_base_definitions.resize(2);
	}

	dcon::unit_type_id add_type(military::unit_type category, float hull, int32_t level, int32_t supply = 1) {
		military::unit_definition def;
		def.type = category;
		def.is_land = false;
		def.defence_or_hull = hull;
		def.min_port_level = level;
		def.supply_consumption_score = supply;
		auto& definitions = state->military_definitions.unit_base_definitions;
		auto id = definitions.emplace_back(def);
		state->world.nation_resize_active_unit(uint32_t(definitions.size()));
		return id;
	}

	dcon::province_id add_port(uint8_t level, float proximity = 0.f) {
		auto port = state->world.create_province();
		state->world.province_set_nation_from_province_ownership(port, owner);
		state->world.province_set_nation_from_province_control(port, owner);
		state->world.province_set_is_coast(port, true);
		state->world.province_set_mid_point_b(port, { proximity, 0.f, 0.f });
		state->world.province_set_building_level(port, uint8_t(economy::province_building_type::naval_base), level);
		return port;
	}

	void add_ships(dcon::unit_type_id type, int32_t count) {
		auto navy = state->world.create_navy();
		state->world.navy_set_controller_from_navy_control(navy, owner);
		for(int32_t i = 0; i < count; ++i) {
			auto ship = state->world.create_ship();
			state->world.ship_set_type(ship, type);
			state->world.force_create_navy_membership(ship, navy);
		}
	}

	std::vector<dcon::province_id> orders_for(dcon::unit_type_id type) {
		std::vector<dcon::province_id> ports;
		for(auto order : state->world.in_province_naval_construction) {
			if(order.get_type() == type)
				ports.push_back(order.get_province().id);
		}
		return ports;
	}
};

}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI uses the highest unlocked hull that can use a port", "[naval_ai]") {
	auto fallback = add_type(military::unit_type::big_ship, 10.f, 1);
	auto preferred = add_type(military::unit_type::big_ship, 20.f, 2);
	auto locked = add_type(military::unit_type::big_ship, 40.f, 1);
	state->military_definitions.unit_base_definitions[locked].active = false;

	auto low_port = add_port(1, 0.9f);
	SECTION("The preferred type can build in a more distant port") {
		auto high_port = add_port(2, 0.1f);
		ai::build_ships(*state);
		CHECK(orders_for(preferred) == std::vector{ high_port });
		CHECK(orders_for(fallback).empty());
	}
	SECTION("The preferred type cannot build in any port") {
		CHECK_FALSE(command::can_start_naval_unit_construction(*state, owner, low_port, preferred));
		REQUIRE(command::can_start_naval_unit_construction(*state, owner, low_port, fallback));
		ai::build_ships(*state);
		CHECK(orders_for(fallback) == std::vector{ low_port });
		CHECK(orders_for(preferred).empty());
	}
	SECTION("National activation makes a non-default type available") {
		state->world.nation_set_active_unit(owner, locked, true);
		ai::build_ships(*state);
		CHECK(orders_for(locked) == std::vector{ low_port });
		CHECK(orders_for(fallback).empty());
	}
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI keeps the type and port tie breakers", "[naval_ai]") {
	auto first_type = add_type(military::unit_type::big_ship, 10.f, 1, 20);
	auto second_type = add_type(military::unit_type::big_ship, 10.f, 1, 20);
	add_port(1, 0.1f);
	auto first_near_port = add_port(1, 0.9f);
	add_port(1, 0.9f);

	ai::build_ships(*state);
	CHECK(orders_for(first_type) == std::vector{ first_near_port });
	CHECK(orders_for(second_type).empty());
}

TEST_CASE("Naval AI incremental selection agrees with ranked port search", "[naval_ai]") {
	// Try each ID ordering, including when a later candidate improves the
	// fallback and when two eligible types have the same hull.
	std::array<size_t, 4> order{ 0, 1, 2, 3 };
	do {
		CAPTURE(order);
		naval_ai_fixture fixture;
		auto& state = *fixture.state;
		std::array<float, 4> hulls{ 10.f, 20.f, 20.f, 30.f };
		std::array<int32_t, 4> levels{ 1, 2, 2, 3 };
		std::vector<dcon::unit_type_id> types;
		for(auto index : order)
			types.push_back(fixture.add_type(military::unit_type::big_ship, hulls[index], levels[index], 20));

		auto near_port = fixture.add_port(1, 0.9f);
		auto far_port = fixture.add_port(2, 0.1f);
		auto const& definitions = state.military_definitions.unit_base_definitions;
		std::sort(types.begin(), types.end(), [&](dcon::unit_type_id a, dcon::unit_type_id b) {
			auto a_hull = definitions[a].defence_or_hull;
			auto b_hull = definitions[b].defence_or_hull;
			return a_hull == b_hull ? a.index() < b.index() : a_hull > b_hull;
		});
		dcon::unit_type_id expected_type;
		dcon::province_id expected_port;
		for(auto type : types) {
			for(auto port : { near_port, far_port }) {
				if(command::can_start_naval_unit_construction(state, fixture.owner, port, type)) {
					expected_type = type;
					expected_port = port;
					break;
				}
			}
			if(expected_type)
				break;
		}
		REQUIRE(expected_type);
		ai::build_ships(state);
		for(auto type : types)
			CHECK(fixture.orders_for(type) == (type == expected_type ? std::vector{ expected_port } : std::vector<dcon::province_id>{}));
	} while(std::next_permutation(order.begin(), order.end()));
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI rebuilds unlocked preferences from current activations and base definitions", "[naval_ai]") {
	auto first = add_type(military::unit_type::big_ship, 10.f, 1, 20);
	auto second = add_type(military::unit_type::big_ship, 10.f, 1, 20);
	auto& definitions = state->military_definitions.unit_base_definitions;
	definitions[first].active = false;
	definitions[second].active = false;
	add_port(1);
	state->world.nation_resize_unit_stats(uint32_t(definitions.size()));
	state->world.nation_get_unit_stats(owner, second).defence_or_hull = 100.f;

	auto check_cycle = [&](dcon::unit_type_id expected) {
		ai::build_ships(*state);
		auto orders = state->world.nation_get_province_naval_construction(owner);
		if(!expected) {
			CHECK(orders.begin() == orders.end());
			return;
		}
		REQUIRE(orders.end() - orders.begin() == 1);
		auto order = *orders.begin();
		CHECK(order.get_type() == expected);
		state->world.delete_province_naval_construction(order.id);
	};
	check_cycle({});
	state->world.nation_set_active_unit(owner, second, true);
	check_cycle(second);
	state->world.nation_set_active_unit(owner, first, true);
	check_cycle(first); // Base hull ties even though national hull differs.
	check_cycle(first);
	state->military_definitions.naval_preferences = {};
	check_cycle(first);
	state->world.nation_set_active_unit(owner, first, false);
	check_cycle(second);
	state->world.nation_set_active_unit(owner, second, false);
	check_cycle({});

	// Reconstruct activations as on load, keeping the previous preferences.
	auto tech = state->world.create_technology();
	auto inv = state->world.create_invention();
	state->world.technology_resize_activate_unit(uint32_t(definitions.size()));
	state->world.invention_resize_activate_unit(uint32_t(definitions.size()));
	state->world.technology_resize_increase_building(economy::max_building_types);
	state->world.invention_resize_increase_building(economy::max_building_types);
	state->world.nation_resize_max_building_level(economy::max_building_types);
	state->world.nation_resize_active_technologies(state->world.technology_size());
	state->world.nation_resize_active_inventions(state->world.invention_size());
	state->world.technology_set_activate_unit(tech, second, true);
	state->world.invention_set_activate_unit(inv, first, true);
	state->world.nation_set_active_technologies(owner, tech, true);
	state->world.nation_set_active_inventions(owner, inv, true);
	culture::clear_existing_tech_effects(*state);
	culture::repopulate_technology_effects(*state);
	check_cycle(second);
	culture::repopulate_invention_effects(*state);
	check_cycle(first);
	culture::clear_existing_tech_effects(*state);
	check_cycle({});

	definitions[first].active = true;
	check_cycle(first);
	definitions[second].active = true;
	check_cycle(first);
	definitions[second].defence_or_hull = 11.f;
	check_cycle(second);
	definitions[second].supply_consumption_score = 22;
	check_cycle({});
	definitions[first].supply_consumption_score = 22;
	check_cycle({});
	definitions[second].supply_consumption_score = 20;
	check_cycle(second);
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI keeps unlocks separate when a nation joins a later cycle", "[naval_ai]") {
	auto basic = add_type(military::unit_type::light_ship, 10.f, 1);
	auto advanced = add_type(military::unit_type::light_ship, 20.f, 1);
	state->military_definitions.unit_base_definitions[advanced].active = false;
	auto home = add_port(1);
	state->world.nation_set_active_unit(owner, advanced, true);
	ai::build_ships(*state);
	REQUIRE(orders_for(advanced) == std::vector{ home });
	auto orders = state->world.nation_get_province_naval_construction(owner);
	state->world.delete_province_naval_construction((*orders.begin()).id);

	auto other = state->world.create_nation();
	auto away = add_port(1);
	state->world.province_set_nation_from_province_ownership(away, other);
	state->world.province_set_nation_from_province_control(away, other);
	state->world.nation_set_capital(other, away);
	state->world.nation_set_naval_supply_points(other, 30);
	ai::build_ships(*state);
	CHECK(orders_for(advanced) == std::vector{ home });
	CHECK(orders_for(basic) == std::vector{ away });
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI refreshes fallback eligibility between cycles", "[naval_ai]") {
	auto fallback = add_type(military::unit_type::big_ship, 10.f, 0, 20);
	auto preferred = add_type(military::unit_type::big_ship, 20.f, 2, 20);
	add_type(military::unit_type::big_ship, 30.f, 3, 20);
	auto& definitions = state->military_definitions.unit_base_definitions;
	definitions[preferred].active = false;
	definitions[preferred].can_build_overseas = false;
	auto near_port = add_port(2, 0.9f);
	auto far_port = add_port(1, 0.1f);
	state->world.province_set_continent(near_port, state->world.create_modifier());
	state->world.province_set_connected_region_id(near_port, 1);
	REQUIRE(province::is_overseas(*state, near_port));

	auto check_cycle = [&](dcon::unit_type_id type, dcon::province_id port) {
		ai::build_ships(*state);
		auto orders = state->world.nation_get_province_naval_construction(owner);
		REQUIRE(orders.end() - orders.begin() == 1);
		auto order = *orders.begin();
		CHECK(order.get_type() == type);
		CHECK(order.get_province().id == port);
		state->world.delete_province_naval_construction(order.id);
	};
	check_cycle(fallback, near_port);
	state->world.nation_set_active_unit(owner, preferred, true);
	check_cycle(fallback, near_port);
	state->world.province_set_building_level(far_port, uint8_t(economy::province_building_type::naval_base), 2);
	check_cycle(preferred, far_port);
	auto other = state->world.create_nation();
	state->world.province_set_nation_from_province_control(far_port, other);
	check_cycle(fallback, near_port);
	state->world.nation_set_capital(owner, near_port);
	check_cycle(preferred, near_port);
	state->world.province_set_nation_from_province_ownership(near_port, other);
	state->world.province_set_nation_from_province_control(far_port, owner);
	check_cycle(fallback, far_port);
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI respects overseas and occupation restrictions when falling back", "[naval_ai]") {
	auto fallback = add_type(military::unit_type::light_ship, 10.f, 1);
	auto preferred = add_type(military::unit_type::light_ship, 20.f, 1);
	state->military_definitions.unit_base_definitions[preferred].can_build_overseas = false;
	auto overseas = add_port(1);
	state->world.province_set_continent(overseas, state->world.create_modifier());
	state->world.province_set_connected_region_id(overseas, 1);
	REQUIRE(province::is_overseas(*state, overseas));

	auto occupied = add_port(2);
	state->world.province_set_nation_from_province_control(occupied, state->world.create_nation());
	ai::build_ships(*state);
	CHECK(orders_for(fallback) == std::vector{ overseas });
	CHECK(orders_for(preferred).empty());
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI leaves the queue empty when no order is eligible", "[naval_ai]") {
	auto type = add_type(military::unit_type::big_ship, 10.f, 2);
	SECTION("No ports") {}
	SECTION("No type fits the port") { add_port(1); }
	SECTION("No port is controlled") {
		auto port = add_port(2);
		state->world.province_set_nation_from_province_control(port, state->world.create_nation());
	}
	SECTION("Disarmed nation") {
		add_port(2);
		state->world.nation_set_disarmed_until(owner, state->current_date + 10);
	}
	SECTION("Player-controlled nation") {
		add_port(2);
		state->world.nation_set_is_player_controlled(owner, true);
	}
	SECTION("Scene gate applies even in release builds") {
		add_port(2);
		state->current_scene.game_in_progress = false;
	}
	ai::build_ships(*state);
	CHECK(orders_for(type).empty());
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI does not add orders when the nation already has naval construction", "[naval_ai]") {
	auto queued_type = add_type(military::unit_type::light_ship, 10.f, 1);
	auto other_type = add_type(military::unit_type::big_ship, 10.f, 1);
	auto queued_port = add_port(1);
	add_port(1);
	REQUIRE(command::can_start_naval_unit_construction(*state, owner, queued_port, queued_type));
	command::execute_start_naval_unit_construction(*state, owner, queued_port, queued_type);

	ai::build_ships(*state);
	CHECK(orders_for(queued_type) == std::vector{ queued_port });
	CHECK(orders_for(other_type).empty());
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI charges actual fallback transport capacity before allocating combat supply", "[naval_ai]") {
	auto transport = add_type(military::unit_type::transport, 10.f, 1, 4);
	auto preferred_transport = add_type(military::unit_type::transport, 20.f, 2, 10);
	auto light = add_type(military::unit_type::light_ship, 10.f, 1, 5);
	auto preferred_light = add_type(military::unit_type::light_ship, 20.f, 2, 1);
	auto big = add_type(military::unit_type::big_ship, 10.f, 1, 5);
	auto preferred_big = add_type(military::unit_type::big_ship, 20.f, 2, 1);
	auto first = add_port(1);
	auto second = add_port(1);
	add_port(1);

	// Target 21: two transports commit 8 points. Each combat category gets 6.5.
	ai::build_ships(*state);
	CHECK(orders_for(transport) == (std::vector{ first, second }));
	CHECK(orders_for(light) == std::vector{ first });
	CHECK(orders_for(big) == std::vector{ first });
	CHECK(orders_for(preferred_transport).empty());
	CHECK(orders_for(preferred_light).empty());
	CHECK(orders_for(preferred_big).empty());
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI applies the transport minimum after capacity is satisfied", "[naval_ai]") {
	auto transport = add_type(military::unit_type::transport, 10.f, 1);
	auto preferred = add_type(military::unit_type::transport, 20.f, 2);
	auto light = add_type(military::unit_type::light_ship, 10.f, 1, 12);
	add_ships(transport, 9);
	auto first = add_port(1);
	add_port(1);

	// The tenth transport leaves 11 of the 21 available points.
	ai::build_ships(*state);
	CHECK(orders_for(transport) == std::vector{ first });
	CHECK(orders_for(preferred).empty());
	CHECK(orders_for(light).empty());
}

TEST_CASE_METHOD(naval_ai_fixture, "Naval AI retains combat budget and the port-eligible preferred type", "[naval_ai]") {
	auto cheap_light = add_type(military::unit_type::light_ship, 10.f, 1);
	auto heavy_light = add_type(military::unit_type::light_ship, 20.f, 1, 11);
	auto blocked_big = add_type(military::unit_type::big_ship, 10.f, 2);
	auto port = add_port(1);

	SECTION("An unlocked but blocked category retains its budget share") {
		ai::build_ships(*state);
		CHECK(orders_for(heavy_light).empty());
		CHECK(orders_for(cheap_light).empty());
		CHECK(orders_for(blocked_big).empty());
	}
	SECTION("With no unlocked competing category the preferred type fits") {
		state->military_definitions.unit_base_definitions[blocked_big].active = false;
		ai::build_ships(*state);
		CHECK(orders_for(heavy_light) == std::vector{ port });
		CHECK(orders_for(cheap_light).empty());
	}
	SECTION("An over-budget buildable fallback is not replaced by a cheaper class") {
		add_type(military::unit_type::light_ship, 30.f, 2);
		ai::build_ships(*state);
		auto orders = state->world.nation_get_province_naval_construction(owner);
		CHECK(orders.begin() == orders.end());
	}
	SECTION("A port-blocked preferred type can fall back within the budget") {
		state->military_definitions.unit_base_definitions[heavy_light].min_port_level = 2;
		ai::build_ships(*state);
		CHECK(orders_for(cheap_light) == std::vector{ port });
		CHECK(orders_for(heavy_light).empty());
	}
}


TEST_CASE_METHOD(naval_ai_fixture, "Naval AI retains transport minimum under a global supply penalty", "[naval_ai]") {
	auto transport = add_type(military::unit_type::transport, 10.f, 1, 4);
	auto preferred = add_type(military::unit_type::transport, 20.f, 2, 4);
	auto combat = add_type(military::unit_type::big_ship, 10.f, 1);
	auto port = add_port(1);
	add_ships(transport, 9);
	military::update_naval_supply_points(*state);
	state->world.nation_set_naval_supply_points(owner, 30);

	REQUIRE(state->world.nation_get_used_naval_supply_points(owner) == 36);
	REQUIRE(military::get_over_naval_cap_penalty_modifier(*state, owner) == Approx(0.8f));
	REQUIRE(command::can_start_naval_unit_construction(*state, owner, port, transport));
	REQUIRE(command::can_start_naval_unit_construction(*state, owner, port, combat));

	ai::build_ships(*state);
	CHECK(orders_for(transport) == std::vector{ port });
	CHECK(orders_for(preferred).empty());
	CHECK(orders_for(combat).empty());
}
