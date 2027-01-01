#include "city_scene.hpp"
#include "city_life.hpp"
#include "city_gen.hpp"
#include "system_state.hpp"
#include "text.hpp"
#include "demographics.hpp"
#include "economy.hpp"
#include "economy_production.hpp"
#include "game_scene.hpp"
#include "gui_element_types.hpp"
#include "map_modes.hpp"
#include "military.hpp"
#include "opengl_wrapper.hpp"
#include "simple_fs.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <string_view>

namespace city_view {

namespace {

struct label {
	name_tag tag;
	text::layout line = {};
	float left = 0.f, width = 0.f; // of the written name, in interface units
};

// Lies over the town and writes the place names on it
class names_layer : public ui::container_base {
protected:
	void render(sys::state& state, int32_t x, int32_t y) noexcept override;
};

struct view_state {
	renderer gl;
	dcon::province_id province;
	int32_t loaded_id = -1;
	bool invented = false; // no town file, so city_gen made one up
	camera now, aim;
	look town;
	life doings;
	happenings now_here;
	std::vector<label> names;
	uint16_t name_font = 0;
	bool show_names = true;
	bool held[3] = {false, false, false};
	int32_t mx = 0, my = 0;
	bool forward = false, backward = false, left = false, right = false, turn_left = false, turn_right = false;
	std::chrono::steady_clock::time_point last;
	std::unique_ptr<ui::container_base> root;
};
view_state v;

std::optional<simple_fs::file> town_file(sys::state& state, int32_t id, char const* ending) {
	auto folder = simple_fs::open_directory(simple_fs::open_directory(simple_fs::get_root(state.common_fs), NATIVE("assets")), NATIVE("city"));
	return simple_fs::open_file(folder, simple_fs::utf8_to_native(std::to_string(id) + ending));
}

// Townspeople against the year the real Copenhagen had that many (census, 1801 to 1930)
float year_of(float people) {
	static constexpr float t[][2] = {{80000.f, 1770.f}, {100975.f, 1801.f}, {120819.f, 1840.f}, {155143.f, 1860.f}, {181291.f, 1870.f}, {234850.f, 1880.f}, {312859.f, 1890.f}, {378235.f, 1901.f}, {462161.f, 1911.f}, {561344.f, 1921.f}, {617069.f, 1930.f}, {700000.f, 1937.f}};
	if(people <= t[0][0])
		return t[0][1];
	for(size_t i = 1; i < std::size(t); ++i) {
		if(people <= t[i][0])
			return t[i - 1][1] + (t[i][1] - t[i - 1][1]) * (people - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
	}
	return 1937.f;
}

// Everyone who doesn't work the land. A pop counts grown men, so four times that gives the people in town.
float townspeople(sys::state& state, dcon::province_id p) {
	auto n = state.world.province_get_demographics(p, demographics::total);
	for(auto t : {state.culture_definitions.farmers, state.culture_definitions.laborers, state.culture_definitions.slaves}) {
		if(t)
			n -= state.world.province_get_demographics(p, demographics::to_key(state, t));
	}
	return std::max(0.f, n * 4.f);
}

float town_year(float people) {
	return v.invented ? city_gen::year_of(people) : year_of(people);
}

void name_places(std::vector<name_tag> const& tags) {
	v.names.clear();
	for(auto const& t : tags)
		v.names.push_back(label{t});
}

// Done each time the view opens, because language, font and interface size may have changed since the last time
void write_names(sys::state& state) {
	v.name_font = text::make_font_id(state, false, 18.f);
	bool rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
	for(auto& n : v.names) {
		n.line = text::layout{};
		{
			text::single_line_layout l{n.line, text::layout_parameters{0, 0, 1000, 30, v.name_font, 0, text::alignment::left, text::text_color::white, true, true},
				rtl ? text::layout_base::rtl_status::rtl : text::layout_base::rtl_status::ltr};
			l.add_text(state, text::produce_simple_string(state, n.tag.text));
		} // the line is finished when l goes
		float from = 1000.f, to = 0.f;
		for(auto const& c : n.line.contents) {
			from = std::min(from, c.x);
			to = std::max(to, c.x + float(c.width));
		}
		n.left = from;
		n.width = std::max(0.f, to - from);
	}
}

void names_layer::render(sys::state& state, int32_t, int32_t) noexcept {
	if(!v.show_names || v.names.empty())
		return;
	float w = float(state.x_size) / state.user_settings.ui_scale, h = float(state.y_size) / state.user_settings.ui_scale;
	float line = state.font_collection.line_height(state, v.name_font), high = line + 4.f;
	std::vector<glm::vec4> taken; // left, top, right, bottom
	for(auto& n : v.names) {
		auto const& t = n.tag;
		if(n.width <= 0.f || t.from > v.town.year || (t.walls == name_tag::when::without_walls && v.town.walls > .5f) || (t.walls == name_tag::when::with_walls && v.town.walls < .5f))
			continue;
		auto at = v.gl.on_screen(glm::vec3(t.x, t.y, t.z));
		if(!at || at->z > 3000.f || at->z < 40.f)
			continue;
		float wide = n.width + 14.f, left = std::round(at->x * w - wide * .5f), top = std::round(at->y * h - high);
		glm::vec4 box(left - 3.f, top - 2.f, left + wide + 3.f, top + high + 2.f);
		if(std::any_of(taken.begin(), taken.end(), [&](glm::vec4 const& o) { return box.x < o.z && o.x < box.z && box.y < o.w && o.y < box.w; }))
			continue;
		taken.push_back(box);
		ogl::render_alpha_colored_rect(state, left, top, wide, high, .13f, .086f, .04f, .85f);
		for(auto& c : n.line.contents)
			ui::render_text_chunk(state, c, left + 7.f + c.x - n.left, top + 2.f, v.name_font, ogl::color3f{1.f, .957f, .847f}, ogl::color_modification::none);
	}
}

layout layout_of(city_gen::plan const& p) {
	auto spots = [](std::vector<city_gen::place> const& l) {
		std::vector<spot> r;
		for(auto const& q : l)
			r.push_back(spot{q.x, q.y, q.turn});
		return r;
	};
	auto line = [](std::vector<city_gen::place> const& l) {
		std::vector<glm::vec2> r;
		for(auto const& q : l)
			r.emplace_back(q.x, q.y);
		return r;
	};
	layout l;
	l.works = spots(p.works);
	l.yards = spots(p.yards);
	l.quay = spots(p.quay);
	for(auto const& q : l.quay) // the land is to the left of the ships
		l.cranes.push_back(spot{q.x - std::sin(q.turn) * 14.f, q.y + std::cos(q.turn) * 14.f, q.turn - 1.5708f});
	l.navy = spots(p.navy);
	l.anchorage = spots(p.anchorage);
	l.blockade = spots(p.blockade);
	l.bastions = spots(p.bastions);
	l.outworks = spots(p.outworks);
	l.fires = spots(p.fires);
	l.friends = spots(p.friends);
	l.foes = spots(p.foes);
	for(auto const& r : p.rails)
		l.rails.push_back(line(r));
	l.lane = line(p.lane);
	l.wall_top = p.wall_top;
	l.ramparts = p.ramparts;
	l.mills = false;
	l.sprawling = true;
	return l;
}

// What the game knows about a place, in the few words city_gen understands
city_gen::site site_of(sys::state& state, dcon::province_id p) {
	using namespace city_gen;
	auto any = [](std::string_view name, std::initializer_list<std::string_view> parts) {
		return std::any_of(parts.begin(), parts.end(), [&](std::string_view part) { return name.find(part) != std::string_view::npos; });
	};
	auto called = [&](dcon::modifier_id m) { return m ? state.to_string_view(state.world.modifier_get_name(m)) : std::string_view{}; };
	auto culture = state.world.province_get_dominant_culture(p);
	auto group = culture ? state.world.culture_get_group_from_culture_group_membership(culture) : dcon::culture_group_id{};
	auto religion = state.world.province_get_dominant_religion(p);
	auto people = group ? state.to_string_view(state.world.culture_group_get_name(group)) : std::string_view{};
	auto belief = religion ? state.to_string_view(state.world.religion_get_name(religion)) : std::string_view{};
	auto land = called(state.world.province_get_terrain(p)), continent = called(state.world.province_get_continent(p));
	bool overseas = any(continent, {"america", "oceania"});

	site s;
	s.seed = state.world.province_get_provid(p);

	if(any(belief, {"sunni", "shiite", "ibadi", "druze"}))
		s.belief = faith::mosque;
	else if(any(belief, {"mahayana", "gelugpa", "theravada", "shinto"}))
		s.belief = faith::pagoda;
	else if(any(belief, {"hindu", "sikh", "jain"}))
		s.belief = faith::temple;
	else if(any(belief, {"animist", "jewish"}))
		s.belief = faith::none;

	// "south_slavic" has to be asked for before the other Slavs, "southeast_asian" before the rest of Asia
	if(any(people, {"diaspora", "american_cultures", "neo_european"}) && !any(people, {"latin"}))
		s.houses = style::new_world;
	else if(any(people, {"african", "native", "oceanic", "pacific"}))
		s.houses = style::african;
	else if(any(people, {"east_asian"}))
		s.houses = style::east_asian;
	else if(any(people, {"south_asian"}))
		s.houses = style::indian;
	else if(any(people, {"arab", "turk", "iranian", "central_asian", "middle_east"}))
		s.houses = style::arab;
	else if(any(people, {"latin", "iberian", "italian", "levantine", "south_slavic", "romanian", "southern"}))
		s.houses = style::southern;
	else if(people.empty()) // nobody lives here, go by the map
		s.houses = overseas ? style::new_world : any(continent, {"africa"}) ? style::african : any(continent, {"asia"}) ? style::arab : style::northern;
	else
		s.houses = overseas ? style::new_world : style::northern;

	if(any(land, {"desert"}))
		s.soil = ground::desert;
	else if(any(land, {"arctic"}))
		s.soil = ground::arctic;
	else if(any(land, {"jungle"}))
		s.soil = ground::jungle;
	else if(any(land, {"marsh"}))
		s.soil = ground::marsh;
	else if(any(land, {"forest", "woods"}))
		s.soil = ground::forest;
	else if(any(land, {"steppe"}) || s.houses == style::southern || s.houses == style::arab)
		s.soil = ground::dry;

	s.wide_river = state.world.province_get_has_major_river(p);
	s.river = s.wide_river || state.world.province_get_has_minor_river(p);

	// The sea lies towards the sea province of the port, or else the first one next door. North is up in map coordinates.
	auto sea = state.world.province_get_port_to(p);
	if(!sea) {
		for(auto adj : state.world.province_get_province_adjacency_as_connected_provinces(p)) {
			auto a = adj.get_connected_provinces(0).id, b = adj.get_connected_provinces(1).id, other = a == p ? b : a;
			if(other && other.index() >= state.province_definitions.first_sea_province.index()) {
				sea = other;
				break;
			}
		}
	}
	if(sea) {
		auto d = state.world.province_get_mid_point(sea) - state.world.province_get_mid_point(p);
		float around = float(state.map_state.map_data.size_x);
		if(d.x > around * .5f)
			d.x -= around;
		else if(d.x < around * -.5f)
			d.x += around;
		s.coast = true;
		s.sea = std::atan2(d.x, d.y);
	}
	return s;
}

bool load_town(sys::state& state, dcon::province_id p, int32_t id) {
	auto town = town_file(state, id, ".city");
	if(!town) {
		auto t = city_gen::make(site_of(state, p));
		auto pic = [](city_gen::picture const& i) { return picture{i.rgba.data(), i.size, i.size}; };
		v.invented = true;
		static constexpr uint8_t nothing[4] = {0, 0, 0, 0}; // no land waits to be filled in here
		if(!v.gl.load(t.file.data(), t.file.size(), pic(t.land), pic(t.built), pic(t.mask), pic(t.far_land), picture{nothing, 1, 1}))
			return false;
		v.doings.move_to(layout_of(t.places));
		name_places({}); // nobody has named anything here
		return true;
	}
	v.invented = false;
	auto land = town_file(state, id, "_land.png"), built = town_file(state, id, "_town.png"), mask = town_file(state, id, "_mask.png"), far_land = town_file(state, id, "_far.png"), zones = town_file(state, id, "_zones.png");
	if(!land || !built || !mask || !far_land || !zones) {
		state.console_log("City view: some files for province " + std::to_string(id) + " are missing from assets/city");
		return false;
	}
	auto a = ogl::load_stb_image(*land), b = ogl::load_stb_image(*built), c = ogl::load_stb_image(*mask), d = ogl::load_stb_image(*far_land), e = ogl::load_stb_image(*zones);
	auto pic = [](ogl::image const& i) { return picture{i.data, i.size_x, i.size_y}; };
	auto content = simple_fs::view_contents(*town);
	if(!a.data || !b.data || !c.data || !d.data || !e.data || !v.gl.load(content.data, content.file_size, pic(a), pic(b), pic(c), pic(d), pic(e)))
		return false;
	auto here = copenhagen(); // the only town file there is so far
	v.doings.move_to(here);
	name_places(here.names);
	return true;
}

bool has(std::string_view text, std::initializer_list<std::string_view> parts) {
	for(auto p : parts) {
		if(text.find(p) != std::string_view::npos)
			return true;
	}
	return false;
}
trade trade_of(std::string_view name) { // from the building names the game and its mods use
	if(has(name, {"shipyard"}))
		return trade::shipyard;
	if(has(name, {"glass", "cement", "brick", "ceramic"}))
		return trade::kiln;
	if(has(name, {"winery", "liquor", "distill", "canned", "food", "brew", "sugar", "tobacco"}))
		return trade::food;
	if(has(name, {"lumber", "furniture", "wood"}))
		return trade::timber;
	if(has(name, {"fertilizer", "explosive", "dye", "oil", "fuel", "refinery", "chem", "rubber"}))
		return trade::chemical;
	if(has(name, {"fabric", "clothes", "textile", "paper"}))
		return trade::mill;
	return trade::heavy;
}
uint32_t colour_of(sys::state& state, dcon::nation_id n) {
	auto c = state.world.nation_get_color(n);
	return uint32_t(sys::int_red_from_int(c)) << 16 | uint32_t(sys::int_green_from_int(c)) << 8 | uint32_t(sys::int_blue_from_int(c));
}

// Everything the view needs to know, read at the moment the rest of the interface reads it too
happenings look_around(sys::state& state, dcon::province_id p) {
	happenings h;
	auto here = dcon::fatten(state.world, p);
	auto owner = state.world.province_get_nation_from_province_ownership(p), holder = state.world.province_get_nation_from_province_control(p);

	std::vector<dcon::factory_type_id> present;
	for(auto fl : here.get_factory_location()) {
		auto f = fl.get_factory();
		auto type = f.get_building_type();
		float size = f.get_size(), men = float(type.get_base_workforce());
		auto upgrade = economy::factory_upgrade(state, f);
		workshop w;
		w.kind = trade_of(state.to_string_view(type.get_name()));
		w.level = std::max(1, int32_t(std::lround(men > 0.f ? size / men : 1.f)));
		w.busy = size > 0.f ? std::clamp(economy::factory_total_employment(state, f) / size, 0.f, 1.f) : 0.f;
		w.progress = upgrade.is_under_construction ? std::clamp(upgrade.progress, 0.f, 1.f) : -1.f;
		h.works.push_back(w);
		present.push_back(type);
	}
	for(auto c : here.get_factory_construction()) {
		if(std::find(present.begin(), present.end(), c.get_type().id) != present.end())
			continue;
		auto& goods = c.get_type().get_construction_costs();
		float total = 0.f, bought = 0.f;
		for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
			total += goods.commodity_amounts[i];
			bought += c.get_purchased_goods()[i];
		}
		workshop w;
		w.kind = trade_of(state.to_string_view(c.get_type().get_name()));
		w.standing = false;
		w.progress = total > 0.f ? std::clamp(bought / total, 0.f, 1.f) : 0.f;
		h.works.push_back(w);
	}

	auto level = [&](economy::province_building_type t) { return int32_t(state.world.province_get_building_level(p, uint8_t(t))); };
	auto rising = [&](economy::province_building_type t) { return economy::province_building_construction(state, p, t).is_under_construction; };
	h.rail = level(economy::province_building_type::railroad);
	h.port = level(economy::province_building_type::naval_base);
	h.fort = level(economy::province_building_type::fort);
	h.rail_rising = rising(economy::province_building_type::railroad);
	h.port_rising = rising(economy::province_building_type::naval_base);
	h.fort_rising = rising(economy::province_building_type::fort);

	for(auto nl : here.get_navy_location()) {
		for(auto m : nl.get_navy().get_navy_membership()) {
			auto type = m.get_ship().get_type();
			auto name = state.to_string_view(state.military_definitions.unit_base_definitions[type].name);
			(has(name, {"manowar", "frigate", "clipper", "sail", "brig"}) ? h.sailing_warships : h.steam_warships) += 1;
		}
	}
	for(auto al : here.get_army_location()) {
		auto boss = al.get_army().get_controller_from_army_control();
		int32_t n = 0;
		for(auto r : al.get_army().get_army_membership()) {
			(void)r;
			++n;
		}
		if(boss && (boss.id == owner || !military::are_at_war(state, boss, owner)))
			h.friends += n;
		else {
			h.foes += n;
			h.foe_colour = boss ? colour_of(state, boss) : 0x3a3330;
		}
	}
	h.siege = state.world.province_get_siege_progress(p);
	h.rebels = bool(state.world.province_get_rebel_faction_from_province_rebel_control(p));
	h.taken = holder && holder != owner;
	h.blockaded = military::province_is_blockaded(state, p);
	if(h.taken && !h.foes)
		h.foe_colour = colour_of(state, holder);
	auto flying = h.taken ? holder : owner;
	h.colour = h.rebels ? 0x8b1e1e : flying ? colour_of(state, flying) : 0x777777;

	float total = state.world.province_get_demographics(p, demographics::total);
	h.anger = total > 0.f ? state.world.province_get_demographics(p, demographics::militancy) / total : 0.f;
	h.people = townspeople(state, p);
	h.steam = .05f;
	if(owner) {
		state.world.for_each_factory_type([&](dcon::factory_type_id t) {
			if(state.world.nation_get_active_building(owner, t) && has(state.to_string_view(state.world.factory_type_get_name(t)), {"steamer"}))
				h.steam = .65f;
		});
	}
	auto date = state.current_date.to_ymd(state.start_date);
	h.month = float(date.month) - 1.f + float(date.day - 1) / 31.f;
	// Height on the map, measured against real cities: Rome lies at 0.68, Vienna at 0.74, Copenhagen at 0.81
	float north = state.world.province_get_mid_point(p).y / float(std::max(1u, uint32_t(state.map_state.map_data.size_y)));
	h.cold = std::clamp((north - .69f) / .08f, 0.f, 1.f);
	if(north < .11f) { // the far south has its winter in July
		h.cold = std::clamp((.11f - north) / .08f, 0.f, 1.f);
		h.month = std::fmod(h.month + 6.f, 12.f);
	}
	if(auto t = state.world.province_get_terrain(p); t && has(state.to_string_view(state.world.modifier_get_name(t)), {"arctic"}))
		h.cold = 1.f;
	return h;
}

void render(sys::state& state) {
	auto t = std::chrono::steady_clock::now();
	float dt = std::clamp(std::chrono::duration<float>(t - v.last).count(), 0.f, .1f);
	v.last = t;
	v.town.time += dt;

	float fx = float(v.right) - float(v.left), fy = float(v.forward) - float(v.backward), speed = v.aim.distance * .8f * dt;
	v.aim.heading += (float(v.turn_right) - float(v.turn_left)) * dt * 1.1f;
	v.aim.x += (std::cos(v.aim.heading) * fx + std::sin(v.aim.heading) * fy) * speed;
	v.aim.y += (std::cos(v.aim.heading) * fy - std::sin(v.aim.heading) * fx) * speed;
	v.aim.x = std::clamp(v.aim.x, -3100.f, 3100.f);
	v.aim.y = std::clamp(v.aim.y, -3100.f, 3100.f);
	v.aim.distance = std::clamp(v.aim.distance, 70.f, 5200.f);
	v.aim.pitch = std::clamp(v.aim.pitch, .07f, 1.45f);
	float k = 1.f - std::exp(-dt * 4.5f);
	for(auto m : {&camera::x, &camera::y, &camera::distance, &camera::heading, &camera::pitch})
		v.now.*m += (v.aim.*m - v.now.*m) * k;

	// the town follows the province while the game runs
	float year = town_year(v.now_here.people), walls = v.now_here.fort > 0 ? 1.f : 0.f;
	float g = 1.f - std::exp(-dt * 2.2f);
	v.town.year += (year - v.town.year) * g;
	v.town.walls += (walls - v.town.walls) * g;

	v.doings.update(v.gl, v.town, v.now_here, dt);

	GLint target = 0;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &target);
	v.gl.draw(state.x_size, state.y_size, v.now, v.town, GLuint(target));
}

void keys(sys::virtual_key k, bool down) {
	switch(k) {
	case sys::virtual_key::W: case sys::virtual_key::UP: v.forward = down; break;
	case sys::virtual_key::S: case sys::virtual_key::DOWN: v.backward = down; break;
	case sys::virtual_key::A: case sys::virtual_key::LEFT: v.left = down; break;
	case sys::virtual_key::D: case sys::virtual_key::RIGHT: v.right = down; break;
	case sys::virtual_key::Q: v.turn_left = down; break;
	case sys::virtual_key::E: v.turn_right = down; break;
	default: break;
	}
}

} // namespace

