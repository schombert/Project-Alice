#include "city_gen.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iterator>
#include <thread>

namespace city_gen {

namespace {

constexpr float pi = 3.14159265f;
constexpr float half_size = 3400.f;     // the detailed ground, as the renderer expects it
constexpr float far_half = 10000.f;     // the coarse ground around it
constexpr float town_radius = 2400.f;   // nothing is built further out than this
constexpr float people_per_km2 = 12000.f;
constexpr int16_t always = 1700, never = 9999;
constexpr int16_t last_year = 1985;     // the ground shader ignores years from 1990 on

// ---------- chance ----------

uint32_t scramble(uint32_t h) {
	h ^= h >> 16;
	h *= 0x7feb352du;
	h ^= h >> 15;
	h *= 0x846ca68bu;
	h ^= h >> 16;
	return h;
}

struct dice { // the standard distributions differ between compilers, this doesn't
	uint32_t s;
	explicit dice(uint32_t seed) : s(scramble(seed + 0x9e3779b9u)) { }
	uint32_t next() {
		s += 0x9e3779b9u;
		return scramble(s);
	}
	float unit() {
		return float(next() >> 8) / 16777216.f;
	}
	float in(float a, float b) {
		return a + (b - a) * unit();
	}
	bool chance(float p) {
		return unit() < p;
	}
	int32_t pick(int32_t n) {
		return int32_t(next() % uint32_t(n));
	}
};

float cell_value(int32_t x, int32_t y, uint32_t seed) {
	return float(scramble(uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u ^ seed) >> 8) / 16777216.f;
}

float mix(float a, float b, float k) {
	return a + (b - a) * k;
}

float ramp(float a, float b, float v) {
	float t = std::clamp((v - a) / (b - a), 0.f, 1.f);
	return t * t * (3.f - 2.f * t);
}

float noise(float x, float y, uint32_t seed) { // -1 to 1
	float fx = std::floor(x), fy = std::floor(y);
	int32_t ix = int32_t(fx), iy = int32_t(fy);
	float u = x - fx, v = y - fy;
	u = u * u * (3.f - 2.f * u);
	v = v * v * (3.f - 2.f * v);
	float low = mix(cell_value(ix, iy, seed), cell_value(ix + 1, iy, seed), u);
	float high = mix(cell_value(ix, iy + 1, seed), cell_value(ix + 1, iy + 1, seed), u);
	return mix(low, high, v) * 2.f - 1.f;
}

// ---------- shapes ----------

struct vec { // metres, x east and y north
	float x = 0.f, y = 0.f;
};
vec operator+(vec a, vec b) { return {a.x + b.x, a.y + b.y}; }
vec operator-(vec a, vec b) { return {a.x - b.x, a.y - b.y}; }
vec operator*(vec a, float k) { return {a.x * k, a.y * k}; }
float dot(vec a, vec b) { return a.x * b.x + a.y * b.y; }
float cross(vec a, vec b) { return a.x * b.y - a.y * b.x; }
float length(vec a) { return std::sqrt(dot(a, a)); }
vec left_of(vec a) { return {-a.y, a.x}; }
vec unit(vec a) { return a * (1.f / std::max(1e-6f, length(a))); }
vec between(vec a, vec b, float k) { return a + (b - a) * k; }
vec turned(vec a, float angle) {
	float c = std::cos(angle), s = std::sin(angle);
	return {a.x * c - a.y * s, a.x * s + a.y * c};
}

float to_segment(vec p, vec a, vec b) {
	vec d = b - a;
	float k = std::clamp(dot(p - a, d) / std::max(1e-6f, dot(d, d)), 0.f, 1.f);
	return length(p - (a + d * k));
}

struct corner {
	vec p;
	float half = 0.f; // half the width of the street along the edge that starts here
};
using shape = std::vector<corner>; // convex, counter-clockwise

float area_of(shape const& s) {
	float a = 0.f;
	for(size_t i = 0; i < s.size(); ++i)
		a += cross(s[i].p, s[(i + 1) % s.size()].p);
	return a * .5f;
}

vec middle_of(shape const& s) {
	vec m;
	for(auto const& c : s)
		m = m + c.p;
	return m * (1.f / float(std::max<size_t>(1, s.size())));
}

// Keeps the part where dot(p, n) >= d. The fresh edge gets a street of the given half width.
shape clip(shape const& s, vec n, float d, float half) {
	shape r;
	for(size_t i = 0; i < s.size(); ++i) {
		auto const& a = s[i];
		auto const& b = s[(i + 1) % s.size()];
		float da = dot(a.p, n) - d, db = dot(b.p, n) - d;
		if(da >= 0.f)
			r.push_back(a);
		if((da >= 0.f) != (db >= 0.f))
			r.push_back(corner{between(a.p, b.p, da / (da - db)), da >= 0.f ? half : a.half});
	}
	return r;
}

shape without_streets(shape const& s) {
	shape r = s;
	for(size_t i = 0; i < s.size() && r.size() > 2; ++i) {
		vec n = left_of(unit(s[(i + 1) % s.size()].p - s[i].p));
		r = clip(r, n, dot(s[i].p, n) + s[i].half, 0.f);
	}
	// edges too short to hold anything only make trouble later
	shape t;
	for(size_t i = 0; i < r.size(); ++i)
		if(length(r[(i + 1) % r.size()].p - r[i].p) > .5f)
			t.push_back(r[i]);
	return t;
}

// ---------- colours ----------

struct rgb {
	uint8_t r = 0, g = 0, b = 0;
};

constexpr rgb hex(uint32_t v) {
	return rgb{uint8_t((v >> 16) & 255), uint8_t((v >> 8) & 255), uint8_t(v & 255)};
}

rgb blend(rgb a, rgb b, float k) {
	auto f = [k](uint8_t u, uint8_t v) { return uint8_t(std::clamp(mix(float(u), float(v), k) + .5f, 0.f, 255.f)); };
	return rgb{f(a.r, b.r), f(a.g, b.g), f(a.b, b.b)};
}

rgb scaled(rgb a, float k) {
	auto f = [k](uint8_t u) { return uint8_t(std::clamp(float(u) * k + .5f, 0.f, 255.f)); };
	return rgb{f(a.r), f(a.g), f(a.b)};
}

// the vertex colours of a town file are linear
rgb linear(rgb a) {
	auto f = [](uint8_t u) {
		float x = float(u) / 255.f;
		return uint8_t(255.f * (x < .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f)) + .5f);
	};
	return rgb{f(a.r), f(a.g), f(a.b)};
}

struct look_of { // how people build here
	std::array<rgb, 6> wall;
	std::array<rgb, 4> roof;
	rgb paving, street;
	bool flat;        // flat roofs
	bool grid;        // a planned chequerboard rather than roads meeting at a market
	bool stone_walls; // a stone wall with towers rather than ramparts and a moat
	float apart;      // chance that a house stands alone in its yard
	float pitch;      // height of the roof against the depth of the house
	float crooked;    // how far streets stray from the straight line
};

look_of look_for(style s) {
	switch(s) {
	case style::southern:
		return {{hex(0xe6d3ac), hex(0xdcbd8c), hex(0xd9a77c), hex(0xefe4cb), hex(0xcfa882), hex(0xe2c79d)}, {hex(0xb9684c), hex(0xc27a58), hex(0xa65a43), hex(0xc98563)}, hex(0xd3c19c), hex(0xb7a482), false, false, false, .08f, .26f, .16f};
	case style::arab:
		return {{hex(0xd9be92), hex(0xe3cda4), hex(0xcbab7c), hex(0xeee3cc), hex(0xd2b48a), hex(0xc39f72)}, {hex(0xcdb389), hex(0xbfa377), hex(0xd8c29b), hex(0xb89a70)}, hex(0xcfb78c), hex(0xc0a679), true, false, true, .05f, 0.f, .3f};
	case style::east_asian:
		return {{hex(0xcfc6b4), hex(0xb8a88e), hex(0x8a6a4c), hex(0xddd5c4), hex(0xa2533f), hex(0xc4b59a)}, {hex(0x5f625f), hex(0x6b6e69), hex(0x555856), hex(0x74736a)}, hex(0xc8b894), hex(0xb09c7a), false, true, true, .2f, .42f, .03f};
	case style::indian:
		return {{hex(0xe0c79a), hex(0xd6a878), hex(0xc98a66), hex(0xeadfc6), hex(0xd8b98c), hex(0xb9795a)}, {hex(0xc4a57a), hex(0xb08a62), hex(0xa8644a), hex(0xd0b68c)}, hex(0xcbb088), hex(0xb5986e), true, false, true, .15f, 0.f, .26f};
	case style::african:
		return {{hex(0xc09a6c), hex(0xad8257), hex(0xcfae80), hex(0xb58d62), hex(0xd8c19a), hex(0xa57850)}, {hex(0x97825a), hex(0x8b774f), hex(0xa38d63), hex(0x8a7048)}, hex(0xc6a67a), hex(0xb08d62), false, false, true, .85f, .5f, .3f};
	case style::new_world:
		return {{hex(0xe4dcc8), hex(0x9a5a48), hex(0xcdbf9f), hex(0x8c5443), hex(0xd8cfba), hex(0xa9b09a)}, {hex(0x6b6764), hex(0x7d6a58), hex(0x62605f), hex(0x8b6a52)}, hex(0xcdbf9e), hex(0xb0a181), false, true, false, .5f, .4f, .01f};
	case style::northern:
	default:
		return {{hex(0xd9b069), hex(0xe3cb98), hex(0xc98b66), hex(0xd9cfb8), hex(0x96594a), hex(0xa26c53)}, {hex(0xb9684c), hex(0xa65a43), hex(0x62605f), hex(0xad6650)}, hex(0xcfc0a0), hex(0xada086), false, false, false, .1f, .45f, .12f};
	}
}

struct soil_of {
	std::array<rgb, 5> field;
	rgb wild_low, wild_high;
	float tilled; // share of the land that is farmed
	float trees;  // chance of a tree on wild land
};

soil_of soil_for(ground g) {
	switch(g) {
	case ground::forest:
		return {{hex(0x86994f), hex(0xb9b065), hex(0x98a657), hex(0x7b8f49), hex(0xa89a5c)}, hex(0x53703a), hex(0x748f4b), .42f, .95f};
	case ground::dry:
		return {{hex(0xc4ab66), hex(0xb0a35c), hex(0xcdb678), hex(0xa39a56), hex(0xb99a62)}, hex(0xab9c5c), hex(0xc2b072), .5f, .14f};
	case ground::desert:
		return {{hex(0xa9a25f), hex(0xbfa96c), hex(0x98995a), hex(0xc9b078), hex(0xb5a468)}, hex(0xcfae78), hex(0xe0c592), .1f, .03f};
	case ground::arctic:
		return {{hex(0xd6d8d0), hex(0xc9ccc2), hex(0xe2e3dc), hex(0xbfc3b6), hex(0xd0d0c4)}, hex(0xcfd2c8), hex(0xeaebe5), .2f, .4f};
	case ground::jungle:
		return {{hex(0x7f9a48), hex(0x93a652), hex(0x6d8b40), hex(0xa6a658), hex(0x86a04a)}, hex(0x3f6230), hex(0x5d7f3c), .34f, 1.f};
	case ground::marsh:
		return {{hex(0x8c9a58), hex(0x9ba463), hex(0x7f8f50), hex(0xa9a569), hex(0x889656)}, hex(0x6d7f4a), hex(0x8b9a5c), .4f, .3f};
	case ground::fields:
	default:
		return {{hex(0xc8b36a), hex(0x93a557), hex(0xb7a061), hex(0x7f9650), hex(0xd1bf7e)}, hex(0x7f9650), hex(0xa0b163), .82f, .3f};
	}
}

constexpr rgb deep = hex(0x46686c), shallow = hex(0x54828a);

// ---------- growth ----------

constexpr float smallest = 800.f, largest = 1500000.f;

float year_at(float reach) { // the town needs this many people before it gets this far out
	return year_of(people_per_km2 * pi * reach * reach / 1000000.f);
}

int16_t as_year(float y) {
	return int16_t(std::clamp(y, 1740.f, float(last_year)));
}

// ---------- the town file ----------

struct vertex {
	int16_t at[4];
	int16_t life[4];
	int8_t normal[4];
	uint8_t colour[4];
	uint8_t info[4];
};
static_assert(sizeof(vertex) == 28);

struct life_span {
	int16_t from = always, to = never, when = 0; // when: 1 only without city walls, 2 only with them
};

struct windows {
	float storey = 0.f;  // metres, 0 = a blank wall
	int32_t kind = 0;    // 1 houses, 2 works
	uint32_t seed = 0;
	float top = 0.f;
};

struct point {
	vec p;
	float z = 0.f;
};

struct heap { // everything inside one square kilometre
	vec middle;
	std::vector<vertex> v;
	std::vector<uint32_t> ix;
	life_span life;

