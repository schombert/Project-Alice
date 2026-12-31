#include "catch2/catch.hpp"
#include "events.hpp"
#include "military.hpp"
#include "parsers_declarations.hpp"
#include "serialization.hpp"
#include "system_state.hpp"

namespace {

struct battle_action_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::nation_id texas = state->world.create_nation();
	dcon::nation_id mexico = state->world.create_nation();
	dcon::nation_id other = state->world.create_nation();
	dcon::nation_id ally = state->world.create_nation();
	dcon::province_id capital = state->world.create_province();
	dcon::province_id land = state->world.create_province();
	dcon::province_id sea = state->world.create_province();
	parsers::scenario_building_context context{*state};

	battle_action_fixture() {
		auto& world = state->world;
		state->current_date = sys::date(10);
		state->province_definitions.first_sea_province = sea;
		state->defines.alice_battle_won_score_to_leadership = 1.f;
		state->defines.alice_battle_lost_score_to_leadership = 1.f;
		state->defines.alice_max_event_iterations = 10.f;
		world.nation_resize_modifier_values(sys::national_mod_offsets::count);
		world.nation_resize_is_at_war_with(world.nation_size());
		world.nation_resize_is_in_common_war_with(world.nation_size());
		world.nation_resize_is_on_same_side_in_war_with(world.nation_size());
		world.province_resize_modifier_values(sys::provincial_mod_offsets::count);
		world.nation_set_is_player_controlled(texas, true);
		world.nation_set_is_player_controlled(ally, true);
		world.nation_set_capital(texas, capital);
		world.province_set_nation_from_province_ownership(capital, texas);
		world.province_set_nation_from_province_control(capital, texas);
		world.province_set_nation_from_province_ownership(land, mexico);
		world.province_set_nation_from_province_control(land, other);
		tag("TEX", texas);
		tag("MEX", mexico);
		tag("OTH", other);
		tag("ALY", ally);
		context.original_id_to_prov_id_map.resize(22);
		context.original_id_to_prov_id_map[20] = land;
		context.original_id_to_prov_id_map[21] = sea;
	}

	void tag(std::string_view tag_name, dcon::nation_id holder) {
		auto identity = state->world.create_national_identity();
		auto key = nations::tag_to_int(tag_name[0], tag_name[1], tag_name[2]);
		state->world.national_identity_set_identifying_int(identity, key);
		state->world.nation_set_identity_from_identity_holder(holder, identity);
		context.map_of_ident_names.emplace(key, identity);
	}

	void parse(std::string_view actions, std::string_view definitions, bool scan_events_first = false,
			std::string_view expected_error = {}) {
		parsers::error_handler err("battle fixture");
		parsers::token_generator action_gen(actions.data(), actions.data() + actions.size());
		parsers::token_generator event_gen(definitions.data(), definitions.data() + definitions.size());
		if(scan_events_first)
			parsers::parse_event_file(event_gen, err, context);
		parsers::parse_on_action_file(action_gen, err, context);
		if(!scan_events_first)
			parsers::parse_event_file(event_gen, err, context);
		parsers::commit_pending_events(err, context);
		INFO(err.accumulated_errors);
		if(expected_error.empty())
			REQUIRE(err.accumulated_errors.empty());
		else
			REQUIRE(err.accumulated_errors.find(expected_error) != std::string::npos);
		state->world.nation_resize_flag_variables(uint32_t(state->national_definitions.num_allocated_national_flags));
	}

	bool flag(dcon::nation_id nation, std::string_view name) {
		return state->world.nation_get_flag_variables(nation, context.map_of_national_flags.at(std::string(name)));
	}