bool available(sys::state& state, dcon::province_id p) {
	return p && p.index() < state.province_definitions.first_sea_province.index();
}

void open(sys::state& state, dcon::province_id p) {
	auto id = int32_t(state.world.province_get_provid(p));
	if(!v.gl.ready() || v.loaded_id != id) {
		v.loaded_id = -1;
		if(!load_town(state, p, id)) {
			state.console_log("City view: " + (v.gl.error().empty() ? std::string("the town could not be read") : v.gl.error()));
			v.gl = renderer{}; // a failed load has let go of everything, this also forgets the message
			return;
		}
		v.loaded_id = id;
	}
	if(!v.root)
		v.root = std::make_unique<names_layer>();
	v.root->base_data.size.x = int16_t(state.x_size / state.user_settings.ui_scale);
	v.root->base_data.size.y = int16_t(state.y_size / state.user_settings.ui_scale);
	write_names(state);
	v.province = p;
	v.aim = camera{};
	v.now = camera{-400.f, -400.f, 3600.f, 1.1f, .5f};
	v.now_here = look_around(state, p);
	v.town.year = town_year(v.now_here.people);
	v.town.walls = v.now_here.fort > 0 ? 1.f : 0.f;
	v.doings.settle(v.town, v.now_here);
	v.town.hour = 0;
	for(auto& h : v.held)
		h = false;
	v.forward = v.backward = v.left = v.right = v.turn_left = v.turn_right = false;
	v.last = std::chrono::steady_clock::now();
	state.ui_state.under_mouse = nullptr;
	state.ui_state.left_mouse_hold_target = nullptr;
	game_scene::switch_scene(state, game_scene::scene_id::in_game_city_view);
}

