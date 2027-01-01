// Checks invented towns without starting the game, and can write one to disk to look at.
//   city_gen_test check <first seed> <how many>
//   city_gen_test write <folder> <seed> <style 0-6> <ground 0-6> <faith 0-4> <coast 0/1> <river 0-2> [sea in degrees]
// Build: c++ -std=c++20 -O2 -I src/city tools/city_gen/city_gen_test.cpp src/city/city_gen.cpp
// The pictures are written as raw RGBA, first row north.
#include "city_gen.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>

using namespace city_gen;

namespace {

struct report {
	std::string wrong;
	size_t houses = 0; // corners of buildings
	size_t trees = 0;
	size_t standing_small = 0; // triangles standing with 2,000 and 150,000 townspeople
	size_t standing_big = 0;
};

// The same tests as renderer::load in city_gl.cpp, and then some that the graphics card can't report
report inspect(town const& t) {
	report r;
	auto const& f = t.file;
	auto fail = [&](char const* what) { if(r.wrong.empty()) r.wrong = what; };
	uint32_t head[3], len[7];
	if(f.size() < 16 || std::memcmp(f.data(), "CITY", 4) != 0) {
		fail("not a town file");
		return r;
	}
	std::memcpy(head, f.data() + 4, 12);
	if(head[0] != 1 || head[1] > 4096 || head[1] == 0 || head[2] != 7) {
		fail("bad header");
		return r;
	}
	struct part { float x, z; uint32_t first, count, base; };
	std::vector<part> parts(head[1]);
	size_t at = 16;
	std::memcpy(parts.data(), f.data() + at, parts.size() * sizeof(part));
	at += parts.size() * sizeof(part);
	std::memcpy(len, f.data() + at, 28);
	at += 28;
	size_t start[7];
	for(int i = 0; i < 7; ++i) {
		start[i] = at;
		at += len[i];
	}
	if(at != f.size()) {
		fail("lengths don't add up to the file");
		return r;
	}
	if(len[0] % 28 || len[1] % 12 || len[2] % 14 || len[3] % 6 || len[4] % 12)
		fail("a block has a broken element");
	size_t corners = len[0] / 28;
	r.houses = corners;
	r.trees = len[2] / 14;
	std::vector<int16_t> v(len[0] / 2);
	std::memcpy(v.data(), f.data() + start[0], len[0]);
	std::vector<uint32_t> ix(len[1] / 4), earth(len[4] / 4);
	std::memcpy(ix.data(), f.data() + start[1], len[1]);
	std::memcpy(earth.data(), f.data() + start[4], len[4]);
	float small = year_of(2000.f), big = year_of(150000.f);
	for(size_t p = 0; p < parts.size(); ++p) {
		size_t end = p + 1 < parts.size() ? parts[p + 1].base : corners;
		if(size_t(parts[p].first) + parts[p].count > ix.size()) {
			fail("a part reaches past the indices");
			return r;
		}
		for(uint32_t k = 0; k < parts[p].count; ++k) {
			size_t c = size_t(parts[p].base) + ix[parts[p].first + k];
			if(c >= end) {
				fail("an index points outside its part");
				return r;
			}
			int16_t const* q = &v[c * 14];
			if(std::abs(int(q[0])) >= 32760 || std::abs(int(q[2])) >= 32760)
				fail("a building sticks out of its square");
			if(q[1] < 0)
				fail("a building goes underground");
			if(q[4] >= q[5])
				fail("a building is torn down before it is built");
			if(k % 3 == 0) {
				r.standing_small += float(q[4]) <= small && float(q[5]) > small && q[6] != 2;
				r.standing_big += float(q[4]) <= big && float(q[5]) > big && q[6] != 2;
			}
		}
	}
	for(auto i : earth)
		if(i >= len[3] / 6)
			fail("an earthwork index is out of range");
	for(auto const* p : {&t.land, &t.built, &t.mask, &t.far_land})
		if(p->size <= 0 || p->rgba.size() != size_t(p->size) * size_t(p->size) * 4)
			fail("a picture has the wrong size");
	return r;
}

site any_site(uint32_t seed) {
	site s;
	s.seed = seed;
	s.houses = style(seed % 7);
	s.soil = ground(seed / 7 % 7);
	s.belief = faith(seed / 3 % 5);
	s.coast = seed % 2 == 0;
	s.sea = float(seed % 63) * .1f;
	s.river = seed % 3 != 0;
	s.wide_river = seed % 3 == 1;
	return s;
}

} // namespace