	dcon::war_id war(dcon::nation_id attacker, dcon::nation_id defender, bool with_ally = false) {
		auto& world = state->world;
		auto id = world.create_war();
		world.war_set_primary_attacker(id, attacker);
		world.war_set_primary_defender(id, defender);
		world.nation_set_is_at_war_with(attacker, defender, true);
		world.nation_set_is_at_war_with(defender, attacker, true);
		world.war_participant_set_is_attacker(world.force_create_war_participant(id, attacker), true);
		world.force_create_war_participant(id, defender);
		if(with_ally)
			world.war_participant_set_is_attacker(world.force_create_war_participant(id, ally), true);
		return id;
	}

	dcon::land_battle_id land_battle(dcon::war_id war, bool with_ally = false) {
		auto& world = state->world;
		auto id = world.create_land_battle();
		world.land_battle_set_war_from_land_battle_in_war(id, war);
		world.land_battle_set_location_from_land_battle_location(id, land);
		world.land_battle_set_war_attacker_is_attacker(id, true);
		world.land_battle_set_start_date(id, state->current_date);
		auto army = [&](dcon::nation_id nation) {
			auto unit = world.create_army();
			world.army_set_location_from_army_location(unit, land);
			world.army_set_controller_from_army_control(unit, nation);
			world.army_set_battle_from_army_battle_participation(unit, id);
		};
		army(texas);
		army(texas);
		army(other);
		if(with_ally)
			army(ally);
		return id;
	}

	dcon::naval_battle_id naval_battle(dcon::war_id war) {
		auto& world = state->world;
		auto id = world.create_naval_battle();
		world.naval_battle_set_war_from_naval_battle_in_war(id, war);
		world.naval_battle_set_location_from_naval_battle_location(id, sea);
		world.naval_battle_set_war_attacker_is_attacker(id, true);
		world.naval_battle_set_start_date(id, state->current_date);
		auto navy = [&](dcon::nation_id nation) {
			auto unit = world.create_navy();
			world.navy_set_location_from_navy_location(unit, sea);
			world.navy_set_controller_from_navy_control(unit, nation);
			world.navy_set_battle_from_navy_battle_participation(unit, id);
			world.navy_set_is_retreating(unit, true);
		};
		navy(texas);
		navy(other);
		navy(other);
		return id;
	}
};

}

