#pragma once
// What the game has done to a town: works, railways, ships, forts, camps, fires and snow.
// Turns a plain list of facts into models and smoke for the renderer. Knows nothing about the game state.
#include "city_gl.hpp"
#include <string_view>

namespace city_view {

enum class trade : uint8_t { mill, heavy, kiln, food, timber, chemical, shipyard };

struct workshop {
	trade kind = trade::mill;
	int32_t level = 1;
	float busy = 1.f;       // share of the jobs that are filled
	float progress = -1.f;  // 0 to 1 while being built or extended, otherwise below 0
	bool standing = true;   // false for one that is still only a building site

	bool operator==(workshop const& o) const {
		return kind == o.kind && level == o.level && standing == o.standing && int32_t(progress * 8.f) == int32_t(o.progress * 8.f) && (busy > .05f) == (o.busy > .05f);
	}
};

struct happenings {
	std::vector<workshop> works;
	int32_t rail = 0, port = 0, fort = 0;
	bool rail_rising = false, port_rising = false, fort_rising = false;
	int32_t sailing_warships = 0, steam_warships = 0; // in harbour here
	int32_t friends = 0, foes = 0;                    // regiments standing in the province
	float siege = 0.f;                                // 0 to 1
	bool taken = false;                               // held by an enemy
	bool rebels = false;                              // held by rebels
	float anger = 0.f;                                // average militancy, 0 to 10
	bool blockaded = false;
	float people = 120000.f;                          // in town
	float steam = 0.f;                                // share of trading ships under steam
	float month = 6.f;                                // 0 is the first of January, in a southern town the first of July
	float cold = 1.f;                                 // 0 where it never snows, 1 where it always does in winter
	uint32_t colour = 0xc8102e, foe_colour = 0x4b5a78;
};

struct spot { // metres east and north of the middle, and a direction counter-clockwise from east
	float x = 0.f, y = 0.f, turn = 0.f;
};

struct name_tag {
	std::string text; // a localisation key, or the name itself where it is the same in every language
	float x, y, z;    // metres east and north of the middle, and up
	float from = 0.f; // the year of the town it first shows
	enum class when : uint8_t { always, without_walls, with_walls } walls = when::always;
};

// Where things go in this particular town. Lists are used from the front.
struct layout {
	std::vector<spot> works;
	std::vector<spot> yards;      // on the shore, facing inland
	std::vector<spot> quay;       // ships along a quay, facing along it
	std::vector<spot> cranes;     // on the quay, reaching out over the water
	std::vector<spot> navy, anchorage, blockade;
	std::vector<spot> bastions;   // facing out
	std::vector<spot> outworks;   // facing out
	std::vector<spot> fires;
	std::vector<spot> friends, foes;
	std::vector<std::vector<glm::vec2>> rails; // from the station outwards
	std::vector<glm::vec2> lane;  // where trading ships sail
	std::vector<name_tag> names;  // the most important first: a name gives way to those before it
	std::vector<glm::vec2> growth; // townspeople and the year the real city had that many; empty for an invented town
	float wall_top = 8.6f;
	bool ramparts = true;         // room for mills and guns on the wall
	bool mills = true;
	bool sprawling = false;       // camps have to keep clear of a town that grows over them
};

// A real city's places file, described in docs/city_view.md. If it can't be read, "wrong" says why.
bool read_places(std::string_view text, layout& l, std::string& wrong);
float year_of(std::vector<glm::vec2> const& growth, float people); // growth must not be empty

class life {
public:
	void move_to(layout const& l); // another town: call after the renderer has been loaded anew
	void settle(look& l, happenings const& h) const; // skip the slow changes, for when the view opens
	void update(renderer& gl, look& l, happenings const& h, float dt);

private:
	struct plant {
		workshop shown;
		bool used = false;
		int32_t model = -1;
		std::vector<puff> smoke;
	};
	struct track {
		std::vector<glm::vec2> points;
		std::vector<float> along;
		glm::vec4 at(float d) const; // x, y and direction
		float length() const {
			return along.back();
		}
	};
	void make_models(renderer& gl);
	layout here;
	void build_plant(renderer& gl, size_t i, workshop const& w);
	std::vector<plant> plants;
	std::vector<track> tracks;
	std::vector<int32_t> rails, station;
	track sea_lane;
	bool made = false;
	uint32_t camp_colour = 0, foe_camp_colour = 0, flag_colour = 0;
	int32_t engine = -1, wagon[3] = {-1, -1, -1};
	int32_t sail = -1, bare = -1, steamer = -1, ship_of_line = -1, ironclad = -1;
	int32_t mill_body = -1, mill_sails = -1, lunette = -1, battery = -1, flag = -1, scaffold = -1, crane = -1;
	int32_t camp = -1, foe_camp = -1;
	float time = 0.f;
};

} // namespace city_view