int main(int argc, char** argv) {
	if(argc >= 4 && std::strcmp(argv[1], "check") == 0) {
		auto first = uint32_t(std::atoi(argv[2])), n = uint32_t(std::atoi(argv[3]));
		size_t bad = 0, biggest = 0, fewest = size_t(-1);
		double slowest = 0., total = 0.;
		for(uint32_t i = first; i < first + n; ++i) {
			auto a = std::chrono::steady_clock::now();
			town t = make(any_site(i));
			double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
			report r = inspect(t);
			if(r.wrong.empty() && r.standing_small * 2 > r.standing_big)
				r.wrong = "the town hardly grows";
			if(r.wrong.empty() && r.standing_small < 200)
				r.wrong = "a small town is empty";
			if(r.wrong.empty() && i % 10 == 0) { // the same place must give the same town
				town u = make(any_site(i));
				if(u.file != t.file || u.land.rgba != t.land.rgba || u.built.rgba != t.built.rgba || u.mask.rgba != t.mask.rgba || u.far_land.rgba != t.far_land.rgba)
					r.wrong = "not the same town twice";
			}
			if(!r.wrong.empty()) {
				++bad;
				std::printf("seed %u: %s (small %zu, big %zu)\n", i, r.wrong.c_str(), r.standing_small, r.standing_big);
			}
			slowest = std::max(slowest, ms);
			total += ms;
			biggest = std::max(biggest, t.file.size());
			fewest = std::min(fewest, r.standing_big);
		}
		std::printf("%u towns, %zu bad, average %.0f ms, slowest %.0f ms, biggest file %.1f MB, fewest triangles at 150,000 people %zu\n", n, bad, total / n, slowest, double(biggest) / 1e6, fewest);
		return bad ? 1 : 0;
	}
	if(argc >= 9 && std::strcmp(argv[1], "write") == 0) {
		auto arg = [&](int i) { return std::atoi(argv[i]); };
		site s;
		s.seed = uint32_t(arg(3));
		s.houses = style(arg(4));
		s.soil = ground(arg(5));
		s.belief = faith(arg(6));
		s.coast = arg(7) != 0;
		s.river = arg(8) != 0;
		s.wide_river = arg(8) > 1;
		s.sea = argc > 9 ? float(arg(9)) * .0174533f : 0.f;
		town t = make(s);
		std::string base = std::string(argv[2]) + "/" + argv[3];
		auto save = [&](std::string const& name, void const* data, size_t n) {
			std::ofstream(name, std::ios::binary).write(static_cast<char const*>(data), std::streamsize(n));
		};
		save(base + ".city", t.file.data(), t.file.size());
		save(base + "_land.raw", t.land.rgba.data(), t.land.rgba.size());
		save(base + "_town.raw", t.built.rgba.data(), t.built.rgba.size());
		save(base + "_mask.raw", t.mask.rgba.data(), t.mask.rgba.size());
		save(base + "_far.raw", t.far_land.rgba.data(), t.far_land.rgba.size());
		report r = inspect(t);
		std::printf("%s: %s, %zu corners, %zu trees, %.1f MB\n", base.c_str(), r.wrong.empty() ? "ok" : r.wrong.c_str(), r.houses, r.trees, double(t.file.size()) / 1e6);
		return r.wrong.empty() ? 0 : 1;
	}
	std::puts("city_gen_test check <first seed> <how many>\ncity_gen_test write <folder> <seed> <style> <ground> <faith> <coast> <river> [sea]");
	return 2;
}