	void push(point const& q, float nx, float ny, float nz, rgb c, std::array<uint8_t, 4> const& f) {
		auto at = [](float m) { return int16_t(std::clamp(std::round(m * 20.f), -32760.f, 32760.f)); };
		auto dir = [](float m) { return int8_t(std::clamp(m * 127.f, -127.f, 127.f)); };
		v.push_back(vertex{{at(q.p.x - middle.x), at(q.z), at(middle.y - q.p.y), 0}, {life.from, life.to, life.when, 0}, {dir(nx), dir(nz), dir(-ny), 0}, {c.r, c.g, c.b, 255}, {f[0], f[1], f[2], f[3]}});
	}
	void quad(point const& a, point const& b, point const& c, point const& d, rgb colour, windows const& w = {}) {
		float ux = b.p.x - a.p.x, uy = b.p.y - a.p.y, uz = b.z - a.z, vx = d.p.x - a.p.x, vy = d.p.y - a.p.y, vz = d.z - a.z;
		float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, l = 1.f / std::max(1e-6f, std::sqrt(nx * nx + ny * ny + nz * nz));
		std::array<uint8_t, 4> f{uint8_t(std::clamp(w.storey * 10.f, 0.f, 255.f)), uint8_t(w.kind), uint8_t(w.seed & 255), uint8_t(std::clamp(w.top * 2.f, 0.f, 255.f))};
		auto s = uint32_t(v.size());
		rgb lc = linear(colour);
		for(auto const* q : {&a, &b, &c, &d})
			push(*q, nx * l, ny * l, nz * l, lc, f);
		for(uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
			ix.push_back(s + i);
	}
	void sides(std::vector<vec> const& low, float z0, std::vector<vec> const& high, float z1, rgb colour, windows const& w = {}) {
		for(size_t i = 0, n = low.size(); i < n; ++i) {
			size_t j = (i + 1) % n;
			quad({low[i], z0}, {low[j], z0}, {high[j], z1}, {high[i], z1}, colour, w);
		}
	}
	void lid(std::vector<vec> const& r, float z, rgb colour) { // convex only
		auto s = uint32_t(v.size());
		rgb lc = linear(colour);
		for(auto p : r)
			push({p, z}, 0.f, 0.f, 1.f, lc, {0, 0, 0, 0});
		for(uint32_t i = 2; i < uint32_t(r.size()); ++i)
			for(uint32_t k : {0u, i - 1, i})
				ix.push_back(s + k);
	}
	void box(std::vector<vec> const& r, float z0, float z1, rgb wall, rgb roof, windows const& w = {}) {
		sides(r, z0, r, z1, wall, w);
		lid(r, z1, roof);
	}
	// four corners, the ridge runs along the first edge
	void gable(std::array<vec, 4> const& r, float eave, float rise, rgb wall, rgb roof, windows const& w) {
		sides({r[0], r[1], r[2], r[3]}, 0.f, {r[0], r[1], r[2], r[3]}, eave, wall, w);
		point p{between(r[1], r[2], .5f), eave + rise}, q{between(r[3], r[0], .5f), eave + rise};
		quad({r[0], eave}, {r[1], eave}, p, q, roof);
		quad({r[2], eave}, {r[3], eave}, q, p, roof);
		quad({r[1], eave}, {r[2], eave}, p, p, wall);
		quad({r[3], eave}, {r[0], eave}, q, q, wall);
	}
};

std::vector<vec> circle(vec c, float r, int32_t n, float turn = 0.f) {
	std::vector<vec> o;
	for(int32_t i = 0; i < n; ++i) {
		float a = turn + float(i) / float(n) * 2.f * pi;
		o.push_back(c + vec{std::cos(a), std::sin(a)} * r);
	}
	return o;
}

struct frame { // a place to build, turned to face its street
	vec at;
	float turn = 0.f;
	vec operator()(float u, float v) const {
		return at + turned({u, v}, turn);
	}
	std::array<vec, 4> plot(float u0, float v0, float u1, float v1) const {
		return {(*this)(u0, v0), (*this)(u1, v0), (*this)(u1, v1), (*this)(u0, v1)};
	}
};

std::vector<vec> ring(std::array<vec, 4> const& a) {
	return {a.begin(), a.end()};
}

void dome(heap& h, vec c, float r, float z, rgb colour) {
	float r0 = r, z0 = z;
	for(int32_t i = 1; i <= 5; ++i) {
		float a = float(i) / 5.f * 1.5f, r1 = r * std::cos(a), z1 = z + r * 1.1f * std::sin(a);
		h.sides(circle(c, r0, 14), z0, circle(c, r1, 14), z1, colour);
		r0 = r1;
		z0 = z1;
	}
	h.sides(circle(c, .25f, 5), z0 - .2f, circle(c, .08f, 5), z0 + r * .35f, hex(0xd9a93a));
}

void holy_place(heap& h, faith kind, frame const& f, float size, rgb wall, rgb roof, uint32_t seed) {
	auto m = [&](float v) { return v * size; };
	switch(kind) {
	case faith::church: {
		h.gable(f.plot(m(-14.f), m(-6.5f), m(18.f), m(6.5f)), m(11.f), m(7.f), wall, roof, {m(9.f), 1, seed, m(10.f)});
		h.gable(f.plot(m(6.f), m(-11.f), m(13.f), m(11.f)), m(8.f), m(4.f), wall, roof, {m(7.f), 1, seed + 1, m(7.f)});
		auto t = ring(f.plot(m(-22.f), m(-4.f), m(-14.f), m(4.f)));
		h.sides(t, 0.f, t, m(27.f), wall, {m(8.f), 1, seed + 2, m(26.f)});
		h.sides(ring(f.plot(m(-22.6f), m(-4.6f), m(-13.4f), m(4.6f))), m(27.f), circle(f(m(-18.f), 0.f), .1f, 4, f.turn + pi * 1.25f), m(50.f), hex(0x5f6f66));
		break;
	}
	case faith::mosque: {
		rgb pale = blend(wall, hex(0xf2ead8), .6f);
		h.box(ring(f.plot(m(-15.f), m(-15.f), m(15.f), m(15.f))), 0.f, m(10.f), pale, scaled(pale, .93f), {m(5.f), 1, seed, m(9.f)});
		h.box(circle(f(0.f, 0.f), m(10.5f), 14), m(10.f), m(13.5f), pale, pale);
		dome(h, f(0.f, 0.f), m(10.f), m(13.5f), hex(0x8fa79a));
		for(float u : {-15.f, 15.f}) {
			vec c = f(m(u), m(-15.f));
			h.sides(circle(c, m(1.7f), 8), 0.f, circle(c, m(1.3f), 8), m(30.f), pale);
			h.box(circle(c, m(2.3f), 8), m(30.f), m(31.2f), pale, pale);
			h.sides(circle(c, m(1.2f), 8), m(31.2f), circle(c, .1f, 8), m(40.f), hex(0x6f8a80));
		}
		break;
	}
	case faith::temple: { // a stepped tower over the shrine, a hall in front of it
		rgb stone = blend(wall, hex(0xc9a06c), .5f);
		float z = m(6.f), r = 9.f;
		h.box(ring(f.plot(m(-11.f), m(-11.f), m(26.f), m(11.f))), 0.f, m(2.f), scaled(stone, .85f), scaled(stone, .95f));
		h.box(ring(f.plot(m(10.f), m(-7.f), m(23.f), m(7.f))), m(2.f), m(8.f), stone, scaled(stone, .9f));
		h.sides(ring(f.plot(m(-r), m(-r), m(r), m(r))), m(2.f), ring(f.plot(m(-r), m(-r), m(r), m(r))), z, stone);
		for(int32_t i = 0; i < 7; ++i) {
			float r1 = r * .83f, z1 = z + m(4.2f - float(i) * .28f);
			h.sides(ring(f.plot(m(-r), m(-r), m(r), m(r))), z, ring(f.plot(m(-r1), m(-r1), m(r1), m(r1))), z1, scaled(stone, i % 2 ? .86f : 1.f));
			r = r1;
			z = z1;
		}
		h.sides(circle(f(0.f, 0.f), m(r), 8), z, circle(f(0.f, 0.f), .1f, 8), z + m(3.f), hex(0xd9a93a));
		break;
	}
	case faith::pagoda: {
		rgb red = hex(0x9a4636), tile = hex(0x565a57);
		h.box(ring(f.plot(m(-13.f), m(-13.f), m(13.f), m(13.f))), 0.f, m(1.5f), hex(0xb9b09c), hex(0xc4bba6));
		float z = m(1.5f);
		for(int32_t i = 0; i < 5; ++i) {
			float r = 7.5f - float(i) * 1.05f, e = r + 2.6f;
			auto wallring = ring(f.plot(m(-r), m(-r), m(r), m(r)));
			h.sides(wallring, z, wallring, z + m(4.2f), red);
			h.sides(ring(f.plot(m(-e), m(-e), m(e), m(e))), z + m(3.7f), ring(f.plot(m(-r * .8f), m(-r * .8f), m(r * .8f), m(r * .8f))), z + m(5.4f), tile);
			z += m(5.2f);
		}
		h.sides(circle(f(0.f, 0.f), m(.5f), 6), z, circle(f(0.f, 0.f), .08f, 6), z + m(7.f), hex(0xd9a93a));
		break;
	}
	case faith::none:
	default: // the hall where people meet
		h.gable(f.plot(m(-13.f), m(-6.f), m(13.f), m(6.f)), m(4.5f), m(6.f), wall, roof, {});
		break;
	}
}

// ---------- pictures ----------

struct canvas {
	int32_t n;
	float half;
	std::vector<uint8_t>& px;

