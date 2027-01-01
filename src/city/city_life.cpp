#include "city_life.hpp"
#include <algorithm>
#include <cmath>

namespace city_view {

// ---------- shapes ----------

namespace {
uint8_t linear(uint32_t v) {
	float x = float(v & 255) / 255.f;
	return uint8_t(std::lround(255.f * (x < .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f))));
}
constexpr float pi = 3.14159265f;
glm::u8vec4 windows(float storey, int32_t style, int32_t seed, float height) {
	return glm::u8vec4(uint8_t(storey * 10.f), uint8_t(style), uint8_t(seed * 37 % 251), uint8_t(std::min(255.f, height * 2.f)));
}
ring around(float x, float y, float r, int32_t n, float turn = 0.f) {
	ring q;
	for(int32_t i = 0; i < n; ++i)
		q.emplace_back(x + std::cos(turn + float(i) / float(n) * 2.f * pi) * r, y + std::sin(turn + float(i) / float(n) * 2.f * pi) * r);
	return q;
}
ring box(float x0, float y0, float x1, float y1) {
	return ring{{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}
ring scaled(ring r, float kx, float ky) {
	for(auto& p : r)
		p = glm::vec2(p.x * kx, p.y * ky);
	return r;
}
float chance(int32_t a, int32_t b = 0) {
	float s = std::sin(float(a) * 12.9898f + float(b) * 78.233f) * 43758.5453f;
	return s - std::floor(s);
}
// from metres east and north of the middle to where the renderer wants it
glm::mat4 stand(float x, float y, float up = 0.f, float turn = 0.f, float size = 1.f) {
	auto m = glm::translate(glm::mat4(1.f), glm::vec3(x, up, -y));
	return glm::scale(glm::rotate(m, turn, glm::vec3(0.f, 1.f, 0.f)), glm::vec3(size));
}
puff cloud(float x, float y, float up, float size, float kind, float strength = 1.f) {
	return puff{x, up, -y, size, kind, chance(int32_t(x), int32_t(y)), strength};
}
constexpr uint32_t bricks[] = {0x9a4b38, 0xa85a41, 0x8b4232, 0xb0664a, 0x944f3d}, slate = 0x4a4f57, tile = 0xa3523a, iron = 0x2c2a29, wood = 0x6d4f30, plank = 0xa98a5c, pale = 0xd8cdb4, lead = 0x8fa0a0, turf = 0x6f8444;
} // namespace

void pile::quad(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, uint32_t colour, glm::u8vec4 info) {
	auto n = glm::cross(b - a, d - a);
	float len = glm::length(n);
	if(len < 1e-6f) {
		n = glm::cross(c - b, d - b);
		len = std::max(glm::length(n), 1e-6f);
	}
	n *= 127.f / len;
	auto s = uint32_t(corners.size());
	for(auto const& p : {a, b, c, d})
		corners.push_back(corner{p.x * 20.f, p.z * 20.f, -p.y * 20.f, {int8_t(n.x), int8_t(n.z), int8_t(-n.y), 0}, {linear(colour >> 16), linear(colour >> 8), linear(colour), 255}, {info.x, info.y, info.z, info.w}});
	for(uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
		order.push_back(s + i);
}
void pile::walls(ring const& r, float z0, float z1, uint32_t colour, glm::u8vec4 info) {
	for(size_t i = 0; i < r.size(); ++i) {
		auto a = r[i], b = r[(i + 1) % r.size()];
		quad({a, z0}, {b, z0}, {b, z1}, {a, z1}, colour, info);
	}
}
void pile::loft(ring const& low, float z0, ring const& high, float z1, uint32_t colour) {
	for(size_t i = 0; i < low.size(); ++i) {
		size_t j = (i + 1) % low.size();
		quad({low[i], z0}, {low[j], z0}, {high[j], z1}, {high[i], z1}, colour);
	}
}
void pile::lid(ring const& r, float z, uint32_t colour) {
	for(size_t i = 1; i + 1 < r.size(); i += 2)
		quad({r[0], z}, {r[i], z}, {r[i + 1], z}, {r[std::min(i + 2, r.size() - 1)], z}, colour);
}
void pile::block(ring const& r, float z0, float z1, uint32_t colour, uint32_t top, glm::u8vec4 info) {
	walls(r, z0, z1, colour, info);
	lid(r, z1, top);
}
void pile::gable(ring r, float eave, float rise, uint32_t wall, uint32_t roof, glm::u8vec4 info) { // four corners, ridge along the longer side
	if(glm::distance(r[0], r[1]) < glm::distance(r[1], r[2]))
		r = ring{r[1], r[2], r[3], r[0]};
	glm::vec3 p((r[1] + r[2]) * .5f, eave + rise), q((r[3] + r[0]) * .5f, eave + rise);
	walls(r, 0.f, eave, wall, info);
	quad({r[0], eave}, {r[1], eave}, p, q, roof);
	quad({r[2], eave}, {r[3], eave}, q, p, roof);
	quad({r[1], eave}, {r[2], eave}, p, p, wall);
	quad({r[3], eave}, {r[0], eave}, q, q, wall);
}

namespace {

void chimney(pile& p, float x, float y, float height, uint32_t colour) {
	p.loft(around(x, y, 2.5f, 10), 0.f, around(x, y, 1.45f, 10), height, colour);
	p.walls(around(x, y, 1.85f, 10), height - 1.7f, height, bricks[2]);
}
void sawtooth(pile& p, float x0, float y0, float x1, float y1, float eave, uint32_t wall, int32_t seed) { // halls lit from the north
	int32_t n = std::max(1, int32_t((y1 - y0) / 10.f));
	float step = (y1 - y0) / float(n);
	for(int32_t i = 0; i < n; ++i) {
		float a = y0 + float(i) * step, b = a + step;
		p.walls(box(x0, a, x1, b), 0.f, eave, wall, windows(7.5f, 2, seed + i, eave));
		p.quad({x1, b, eave}, {x0, b, eave}, {x0, b, eave + 4.5f}, {x1, b, eave + 4.5f}, 0x9fb0b0);
		p.quad({x0, a, eave}, {x1, a, eave}, {x1, b, eave + 4.5f}, {x0, b, eave + 4.5f}, slate);
		p.quad({x1, a, eave}, {x1, b, eave}, {x1, b, eave + 4.5f}, {x1, b, eave + 4.5f}, wall);
		p.quad({x0, b, eave}, {x0, a, eave}, {x0, b, eave + 4.5f}, {x0, b, eave + 4.5f}, wall);
	}
}
void poles(pile& p, float x0, float y0, float x1, float y1, float height) { // scaffolding
	int32_t nx = std::max(1, int32_t((x1 - x0) / 6.f)), ny = std::max(1, int32_t((y1 - y0) / 6.f));
	float sx = (x1 - x0) / float(nx), sy = (y1 - y0) / float(ny);
	for(int32_t i = 0; i <= nx; ++i)
		for(float y : {y0, y1})
			p.walls(around(x0 + float(i) * sx, y, .22f, 4), 0.f, height + 2.f, wood);
	for(int32_t i = 0; i <= ny; ++i)
		for(float x : {x0, x1})
			p.walls(around(x, y0 + float(i) * sy, .22f, 4), 0.f, height + 2.f, wood);
	for(float z = 3.5f; z < height + 1.f; z += 3.5f) {
		for(float y : {y0, y1})
			p.block(box(x0, y - .7f, x1, y + .7f), z, z + .25f, plank, plank);
		for(float x : {x0, x1})
			p.block(box(x - .7f, y0, x + .7f, y1), z, z + .25f, plank, plank);
	}
}

ring const hull = {{0.f, 17.f}, {-2.6f, 11.f}, {-3.6f, 3.f}, {-3.4f, -9.f}, {-2.4f, -15.f}, {2.4f, -15.f}, {3.4f, -9.f}, {3.6f, 3.f}, {2.6f, 11.f}};
ring const long_hull = {{0.f, 24.f}, {-2.8f, 16.f}, {-4.f, 5.f}, {-4.f, -12.f}, {-2.6f, -20.f}, {2.6f, -20.f}, {4.f, -12.f}, {4.f, 5.f}, {2.8f, 16.f}};

void sailing_ship(pile& p, bool sails, bool warship) {
	p.loft(scaled(hull, .7f, .9f), -.3f, hull, warship ? 5.2f : 3.6f, warship ? 0x241f1b : 0x3a2c20);
	auto band = scaled(hull, 1.012f, 1.012f);
	if(warship) { // two rows of gun ports
		for(float z : {1.9f, 3.6f}) {
			p.walls(band, z, z + .85f, 0xe9dcb4);
			for(int32_t i = 0; i < 9; ++i)
				for(float side : {-1.f, 1.f})
					p.block(box(side * 3.35f - .45f, -9.f + float(i) * 1.7f, side * 3.35f + .45f, -8.2f + float(i) * 1.7f), z + .1f, z + .75f, iron, iron);
		}
	} else
		p.walls(band, 2.3f, 3.f, 0xd8c793);
	p.lid(hull, warship ? 4.8f : 3.3f, plank);
	struct mast {
		float y, h;
	};
	for(auto m : {mast{9.f, 23.f}, mast{0.f, 27.f}, mast{-9.5f, 20.f}}) {
		p.loft(around(0.f, m.y, .35f, 5), 3.f, around(0.f, m.y, .12f, 5), m.h, wood);
		if(sails) {
			struct canvas {
				float z0, z1, w0, w1;
			};
			for(auto c : {canvas{.24f, .5f, 5.6f, 4.6f}, canvas{.53f, .74f, 4.4f, 3.3f}, canvas{.77f, .93f, 3.1f, 2.1f}})
				p.quad({-c.w0, m.y + .7f, m.h * c.z0}, {c.w0, m.y + .7f, m.h * c.z0}, {c.w1, m.y + .4f, m.h * c.z1}, {-c.w1, m.y + .4f, m.h * c.z1}, 0xefe6cd);
		} else {
			for(float k : {.35f, .6f, .8f})
				p.quad({-5.6f * (1.2f - k), m.y + .3f, m.h * k}, {5.6f * (1.2f - k), m.y + .3f, m.h * k}, {5.6f * (1.2f - k), m.y + .3f, m.h * k + .4f}, {-5.6f * (1.2f - k), m.y + .3f, m.h * k + .4f}, wood);
		}
	}
}
void steam_ship(pile& p, bool warship) {
	p.loft(scaled(long_hull, .8f, .95f), -.3f, long_hull, 4.2f, warship ? 0x33383b : 0x2b2a2b);
	p.walls(scaled(long_hull, 1.01f, 1.01f), 3.2f, 4.2f, warship ? 0x565d60 : 0x8c2f1e);
	p.lid(long_hull, 4.f, warship ? 0x6e675a : 0x97805a);
	if(warship) {
		p.block(box(-2.4f, -5.f, 2.4f, 5.f), 4.f, 7.f, 0x6c7477, 0x565d60);
		for(float y : {10.f, -11.f}) { // gun turrets
			p.block(around(0.f, y, 2.1f, 10), 4.f, 6.f, 0x50575a, 0x42484b);
			float d = y > 0.f ? 1.f : -1.f;
			for(float x : {-.6f, .6f})
				p.block(box(x - .25f, std::min(y, y + d * 6.f), x + .25f, std::max(y, y + d * 6.f)), 4.9f, 5.4f, iron, iron);
		}
		for(float y : {-2.f, 2.5f})
			p.block(around(0.f, y, 1.2f, 10), 7.f, 13.5f, 0x4a4f50, iron);
		p.walls(around(0.f, 6.5f, .3f, 5), 4.f, 17.f, 0x4a4f50);
	} else {
		p.block(box(-2.6f, -8.f, 2.6f, 7.f), 4.f, 7.4f, 0xe6dcc4, 0xb9a982, windows(3.f, 1, 4, 7.5f));
		p.block(around(0.f, 0.f, 1.5f, 10), 7.f, 14.5f, 0x1f1d1c, iron);
		p.walls(around(0.f, 0.f, 1.56f, 10), 11.f, 12.6f, 0x9c2a1a);
		for(float y : {13.f, -13.f})
			p.walls(around(0.f, y, .2f, 5), 4.f, 17.f, wood);
	}
}
void tents(pile& p, uint32_t colour) { // one regiment: canvas in rows, a parade of men, two guns
	for(int32_t r = 0; r < 4; ++r)
		for(int32_t i = 0; i < 9; ++i) {
			float x = -36.f + float(i) * 8.5f + chance(i, r) * 1.2f, y = -4.f + float(r) * 10.f + chance(r, i) * 1.2f;
			p.loft(around(x, y, 2.6f, 7, chance(i, r + 9)), 0.f, around(x, y, .12f, 7, chance(i, r + 9)), 3.9f, r % 2 ? 0xe9e2cf : 0xded5bd);
		}
	p.gable(box(-7.f, 38.f, 7.f, 46.f), 2.4f, 2.6f, 0xe9e2cf, colour);
	p.walls(around(0.f, 50.f, .15f, 4), 0.f, 12.f, wood);
	p.quad({0.f, 50.f, 8.6f}, {5.4f, 50.5f, 8.4f}, {5.4f, 50.5f, 11.4f}, {0.f, 50.f, 11.8f}, colour);
	for(int32_t i = 0; i < 24; ++i)
		for(int32_t j = 0; j < 3; ++j) {
			float x = -25.f + float(i) * 2.1f, y = -24.f + float(j) * 2.4f;
			p.block(box(x, y, x + .6f, y + .45f), 0.f, 1.45f, colour, 0xd7a982);
			p.block(box(x + .1f, y + .05f, x + .5f, y + .4f), 1.45f, 1.85f, 0x27221e, 0x27221e);
		}
	for(float x : {32.f, 39.f}) {
		p.block(box(x - .25f, -28.f, x + .25f, -24.f), .9f, 1.4f, 0x8a6a2f, 0x8a6a2f);
		for(float s : {-.9f, .9f})
			p.block(box(x + s - .1f, -26.2f, x + s + .1f, -24.8f), 0.f, 1.4f, wood, wood);
	}
}

} // namespace

// ---------- Copenhagen ----------

layout copenhagen() {
	layout l;
	l.works = {{-927.f, -389.f, 1.25f}, {-482.f, -1199.f, 0.48f}, {614.f, -1391.f, 1.02f}, {-1252.f, 395.f, 1.04f}, {129.f, 1464.f, 2.74f}, {1318.f, -1226.f, 0.72f}, {1032.f, -1703.f, 0.11f}, {1856.f, -867.f, 2.2f}, {-973.f, 1324.f, 1.12f}};
	l.yards = {{1850.f, 1562.f, 0.f}, {1852.f, 1462.f, 0.f}};
	l.quay = {{516.709f, -750.904f, 0.821f}, {560.486f, -641.141f, 0.821f}, {670.09f, -480.312f, 0.791f}, {853.031f, -332.828f, 0.771f}, {912.574f, -273.497f, -2.329f}, {1158.884f, 42.609f, 1.121f}, {1172.889f, 194.132f, 1.171f}, {1373.406f, 309.581f, 1.271f}, {1193.724f, 549.665f, 1.321f}, {1268.037f, 733.076f, -1.729f}, {443.05f, -837.496f, 0.821f}, {776.205f, -391.935f, -2.329f}, {1208.491f, 279.283f, -1.929f}, {332.195f, -972.044f, 0.821f}, {1379.254f, 1125.081f, 1.471f}};
	l.cranes = {{526.223f, -759.763f, 2.392f}, {550.972f, -632.281f, -0.75f}, {660.847f, -471.171f, -0.78f}, {843.972f, -323.504f, -0.8f}, {903.135f, -264.558f, -0.758f}, {1147.178f, 48.261f, -0.45f}, {1160.914f, 199.192f, -0.4f}, {1385.826f, 305.742f, 2.842f}, {1181.128f, 552.878f, -0.25f}, {1255.199f, 735.124f, -0.158f}, {452.564f, -846.356f, 2.392f}, {766.766f, -382.996f, -0.758f}, {1196.316f, 283.84f, -0.358f}, {341.709f, -980.904f, 2.392f}, {1366.318f, 1126.376f, -0.1f}};
	l.navy = {{1952.f, 390.f, 1.511f}, {1968.f, 260.f, 1.551f}, {1950.f, 310.f, -1.629f}, {1972.f, 150.f, 1.521f}, {1950.f, 80.f, -1.529f}, {1968.f, 0.f, 1.471f}, {1942.f, -120.f, -1.729f}, {1900.f, -240.f, 1.071f}, {1580.f, 950.f, 1.471f}, {1620.f, 1100.f, 1.471f}, {1570.f, 1220.f, 1.371f}, {1660.f, 1320.f, 1.571f}};
	l.anchorage = {{2660.f, 2050.f, 1.321f}, {2790.f, 2050.f, 1.321f}, {2920.f, 2050.f, 1.321f}, {3050.f, 2050.f, 1.321f}, {2684.f, 1860.f, 1.321f}, {2814.f, 1860.f, 1.321f}, {2944.f, 1860.f, 1.321f}, {3074.f, 1860.f, 1.321f}, {2708.f, 1670.f, 1.321f}, {2838.f, 1670.f, 1.321f}, {2968.f, 1670.f, 1.321f}, {3098.f, 1670.f, 1.321f}, {2732.f, 1480.f, 1.321f}, {2862.f, 1480.f, 1.321f}, {2992.f, 1480.f, 1.321f}, {3122.f, 1480.f, 1.321f}, {2756.f, 1290.f, 1.321f}, {2886.f, 1290.f, 1.321f}, {3016.f, 1290.f, 1.321f}, {3146.f, 1290.f, 1.321f}, {2780.f, 1100.f, 1.321f}, {2910.f, 1100.f, 1.321f}, {3040.f, 1100.f, 1.321f}, {3170.f, 1100.f, 1.321f}, {2804.f, 910.f, 1.321f}, {2934.f, 910.f, 1.321f}, {3064.f, 910.f, 1.321f}, {3194.f, 910.f, 1.321f}};
	l.blockade = {{2800.f, 3300.f, -1.329f}, {2860.f, 2970.f, -1.329f}, {2920.f, 2640.f, -1.329f}, {2980.f, 2310.f, -1.329f}, {3040.f, 1980.f, -1.329f}, {3100.f, 1650.f, -1.329f}, {3160.f, 1320.f, -1.329f}};
	l.bastions = {{-292.f, -858.f, -2.42f}, {-434.f, -685.f, -2.5f}, {-566.f, -492.f, -2.6f}, {-685.f, -263.f, -2.82f}, {-697.f, -90.f, 3.03f}, {-648.f, 92.f, 2.71f}, {-514.f, 314.f, 2.53f}, {-341.f, 529.f, 2.4f}, {-139.f, 720.f, 2.33f}, {81.f, 931.f, 2.33f}, {301.f, 1135.f, 2.33f}};
	l.outworks = {{-528.535f, -755.62f, -2.5f}, {-755.179f, 141.362f, 2.71f}, {-0.225f, 1016.595f, 2.33f}, {-667.113f, -552.829f, -2.6f}, {-610.611f, 381.752f, 2.53f}, {219.775f, 1220.595f, 2.33f}, {-796.951f, -300.297f, -2.82f}, {-428.012f, 608.705f, 2.4f}, {-380.589f, -935.949f, -2.42f}, {-814.266f, -76.859f, 3.03f}, {-220.225f, 805.595f, 2.33f}};
	l.fires = {{103.f, -395.f, 0.f}, {-200.f, 30.f, 0.f}, {340.f, 120.f, 0.f}, {800.f, -680.f, 0.f}, {-340.f, -320.f, 0.f}, {580.f, 400.f, 0.f}, {-50.f, 320.f, 0.f}, {1000.f, -470.f, 0.f}, {250.f, -150.f, 0.f}, {-480.f, -90.f, 0.f}, {150.f, 600.f, 0.f}, {480.f, -250.f, 0.f}};
	l.friends = {{660.f, -2120.f, 0.2f}, {780.f, -2120.f, 0.2f}, {660.f, -2250.f, 0.2f}, {780.f, -2250.f, 0.2f}, {900.f, -2200.f, 0.2f}, {540.f, -2200.f, 0.2f}, {660.f, -2380.f, 0.2f}, {780.f, -2380.f, 0.2f}, {900.f, -2330.f, 0.2f}, {540.f, -2330.f, 0.2f}, {660.f, -2510.f, 0.2f}, {780.f, -2510.f, 0.2f}, {900.f, -2460.f, 0.2f}, {660.f, -2640.f, 0.2f}, {780.f, -2640.f, 0.2f}, {900.f, -2590.f, 0.2f}};
	l.foes = {{-610.f, 2120.f, 2.8f}, {-492.f, 2160.f, 2.8f}, {-374.f, 2200.f, 2.8f}, {-646.f, 2248.f, 2.8f}, {-528.f, 2288.f, 2.8f}, {-410.f, 2328.f, 2.8f}, {-682.f, 2376.f, 2.8f}, {-564.f, 2416.f, 2.8f}, {-446.f, 2456.f, 2.8f}, {-600.f, 2544.f, 2.8f}, {-482.f, 2584.f, 2.8f}, {-636.f, 2672.f, 2.8f}, {-518.f, 2712.f, 2.8f}, {-790.f, 2760.f, 2.8f}, {-672.f, 2800.f, 2.8f}, {-554.f, 2840.f, 2.8f}};
	l.rails = {{{-685.f, -875.f}, {-638.f, -1065.f}, {-685.f, -1360.f}, {-840.f, -1570.f}, {-1100.f, -1730.f}, {-1450.f, -1870.f}, {-1900.f, -1970.f}, {-2250.f, -2015.f}, {-2800.f, -2025.f}, {-3400.f, -2035.f}, {-5500.f, -2000.f}}, {{540.f, 1435.f}, {660.f, 1650.f}, {580.f, 2000.f}, {520.f, 2400.f}, {400.f, 2850.f}, {250.f, 3300.f}, {50.f, 4000.f}, {-400.f, 5700.f}}};
	l.lane = {{-340.f, -2000.f}, {-120.f, -1500.f}, {110.f, -1210.f}, {440.f, -850.f}, {800.f, -440.f}, {1140.f, -120.f}, {1390.f, 460.f}, {1530.f, 1140.f}, {1660.f, 1900.f}, {2100.f, 2900.f}, {3700.f, 4300.f}, {6300.f, 6300.f}};
	l.names = {{"Vor Frelsers Kirke", 1084.f, -757.f, 92.f}, {"Børsen", 443.f, -510.f, 58.f}, {"Christiansborg", 103.f, -522.f, 40.f}, {"Rosenborg", -27.f, 600.f, 46.f}, {"Rundetårn", -107.f, 113.f, 45.f}, {"Kastellet", 960.f, 1300.f, 22.f}, {"Amalienborg", 890.f, 470.f, 30.f}, {"Holmen", 1800.f, 200.f, 24.f}, {"Vor Frue Kirke", -279.f, -113.f, 62.f}, {"Christianshavn", 800.f, -880.f, 30.f}, {"Marmorkirken", 737.f, 561.f, 82.f, 1894.f}, {"alice_city_name_hall", -410.f, -563.f, 100.f, 1905.f, name_tag::when::without_walls}, {"Tivoli", -480.f, -820.f, 20.f, 1870.f, name_tag::when::without_walls}, {"Nørrebro", -1480.f, 850.f, 30.f, 1868.f}, {"Vesterbro", -1480.f, -1240.f, 30.f, 1872.f}, {"Østerbro", 50.f, 2200.f, 30.f, 1888.f}, {"Frederiksberg", -2400.f, -680.f, 30.f, 1868.f}, {"alice_city_name_lakes", -1200.f, 200.f, 8.f}, {"alice_city_name_ramparts", -200.f, 685.f, 20.f, 0.f, name_tag::when::with_walls}};
	return l;
}

// ---------- lines to run along ----------

namespace {
float city_reach(float people) { // as city_gen::reach_of, which this file doesn't need to know
	return std::min(2160.f, std::sqrt(std::max(people, 0.f) / 12000.f / pi) * 1000.f) * 1.2f;
}
} // namespace

glm::vec4 life::track::at(float d) const {
	d = std::clamp(d, 0.f, length());
	auto i = size_t(std::clamp<ptrdiff_t>(std::upper_bound(along.begin(), along.end(), d) - along.begin(), 1, ptrdiff_t(along.size()) - 1));
	float t = (d - along[i - 1]) / std::max(along[i] - along[i - 1], 1e-4f);
	auto p = glm::mix(points[i - 1], points[i], t), q = glm::normalize(points[i] - points[i - 1]);
	return glm::vec4(p, q);
}

namespace {
template<typename T>
void smooth_line(T& t, std::vector<glm::vec2> const& c) {
	for(size_t i = 0; i + 1 < c.size(); ++i) {
		auto a = c[i ? i - 1 : 0], b = c[i], d = c[i + 1], e = c[std::min(i + 2, c.size() - 1)];
		for(int32_t k = 0; k < 24; ++k) {
			float u = float(k) / 24.f;
			t.points.push_back(.5f * (2.f * b + (d - a) * u + (2.f * a - 5.f * b + 4.f * d - e) * u * u + (3.f * b - a - 3.f * d + e) * u * u * u));
		}
	}
	t.points.push_back(c.back());
	t.along.push_back(0.f);
	for(size_t i = 1; i < t.points.size(); ++i)
		t.along.push_back(t.along.back() + std::max(.01f, glm::distance(t.points[i], t.points[i - 1])));
}
} // namespace

// ---------- models that never change ----------

void life::move_to(layout const& l) {
	here = l;
	made = false;
	plants.clear();
	tracks.clear();
	rails.clear();
	station.clear();
	sea_lane = track{};
	camp = foe_camp = flag = -1;
}

void life::make_models(renderer& gl) {
	made = true;
	tracks.resize(here.rails.size());
	rails.resize(here.rails.size(), -1);
	station.resize(here.rails.size(), -1);
	for(size_t k = 0; k < tracks.size(); ++k)
		smooth_line(tracks[k], here.rails[k]);
	if(here.lane.size() > 1)
		smooth_line(sea_lane, here.lane);

	for(size_t k = 0; k < tracks.size(); ++k) {
		auto const& t = tracks[k];
		pile p;
		auto strip = [&](float off, float half, float z, uint32_t colour) {
			for(size_t i = 1; i < t.points.size(); ++i) {
				auto side = [&](size_t j) {
					auto d = glm::normalize(t.points[std::min(j + 1, t.points.size() - 1)] - t.points[j ? j - 1 : 0]);
					return glm::vec2(-d.y, d.x);
				};
				auto a = t.points[i - 1] - t.points[0], b = t.points[i] - t.points[0], na = side(i - 1), nb = side(i);
				p.quad({a + na * (off - half), z}, {b + nb * (off - half), z}, {b + nb * (off + half), z}, {a + na * (off + half), z}, colour);
			}
		};
		for(float o : {-3.f, 3.f}) {
			strip(o, 2.3f, .3f, 0x8a7a63);
			for(float r : {-.75f, .75f})
				strip(o + r, .12f, .5f, 0x4b4642);
		}
		rails[k] = gl.set_model(-1, p);

		pile s; // the station at its end, tracks running in from the east of its own axis
		s.gable(box(-6.f, -17.f, 92.f, 17.f), 9.f, 8.f, 0xc9b48e, slate, windows(9.f, 2, 3, 9.f));
		s.block(box(-16.f, -24.f, -6.f, 24.f), 0.f, 13.f, bricks[1], slate, windows(4.3f, 1, 8, 13.f));
		s.walls(box(-15.f, -3.f, -9.f, 3.f), 13.f, 20.f, bricks[1]);
		s.loft(box(-15.4f, -3.4f, -8.6f, 3.4f), 20.f, around(-12.f, 0.f, .1f, 4, -2.356f), 28.f, 0x6fa58c);
		station[k] = gl.set_model(-1, s);
	}
	{
		pile p; // engine, running towards north
		p.block(box(-1.3f, -5.f, 1.3f, 5.f), .7f, 1.5f, 0x8c2f1e, 0x8c2f1e);
		ring boiler = around(0.f, 2.9f, 1.2f, 10);
		for(size_t i = 0; i < boiler.size(); ++i) {
			auto a = boiler[i], b = boiler[(i + 1) % boiler.size()];
			p.quad({b.x, -2.f, b.y}, {a.x, -2.f, a.y}, {a.x, 5.2f, a.y}, {b.x, 5.2f, b.y}, 0x23302a);
			p.quad({a.x, 5.2f, a.y}, {0.f, 5.2f, 2.9f}, {0.f, 5.2f, 2.9f}, {b.x, 5.2f, b.y}, 0x1a221e);
		}
		p.block(box(-1.4f, -4.6f, 1.4f, -2.f), 1.4f, 4.6f, 0x23302a, 0x1a221e);
		p.block(around(0.f, 4.f, .45f, 8), 3.6f, 6.f, iron, iron);
		engine = gl.set_model(-1, p);
	}
	uint32_t paint[3] = {0x6b2a1f, 0x5a4a2a, 0x2f4a3c};
	for(size_t i = 0; i < 3; ++i) {
		pile p;
		p.block(box(-1.45f, -4.75f, 1.45f, 4.75f), 1.2f, 3.8f, paint[i], 0x37312b, windows(2.9f, 1, int32_t(i), 3.8f));
		wagon[i] = gl.set_model(-1, p);
	}
	auto ship = [&](auto&& draw) {
		pile p;
		draw(p);
		return gl.set_model(-1, p);
	};
	sail = ship([](pile& p) { sailing_ship(p, true, false); });
	bare = ship([](pile& p) { sailing_ship(p, false, false); });
	ship_of_line = ship([](pile& p) { sailing_ship(p, false, true); });
	steamer = ship([](pile& p) { steam_ship(p, false); });
	ironclad = ship([](pile& p) { steam_ship(p, true); });
	{
		pile p; // Dutch mill
		p.loft(around(0.f, 0.f, 4.6f, 8), 0.f, around(0.f, 0.f, 3.f, 8), 11.f, 0x8a7358);
		p.loft(around(0.f, 0.f, 3.3f, 8), 11.f, around(0.f, 0.f, .4f, 8), 14.2f, 0x5b4c3c);
		mill_body = gl.set_model(-1, p);
		pile s; // sails, turning round the y axis of their own model
		for(int32_t i = 0; i < 4; ++i) {
			float a = float(i) * pi * .5f, c = std::cos(a), d = std::sin(a);
			auto t = [&](float u, float v) { return glm::vec3(u * c - v * d, 0.f, u * d + v * c); };
			s.quad(t(0.f, -.15f), t(10.5f, -.15f), t(10.5f, .15f), t(0.f, .15f), wood);
			s.quad(t(2.f, .15f), t(10.3f, .15f), t(10.3f, 1.9f), t(2.f, 1.9f), 0xe3d8bd);
		}
		mill_sails = gl.set_model(-1, s);
	}
	{
		pile p; // small outwork in front of the moat, point towards east
		ring low = {{34.f, 0.f}, {8.f, 30.f}, {-20.f, 24.f}, {-20.f, -24.f}, {8.f, -30.f}}, high = scaled(low, .62f, .62f);
		p.loft(low, 0.f, high, 5.5f, turf);
		p.lid(high, 5.5f, 0xb9a681);
		for(float s : {-1.f, 1.f})
			for(int32_t i = 0; i < 3; ++i) {
				float x = 15.f - float(i) * 6.f, y = s * (3.f + float(i) * 5.5f);
				p.block(box(x, y - .4f, x + 5.f, y + .4f), 6.1f, 6.9f, iron, iron);
				p.block(box(x - .8f, y - .9f, x + 1.6f, y + .9f), 5.5f, 6.3f, wood, wood);
			}
		p.block(box(-11.f, -5.f, -5.f, 5.f), 5.5f, 8.f, bricks[0], turf);
		lunette = gl.set_model(-1, p);
		pile b; // guns on a bastion
		for(int32_t i = -2; i <= 2; ++i) {
			float y = float(i) * 6.f;
			b.block(box(0.f, y - .45f, 6.f, y + .45f), .9f, 1.8f, iron, iron);
			b.block(box(-1.f, y - 1.f, 2.f, y + 1.f), 0.f, 1.f, wood, wood);
		}
		battery = gl.set_model(-1, b);
	}
	{
		pile p;
		poles(p, -16.f, -10.f, 16.f, 10.f, 11.f);
		p.walls(box(-14.f, -8.f, 14.f, 8.f), 0.f, 5.f, bricks[1]);
		for(int32_t i = 0; i < 6; ++i)
			p.block(box(20.f + float(i % 3) * 5.f, -8.f + float(i / 3) * 7.f, 23.5f + float(i % 3) * 5.f, -4.f + float(i / 3) * 7.f), 0.f, 1.6f, i % 2 ? plank : bricks[3], i % 2 ? plank : bricks[3]);
		scaffold = gl.set_model(-1, p);
		pile c; // quayside crane
		c.block(box(-3.f, -3.f, 3.f, 3.f), 0.f, 5.f, 0x5b4c3c, 0x3e352c);
		c.quad({-.5f, 0.f, 5.f}, {.5f, 0.f, 5.f}, {.35f, 13.f, 18.f}, {-.35f, 13.f, 18.f}, iron);
		c.quad({0.f, -.5f, 5.f}, {0.f, .5f, 5.f}, {0.f, 13.3f, 18.f}, {0.f, 12.7f, 18.f}, iron);
		c.walls(around(0.f, 12.6f, .12f, 4), 7.f, 17.6f, iron);
		crane = gl.set_model(-1, c);
	}
}

// ---------- works ----------

void life::build_plant(renderer& gl, size_t i, workshop const& w) {
	auto& o = plants[i];
	o.shown = w;
	o.used = true;
	o.smoke.clear();
	pile p;
	auto seed = int32_t(i);
	uint32_t red = bricks[(i * 2) % 5];
	int32_t n = std::clamp(w.level, 1, 7);
	float hot = w.busy > .05f ? .45f + .55f * std::min(1.f, w.busy) : 0.f;
	auto top = [&](float x, float y, float z, float size, float kind) {
		if(hot > 0.f)
			o.smoke.push_back(puff{x, z, y, size, kind, chance(seed, int32_t(x) + int32_t(y) * 7), hot});
	};
	auto stack = [&](float x, float y, float h) {
		chimney(p, x, y, h, red);
		top(x, y, h, 1.9f, 1.f);
	};
	if(w.standing) {
		float half = 26.f + float(n) * 6.f;
		if(w.kind != trade::shipyard)
			p.block(box(-half - 6.f, -42.f, half + 6.f, 42.f), 0.f, .12f, 0x8d8069, 0x9a8b72);
		switch(w.kind) {
		case trade::mill: // tall blocks full of windows
			for(int32_t k = 0; k < (n + 1) / 2; ++k) {
				float y = -28.f + float(k) * 19.f, h = 16.f + float((k + seed) % 2) * 3.5f;
				p.gable(box(-half, y, half, y + 14.f), h, 4.f, red, slate, windows(3.6f, 2, seed + k, h));
				p.walls(box(half - 9.f, y + 3.f, half - 1.f, y + 11.f), h, h + 7.f, red);
				p.loft(box(half - 9.6f, y + 2.4f, half - .4f, y + 11.6f), h + 7.f, around(half - 5.f, y + 7.f, .1f, 4, -2.356f), h + 12.f, slate);
			}
			p.gable(box(-half, 30.f, -half + 22.f, 40.f), 7.f, 3.f, bricks[(i + 1) % 5], slate, windows(7.f, 2, seed, 7.f));
			for(int32_t k = 0; k < (n + 2) / 3; ++k)
				stack(-half + 30.f + float(k) * 14.f, 35.f, 38.f + float(k * 5));
			break;
		case trade::heavy: // rows of halls and a forest of chimneys
			sawtooth(p, -half, -36.f, half, 14.f, 8.f, red, seed * 9);
			p.gable(box(-half, 20.f, -half + 30.f, 32.f), 11.f, 5.f, bricks[(i + 2) % 5], tile, windows(3.6f, 1, seed * 5, 11.f));
			for(int32_t k = 0; k < n; ++k)
				stack(-half + 40.f + float(k) * 9.5f, 26.f, 32.f + float((k * 7 + seed * 5) % 13));
			break;
		case trade::kiln: // bottle ovens
			for(int32_t k = 0; k < n + 1; ++k) {
				float x = -half + 10.f + float(k) * (2.f * half - 20.f) / float(n), y = 20.f - float(k % 2) * 8.f;
				float prof[][2] = {{7.2f, 0.f}, {7.6f, 5.f}, {6.6f, 11.f}, {3.6f, 17.f}, {2.3f, 21.f}, {2.6f, 23.f}};
				for(int32_t j = 0; j < 5; ++j)
					p.loft(around(x, y, prof[j][0], 14), prof[j][1], around(x, y, prof[j + 1][0], 14), prof[j + 1][1], bricks[size_t(k + seed) % 5]);
				top(x, y, 23.f, 2.f, 1.f);
			}
			sawtooth(p, -half, -36.f, half, -6.f, 7.f, red, seed * 9);
			stack(half - 4.f, 34.f, 36.f);
			break;
		case trade::food: // brewhouse and silos
			p.gable(box(-half, -30.f, half, -12.f), 15.f, 7.f, red, tile, windows(4.2f, 1, seed, 15.f));
			p.gable(box(-half, -8.f, half * .4f, 8.f), 9.f, 5.f, pale, tile, windows(4.2f, 1, seed + 3, 9.f));
			for(int32_t k = 0; k < n + 1; ++k) {
				float x = -half + 6.f + float(k) * 10.5f;
				p.walls(around(x, 24.f, 4.6f, 14), 0.f, 17.f, pale);
				p.loft(around(x, 24.f, 5.f, 14), 17.f, around(x, 24.f, .4f, 14), 21.f, 0x6fa58c);
			}
			stack(half - 6.f, 6.f, 36.f);
			top(-half * .5f, -21.f, 22.f, .9f, 0.f);
			break;
		case trade::timber: // open sheds and stacks of planks
			for(int32_t k = 0; k < (n + 2) / 2; ++k)
				p.gable(box(-half, -34.f + float(k) * 15.f, half * .55f, -23.f + float(k) * 15.f), 6.5f, 4.f, 0x8b7350, slate);
			for(int32_t k = 0; k < 6 + n * 3; ++k) {
				float x = half * .62f + float(k % 3) * 8.f, y = -34.f + float(k / 3) * 9.f;
				if(y < 36.f)
					p.block(box(x, y, x + 6.f, y + 6.5f), 0.f, 2.f + chance(k, seed) * 3.f, k % 2 ? 0xc9a66b : 0xb48f57, 0xd5b67e);
			}
			stack(-half + 8.f, 34.f, 30.f);
			top(-half * .3f, 2.f, 11.f, .9f, 0.f);
			break;
		case trade::chemical: // tanks in iron frames
			sawtooth(p, -half, -36.f, half, -10.f, 8.f, red, seed * 9);
			for(int32_t k = 0; k < (n + 2) / 2; ++k) {
				float x = -half + 14.f + float(k) * 28.f;
				p.block(around(x, 14.f, 10.5f, 20), 0.f, 9.f + float(k % 2) * 4.f, 0x77706a, 0x8f877f);
				for(auto q : around(x, 14.f, 12.f, 8))
					p.walls(around(q.x, q.y, .4f, 4), 0.f, 19.f, iron);
				p.walls(around(x, 14.f, 12.2f, 16), 18.f, 19.f, iron);
			}
			stack(half - 4.f, 34.f, 44.f);
			stack(half - 15.f, 34.f, 38.f);
			break;
		case trade::shipyard: { // slipways with a hull on each, bows to the west
			for(int32_t k = 0; k < std::min(4, (n + 2) / 2); ++k) {
				float y = -38.f + float(k) * 25.f;
				p.block(box(-46.f, y - 7.f, 20.f, y + 7.f), 0.f, 1.2f, 0x7a6a50, 0x8d7b5d);
				float done = .35f + .2f * float((k + seed) % 4);
				ring body = around(0.f, 0.f, 1.f, 12);
				for(auto& q : body)
					q = glm::vec2(-14.f + q.x * 25.f, y + q.y * 4.4f);
				p.loft(scaled(body, 1.f, 1.f), 1.5f, body, 1.5f + 6.f * done, k % 2 ? 0x8a7350 : 0x5c5f60);
				for(int32_t j = 0; j < 9; ++j)
					for(float s : {-1.f, 1.f})
						p.walls(around(-38.f + float(j) * 6.f, y + s * 6.f, .25f, 4), 0.f, 12.f, wood);
				p.block(box(-38.f, y + 5.4f, 10.f, y + 6.6f), 6.f, 6.25f, plank, plank);
				p.block(box(-38.f, y - 6.6f, 10.f, y - 5.4f), 6.f, 6.25f, plank, plank);
			}
			sawtooth(p, 26.f, -40.f, 40.f + float(n) * 4.f, 20.f, 9.f, red, seed * 9);
			stack(32.f, 32.f, 36.f);
			break;
		}
		}
	}
	if(w.progress >= 0.f) { // walls going up behind poles
		float x0 = w.standing ? 36.f + float(n) * 6.f : -20.f, h = 2.f + 11.f * std::min(1.f, w.progress);
		p.block(box(x0 - 5.f, -18.f, x0 + 41.f, 18.f), 0.f, .15f, 0x8d8069, 0x9a8b72);
		p.walls(box(x0, -12.f, x0 + 32.f, 12.f), 0.f, h, red, windows(5.f, 0, 0, h));
		p.walls(box(x0 + 31.6f, -11.6f, x0 + .4f, 11.6f), 0.f, h, bricks[3]);
		poles(p, x0 - 2.f, -14.f, x0 + 34.f, 14.f, h);
	}
	o.model = gl.set_model(o.model, p);
}

// ---------- every frame ----------

void life::settle(look& l, happenings const& h) const {
	// land is filled in when somebody needs it
	int32_t industry = 0;
	bool has_yard = false;
	for(auto const& w : h.works) {
		industry += w.standing ? w.level : 0;
		has_yard |= w.kind == trade::shipyard;
	}
	l.zones[0] = h.rail >= 2 ? 1.f : 0.f;
	l.zones[1] = h.port >= 3 ? 1.f : 0.f;
	l.zones[2] = h.port >= 2 || has_yard ? 1.f : 0.f;
	l.zones[3] = industry >= 8 ? 1.f : 0.f;

	// snow lies from December into March
	float m = h.month < 6.f ? h.month + 12.f : h.month; // 11 is December, 14 is March
	l.snow = h.cold * std::clamp((m - 10.7f) / .7f, 0.f, 1.f) * std::clamp((14.6f - m) / .9f, 0.f, 1.f);
}

void life::update(renderer& gl, look& l, happenings const& h, float dt) {
	if(!made)
		make_models(gl);
	time += dt;
	gl.things.clear();
	gl.smoke.clear();
	auto put = [&](int32_t m, glm::mat4 const& w) { gl.things.push_back(thing{m, w}); };
	float ease = 1.f - std::exp(-dt * 1.4f);

	auto goal = l;
	settle(goal, h);
	for(size_t i = 0; i < 4; ++i)
		l.zones[i] += (goal.zones[i] - l.zones[i]) * ease;
	l.snow += (goal.snow - l.snow) * ease;

	// works
	size_t used = 0, at_yard = 0;
	size_t count = std::min(h.works.size(), here.works.size() + here.yards.size());
	if(plants.size() < count)
		plants.resize(count);
	for(size_t i = 0; i < count; ++i) {
		auto const& w = h.works[i];
		spot s{};
		if(w.kind == trade::shipyard && at_yard < here.yards.size())
			s = here.yards[at_yard++];
		else if(used < here.works.size())
			s = here.works[used++];
		else
			continue;
		if(!plants[i].used || !(plants[i].shown == w))
			build_plant(gl, i, w);
		auto place = stand(s.x, s.y, 0.f, s.turn);
		put(plants[i].model, place);
		for(auto q : plants[i].smoke) { // stored as x, height, y in the model's own frame
			auto v = place * glm::vec4(q.x, q.y, -q.z, 1.f);
			q.x = v.x;
			q.y = v.y;
			q.z = v.z;
			gl.smoke.push_back(q);
		}
	}

	// railway
	for(size_t k = 0; k < tracks.size(); ++k) {
		if(h.rail < (k ? 3 : 1))
			continue;
		auto const& t = tracks[k];
		auto o = t.points[0], d = glm::normalize(t.points[3] - t.points[0]);
		put(rails[k], stand(o.x, o.y));
		put(station[k], stand(o.x, o.y, 0.f, std::atan2(d.y, d.x)));
	}
	struct service {
		size_t line;
		float start;
		int32_t level;
	};
	for(auto s : {service{0, 0.f, 1}, service{0, 1.f, 1}, service{0, .5f, 2}, service{1, .1f, 3}, service{1, 1.1f, 3}, service{0, 1.5f, 4}, service{1, .6f, 5}}) {
		if(h.rail < s.level || s.line >= tracks.size())
			continue;
		auto const& t = tracks[s.line];
		float w = std::fmod(s.start + time * 16.f / t.length(), 2.f);
		bool back = w > 1.f;
		float head = (back ? 2.f - w : w) * t.length(), sign = back ? 1.f : -1.f, off = back ? 3.f : -3.f;
		for(int32_t i = 0; i < 7; ++i) {
			auto q = t.at(head + sign * float(i) * 10.4f);
			float x = q.x - q.w * off, y = q.y + q.z * off, turn = std::atan2(q.w, q.z) - pi * .5f + (back ? pi : 0.f);
			put(i ? wagon[i % 3] : engine, stand(x, y, .3f, turn));
			if(i == 0)
				gl.smoke.push_back(cloud(x, y, 6.4f, .42f, 0.f));
		}
	}
	if(h.rail_rising && !tracks.empty()) {
		auto q = tracks[0].at(h.rail < 1 ? 30.f : 190.f);
		put(scaffold, stand(q.x - q.w * 24.f, q.y + q.z * 24.f, 0.f, std::atan2(q.w, q.z)));
	}

	// ships
	auto afloat = [&](int32_t model, float x, float y, float turn, float size, int32_t i) {
		float f = float(i);
		auto w = stand(x, y, std::sin(time * .8f + f) * .12f, turn - pi * .5f, size);
		w = glm::rotate(w, std::sin(time * .7f + f) * .014f, glm::vec3(0.f, 0.f, 1.f));
		put(model, glm::rotate(w, std::sin(time * .9f + f * 2.f) * .01f, glm::vec3(1.f, 0.f, 0.f)));
	};
	auto steamy = [&](int32_t i) { return chance(i, 5) < h.steam; };
	int32_t berths = std::clamp(3 + int32_t(h.people / 60000.f) + h.port * 2, 3, 18);
	if(h.blockaded)
		berths = 18; // nobody gets out
	berths = std::min(berths, int32_t(here.quay.size()));
	for(int32_t i = 0; i < berths; ++i) {
		bool st = steamy(i);
		auto const& q = here.quay[size_t(i)];
		afloat(st ? steamer : bare, q.x, q.y, q.turn, 1.f, i);
		if(st && i % 3 == 0)
			gl.smoke.push_back(cloud(q.x, q.y, 15.f, .45f, 0.f, .7f));
	}
	int32_t men_of_war = std::min(int32_t(here.navy.size() + here.anchorage.size()), h.sailing_warships + h.steam_warships);
	for(int32_t i = 0; i < men_of_war; ++i) {
		bool st = i >= h.sailing_warships;
		auto const& q = size_t(i) < here.navy.size() ? here.navy[size_t(i)] : here.anchorage[size_t(i) - here.navy.size()]; // the rest ride at anchor
		afloat(st ? ironclad : ship_of_line, q.x, q.y, q.turn, 1.45f, i + 30);
		if(st && i % 2 == 0)
			gl.smoke.push_back(cloud(q.x, q.y, 20.f, .7f, 1.f, .6f));
	}
	if(!h.blockaded && !sea_lane.along.empty()) {
		int32_t n = std::clamp(2 + int32_t(h.people / 90000.f) + h.port, 2, 12);
		for(int32_t i = 0; i < n; ++i) {
			bool back = i % 2 == 1;
			float u = float(i) / float(n) + time * .0011f * (1.f + float(i % 3) * .12f);
			u -= std::floor(u);
			auto q = sea_lane.at((back ? 1.f - u : u) * sea_lane.length());
			float o = back ? 20.f : -20.f, turn = std::atan2(q.w, q.z) + (back ? pi : 0.f);
			bool st = steamy(i + 50);
			float x = q.x - q.w * o, y = q.y + q.z * o;
			afloat(st ? steamer : sail, x, y, turn, 1.15f, i + 70);
			if(st)
				gl.smoke.push_back(cloud(x, y, 16.5f, .6f, 1.f, .7f));
		}
	} else if(h.blockaded) { // an enemy line out at sea
		for(size_t i = 0; i < here.blockade.size(); ++i)
			afloat(h.steam > .5f ? ironclad : ship_of_line, here.blockade[i].x, here.blockade[i].y, here.blockade[i].turn, 1.6f, int32_t(i) + 90);
	}
	if(!here.quay.empty()) {
		size_t cranes = std::min(here.cranes.size(), size_t(std::max(0, h.port)) * 2);
		for(size_t i = 0; i < cranes; ++i) {
			auto const& q = here.cranes[i * 7 % here.cranes.size()];
			put(crane, stand(q.x, q.y, 0.f, q.turn - pi * .5f + (i % 2 ? .4f : -.2f)));
		}
		if(h.port_rising) {
			auto const& q = here.quay[here.quay.size() / 2];
			put(scaffold, stand(q.x - std::sin(q.turn) * 34.f, q.y + std::cos(q.turn) * 34.f, 0.f, q.turn));
		}
	}

	// walls, mills and guns
	if(h.colour != flag_colour || flag < 0) {
		flag_colour = h.colour;
		pile p;
		p.walls(around(0.f, 0.f, .22f, 5), 0.f, 17.f, wood);
		p.quad({0.f, 0.f, 11.f}, {8.f, .8f, 10.6f}, {8.f, .8f, 16.f}, {0.f, 0.f, 16.6f}, h.colour);
		flag = gl.set_model(flag, p);
	}
	if(l.walls > .5f) {
		float up = here.wall_top * l.walls;
		for(size_t i = 0; i < here.bastions.size(); ++i) {
			auto const& b = here.bastions[i];
			if(here.ramparts && here.mills && i % 2 == 0) {
				put(mill_body, stand(b.x, b.y, up, b.turn));
				auto s = stand(b.x + std::cos(b.turn) * 3.6f, b.y + std::sin(b.turn) * 3.6f, up + 10.8f, b.turn - pi * .5f);
				put(mill_sails, glm::rotate(s, time * .7f + float(i), glm::vec3(0.f, 0.f, 1.f)));
			} else if(here.ramparts)
				put(battery, stand(b.x + std::cos(b.turn) * 10.f, b.y + std::sin(b.turn) * 10.f, up - .6f, b.turn));
			if(i % 3 == 1)
				put(flag, stand(b.x - std::cos(b.turn) * (here.ramparts ? 8.f : 0.f), b.y - std::sin(b.turn) * (here.ramparts ? 8.f : 0.f), up - .4f, .4f));
		}
		size_t outworks = std::min(here.outworks.size(), size_t(std::max(0, h.fort - 1)) * 3);
		for(size_t i = 0; i < outworks; ++i)
			put(lunette, stand(here.outworks[i].x, here.outworks[i].y, 0.f, here.outworks[i].turn));
	}
	if(h.fort_rising && !here.bastions.empty()) {
		auto const& b = here.bastions[here.bastions.size() / 2];
		put(scaffold, stand(b.x + std::cos(b.turn) * 62.f, b.y + std::sin(b.turn) * 62.f, 0.f, b.turn + pi * .5f));
	}

	// armies, sieges and trouble
	if(h.friends > 0 && (camp < 0 || camp_colour != h.colour)) {
		camp_colour = h.colour;
		pile p;
		tents(p, h.colour);
		camp = gl.set_model(camp, p);
	}
	if(h.foes > 0 && (foe_camp < 0 || foe_camp_colour != h.foe_colour)) {
		foe_camp_colour = h.foe_colour;
		pile p;
		tents(p, h.foe_colour);
		foe_camp = gl.set_model(foe_camp, p);
	}
	// regiments pitch their tents on the nearest free ground outside the town
	float town = here.sprawling ? city_reach(h.people) : 0.f;
	auto encamp = [&](std::vector<spot> const& ground, int32_t regiments, int32_t model, bool firing) {
		int32_t n = 0;
		for(auto const& s : ground) {
			if(n >= std::min(regiments, 16))
				break;
			if(glm::length(glm::vec2(s.x, s.y)) < town + 130.f)
				continue;
			put(model, stand(s.x, s.y, 0.f, s.turn));
			gl.smoke.push_back(cloud(s.x + 10.f, s.y + 20.f, 1.f, .22f, 0.f, .8f));
			if(firing && n < 6)
				gl.smoke.push_back(cloud(s.x + 34.f, s.y - 20.f, 1.5f, 1.6f, 3.f));
			++n;
		}
	};
	encamp(here.friends, h.friends, camp, false);
	encamp(here.foes, h.foes, foe_camp, h.siege > 0.f);
	int32_t burning = 0;
	if(h.siege > 0.f)
		burning = 2 + int32_t(h.siege * 10.f);
	if(h.taken)
		burning = std::max(burning, 4);
	if(h.rebels)
		burning = std::max(burning, 7);
	if(h.anger > 5.f)
		burning = std::max(burning, int32_t(h.anger) - 4);
	for(int32_t i = 0; i < std::min(burning, int32_t(here.fires.size())); ++i) {
		auto const& f = here.fires[size_t(i)];
		gl.smoke.push_back(cloud(f.x, f.y, 8.f, 4.2f, 2.f));
		gl.smoke.push_back(cloud(f.x + 16.f, f.y - 9.f, 7.f, 3.f, 2.f));
		gl.smoke.push_back(cloud(f.x - 13.f, f.y - 12.f, 7.f, 2.6f, 2.f));
		gl.smoke.push_back(cloud(f.x + 3.f, f.y, 24.f, 4.6f, 1.f));
		gl.smoke.push_back(cloud(f.x + 12.f, f.y - 7.f, 20.f, 3.2f, 1.f));
	}
}

} // namespace city_view
