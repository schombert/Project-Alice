// Reads places files the way the game does, without starting it, and writes out what it found.
//   city_places_test <file>...
// Build: c++ -std=c++20 -O2 -I src/city tools/city_places/city_places_test.cpp src/city/city_places.cpp
// Needs the headers of GLEW and GLM, but links with neither.
#include "city_life.hpp"
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace city_view;

int main(int argc, char** argv) {
	int bad = 0;
	// files that must be turned down
	for(auto text : {"", "works 1 2 3", "people 1 1800\nworks 1 2", "people 1 1800\nworks 1 2 x", "people 1 1800\nworks 1 2 3f", "people 1 1800\nquay 1 2 nan", "people 1 1800\nrail 1 2", "people 1 1800\nrail 1 2 1 2", "people 1 1800\nlane 1 2 3",
		"people 1 1800\nlane 1 2 3 4\nlane 1 2 3 4", "people 2 1800\npeople 1 1801", "people 1 1800\nmills 1", "people 1 1800\nwall_top", "people 1 1800\nharbour 1 2 3", "people 1 1800\nname 1 2 3 0 always", "people 1 1800\nname 1 2 3 0 sometimes Tower", "people 1 1800\nname 1 2 3 Tower Hill Gate"}) {
		layout l;
		std::string wrong;
		if(read_places(text, l, wrong)) {
			std::printf("should have been turned down: %s\n", text);
			++bad;
		}
	}
	{ // Windows line endings, remarks, and no newline at the end
		layout l;
		std::string wrong;
		if(!read_places("\xEF\xBB\xBF# a town\r\n\r\npeople 1000 1800 # first\r\npeople 3000 1900\r\n\tfire 1 -2.5 0\r\nname 1 2 3 1850 with_walls The Old  Gate \r\nmills no", l, wrong) || l.mills || l.fires.size() != 1 || l.fires[0].y != -2.5f || l.names.size() != 1 || l.names[0].text != "The Old  Gate" || l.names[0].from != 1850.f || l.names[0].walls != name_tag::when::with_walls || year_of(l.growth, 2000.f) != 1850.f || year_of(l.growth, 1.f) != 1800.f || year_of(l.growth, 9999.f) != 1900.f) {
			std::printf("a good file was read wrongly: %s\n", wrong.c_str());
			++bad;
		}
	}
	for(int i = 1; i < argc; ++i) {
		std::ifstream f(argv[i], std::ios::binary);
		std::string text{std::istreambuf_iterator<char>(f), {}}, wrong;
		layout l;
		if(!f || !read_places(text, l, wrong)) {
			std::printf("%s: %s\n", argv[i], f ? wrong.c_str() : "could not be opened");
			++bad;
			continue;
		}
		std::printf("== %s\nwall_top %.9g ramparts %d mills %d sprawling %d\n", argv[i], l.wall_top, l.ramparts, l.mills, l.sprawling);
		auto spots = [](char const* name, std::vector<spot> const& list) {
			std::printf("%s", name);
			for(auto const& s : list)
				std::printf(" %.9g %.9g %.9g", s.x, s.y, s.turn);
			std::printf("\n");
		};
		auto points = [](char const* name, std::vector<glm::vec2> const& list) {
			std::printf("%s", name);
			for(auto const& p : list)
				std::printf(" %.9g %.9g", p.x, p.y);
			std::printf("\n");
		};
		points("people", l.growth);
		spots("works", l.works);
		spots("yards", l.yards);
		spots("quay", l.quay);
		spots("cranes", l.cranes);
		spots("navy", l.navy);
		spots("anchorage", l.anchorage);
		spots("blockade", l.blockade);
		spots("bastions", l.bastions);
		spots("outworks", l.outworks);
		spots("fires", l.fires);
		spots("friends", l.friends);
		spots("foes", l.foes);
		for(auto const& r : l.rails)
			points("rails", r);
		points("lane", l.lane);
		for(auto const& t : l.names)
			std::printf("name %.9g %.9g %.9g %.9g %d [%s]\n", t.x, t.y, t.z, t.from, int(t.walls), t.text.c_str());
	}
	std::printf("%s\n", bad ? "FAILED" : "all good");
	return bad ? 1 : 0;
}