TEST_CASE_METHOD(battle_action_fixture, "Land outcome keeps country, battle province and empty FROM", "[battle_on_action]") {
	auto terrain = state->world.create_modifier();
	context.map_of_terrain_types.emplace("battle_fixture_terrain", parsers::terrain_type{terrain});
	state->world.province_set_terrain(land, terrain);
	state->world.province_set_is_coast(land, true);
	state->world.province_set_is_colonial(land, true);
	state->world.force_create_province_adjacency(land, capital, dcon::province_id{});
	state->world.pop_set_province_from_pop_location(state->world.create_pop(), land);
	context.original_id_to_prov_id_map[19] = capital;
	parsers::error_handler stored_err("battle stored trigger");
	std::string_view stored = "main_parameter = nation this_parameter = nation tag = TEX";
	parsers::token_generator stored_gen(stored.data(), stored.data() + stored.size());
	parsers::make_stored_trigger("texas_recipient", stored_gen, stored_err, context);
	REQUIRE(stored_err.accumulated_errors.empty());
	parse(R"(
		on_battle_won = { 100 = 501 10 = 502 0 = 504 -1 = 504 }
		on_battle_lost = { 10 = 503 }
	)", R"(
		country_event = {
			id = 501 is_triggered_only = yes fire_only_once = yes
			trigger = {
				tag = TEX war_with = MEX province_id = 20
				owner = { tag = MEX } controller = { tag = OTH }
				THIS = { test = texas_recipient province_id = 20 terrain = battle_fixture_terrain }
				is_coastal = yes is_colonial = yes controlled_by = OTH NOT = { controlled_by = THIS }
				any_neighbor_province = { province_id = 19 }
				any_pop = { always = yes }
				NOT = { FROM = { tag = MEX } }
			}
			immediate = {
				set_country_flag = selected
				owner = { set_country_flag = site_owner }
				controller = { limit = { tag = OTH } set_country_flag = site_controller }
				owner = { limit = { tag = ALY } set_country_flag = bad }
				FROM = { set_country_flag = bad }
			}
			option = {
				name = peace
				THIS = { controller = { set_country_flag = option_controller } }
				MEX = { country_event = 505 }
			}
		}
		province_event = { id = 502 is_triggered_only = yes trigger = { tag = ALY province_id = 20 MEX = { has_country_flag = site_owner } }
			option = { name = ally_receives } }
		province_event = { id = 503 is_triggered_only = yes trigger = { tag = OTH province_id = 20 }
			immediate = { set_country_flag = lost_immediate }
			option = { name = loss set_country_flag = lost_option } }
		country_event = { id = 504 is_triggered_only = yes option = { name = never } }
		country_event = { id = 505 is_triggered_only = yes option = { name = treaty set_country_flag = negotiated FROM = { set_country_flag = ordinary_from } end_war = TEX } }
	)");
	war(texas, mexico);
	auto third_country_war = war(texas, other, true);
	auto battle = land_battle(third_country_war, true);
	military::end_battle(*state, battle, military::battle_result::attacker_won);
	REQUIRE_FALSE(state->world.land_battle_is_valid(battle));
	CHECK_FALSE(state->world.army_get_controller_from_army_control(dcon::army_id{2}));
	REQUIRE(state->battle_selections.size() == 3u);
	CHECK_FALSE(flag(texas, "selected"));
	military::end_battle(*state, battle, military::battle_result::attacker_won);
	REQUIRE(state->battle_selections.size() == 3u);

	event::update_battle_events(*state);
	REQUIRE(state->pending_n_event.size() == 2u);
	auto pending = state->pending_n_event.front();
	CHECK(pending.n == texas);
	CHECK(pending.battle_province() == land);
	CHECK(pending.script_primary_slot() == texas.index());
	CHECK(pending.ft == event::slot_type::none);
	CHECK(pending.from_slot == -1);
	CHECK(state->pending_n_event.back().n == ally);
	CHECK(flag(texas, "selected"));
	CHECK(flag(mexico, "site_owner"));
	CHECK(flag(other, "site_controller"));
	CHECK_FALSE(flag(mexico, "bad"));
	CHECK(flag(other, "lost_immediate"));
	CHECK(flag(other, "lost_option"));

	// A pending popup can suppress a duplicate without skipping the immediate block.
	auto repeat = land_battle(third_country_war);
	state->world.nation_set_flag_variables(texas, context.map_of_national_flags.at("selected"), false);
	military::end_battle(*state, repeat, military::battle_result::attacker_won);
	event::update_battle_events(*state);
	CHECK(flag(texas, "selected"));
	CHECK(state->pending_n_event.size() == 2u);

	event::take_option(*state, pending, 0);
	event::update_future_events(*state);
	CHECK(flag(other, "option_controller"));
	CHECK(flag(mexico, "negotiated"));
	CHECK(flag(texas, "ordinary_from"));
	CHECK_FALSE(military::are_at_war(*state, texas, mexico));
	CHECK(military::are_at_war(*state, texas, other));
}

TEST_CASE_METHOD(battle_action_fixture, "Naval defender victory and indecisive cleanup use the same event pools", "[battle_on_action]") {
	parse("on_battle_won = { 10 = 510 } on_battle_lost = { 10 = 511 }", R"(
		province_event = { id = 510 is_triggered_only = yes trigger = { province_id = 21 tag = OTH NOT = { owner = { always = yes } } }
			option = { name = won set_country_flag = naval_winner } }
		country_event = { id = 511 is_triggered_only = yes trigger = { province_id = 21 tag = TEX }
			option = { name = lost set_country_flag = naval_loser } }
	)", true);
	auto contest = war(texas, other);
	auto aborted = naval_battle(contest);
	military::end_battle(*state, aborted, military::battle_result::indecisive);
	CHECK(state->battle_selections.empty());
	auto result = naval_battle(contest);
	military::end_battle(*state, result, military::battle_result::defender_won);
	REQUIRE_FALSE(state->world.naval_battle_is_valid(result));
	REQUIRE(state->battle_selections.size() == 2u);
	event::update_battle_events(*state);
	CHECK(flag(other, "naval_winner"));
	REQUIRE(state->pending_n_event.size() == 1u);
	auto pending = state->pending_n_event.front();
	CHECK(pending.battle_province() == sea);
	event::take_option(*state, pending, 0);
	CHECK(flag(texas, "naval_loser"));
}