void close(sys::state& state) {
	state.ui_state.under_mouse = nullptr;
	game_scene::switch_scene(state, game_scene::scene_id::in_game_basic);
	map_mode::update_map_mode(state);
	state.ui_state.root->impl_on_update(state);
}

void on_mouse_move(sys::state& state, int32_t x, int32_t y) {
	float dx = float(x - v.mx), dy = float(y - v.my);
	v.mx = x;
	v.my = y;
	if(v.held[1] || v.held[2]) { // turn and tilt
		v.aim.heading += dx * .005f;
		v.aim.pitch += dy * .004f;
	} else if(v.held[0]) { // drag the ground along
		float s = v.now.distance * .768f / float(std::max(1, state.y_size)), u = -dx * s, w = dy * s / std::max(.35f, std::sin(v.now.pitch));
		v.aim.x += std::cos(v.aim.heading) * u + std::sin(v.aim.heading) * w;
		v.aim.y += std::cos(v.aim.heading) * w - std::sin(v.aim.heading) * u;
	}
}

void on_button(sys::state& state, int32_t button, bool down, int32_t x, int32_t y) {
	v.held[std::clamp(button, 0, 2)] = down;
	v.mx = x;
	v.my = y;
}

void on_wheel(sys::state& state, float amount) {
	v.aim.distance *= std::exp(-std::clamp(amount, -3.f, 3.f) * .14f);
}

