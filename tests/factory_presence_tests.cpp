#include "catch.hpp"
#include "economy_factory_view.hpp"
#include "economy_stats.hpp"
#include "fif_common.hpp"
#include "parsers_declarations.hpp"
#include "trigger_parsing.hpp"
#include "triggers.hpp"

namespace {

struct factory_presence_fixture {
	std::unique_ptr<sys::state> state = std::make_unique<sys::state>();
	dcon::data_container& world = state->world;
	dcon::nation_id owner = world.create_nation();
	dcon::nation_id other_owner = world.create_nation();
	dcon::state_definition_id region = world.create_state_definition();
	dcon::state_instance_id home = add_state(region, owner);
	dcon::state_instance_id foreign = add_state(region, other_owner);
	dcon::province_id site = add_province(home);
	dcon::province_id neighbour = add_province(home);
	dcon::province_id border = add_province(foreign);
	dcon::factory_type_id factory_type = world.create_factory_type();

	dcon::state_instance_id add_state(dcon::state_definition_id definition, dcon::nation_id nation) {
		auto instance = world.create_state_instance();
		world.state_instance_set_definition(instance, definition);
		world.force_create_state_ownership(instance, nation);
		return instance;
	}

	dcon::province_id add_province(dcon::state_instance_id instance) {
		auto province = world.create_province();
		world.force_create_abstract_state_membership(province, world.state_instance_get_definition(instance));
		set_province_state(province, instance);
		return province;
	}

	void set_province_state(dcon::province_id province, dcon::state_instance_id instance) {
		auto nation = world.state_instance_get_nation_from_state_ownership(instance);
		world.force_create_province_ownership(province, nation);
		world.province_set_state_membership(province, instance);
	}

	dcon::factory_id add_factory(dcon::province_id province) {
		auto factory = world.create_factory();
		world.factory_set_building_type(factory, factory_type);
		world.factory_set_size(factory, 1000.0f);
		world.force_create_factory_location(factory, province);
		return factory;
	}

	dcon::factory_construction_id add_construction(dcon::province_id province, bool is_upgrade = false) {
		auto nation = world.province_get_nation_from_province_ownership(province);
		auto construction = world.force_create_factory_construction(province, nation);
		world.factory_construction_set_type(construction, factory_type);
		world.factory_construction_set_is_upgrade(construction, is_upgrade);
		return construction;
	}

	dcon::trigger_key compile(std::string_view script, trigger::slot_contents scope) {
		parsers::error_handler errors("factory presence test");
		parsers::token_generator tokens(script.data(), script.data() + script.size());
		parsers::scenario_building_context outer(*state);
		outer.map_of_factory_names.emplace("test_factory", factory_type);
		parsers::trigger_building_context context(outer, scope, scope, trigger::slot_contents::empty);
		auto key = parsers::make_trigger(tokens, errors, context);
		INFO(script);
		INFO(errors.accumulated_errors);
		REQUIRE(errors.accumulated_errors.empty());
		REQUIRE(bool(key));
		return key;
	}

	template<typename Id>
	bool evaluate(dcon::trigger_key key, Id id) {
		return trigger::evaluate(*state, key, trigger::to_generic(id), trigger::to_generic(id), 0);
	}
};

} // namespace

TEST_CASE("Factory presence follows provincial construction and completed factories", "[factory_presence]") {
	factory_presence_fixture f;
	auto present = [&](bool expected) {
		CHECK(economy::has_factory(*f.state, f.site) == expected);
		CHECK(economy::has_factory(*f.state, f.home) == expected);
		CHECK_FALSE(economy::has_factory(*f.state, f.neighbour));
		CHECK_FALSE(economy::has_factory(*f.state, f.foreign));
	};

	present(false);
	CHECK_FALSE(economy::has_factory(*f.state, dcon::province_id{}));
	CHECK_FALSE(economy::has_factory(*f.state, dcon::state_instance_id{}));
	CHECK_FALSE(economy::has_factory(*f.state, f.world.create_state_instance()));

	auto construction = f.add_construction(f.site);
	present(true);
	CHECK(economy::has_factory(*f.state, f.home, f.factory_type));
	CHECK_FALSE(economy::has_constructed_factory(*f.state, f.home, f.factory_type));

	f.world.delete_factory_construction(construction);
	present(false);
	CHECK_FALSE(economy::has_factory(*f.state, f.home, f.factory_type));

	construction = f.add_construction(f.site);
	auto factory = f.add_factory(f.site);
	f.world.delete_factory_construction(construction);
	f.world.factory_set_primary_employment(factory, 1.0f);
	REQUIRE_FALSE(economy::factory_is_closed(*f.state, factory));
	present(true);

	f.world.factory_set_primary_employment(factory, 0.0f);
	REQUIRE(economy::factory_is_closed(*f.state, factory));
	present(true);
	CHECK(economy::has_constructed_factory(*f.state, f.home, f.factory_type));

	auto expansion = f.add_construction(f.site, true);
	present(true);
	f.world.delete_factory_construction(expansion);
	present(true);

	f.world.delete_factory(factory);
	present(false);
	CHECK_FALSE(economy::has_factory(*f.state, f.home, f.factory_type));
}