TEST_CASE_METHOD(battle_action_fixture, "Battle selection filters then draws deterministically across both declarations", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 520 9 = 521 23 = 522 0 = 523 12 = 0 }", R"(
		country_event = { id = 520 is_triggered_only = yes trigger = { tag = TEX } option = { name = light } }
		province_event = { id = 521 is_triggered_only = yes trigger = { tag = TEX } option = { name = heavy } }
		country_event = { id = 522 is_triggered_only = yes trigger = { tag = OTH } option = { name = unavailable } }
		country_event = { id = 523 is_triggered_only = yes option = { name = zero } }
	)");
	auto& pool = state->national_definitions.on_battle_won;
	REQUIRE(pool.size() == 3u);
	auto draw = [&](uint32_t seed) {
		state->battle_selections.push_back({seed, texas, land, true});
		event::update_battle_events(*state);
		REQUIRE(state->pending_n_event.size() == 1u);
		auto result = state->pending_n_event.back();
		state->pending_n_event.clear();
		return result;
	};
	int heavy = 0;
	for(uint32_t seed = 0; seed != 64; ++seed) {
		auto result = draw(seed);
		CHECK((result.e == pool[0].id || result.e == pool[1].id));
		heavy += (result.e == pool[1].id);
		CHECK(draw(seed) == result);
	}
	CHECK(heavy > 32);
	CHECK(heavy < 64);
	state->battle_selections.push_back({1, mexico, sea, true});
	event::update_battle_events(*state);
	CHECK(state->pending_n_event.empty());
}

TEST_CASE_METHOD(battle_action_fixture, "Scenario and save retain player battle event contexts", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 530 }", R"(
		province_event = { id = 530 is_triggered_only = yes allow_multiple_instances = yes
			trigger = { tag = TEX province_id = 20 }
			option = { name = act owner = { set_country_flag = saved_option } } }
	)");
	state->battle_selections.push_back({11, texas, land, true});
	state->battle_selections.push_back({12, texas, land, true});
	event::update_battle_events(*state);
	REQUIRE(state->pending_n_event.size() == 2u);

	auto restored = std::make_unique<sys::state>();
	std::vector<uint8_t> scenario(sys::sizeof_scenario_section(*state).total_size);
	auto scenario_end = sys::write_scenario_section(scenario.data(), *state);
	REQUIRE(scenario_end == scenario.data() + scenario.size());
	REQUIRE(sys::read_scenario_section(scenario.data(), scenario_end, *restored) == scenario_end);
	std::vector<uint8_t> save(sys::sizeof_save_section(*state));
	auto save_end = sys::write_save_section(save.data(), *state);
	REQUIRE(save_end == save.data() + save.size());
	REQUIRE(sys::read_save_section(save.data(), save_end, *restored) == save_end);
	REQUIRE(restored->national_definitions.on_battle_won.size() == 1u);
	REQUIRE(restored->pending_n_event == state->pending_n_event);
	auto pending = restored->pending_n_event.front();
	auto incorrect = pending;
	incorrect.pt = event::slot_type::nation;
	CHECK(incorrect != pending);
	event::update_battle_events(*restored);
	REQUIRE(restored->pending_n_event.size() == 2u);
	event::take_option(*restored, pending, 0);
	CHECK(restored->world.nation_get_flag_variables(mexico, context.map_of_national_flags.at("saved_option")));
}

