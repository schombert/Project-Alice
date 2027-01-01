#pragma once
// Invents a town for a province that has no town file of its own. Knows nothing about the game
// state or the graphics: it gets a short description of the place and hands back the same bytes
// and the same four pictures that a baked town would have had. The same site always gives the
// same town, so nothing has to be saved.
#include <cstdint>
#include <vector>

namespace city_gen {

enum class style : uint8_t { northern, southern, arab, east_asian, indian, african, new_world };
enum class ground : uint8_t { fields, forest, dry, desert, arctic, jungle, marsh };
enum class faith : uint8_t { church, mosque, temple, pagoda, none };

struct site {
	uint32_t seed = 0;
	style houses = style::northern;
	ground soil = ground::fields;
	faith belief = faith::church;
	bool coast = false;
	float sea = 0.f; // where the sea lies: radians clockwise from north
	bool river = false;
	bool wide_river = false;
};

struct picture {
	std::vector<uint8_t> rgba; // 4 channels, first row is north
	int32_t size = 0;
};

struct town {
	std::vector<char> file; // what a .city file holds
	picture land, built, mask, far_land;
};

town make(site const& s);

// Generated towns use the "year" of the town file as a scale of size:
// every building carries the number of townspeople it takes before it is built.
float year_of(float people);

} // namespace city_gen
