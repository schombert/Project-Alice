#pragma once
// Draws one province as a town you can float over. Knows nothing about the game state:
// it gets a baked town file, four pictures, a camera and a handful of numbers.
#include <cstdint>
#include <cstring>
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
	bool load(char const* data, size_t size, picture land, picture town, picture mask, picture far_land);
	void draw(int32_t width, int32_t height, camera const& c, look const& l, GLuint target);
	void unload();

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
	GLuint sheet_vao = 0, empty_vao = 0;
	GLuint tex[4] = {0, 0, 0, 0};
	GLuint shadow_fbo = 0, shadow_tex = 0;
	GLuint p_town = 0, p_tree = 0, p_earth = 0, p_ground = 0, p_sky = 0, p_town_s = 0, p_tree_s = 0, p_earth_s = 0;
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
	glm::vec3 eye;
	float fog_near = 1000.f, fog_far = 9000.f;
};

} // namespace city_view