game_scene::scene_properties scene() {
	return game_scene::scene_properties{
		.id = game_scene::scene_id::in_game_city_view,

		.get_root = [](sys::state& state) -> ui::element_base* { return v.root.get(); },
		.based_on_map = false,
		.is_lobby = false,
		.game_in_progress = true,

		.rbutton_selected_units = game_scene::do_nothing_province_target,
		.rbutton_province = game_scene::do_nothing_province_target,
		.allow_drag_selection = false,
		.on_drag_start = game_scene::do_nothing_screen,
		.drag_selection = game_scene::do_nothing_screen,
		.lbutton_up = game_scene::do_nothing,
		.on_province_selected = game_scene::do_nothing,
		.keycode_mapping = game_scene::replace_keycodes_identity,
		.handle_hotkeys_key_down = [](sys::state& state, sys::virtual_key k, sys::key_modifiers) {
			if(k == sys::virtual_key::ESCAPE)
				close(state);
			else if(k >= sys::virtual_key::NUM_1 && k <= sys::virtual_key::NUM_4)
				v.town.hour = int32_t(k) - int32_t(sys::virtual_key::NUM_1);
			else if(k == sys::virtual_key::N)
				v.show_names = !v.show_names;
			else
				keys(k, true);
		},
		.handle_hotkeys_key_up = [](sys::state&, sys::virtual_key k, sys::key_modifiers) { keys(k, false); },
		.console_log = game_scene::console_log_other,

		.render_map = render,
		.on_game_state_update = [](sys::state& state) { v.now_here = look_around(state, v.province); },
	};
}

} // namespace city_view