TEST_CASE("Scripted factory presence uses the owner's state instance", "[factory_presence][trigger_tests]") {
	factory_presence_fixture f;
	using slot = trigger::slot_contents;
	auto has_factories = f.compile("has_factories = yes", slot::state);
	auto has_no_factories = f.compile("has_factories = no", slot::state);
	auto has_factory = f.compile("has_building = factory", slot::state);
	auto lacks_factory = f.compile("has_building != factory", slot::state);
	auto province_has_factory = f.compile("has_building = factory", slot::province);
	auto province_lacks_factory = f.compile("NOT = { has_building = factory }", slot::province);
	auto has_type = f.compile("has_building = test_factory", slot::state);
	auto province_has_type = f.compile("has_building = test_factory", slot::province);
	auto national_has_factories = f.compile("has_factories = yes", slot::nation);

	auto check_state = [&](dcon::state_instance_id instance, bool expected) {
		CHECK(f.evaluate(has_factories, instance) == expected);
		CHECK(f.evaluate(has_no_factories, instance) == !expected);
		CHECK(f.evaluate(has_factory, instance) == expected);
		CHECK(f.evaluate(lacks_factory, instance) == !expected);
	};
	auto check_province = [&](dcon::province_id province, bool expected) {
		CHECK(f.evaluate(province_has_factory, province) == expected);
		CHECK(f.evaluate(province_lacks_factory, province) == !expected);
	};

	check_state(f.home, false);
	check_state(f.foreign, false);
	check_province(f.site, false);
	auto unowned = f.world.create_province();
	check_province(unowned, false);

	auto construction = f.add_construction(f.site);
	check_state(f.home, true);
	check_state(f.foreign, false);
	check_province(f.neighbour, true);
	check_province(f.border, false);
	CHECK_FALSE(f.evaluate(has_type, f.home));
	CHECK_FALSE(f.evaluate(province_has_type, f.neighbour));
	CHECK_FALSE(f.evaluate(national_has_factories, f.owner));

	ve::tagged_vector<dcon::state_instance_id> instances(f.home);
	instances.set(1, f.foreign);
	auto slots = trigger::to_generic(instances);
	auto batch = trigger::evaluate(*f.state, has_factories, slots, slots, 0);
	CHECK(batch[0]);
	CHECK_FALSE(batch[1]);

	auto factory = f.add_factory(f.site);
	f.world.delete_factory_construction(construction);
	CHECK(f.evaluate(has_type, f.home));
	CHECK(f.evaluate(province_has_type, f.neighbour));
	CHECK(f.evaluate(national_has_factories, f.owner));
	CHECK_FALSE(f.evaluate(has_type, f.foreign));

	// Update the ownership and membership records that transfer changes.
	f.set_province_state(f.site, f.foreign);
	CHECK(economy::has_factory(*f.state, f.site));
	check_state(f.home, false);
	check_state(f.foreign, true);
	check_province(f.neighbour, false);
	check_province(f.border, true);
	CHECK_FALSE(f.evaluate(has_type, f.home));
	CHECK(f.evaluate(has_type, f.foreign));
	CHECK_FALSE(f.evaluate(national_has_factories, f.owner));
	CHECK(f.evaluate(national_has_factories, f.other_owner));

	f.world.delete_factory(factory);
	check_state(f.foreign, false);
	check_province(f.border, false);
}