	canvas(picture& p, int32_t size, float half_width) : n(size), half(half_width), px(p.rgba) {
		p.size = size;
		p.rgba.assign(size_t(size) * size_t(size) * 4, 255);
	}
	vec where(int32_t x, int32_t y) const {
		float s = 2.f * half / float(n);
		return {(float(x) + .5f) * s - half, half - (float(y) + .5f) * s};
	}
	uint8_t* at(int32_t x, int32_t y) {
		return &px[(size_t(y) * size_t(n) + size_t(x)) * 4];
	}
	void set(int32_t x, int32_t y, rgb c) {
		auto* p = at(x, y);
		p[0] = c.r;
		p[1] = c.g;
		p[2] = c.b;
	}
	rgb get(int32_t x, int32_t y) {
		auto* p = at(x, y);
		return {p[0], p[1], p[2]};
	}
	template<typename F>
	void box(vec lo, vec hi, F&& f) { // every pixel in a box, in metres
		float s = float(n) / (2.f * half);
		int32_t x0 = std::max(0, int32_t((lo.x + half) * s) - 1), x1 = std::min(n - 1, int32_t((hi.x + half) * s) + 1);
		int32_t y0 = std::max(0, int32_t((half - hi.y) * s) - 1), y1 = std::min(n - 1, int32_t((half - lo.y) * s) + 1);
		for(int32_t y = y0; y <= y1; ++y)
			for(int32_t x = x0; x <= x1; ++x)
				f(x, y, where(x, y));
	}
	template<typename F>
	void all(F const& f) { // every pixel, a band of rows for each thread
		auto hands = int32_t(std::clamp(std::thread::hardware_concurrency(), 1u, 8u));
		std::vector<std::thread> crew;
		for(int32_t k = 0; k < hands; ++k)
			crew.emplace_back([this, k, hands, &f]() {
				for(int32_t y = n * k / hands; y < n * (k + 1) / hands; ++y)
					for(int32_t x = 0; x < n; ++x)
						f(x, y, where(x, y));
			});
		for(auto& t : crew)
			t.join();
	}
	template<typename F>
	void stroke(vec a, vec b, float half_width, rgb c, F&& allowed) {
		float soft = 2.f * half / float(n);
		vec pad{half_width + soft, half_width + soft};
		box(vec{std::min(a.x, b.x), std::min(a.y, b.y)} - pad, vec{std::max(a.x, b.x), std::max(a.y, b.y)} + pad, [&](int32_t x, int32_t y, vec p) {
			float k = std::clamp((half_width - to_segment(p, a, b)) / soft + .5f, 0.f, 1.f);
			if(k > 0.f && allowed(p))
				set(x, y, blend(get(x, y), c, k));
		});
	}
	template<typename F>
	void fill(shape const& s, F&& f) {
		if(s.size() < 3)
			return;
		vec lo = s[0].p, hi = s[0].p;
		for(auto const& c : s) {
			lo = {std::min(lo.x, c.p.x), std::min(lo.y, c.p.y)};
			hi = {std::max(hi.x, c.p.x), std::max(hi.y, c.p.y)};
		}
		box(lo, hi, [&](int32_t x, int32_t y, vec p) {
			for(size_t i = 0; i < s.size(); ++i)
				if(cross(s[(i + 1) % s.size()].p - s[i].p, p - s[i].p) < 0.f)
					return;
			f(x, y, p);
		});
	}
};

// ---------- the town ----------

struct street {
	vec a, b;
	float half;
};

enum class use : uint8_t { houses, park, holy };

struct block {
	shape outline; // to the middle of the streets around it
	float year;
	use as;
};

struct builder {
	site const s;
	look_of const look;
	soil_of const soil;
	dice d;
	uint32_t const seed;