TEST_CASE_METHOD(battle_action_fixture, "Battle activation shares ordinary fire-only-once history", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 540 }", R"(
		country_event = { id = 540 fire_only_once = yes trigger = { tag = TEX }
			immediate = { set_country_flag = executed }
			option = { name = ordinary_and_battle set_country_flag = ordinary_marked } }
	)");
	auto& pool = state->national_definitions.on_battle_won;
	REQUIRE(pool.size() == 1u);
	auto history = pool.front().free_national;
	REQUIRE(bool(history));
	CHECK_FALSE(state->world.free_national_event_get_has_been_triggered(history));
	event::trigger_national_event(*state, history, texas, 1, 2);
	REQUIRE(state->pending_f_n_event.size() == 1u);
	state->world.nation_set_flag_variables(texas, context.map_of_national_flags.at("executed"), false);
	state->battle_selections.push_back({3, texas, land, true});
	event::update_battle_events(*state);
	CHECK(flag(texas, "executed"));
	CHECK(state->pending_n_event.empty());
	CHECK(state->world.free_national_event_get_has_been_triggered(history));
	state->pending_f_n_event.clear();
	state->world.free_national_event_set_has_been_triggered(history, false);
	state->battle_selections.push_back({4, texas, land, true});
	event::update_battle_events(*state);
	REQUIRE(state->pending_n_event.size() == 1u);
	CHECK(state->world.free_national_event_get_has_been_triggered(history));
}

TEST_CASE_METHOD(battle_action_fixture, "Shared scripted battle ID keeps ordinary calls and on-actions distinct", "[battle_on_action]") {
	parse("on_surrender = { 1 = 590 } on_battle_won = { 1 = 590 1 = 591 }", R"(
		country_event = { id = 590 is_triggered_only = yes trigger = { tag = TEX }
			immediate = { set_country_flag = shared_immediate FROM = { set_country_flag = ordinary_from } }
			option = { name = choose owner = { set_country_flag = chosen_scope } } }
		country_event = { id = 591 is_triggered_only = yes trigger = { tag = MEX }
			immediate = {
				TEX = { country_event = { id = 590 days = 2 } }
				OTH = { country_event = 592 }
			}
			option = { name = schedule } }
		country_event = { id = 592 is_triggered_only = yes
			immediate = { FROM = { set_country_flag = same_tick_followup } }
			option = { name = followup } }
	)");
	auto const& ordinary = state->national_definitions.on_surrender;
	auto const& battle = state->national_definitions.on_battle_won;
	REQUIRE(ordinary.size() == 1u);
	REQUIRE(battle.size() == 2u);
	CHECK(ordinary.front().id != battle.front().id);
	CHECK(ordinary.front().id == battle.front().scripted_national);

	event::fire_fixed_event(*state, ordinary, texas.index(), event::slot_type::nation, texas, mexico.index(), event::slot_type::nation);
	REQUIRE(state->pending_n_event.size() == 1u);
	CHECK(state->pending_n_event.front().e == ordinary.front().id);
	CHECK(flag(mexico, "ordinary_from"));
	state->world.nation_set_flag_variables(texas, context.map_of_national_flags.at("shared_immediate"), false);
	state->battle_selections.push_back({21, texas, land, true});
	state->battle_selections.push_back({22, mexico, land, true});
	event::update_battle_events(*state);
	CHECK(flag(texas, "shared_immediate"));
	CHECK(flag(mexico, "same_tick_followup"));
	REQUIRE(state->pending_n_event.size() == 1u);
	REQUIRE(state->future_n_event.size() == 1u);
	CHECK(state->future_n_event.front().e == ordinary.front().id);
	CHECK(state->future_n_event.front().pt == event::slot_type::nation);
	CHECK(state->future_n_event.front().from_slot == mexico.index());
	event::take_option(*state, state->pending_n_event.front(), 0);
	CHECK(flag(texas, "chosen_scope"));
	CHECK_FALSE(flag(mexico, "chosen_scope"));

	state->battle_selections.push_back({23, texas, land, true});
	event::update_battle_events(*state);
	REQUIRE(state->pending_n_event.size() == 1u);
	CHECK(state->pending_n_event.front().e == battle.front().id);
	CHECK(state->pending_n_event.front().ft == event::slot_type::none);
	event::take_option(*state, state->pending_n_event.front(), 0);
	CHECK(flag(mexico, "chosen_scope"));

	state->current_date = state->current_date + 2;
	event::update_future_events(*state);
	REQUIRE(state->pending_n_event.size() == 1u);
	CHECK(state->pending_n_event.front().e == ordinary.front().id);
}