TEST_CASE("FIF factory triggers follow the same state presence", "[factory_presence][trigger_tests]") {
	factory_presence_fixture f;
	using slot = trigger::slot_contents;
	auto state_has_factories = f.compile("has_factories = yes", slot::state);
	auto state_has_no_factories = f.compile("has_factories = no", slot::state);
	auto state_has_factory = f.compile("has_building = factory", slot::state);
	auto province_has_factory = f.compile("has_building = factory", slot::province);
	auto province_has_no_factory = f.compile("has_building != factory", slot::province);

	auto environment = std::make_unique<fif::environment>();
	std::string interpreter_error;
	environment->report_error = [&](std::string_view error) { interpreter_error += error; };
	fif::common_fif_environment(*f.state, *environment);
	REQUIRE(interpreter_error.empty());

	auto evaluate = [&](dcon::trigger_key key, int32_t index, std::string_view cast) {
		fif::interpreter_stack values;
		auto source = std::to_string(index) + " " + std::string(cast) + " " + fif_trigger::evaluate(*f.state, key);
		fif::run_fif_interpreter(*environment, source, values);
		INFO(source);
		INFO(interpreter_error);
		REQUIRE(interpreter_error.empty());
		REQUIRE(values.main_size() == size_t(2));
		REQUIRE(values.main_type_back(0) == fif::fif_bool);
		return values.main_data_back(0) != 0;
	};

	CHECK_FALSE(evaluate(state_has_factories, f.home.index(), ">state_instance_id"));
	CHECK(evaluate(state_has_no_factories, f.home.index(), ">state_instance_id"));
	auto construction = f.add_construction(f.site);
	CHECK(evaluate(state_has_factories, f.home.index(), ">state_instance_id"));
	CHECK_FALSE(evaluate(state_has_no_factories, f.home.index(), ">state_instance_id"));
	CHECK(evaluate(state_has_factory, f.home.index(), ">state_instance_id"));
	CHECK_FALSE(evaluate(state_has_factory, f.foreign.index(), ">state_instance_id"));
	CHECK(evaluate(province_has_factory, f.neighbour.index(), ">province_id"));
	CHECK(evaluate(province_has_no_factory, f.border.index(), ">province_id"));
	f.world.delete_factory_construction(construction);
	CHECK_FALSE(evaluate(province_has_factory, f.neighbour.index(), ">province_id"));
}

namespace {

bool historical_province_has_factory(sys::state const& state, dcon::province_id province) {
	auto construction = state.world.province_get_factory_construction(province);
	auto factories = state.world.province_get_factory_location(province);
	return construction.begin() != construction.end() || factories.begin() != factories.end();
}

bool historical_state_has_factory(sys::state const& state, dcon::state_instance_id instance) {
	auto definition = state.world.state_instance_get_definition(instance);
	for(auto membership : state.world.state_definition_get_abstract_state_membership(definition)) {
		auto province = membership.get_province();
		if(province.get_state_membership() == instance && historical_province_has_factory(state, province))
			return true;
	}
	return false;
}

bool stub_state_has_factory(sys::state const&, dcon::state_instance_id) {
	return true;
}

} // namespace

TEST_CASE("Factory presence predicate cost", "[.][factory_presence_benchmark]") {
	factory_presence_fixture f;
	std::vector<dcon::state_instance_id> samples;
	std::vector<dcon::state_instance_id> active;
	using predicate = bool (*)(sys::state const&, dcon::state_instance_id);

	for(int i = 0; i < 256; ++i) {
		auto definition = f.world.create_state_definition();
		auto instance = f.add_state(definition, f.owner);
		auto foreign = f.add_state(definition, f.other_owner);
		auto province_count = 4 + i % 5;
		for(int j = 0; j < province_count; ++j) {
			auto province = f.add_province(j < 3 && i % 3 == 2 ? foreign : instance);
			if(i % 3 == 1 && j == (i % 2 == 0 ? 0 : province_count - 1)) {
				if(i % 8 == 1)
					f.add_construction(province);
				else
					f.add_factory(province);
			}
			if(i % 3 == 2 && j == 1)
				f.add_factory(province);
		}
		samples.push_back(instance);
	}

	SECTION("Empty states") {
		for(size_t i = 0; i < samples.size(); i += 3)
			active.push_back(samples[i]);
	}
	SECTION("Industrial states") {
		for(size_t i = 1; i < samples.size(); i += 3)
			active.push_back(samples[i]);
	}
	SECTION("Split states with industry across the border") {
		for(size_t i = 2; i < samples.size(); i += 3)
			active.push_back(samples[i]);
	}
	SECTION("Repeated state lookups") {
		for(size_t i = 0; i < samples.size(); ++i)
			active.insert(active.end(), 16, samples[(i * 137) % samples.size()]);
	}

	for(auto instance : active)
		REQUIRE(economy::has_factory(*f.state, instance) == historical_state_has_factory(*f.state, instance));

	auto batch = [&](predicate check) {
		// Give all three implementations the same call boundary, including the constant stub.
		predicate volatile dispatch = check;
		size_t matches = 0;
		for(auto instance : active)
			matches += dispatch(*f.state, instance);
		return matches;
	};

	BENCHMARK("constant upstream stub") { return batch(stub_state_has_factory); };
	BENCHMARK("historical iterator scan") { return batch(historical_state_has_factory); };
	BENCHMARK("restored presence scan") { return batch(static_cast<predicate>(economy::has_factory)); };
}