	vec sea_dir, along; // out to sea, and along the shore
	float shore = 0.f, river_at = 0.f, river_half = 0.f;
	float wall_radius = 0.f, wall_turn = 0.f;
	int32_t bastions = 0;
	shape square;
	std::vector<shape> cells;
	std::vector<std::vector<vec>> roads; // the ways out of town
	std::vector<street> streets;
	std::vector<block> blocks;
	std::vector<heap> heaps;
	std::vector<int16_t> trees, earth;
	std::vector<uint32_t> earth_ix;
	plan kept;

	explicit builder(site const& where) : s(where), look(look_for(where.houses)), soil(soil_for(where.soil)), d(where.seed), seed(scramble(where.seed ^ 0x51ed270bu)) { }

	// ----- lie of the land -----

	float to_sea(vec p) const { // metres of land left before the sea
		if(!s.coast)
			return 1e6f;
		float v = dot(p, along);
		float line = shore + 110.f * noise(v / 850.f, 3.f, seed) + 35.f * noise(v / 210.f, 7.f, seed) + 900.f * noise(v / 4200.f, 11.f, seed) * ramp(1200.f, 5000.f, std::abs(v));
		return line - dot(p, sea_dir);
	}
	float to_river(vec p) const {
		if(!s.river)
			return 1e6f;
		float u = dot(p, sea_dir);
		auto bed = [&](float q) { return river_at + 260.f * noise(q / 1300.f, 17.f, seed) + 60.f * noise(q / 380.f, 19.f, seed); };
		float slope = (bed(u + 20.f) - bed(u - 20.f)) / 40.f;
		return std::abs(dot(p, along) - bed(u)) / std::sqrt(1.f + slope * slope) - river_half * (1.f + .25f * noise(u / 500.f, 23.f, seed));
	}
	float to_water(vec p) const {
		return std::min(to_sea(p), to_river(p));
	}
	float to_road(vec p) const {
		float m = 1e6f;
		for(auto const& r : roads)
			for(size_t i = 1; i < r.size(); ++i)
				m = std::min(m, to_segment(p, r[i - 1], r[i]));
		return m;
	}
	float reach(vec p) const { // distance from the market as a builder feels it: short along the roads
		return length(p) * (1.f - .24f * std::exp(-to_road(p) / 170.f)) * (1.f + .16f * noise(p.x / 620.f, p.y / 620.f, seed + 5));
	}
	float wall_line(float angle) const {
		float t = angle / (2.f * pi) * float(bastions), f = t - std::floor(t), point = 1.f - std::abs(f * 2.f - 1.f);
		return wall_radius + (look.stone_walls ? 0.f : 34.f * ramp(.45f, 1.f, point));
	}
	float past_wall(vec p) const { // metres outside the wall, negative inside
		float a = std::atan2(p.y, p.x) - wall_turn;
		return length(p) - wall_line(a < 0.f ? a + 2.f * pi : a);
	}
	float glacis() const { // open ground kept in front of the wall
		return look.stone_walls ? 96.f : 122.f; // wide enough for outworks
	}
	bool under_wall(vec p, float room) const {
		float w = past_wall(p);
		return w > -18.f - room && w < glacis() + room;
	}

	void survey() {
		float a = s.coast ? s.sea : d.in(0.f, 2.f * pi);
		sea_dir = {std::sin(a), std::cos(a)};
		along = left_of(sea_dir);
		shore = d.in(240.f, 420.f);
		river_half = s.wide_river ? d.in(38.f, 62.f) : d.in(9.f, 15.f);
		river_at = (d.chance(.5f) ? 1.f : -1.f) * (river_half + d.in(150.f, 260.f));
		// the bed wanders, so move it until the market stays dry
		float here = 260.f * noise(0.f, 17.f, seed) + 60.f * noise(0.f, 19.f, seed);
		river_at -= here;
		wall_radius = d.in(430.f, 540.f);
		wall_turn = d.in(0.f, 1.f);
		bastions = d.pick(4) + 10;
	}

	// ----- streets -----

	void plan_rings() {
		static constexpr float radius[] = {48.f, 165.f, 330.f, 560.f, 880.f, 1300.f, 1820.f, town_radius};
		constexpr size_t rings = std::size(radius);
		size_t rays = size_t(d.pick(3)) + 8;
		float turn = d.in(0.f, 2.f * pi);
		std::vector<std::vector<vec>> node(rays, std::vector<vec>(rings));
		for(size_t i = 0; i < rays; ++i) {
			float bend = 0.f;
			for(size_t j = 0; j < rings; ++j) {
				bend += d.in(-.05f, .05f);
				float a = turn + (float(i) + bend) / float(rays) * 2.f * pi;
				node[i][j] = vec{std::cos(a), std::sin(a)} * (radius[j] * d.in(.95f, 1.05f));
			}
		}
		for(size_t i = 0; i < rays; ++i) {
			bool main = i % 2 == 0;
			float wide = main ? 8.f : 5.f;
			auto const &a = node[i], &b = node[(i + 1) % rays];
			bool next_main = (i + 1) % rays % 2 == 0;
			square.push_back({a[0], 0.f});
			for(size_t j = 1; j < rings; ++j) {
				cells.push_back({{a[j - 1], wide}, {a[j], j + 1 == rings ? 0.f : 5.5f}, {b[j], next_main ? 8.f : 5.f}, {b[j - 1], j == 1 ? 4.f : 5.5f}});
				if(!main)
					streets.push_back({a[j - 1], a[j], 4.5f});
				streets.push_back({a[j - 1], b[j - 1], 4.5f});
			}
			if(main) {
				auto road = a;
				road.push_back(a.back() * 4.8f);
				roads.push_back(road);
			}
		}
	}

	void plan_grid() {
		float turn = s.houses == style::east_asian ? d.in(-.06f, .06f) : d.in(-.6f, .6f);
		float pace = d.in(300.f, 380.f);
		std::vector<float> line;
		for(int32_t k = 7; k >= 0; --k)
			line.push_back(-48.f - float(k) * pace);
		for(int32_t k = 0; k < 8; ++k)
			line.push_back(48.f + float(k) * pace);
		auto at = [&](size_t i, size_t j) { return turned({line[i], line[j]}, turn); };
		auto wide = [](size_t k) { return k == 7 ? 8.f : 5.5f; }; // one line each way is the high street
		for(size_t i = 0; i + 1 < line.size(); ++i)
			for(size_t j = 0; j + 1 < line.size(); ++j) {
				shape c{{at(i, j), wide(j)}, {at(i + 1, j), wide(i + 1)}, {at(i + 1, j + 1), wide(j + 1)}, {at(i, j + 1), wide(i)}};
				if(length(middle_of(c)) > town_radius)
					continue;
				if(i == 7 && j == 7) {
					square = c;
					continue;
				}
				cells.push_back(c);
				for(size_t k = 0; k < 4; ++k)
					streets.push_back({c[k].p, c[(k + 1) % 4].p, 4.5f});
			}
		for(float sign : {-1.f, 1.f}) {
			roads.push_back({turned({sign * 48.f, -48.f}, turn), turned({sign * 11000.f, -48.f}, turn)});
			roads.push_back({turned({-48.f, sign * 48.f}, turn), turned({-48.f, sign * 11000.f}, turn)});
		}
	}

