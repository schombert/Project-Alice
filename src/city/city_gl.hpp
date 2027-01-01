#pragma once
// Draws one province as a town you can float over. Knows nothing about the game state:
// it gets a baked town file, four pictures, a camera and a handful of numbers.
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>
#include "glew.h"
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

namespace city_view {

struct picture {
	uint8_t const* rgba = nullptr; // 4 channels, first row is north
	int32_t w = 0;
	int32_t h = 0;
};

struct look { // what the town should look like right now
	float year = 1836.f;  // the real year the city was this big
	float walls = 1.f;    // 0 = gone, 1 = standing
	float time = 0.f;     // seconds, for water and clouds
	int32_t hour = 0;     // 0 morning, 1 noon, 2 dusk, 3 night
	float snow = 0.f;     // 0 none, 1 midwinter
	float zones[4] = {0.f, 0.f, 0.f, 0.f}; // filled-in land: rail yards, north harbour, shipyards, industrial quay
};

using ring = std::vector<glm::vec2>; // corners counter-clockwise, x east and y north, in metres

// Collects walls and roofs for one thing. Coordinates are x east, y north, z up.
struct pile {
	struct corner {
		float x, y, z;
		int8_t n[4];
		uint8_t colour[4];
		uint8_t info[4]; // storey height x 10, window style, seed, wall height x 2
	};
	std::vector<corner> corners;
	std::vector<uint32_t> order;

	void quad(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, uint32_t colour, glm::u8vec4 info = glm::u8vec4(0));
	void walls(ring const& r, float z0, float z1, uint32_t colour, glm::u8vec4 info = glm::u8vec4(0));
	void loft(ring const& low, float z0, ring const& high, float z1, uint32_t colour);
	void lid(ring const& r, float z, uint32_t colour); // for shapes without dents
	void block(ring const& r, float z0, float z1, uint32_t colour, uint32_t top, glm::u8vec4 info = glm::u8vec4(0));
	void gable(ring r, float eave, float rise, uint32_t wall, uint32_t roof, glm::u8vec4 info = glm::u8vec4(0));
};

struct thing { // a model standing somewhere
	int32_t model = -1;
	glm::mat4 where = glm::mat4(1.f);
};

struct puff { // sixteen clouds drifting from one spot
	float x, y, z, size;
	float kind;     // 0 steam, 1 soot, 2 flames, 3 gun smoke
	float seed, strength;
};

struct camera {
	float x = 250.f, y = -170.f; // metres east and north of the middle
	float distance = 1500.f;
	float heading = 0.95f;       // 0 = looking north
	float pitch = 0.36f;
};

class renderer {
public:
	bool ready() const {
		return vao != 0;
	}
	std::string const& error() const {
		return message;
	}
	bool load(char const* data, size_t size, picture land, picture town, picture mask, picture far_land, picture zone);
	int32_t set_model(int32_t id, pile const& p); // id -1 makes a new one
	void draw(int32_t width, int32_t height, camera const& c, look const& l, GLuint target);
	void unload();
	// Where a spot (x east, y north, z up) was in the last picture: x and y from 0 to 1 from the top left,
	// z the distance to the camera. Nothing if it was outside the picture. Houses in front don't count.
	std::optional<glm::vec3> on_screen(glm::vec3 spot) const;

	// what the game has put here; refilled every frame
	std::vector<thing> things;
	std::vector<puff> smoke;

private:
	struct part {
		float x, z;
		uint32_t first, count, base;
	};
	struct earthwork {
		GLuint vao = 0, vbo = 0, ibo = 0;
		GLsizei count = 0;
	};
	std::string message;
	std::vector<part> parts;
	GLuint vao = 0, vbo = 0, ibo = 0;
	GLuint tree_vao = 0, tree_vbo = 0, tree_inst = 0;
	GLsizei tree_verts = 0, tree_count = 0;
	earthwork west, east;
	std::vector<earthwork> models;
	GLuint sheet_vao = 0, empty_vao = 0;
	GLuint smoke_vao = 0, smoke_vbo = 0;
	GLuint tex[5] = {0, 0, 0, 0, 0};
	GLuint shadow_fbo = 0, shadow_tex = 0;
	GLuint p_town = 0, p_tree = 0, p_earth = 0, p_ground = 0, p_sky = 0, p_smoke = 0, p_town_s = 0, p_tree_s = 0, p_earth_s = 0;
	bool first_frame = true;
	struct sky_state {
		glm::vec3 dir, sun, up, down, top, low;
		float sun_i, hemi_i, night;
	} sky = {};

	GLuint program(char const* vs, char const* fs);
	GLuint make_texture(picture p, bool srgb);
	void make_trees(int16_t const* t, size_t n);
	void make_earth(earthwork& e, int16_t const* v, size_t nv, uint32_t const* ix, size_t ni);
	void scene(glm::mat4 const& vp, look const& l, bool shadow);
	void common(GLuint p, glm::mat4 const& vp, look const& l);
	glm::mat4 shadow_vp;
	glm::mat4 seen = glm::mat4(1.f); // the camera of the last picture
	glm::vec3 eye;
	float fog_near = 1000.f, fog_far = 9000.f;
};

} // namespace city_view