TEST_CASE_METHOD(battle_action_fixture, "Removing the last war defender uses the actual battle side", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 600 } on_battle_lost = { 1 = 601 }", R"(
		country_event = { id = 600 is_triggered_only = yes option = { name = winner } }
		country_event = { id = 601 is_triggered_only = yes option = { name = loser } }
	)");
	auto contest = war(texas, other, true);
	bool war_attacker_is_attacker = GENERATE(true, false);
	SECTION("land") {
		auto battle = land_battle(contest, true);
		state->world.land_battle_set_war_attacker_is_attacker(battle, war_attacker_is_attacker);
		military::cleanup_army(*state, dcon::army_id{0});
		REQUIRE(state->world.land_battle_is_valid(battle));
		military::cleanup_army(*state, dcon::army_id{2});
		REQUIRE_FALSE(state->world.land_battle_is_valid(battle));
		military::cleanup_army(*state, dcon::army_id{2});
		REQUIRE(state->battle_selections.size() == 3u);
		CHECK(state->battle_selections[1].recipient == ally);
		CHECK(state->battle_selections[1].won);
	}
	SECTION("naval") {
		auto battle = naval_battle(contest);
		state->world.naval_battle_set_war_attacker_is_attacker(battle, war_attacker_is_attacker);
		military::cleanup_navy(*state, dcon::navy_id{1});
		REQUIRE(state->world.naval_battle_is_valid(battle));
		military::cleanup_navy(*state, dcon::navy_id{2});
		REQUIRE_FALSE(state->world.naval_battle_is_valid(battle));
		military::cleanup_navy(*state, dcon::navy_id{2});
		REQUIRE(state->battle_selections.size() == 2u);
	}
	CHECK(state->battle_selections.front().recipient == texas);
	CHECK(state->battle_selections.front().won);
	CHECK(state->battle_selections.back().recipient == other);
	CHECK_FALSE(state->battle_selections.back().won);
}

TEST_CASE_METHOD(battle_action_fixture, "War cancellation does not award either battle hook", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 610 } on_battle_lost = { 1 = 610 }", R"(
		country_event = { id = 610 is_triggered_only = yes option = { name = outcome } }
	)");
	auto contest = war(texas, other);
	auto land_id = land_battle(contest);
	auto sea_id = naval_battle(contest);
	military::cleanup_war(*state, contest, military::war_result::draw);
	CHECK_FALSE(state->world.land_battle_is_valid(land_id));
	CHECK_FALSE(state->world.naval_battle_is_valid(sea_id));
	CHECK(state->battle_selections.empty());
}