	void divide(shape const& c, int32_t depth) {
		if(c.size() < 3)
			return;
		vec m = middle_of(c);
		float out = reach(m), area = area_of(c);
		float want = mix(mix(2900.f, 5600.f, ramp(200.f, 900.f, out)), 10500.f, ramp(900.f, 2000.f, out)) * (look.apart > .4f ? 1.25f : 1.f);
		if(area < want * d.in(1.1f, 1.7f) || depth > 12) {
			settle(c, m, out, area);
			return;
		}
		vec dir{1.f, 0.f};
		float longest = 0.f;
		for(size_t i = 0; i < c.size(); ++i) {
			vec e = c[(i + 1) % c.size()].p - c[i].p;
			if(length(e) > longest) {
				longest = length(e);
				dir = unit(e);
			}
		}
		float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
		vec axis[2] = {dir, left_of(dir)};
		for(auto const& p : c)
			for(int32_t k = 0; k < 2; ++k) {
				lo[k] = std::min(lo[k], dot(p.p, axis[k]));
				hi[k] = std::max(hi[k], dot(p.p, axis[k]));
			}
		int32_t k = hi[0] - lo[0] > hi[1] - lo[1] ? 0 : 1;
		vec n = turned(axis[k], d.in(-look.crooked, look.crooked));
		float stray = look.grid ? 0.f : .1f;
		vec through = m + axis[k] * ((hi[k] - lo[k]) * d.in(-stray, stray));
		float half = out < 260.f ? 2.8f : 4.2f, at = dot(through, n);
		shape one = clip(c, n, at, half), two = clip(c, n * -1.f, -at, half);
		if(one.size() < 3 || two.size() < 3) {
			settle(c, m, out, area);
			return;
		}
		for(size_t i = 0; i < one.size(); ++i) { // the cut is where the next corner lies on the line too
			vec a = one[i].p, b = one[(i + 1) % one.size()].p;
			if(std::abs(dot(a, n) - at) < .01f && std::abs(dot(b, n) - at) < .01f)
				streets.push_back({a, b, half * .85f});
		}
		divide(one, depth + 1);
		divide(two, depth + 1);
	}

	void settle(shape const& c, vec m, float out, float area) {
		if(to_water(m) < 6.f || out > town_radius * .9f) // the edge of a grown town is ragged
			return;
		use as = use::houses;
		float roll = d.unit();
		if(out > 230.f && roll < .035f)
			as = use::park;
		else if(out > 330.f && roll < .052f && area > 2500.f)
			as = use::holy;
		blocks.push_back({c, year_at(out), as});
	}

	// ----- room for what the game builds -----

	vec shore_at(float v) const {
		vec p = along * v;
		return p + sea_dir * to_sea(p);
	}
	static place facing(vec p, vec dir) {
		return {p.x, p.y, std::atan2(dir.y, dir.x)};
	}
	void keep_clear(vec p, float room) {
		blocks.erase(std::remove_if(blocks.begin(), blocks.end(), [&](block const& b) {
			if(length(middle_of(b.outline) - p) < room)
				return true;
			return std::any_of(b.outline.begin(), b.outline.end(), [&](corner const& c) { return length(c.p - p) < room; });
		}), blocks.end());
	}

	void set_aside() {
		dice e(seed + 77); // its own dice, so the streets stay what they were
		auto inside = [](vec p, float edge) { return std::abs(p.x) < half_size - edge && std::abs(p.y) < half_size - edge; };
		auto heading = [](float a) { return vec{std::cos(a), std::sin(a)}; };

		// railways: the two driest ways out, well apart
		std::vector<vec> line;
		float taken = -100.f;
		for(int32_t k = 0; k < 2; ++k) {
			float best = -1e9f, angle = 0.f;
			for(int32_t i = 0; i < 48; ++i) {
				float a = float(i) / 48.f * 2.f * pi, score = e.in(0.f, 3.f);
				if(taken > -50.f && std::cos(a - taken) > .35f)
					continue;
				for(float r = 560.f; r < 9000.f; r *= 1.12f) {
					vec q = heading(a) * r;
					score -= to_sea(q) < 90.f ? 30.f : to_river(q) < 20.f ? 2.f : 0.f;
					score -= r < 2200.f && to_road(q) < 45.f ? 1.5f : 0.f;
				}
				if(score > best) {
					best = score;
					angle = a;
				}
			}
			if(best < -60.f) // nowhere to go by land
				break;
			taken = angle;
			vec out = heading(angle), side = left_of(out);
			float start = wall_radius + glacis() + 95.f, bend = e.in(-.1f, .1f);
			std::vector<place> track;
			for(float r : {start, start + 160.f, start + 420.f, start + 900.f, 2400.f, 3600.f, 5600.f, 9000.f}) {
				vec q = out * r + side * (bend * std::max(0.f, r - start - 160.f) * (1.f - r / 12000.f));
				track.push_back({q.x, q.y, angle});
			}
			for(size_t i = 1; i < track.size(); ++i) {
				vec a{track[i - 1].x, track[i - 1].y}, b{track[i].x, track[i].y};
				for(float t = 0.f; t < length(b - a); t += 22.f) {
					vec q = between(a, b, t / length(b - a));
					if(length(q) > town_radius * 1.2f)
						break;
					keep_clear(q, i == 1 ? 34.f : 15.f);
					line.push_back(q);
				}
			}
			kept.rails.push_back(track);
		}
		auto off_rails = [&](vec p, float room) { return std::all_of(line.begin(), line.end(), [&](vec q) { return length(p - q) > room; }); };

		// the harbour
		if(s.coast) {
			float from = s.river && std::abs(river_at) < 330.f ? river_half + 30.f : 0.f;
			for(int32_t i = 0; i < 18; ++i) {
				float v = (i % 2 ? -1.f : 1.f) * (from + 34.f + float(i / 2) * 62.f);
				vec q = shore_at(v), t = unit(shore_at(v + 12.f) - shore_at(v - 12.f));
				if(to_river(q) > 24.f)
					kept.quay.push_back(facing(q + sea_dir * 9.5f, t));
			}
			for(int32_t i = 0; i < 12; ++i)
				kept.navy.push_back(facing(shore_at(float(i % 6) * 92.f - 230.f) + sea_dir * (120.f + float(i / 6) * 75.f), along));
			for(int32_t i = 0; i < 28; ++i)
				kept.anchorage.push_back(facing(shore_at(float(i % 7) * 150.f - 450.f) + sea_dir * (520.f + float(i / 7) * 170.f), along));
			for(int32_t i = 0; i < 7; ++i)
				kept.blockade.push_back(facing(shore_at(float(i - 3) * 330.f) + sea_dir * 1900.f, along));
			struct bend {
				float v, out;
			};
			for(auto b : {bend{-9000.f, 2900.f}, bend{-4500.f, 2300.f}, bend{-1900.f, 1000.f}, bend{-520.f, 330.f}, bend{520.f, 330.f}, bend{1900.f, 1000.f}, bend{4500.f, 2300.f}, bend{9000.f, 2900.f}}) {
				vec q = shore_at(b.v) + sea_dir * b.out;
				kept.lane.push_back({q.x, q.y, 0.f});
			}
			for(float v : {680.f, -680.f, 850.f, -850.f}) {
				vec q = shore_at(v) - sea_dir * 43.f;
				if(kept.yards.size() < 2 && to_river(q) > 70.f && off_rails(q, 90.f) && to_road(q) > 40.f) {
					kept.yards.push_back(facing(q, sea_dir * -1.f));
					keep_clear(q, 62.f);
				}
			}
		}

		// works: first just outside the wall, later ones further out
		for(int32_t i = 0; i < 10; ++i) {
			float r = wall_radius + glacis() + 150.f + float(i) * 125.f;
			for(int32_t n = 0; n < 60; ++n) {
				vec q = heading(e.in(0.f, 2.f * pi)) * (r + e.in(-50.f, 70.f));
				auto far_from = [&](std::vector<place> const& l, float room) { return std::all_of(l.begin(), l.end(), [&](place const& o) { return length(vec{o.x, o.y} - q) > room; }); };
				if(!inside(q, 120.f) || to_water(q) < 78.f || to_road(q) < 62.f || !off_rails(q, 92.f) || !far_from(kept.works, n < 40 ? 330.f : 190.f) || !far_from(kept.yards, 170.f))
					continue;
				float turn = std::atan2(q.y, q.x) + pi * .5f;
				if(look.grid && !streets.empty())
					turn = std::atan2(streets[0].b.y - streets[0].a.y, streets[0].b.x - streets[0].a.x);
				kept.works.push_back({q.x, q.y, turn});
				keep_clear(q, 66.f);
				break;
			}
		}

		// the wall
		kept.ramparts = !look.stone_walls;
		kept.wall_top = look.stone_walls ? 13.f : 7.4f;
		for(int32_t i = 0; i < bastions; ++i) {
			float a = (float(i) + (look.stone_walls ? 0.f : .5f)) / float(bastions) * 2.f * pi;
			vec dir = heading(a + wall_turn), q = dir * wall_line(a);
			if(to_water(q) < 24.f || to_road(q) < 20.f)
				continue;
			kept.bastions.push_back(facing(q, dir));
			vec w = dir * (wall_line(a) + (look.stone_walls ? 56.f : 82.f));
			if(to_water(w) > 42.f && to_road(w) > 40.f && off_rails(w, 46.f))
				kept.outworks.push_back(facing(w, dir));
		}

		for(auto const& b : blocks) {
			vec m = middle_of(b.outline);
			if(kept.fires.size() < 12 && b.as == use::houses && length(m) > 90.f && length(m) < wall_radius * .9f && std::all_of(kept.fires.begin(), kept.fires.end(), [&](place const& o) { return length(vec{o.x, o.y} - m) > 130.f; }))
				kept.fires.push_back({m.x, m.y, 0.f});
		}

		// camps on two dry sides of the town, as far apart as can be
		auto room_towards = [&](float a) {
			int32_t n = 0;
			for(float r = 950.f; r < 3000.f; r += 130.f)
				for(float w = -260.f; w <= 260.f; w += 130.f) {
					vec q = heading(a) * r + left_of(heading(a)) * w;
					n += inside(q, 90.f) && to_water(q) > 60.f && to_road(q) > 55.f && off_rails(q, 60.f) ? 1 : 0;
				}
			return n;
		};
		float side[2] = {0.f, 0.f};
		int32_t best = -1;
		for(int32_t i = 0; i < 24; ++i)
			if(int32_t n = room_towards(float(i) / 24.f * 2.f * pi); n > best) {
				best = n;
				side[0] = float(i) / 24.f * 2.f * pi;
			}
		best = -1;
		for(int32_t i = 0; i < 24; ++i) {
			float a = float(i) / 24.f * 2.f * pi;
			if(std::cos(a - side[0]) > .2f)
				continue;
			if(int32_t n = room_towards(a); n > best) {
				best = n;
				side[1] = a;
			}
		}
		for(int32_t k = 0; k < 2; ++k)
			for(float r = 950.f; r < 3000.f; r += 130.f)
				for(float w = -260.f; w <= 260.f; w += 130.f) {
					vec dir = heading(side[k]), q = dir * r + left_of(dir) * w;
					if(inside(q, 90.f) && to_water(q) > 60.f && to_road(q) > 55.f && off_rails(q, 60.f) && std::all_of(kept.works.begin(), kept.works.end(), [&](place const& o) { return length(vec{o.x, o.y} - q) > 130.f; }))
						(k ? kept.foes : kept.friends).push_back(facing(q, left_of(dir)));
				}
	}

	// ----- buildings -----

	heap& heap_at(vec p) {
		auto k = [](float v) { return std::clamp(int32_t(std::floor((v + 3500.f) / 1000.f)), 0, 6); };
		return heaps[size_t(k(p.y) * 7 + k(p.x))];
	}
	bool dry(std::array<vec, 4> const& r, float room) const {
		return std::all_of(r.begin(), r.end(), [&](vec p) { return to_water(p) > room; });
	}
	int16_t wall_rule(vec p) const { // what stands where the wall runs has to wait until it is gone
		return under_wall(p, 12.f) ? int16_t(1) : int16_t(0);
	}

	void house(std::array<vec, 4> const& r, float deep_by, int32_t floors, float from, float to) {
		vec c = between(r[0], r[2], .5f);
		heap& h = heap_at(c);
		h.life = {from <= float(always) ? always : as_year(from), to > float(last_year) ? never : as_year(to), wall_rule(c)};
		uint32_t mark = d.next();
		rgb wall = scaled(look.wall[size_t(d.pick(6))], d.in(.93f, 1.05f)), roof = scaled(look.roof[size_t(d.pick(4))], d.in(.92f, 1.06f));
		float storey = d.in(2.9f, 3.5f), eave = storey * float(floors) + .4f;
		windows w{storey, 1, mark, eave};
		if(look.flat || (floors > 3 && d.chance(.35f)))
			h.box(ring(r), 0.f, eave + .7f, wall, look.flat ? roof : hex(0x686560), w);
		else
			h.gable(r, eave, std::clamp(deep_by * look.pitch, 1.5f, 6.5f), wall, roof, w);
	}

	void terraces(shape const& plot, block const& b) {
		size_t n = plot.size();
		float room = 1e9f; // how far apart the closest pair of facing sides is
		for(size_t i = 0; i < n; ++i) {
			vec in = left_of(unit(plot[(i + 1) % n].p - plot[i].p));
			float far_side = 0.f;
			for(auto const& q : plot)
				far_side = std::max(far_side, dot(q.p - plot[i].p, in));
			room = std::min(room, far_side);
		}
		float out = reach(middle_of(plot));
		float deep_by = std::min(d.in(9.5f, 12.f), room * .48f);
		if(deep_by < 3.5f)
			return;
		for(size_t i = 0; i < n; ++i) {
			vec a = plot[i].p, e = plot[(i + 1) % n].p, t = unit(e - a), in = left_of(t);
			vec before = left_of(unit(a - plot[(i + n - 1) % n].p)), after = left_of(unit(plot[(i + 2) % n].p - e));
			float len = length(e - a);
			// the row starts behind the row of the side before and ends at the next street, front and back
			auto start = [&](float h) { float k = dot(t, before); return k > .25f ? (deep_by - h * dot(in, before)) / k : 0.f; };
			auto stop = [&](float h) { float k = dot(t, after); return k < -.25f ? len - h * dot(in, after) / k : len; };
			float f0 = std::max(0.f, start(0.f)), f1 = std::min(len, stop(0.f)), b0 = start(deep_by), b1 = stop(deep_by);
			if(f1 - f0 < 5.f || b1 - b0 < 4.f)
				continue;
			float pos = 0.f, span = f1 - f0;
			while(pos < span - 3.f) {
				float width = out < 320.f ? d.in(8.f, 13.f) : out < 900.f ? d.in(11.f, 18.f) : d.in(15.f, 25.f);
				if(span - pos - width < 7.f)
					width = span - pos;
				float k0 = pos / span, k1 = (pos + width) / span;
				pos += width;
				bool alone = d.chance(look.apart * (look.apart > .8f ? 1.f : ramp(60.f, 400.f, out)) + .25f * ramp(900.f, 2200.f, out));
				float born = b.year + d.in(0.f, 9.f), rebuilt = born + d.in(38.f, 105.f);
				bool again = d.chance(.55f) && rebuilt < float(last_year);
				std::array<vec, 4> r{a + t * mix(f0, f1, k0), a + t * mix(f0, f1, k1), a + t * mix(b0, b1, k1) + in * deep_by, a + t * mix(b0, b1, k0) + in * deep_by};
				if(!dry(r, 5.f) || (look.apart > .8f && d.chance(.3f)))
					continue;
				int32_t low = out < 250.f ? 2 + d.pick(2) : 1 + d.pick(2), high = 3 + d.pick(3);
				if(s.houses == style::african || s.houses == style::east_asian) {
					low = 1;
					high = 2 + d.pick(2);
				}
				if(alone) {
					std::array<vec, 4> y = r;
					vec c = between(r[0], r[2], .5f) + in * 1.5f;
					float hw = std::min(width * .5f - 1.2f, d.in(4.f, 6.5f)), hd = deep_by * d.in(.3f, .42f);
					if(hw < 2.f)
						continue;
					y = {c - t * hw - in * hd, c + t * hw - in * hd, c + t * hw + in * hd, c - t * hw + in * hd};
					house(y, hd * 2.f, low, born, again ? rebuilt : 9999.f);
				} else
					house(r, deep_by, low, born, again ? rebuilt : 9999.f);
				if(again)
					house(r, deep_by, high, rebuilt, 9999.f);
			}
		}
		// trees in the yards
		vec m = middle_of(plot);
		if(room > deep_by * 2.f + 9.f)
			for(int32_t i = d.pick(4) + 1; i > 0; --i)
				tree(m + vec{d.in(-1.f, 1.f), d.in(-1.f, 1.f)} * ((room * .5f - deep_by) * .7f), b.year + d.in(0.f, 20.f), 9999.f);
	}