TEST_CASE_METHOD(battle_action_fixture, "Last national army removal awards the rebel side", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 615 } on_battle_lost = { 1 = 615 }", R"(
		country_event = { id = 615 is_triggered_only = yes option = { name = outcome } }
	)");
	auto& world = state->world;
	auto reb = world.create_nation();
	tag("REB", reb);
	state->national_definitions.rebel_id = world.nation_get_identity_from_identity_holder(reb);
	auto faction = world.create_rebel_faction();
	auto battle = world.create_land_battle();
	world.land_battle_set_location_from_land_battle_location(battle, land);
	world.land_battle_set_war_attacker_is_attacker(battle, true);
	world.land_battle_set_start_date(battle, state->current_date);
	auto national_army = world.create_army();
	world.army_set_location_from_army_location(national_army, land);
	world.army_set_controller_from_army_control(national_army, texas);
	world.army_set_battle_from_army_battle_participation(national_army, battle);
	auto rebel_army = world.create_army();
	world.army_set_location_from_army_location(rebel_army, land);
	world.army_set_controller_from_army_rebel_control(rebel_army, faction);
	world.army_set_battle_from_army_battle_participation(rebel_army, battle);
	military::cleanup_army(*state, national_army);
	REQUIRE_FALSE(world.land_battle_is_valid(battle));
	REQUIRE(state->battle_selections.size() == 2u);
	CHECK(state->battle_selections.front().recipient == reb);
	CHECK(state->battle_selections.front().won);
	CHECK(state->battle_selections.back().recipient == texas);
	CHECK_FALSE(state->battle_selections.back().won);
}

TEST_CASE_METHOD(battle_action_fixture, "Battle weights reject malformed and overflowing tokens", "[battle_on_action]") {
	parse("on_battle_won = { 2147483648 = 620 2x = 620 0 = 620 +2 = 620 }", R"(
		country_event = { id = 620 is_triggered_only = yes option = { name = selected } }
	)", false, "2147483648");
	REQUIRE(state->national_definitions.on_battle_won.size() == 1u);
	CHECK(state->national_definitions.on_battle_won.front().weight == 2);
}

TEST_CASE_METHOD(battle_action_fixture, "Voluntary retreat snapshots the last unit and forgets earlier departures", "[battle_on_action]") {
	parse("on_battle_won = { 1 = 550 } on_battle_lost = { 1 = 551 }", R"(
		country_event = { id = 550 is_triggered_only = yes option = { name = winner } }
		province_event = { id = 551 is_triggered_only = yes option = { name = loser set_country_flag = retreated } }
	)");
	auto contest = war(texas, other, true);
	auto battle = land_battle(contest, true);
	// Preinstall the route to exercise retreat completion without pathfinding.
	auto leave = [&](dcon::army_id army) {
		state->world.army_get_path(army).push_back(capital);
		military::retreat(*state, army, {capital}, true);
	};
	leave(dcon::army_id{3});
	REQUIRE(state->world.land_battle_is_valid(battle));
	CHECK(state->battle_selections.empty());
	leave(dcon::army_id{2});
	REQUIRE_FALSE(state->world.land_battle_is_valid(battle));
	REQUIRE(state->battle_selections.size() == 2u);
	CHECK(state->battle_selections[0].recipient == texas);
	CHECK(state->battle_selections[1].recipient == other);
	event::update_battle_events(*state);
	REQUIRE(state->pending_n_event.size() == 1u);
	CHECK(flag(other, "retreated"));
}

TEST_CASE_METHOD(battle_action_fixture, "A battle call cannot overwrite an ordinary event signature", "[battle_on_action]") {
	parse("on_colony_to_state = { 1 = 570 } on_battle_won = { 1 = 571 }", R"(
		country_event = { id = 570 is_triggered_only = yes
			option = { name = ordinary owner = { set_country_flag = state_owner } } }
		province_event = { id = 571 is_triggered_only = yes
			option = { name = battle MEX = { country_event = 570 } } }
	)", false, "Incompatible ordinary scope for battle event call to 570");
	CHECK(state->national_definitions.on_battle_won.empty());
	REQUIRE(state->national_definitions.on_colony_to_state.size() == 1u);
	auto ordinary = context.map_of_national_events.at(570);
	CHECK(ordinary.processed);
	CHECK((ordinary.main_slot == trigger::slot_contents::state));
	CHECK(bool(state->world.national_event_get_options(ordinary.id)[0].effect));
}