	float turn_of(shape const& c) const {
		vec best;
		for(size_t i = 0; i < c.size(); ++i) {
			vec e = c[(i + 1) % c.size()].p - c[i].p;
			if(length(e) > length(best))
				best = e;
		}
		return std::atan2(best.y, best.x);
	}
	static float room_in(shape const& c, vec m) {
		float r = 1e9f;
		for(size_t i = 0; i < c.size(); ++i)
			r = std::min(r, dot(m - c[i].p, left_of(unit(c[(i + 1) % c.size()].p - c[i].p))));
		return r;
	}

	void build() {
		for(int32_t y = 0; y < 7; ++y)
			for(int32_t x = 0; x < 7; ++x) {
				heap h;
				h.middle = {float(x) * 1000.f - 3000.f, float(y) * 1000.f - 3000.f};
				heaps.push_back(h);
			}
		{ // the market, with whatever people gather around
			heap& h = heap_at({});
			h.life = {};
			holy_place(h, s.belief, {{}, turn_of(square)}, 1.f, look.wall[3], look.roof[0], seed);
		}
		for(auto& b : blocks) {
			shape plot = without_streets(b.outline);
			if(plot.size() < 3 || area_of(plot) < 90.f)
				continue;
			vec m = middle_of(plot);
			float room = room_in(plot, m);
			if(b.as != use::houses && (room < 24.f || to_water(m) < room * 1.5f))
				b.as = use::houses;
			heap& h = heap_at(m);
			h.life = {as_year(b.year + 4.f), never, wall_rule(m)};
			if(b.as == use::houses)
				terraces(plot, b);
			else if(b.as == use::holy) {
				holy_place(h, s.belief, {m, turn_of(plot)}, std::min(.95f, room / 27.f), look.wall[size_t(d.pick(6))], look.roof[size_t(d.pick(4))], d.next());
				for(auto p : circle(m, room * .9f, 12))
					tree(p, b.year + 4.f, 9999.f);
			} else
				for(int32_t i = int32_t(area_of(plot) / 190.f); i > 0; --i) {
					vec p = m + vec{d.in(-1.f, 1.f), d.in(-1.f, 1.f)} * (room * 1.3f);
					if(room_in(plot, p) > 3.f)
						tree(p, b.year + d.in(0.f, 12.f), 9999.f);
				}
		}
		for(int32_t i = 0; i < 230; ++i) { // farms, gone once the town gets there
			frame f{turned({d.in(330.f, 3250.f), 0.f}, d.in(0.f, 2.f * pi)), d.in(0.f, pi)};
			if(std::abs(f.at.x) > 3300.f || std::abs(f.at.y) > 3300.f || to_water(f.at) < 45.f || to_road(f.at) < 30.f || under_wall(f.at, 30.f) || reserved(f.at) || reserved(f(0.f, 20.f)))
				continue;
			float gone = length(f.at) < town_radius * 1.1f ? year_at(reach(f.at)) - 3.f : 9999.f;
			if(gone < 1755.f || d.chance(1.f - std::max(.25f, soil.tilled)))
				continue;
			house(f.plot(-9.f, -3.5f, 9.f, 3.5f), 7.f, 1, float(always), gone);
			house(f.plot(-9.f, 9.f, 3.f, 16.f), 7.f, 1, float(always), gone);
			for(int32_t k = 0; k < 4; ++k)
				tree(f(d.in(-16.f, 16.f), d.in(18.f, 24.f)), float(always), gone);
		}
	}

	// ----- trees and walls -----

	bool reserved(vec p) const {
		for(auto const& w : kept.works)
			if(std::abs(w.x - p.x) < 62.f && std::abs(w.y - p.y) < 62.f)
				return true;
		for(auto const& r : kept.rails)
			for(size_t i = 1; i < r.size(); ++i)
				if(to_segment(p, {r[i - 1].x, r[i - 1].y}, {r[i].x, r[i].y}) < 11.f)
					return true;
		return false;
	}

	void tree(vec p, float from, float to) {
		if(to_water(p) < 4.f || std::abs(p.x) > half_size || std::abs(p.y) > half_size || reserved(p))
			return;
		float h = d.in(6.f, 13.f) * (s.soil == ground::arctic || s.soil == ground::dry || s.soil == ground::desert ? .7f : 1.f);
		int16_t t[7] = {int16_t(p.x * 8.f), int16_t(p.y * 8.f), int16_t(h * 10.f), int16_t(h * d.in(2.8f, 4.2f)), int16_t(from), int16_t(to), under_wall(p, 2.f) ? int16_t(1) : int16_t(0)};
		trees.insert(trees.end(), std::begin(t), std::end(t));
	}

	bool is_wild(vec p) const { // the same answer for the picture and for the trees
		return noise(p.x / 540.f, p.y / 540.f, seed + 31) * .5f + noise(p.x / 170.f, p.y / 170.f, seed + 32) * .18f + .5f > soil.tilled;
	}

	void plant() {
		for(int32_t i = 0; i < 19000; ++i) {
			vec p{d.in(-half_size, half_size), d.in(-half_size, half_size)};
			bool wild = is_wild(p);
			if(!d.chance(wild ? soil.trees : soil.trees * .06f) || to_road(p) < 13.f)
				continue;
			float gone = length(p) < town_radius * 1.08f ? year_at(reach(p)) - 2.f : 9999.f;
			if(gone > 1750.f)
				tree(p, float(always), gone);
		}
		if(s.soil != ground::desert)
			for(auto const& r : roads) // an avenue on the way out
				for(size_t k = 1; k < r.size(); ++k) {
					vec t = unit(r[k] - r[k - 1]), side = left_of(t);
					for(float at = 0.f; at < std::min(length(r[k] - r[k - 1]), 4500.f); at += 19.f)
						for(float w : {-10.5f, 10.5f}) {
							vec p = r[k - 1] + t * at + side * w;
							float l = length(p);
							if(l > 620.f && l < 3300.f)
								tree(p, float(always), l < town_radius ? year_at(reach(p)) : 9999.f);
						}
				}
	}

	void fortify() {
		int32_t per = 12, n = bastions * per;
		auto spot = [&](int32_t i, float out) {
			float a = float(i) / float(n) * 2.f * pi;
			return turned({wall_line(a) + out, 0.f}, a + wall_turn);
		};
		auto stands = [&](int32_t i) {
			vec a = spot(i, 0.f), b = spot(i + 1, 0.f);
			return to_water(a) > 14.f && to_water(b) > 14.f && std::min(to_road(a), to_road(b)) > 11.f;
		};
		if(look.stone_walls) {
			rgb stone = blend(look.wall[0], hex(0xa89a82), .6f);
			for(int32_t i = 0; i < n; ++i) {
				if(!stands(i % n))
					continue;
				vec c = spot(i, 0.f);
				heap& h = heap_at(c);
				h.life = {always, never, 2};
				h.box({spot(i, -2.5f), spot(i, 2.5f), spot(i + 1, 2.5f), spot(i + 1, -2.5f)}, 0.f, 9.f, stone, scaled(stone, .9f));
				if(i % (per / 2) == 0)
					h.box(circle(c, 6.f, 8), 0.f, 13.f, scaled(stone, .96f), scaled(stone, .85f));
			}
			return;
		}
		static constexpr float across[] = {-15.f, -6.f, 4.f, 11.f}, height[] = {0.f, 7.f, 7.6f, 0.f};
		for(int32_t i = 0; i < n; ++i) {
			if(!stands(i))
				continue;
			auto base = uint32_t(earth.size() / 3);
			for(int32_t e = 0; e < 2; ++e)
				for(size_t k = 0; k < 4; ++k) {
					vec p = spot(i + e, across[k]);
					earth.push_back(int16_t(p.x * 8.f));
					earth.push_back(int16_t(p.y * 8.f));
					earth.push_back(int16_t(height[k] * 100.f));
				}
			for(uint32_t k = 0; k < 3; ++k)
				for(uint32_t q : {k, k + 1, k + 5, k, k + 5, k + 4})
					earth_ix.push_back(base + q);
			for(uint32_t e : {0u, 4u})
				if(!stands(e == 0u ? (i + n - 1) % n : (i + 1) % n)) // close the open end at a gate
					for(uint32_t q : {0u, 1u, 2u, 0u, 2u, 3u})
						earth_ix.push_back(base + e + q);
		}
	}

	// ----- pictures -----

	rgb water(vec p) const {
		float w = -to_water(p);
		return blend(shallow, deep, std::clamp(w / 160.f, 0.f, 1.f));
	}

	rgb country(vec p, bool fine) const {
		float w = to_water(p);
		if(w < 0.f)
			return water(p);
		rgb c;
		if(is_wild(p))
			c = blend(soil.wild_low, soil.wild_high, .5f + .5f * (.6f * noise(p.x / 90.f, p.y / 90.f, seed + 41) + .4f * noise(p.x / 23.f, p.y / 23.f, seed + 42)));
		else {
			constexpr float acre = 190.f;
			float bx = p.x / acre, by = p.y / acre, near1 = 1e9f, near2 = 1e9f;
			int32_t ix = int32_t(std::floor(bx)), iy = int32_t(std::floor(by));
			uint32_t mark = 0;
			for(int32_t y = iy - 1; y <= iy + 1; ++y)
				for(int32_t x = ix - 1; x <= ix + 1; ++x) {
					vec q{float(x) + .15f + .7f * cell_value(x, y, seed + 51), float(y) + .15f + .7f * cell_value(x, y, seed + 52)};
					float l = length(q - vec{bx, by});
					if(l < near1) {
						near2 = near1;
						near1 = l;
						mark = scramble(uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ seed);
					} else
						near2 = std::min(near2, l);
				}
			c = soil.field[mark % 5];
			if(fine) {
				float a = float(mark >> 8 & 255) / 255.f * pi, band = (p.x * std::cos(a) + p.y * std::sin(a)) / 21.f;
				if(mark >> 16 & 1)
					c = blend(c, soil.field[(mark >> 4) % 5], .55f * ramp(-.15f, .15f, std::sin(band * 2.f)));
				c = blend(c, scaled(soil.wild_low, .8f), .6f * (1.f - ramp(.012f, .045f, near2 - near1))); // hedges
			}
		}
		if(w < 11.f)
			c = blend(hex(0xcdbb8b), c, w / 11.f * .6f);
		return c;
	}

	void paint(town& t) {
		{
			canvas land(t.land, 2048, half_size);
			land.all([&](int32_t x, int32_t y, vec p) { land.set(x, y, country(p, true)); });
			auto on_land = [&](vec p) { return to_sea(p) > 1.f; }; // a river gets a bridge, the sea doesn't
			for(auto const& r : roads)
				for(size_t i = 1; i < r.size(); ++i)
					land.stroke(r[i - 1], r[i], 4.5f, blend(look.street, soil.wild_high, .15f), on_land);
		}
		{
			canvas built(t.built, 2048, half_size);
			built.all([&](int32_t x, int32_t y, vec p) {
				built.set(x, y, to_water(p) < 0.f ? water(p) : scaled(look.paving, 1.f + .05f * noise(p.x / 31.f, p.y / 31.f, seed + 61)));
			});
			rgb grass = blend(soil.wild_low, soil.wild_high, .55f);
			for(auto const& b : blocks)
				built.fill(without_streets(b.outline), [&](int32_t x, int32_t y, vec p) {
					if(to_water(p) < 1.f)
						return;
					if(b.as == use::park)
						built.set(x, y, grass);
					else if(b.as == use::houses && look.apart > .4f)
						built.set(x, y, blend(look.paving, grass, .6f));
				});
			auto dry_land = [&](vec p) { return to_water(p) > 2.f; };
			for(auto const& k : streets)
				built.stroke(k.a, k.b, k.half, look.street, dry_land);
			for(auto const& r : roads)
				for(size_t i = 1; i < r.size(); ++i)
					built.stroke(r[i - 1], r[i], 6.5f, scaled(look.street, .96f), [&](vec p) { return to_sea(p) > 1.f; });
		}
		{ // red: the year the town gets here, green: kept clear for the wall, blue: moat
			canvas mask(t.mask, 1024, half_size);
			mask.all([&](int32_t x, int32_t y, vec p) {
				float w = past_wall(p);
				bool clear = w > -18.f && w < glacis() && to_water(p) > 0.f && to_road(p) > 9.f;
				bool moat = clear && !look.stone_walls && w > 16.f && w < 42.f;
				mask.set(x, y, {255, uint8_t(clear ? 255 : 0), uint8_t(moat ? 255 : 0)});
			});
			auto reached = [&](shape const& c, float year) {
				auto v = uint8_t(std::clamp(year - 1740.f, 0.f, 245.f));
				mask.fill(c, [&](int32_t x, int32_t y, vec p) {
					if(to_water(p) > -4.f)
						mask.at(x, y)[0] = v;
				});
			};
			for(auto const& b : blocks)
				reached(b.outline, b.year);
			reached(square, 1740.f);
		}
		{
			canvas wide(t.far_land, 1024, far_half);
			wide.all([&](int32_t x, int32_t y, vec p) { wide.set(x, y, country(p, false)); });
		}
	}

	// ----- putting it together -----

	template<typename T>
	static void append(std::vector<char>& out, T const* data, size_t n) {
		if(n == 0)
			return;
		size_t at = out.size();
		out.resize(at + n * sizeof(T));
		std::memcpy(out.data() + at, data, n * sizeof(T));
	}

	void write(std::vector<char>& out) const {
		struct part {
			float x, z;
			uint32_t first, count, base;
		};
		std::vector<part> parts;
		uint32_t corners = 0, indices = 0;
		for(auto const& h : heaps)
			if(!h.ix.empty()) {
				parts.push_back({h.middle.x, -h.middle.y, indices, uint32_t(h.ix.size()), corners});
				corners += uint32_t(h.v.size());
				indices += uint32_t(h.ix.size());
			}
		uint32_t const head[3] = {1, uint32_t(parts.size()), 7};
		uint32_t const size[7] = {corners * uint32_t(sizeof(vertex)), indices * 4, uint32_t(trees.size() * 2), uint32_t(earth.size() * 2), uint32_t(earth_ix.size() * 4), 0, 0};
		size_t total = 16 + parts.size() * sizeof(part) + sizeof(size);
		for(auto v : size)
			total += v;
		out.reserve(total);
		append(out, "CITY", 4);
		append(out, head, 3);
		append(out, parts.data(), parts.size());
		append(out, size, 7);
		for(auto const& h : heaps)
			append(out, h.v.data(), h.v.size());
		for(auto const& h : heaps)
			append(out, h.ix.data(), h.ix.size());
		append(out, trees.data(), trees.size());
		append(out, earth.data(), earth.size());
		append(out, earth_ix.data(), earth_ix.size());
	}
};

} // namespace

float year_of(float people) {
	float k = std::log(std::clamp(people, smallest, largest) / smallest) / std::log(largest / smallest);
	return 1745.f + k * (float(last_year) - 1745.f);
}

float reach_of(float people) {
	return std::min(town_radius * .9f, std::sqrt(std::max(people, 0.f) / people_per_km2 / pi) * 1000.f) * 1.2f; // a little more along the roads
}

town make(site const& s) {
	builder b(s);
	b.survey();
	if(b.look.grid)
		b.plan_grid();
	else
		b.plan_rings();
	for(auto const& c : b.cells)
		b.divide(c, 0);
	b.set_aside();
	b.build();
	b.plant();
	b.fortify();
	town t;
	b.paint(t);
	b.write(t.file);
	t.places = b.kept;
	return t;
}

} // namespace city_gen
