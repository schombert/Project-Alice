#include "city_gl.hpp"
#include <algorithm>
#include <cmath>

namespace city_view {

namespace {
constexpr float half_size = 3400.f;  // the detailed ground is 6.8 km square
constexpr int32_t shadow_size = 3072;

char const* const head = "#version 430 core\n";

// How much of a thing is standing: it rises at its birth year, sinks at its death year,
// and may depend on the city walls being gone (1) or standing (2).
char const* const life_fn = R"(
uniform float year, walls;
float alive(vec4 life) {
	float g = smoothstep(0., 1., (year - life.x) / 2.2 + .15) * (1. - smoothstep(0., 1., (year - life.y) / 1.2));
	if(life.z > .5 && life.z < 1.5) g *= 1. - walls;
	if(life.z > 1.5) g *= walls;
	return g;
}
)";

char const* const light_fn = R"(
uniform vec3 sun_dir, sun_col, hemi_up, hemi_down, sky_top, sky_low, eye;
uniform float night, time, fog_near, fog_far;
uniform mat4 shadow_vp;
uniform sampler2DShadow shadow_map;
float hh(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float ns(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); return mix(mix(hh(i), hh(i + vec2(1, 0)), f.x), mix(hh(i + vec2(0, 1)), hh(i + vec2(1, 1)), f.x), f.y); }
float shade(vec3 w, vec3 n) {
	vec4 s = shadow_vp * vec4(w + n * .9, 1.);
	vec3 q = s.xyz * .5 + .5;
	if(q.x < 0. || q.y < 0. || q.x > 1. || q.y > 1. || q.z > 1.) return 1.;
	float t = 1. / 3072., r = 0.;
	for(int i = -1; i <= 1; ++i) for(int j = -1; j <= 1; ++j) r += texture(shadow_map, vec3(q.xy + vec2(i, j) * t, q.z - .0006));
	return r / 9.;
}
vec3 lit(vec3 albedo, vec3 n, vec3 w) {
	float d = max(dot(n, sun_dir), 0.);
	vec3 irr = sun_col * d * (d > 0. ? shade(w, n) : 0.) + mix(hemi_down, hemi_up, .5 * n.y + .5);
	return albedo * irr / 3.14159;
}
vec4 finish(vec3 c, vec3 w) {
	float f = smoothstep(fog_near, fog_far, length(w - eye));
	c = mix(c, sky_low, f);
	return vec4(mix(c * 12.92, 1.055 * pow(max(c, vec3(0.)), vec3(1. / 2.4)) - .055, step(.0031308, c)), 1.);
}
)";

char const* const town_vs = R"(
layout(location = 0) in vec4 pos; layout(location = 1) in vec4 life; layout(location = 2) in vec4 nrm; layout(location = 3) in vec4 col; layout(location = 4) in vec4 info;
uniform mat4 vp; uniform vec2 at;
out vec3 w, n, c, local; out vec4 inf;
void main() {
	local = pos.xyz * .05; float up = alive(life); vec3 p = local; p.y *= up;
	if(up < .004) p = vec3(0., -900., 0.);
	w = p + vec3(at.x, 0., at.y); n = nrm.xyz; c = col.rgb; inf = info; gl_Position = vp * vec4(w, 1.);
}
)";
char const* const town_fs = R"(
in vec3 w, n, c, local; in vec4 inf; out vec4 o;
float hs(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
float bx(vec2 f, vec2 a, vec2 b, vec2 s) { vec2 q = clamp((f - a) / s + .5, 0., 1.) * clamp((b - f) / s + .5, 0., 1.); return q.x * q.y; }
void main() {
	vec3 m = normalize(n), col = c; float glow = 0.;
	if(abs(m.y) < .35) {
		col *= mix(.66, 1., smoothstep(0., 7., local.y)); float st = floor(inf.y + .5);
		if(st > .5) {
			float sp = st < 1.5 ? 2.3 : 4.2, sh = max(2., floor(inf.x + .5) * .1);
			vec2 g = vec2(dot(local.xz, normalize(vec2(m.z, -m.x) + 1e-5)) / sp, local.y / sh), f = fract(g), s = max(fwidth(g), vec2(1e-4)), id = floor(g);
			float on = step((id.y + .86) * sh, inf.w * .5), k = 1. - smoothstep(.3, .75, max(s.x, s.y));
			vec2 a = st < 1.5 ? vec2(.28, .27) : vec2(.15, .25), b = st < 1.5 ? vec2(.72, .84) : vec2(.85, .82);
			float fr = bx(f, a, b, s), pn = bx(f, a + vec2(.045, .035), b - vec2(.045, .035), s);
			pn *= 1. - bx(f, vec2(.475, 0.), vec2(.525, 1.), s); pn *= 1. - bx(f, vec2(0., .61), vec2(1., .65), s);
			float h = hs(id + floor(inf.z + .5)), area = (b.x - a.x) * (b.y - a.y); vec3 gl = mix(vec3(.045, .055, .065), vec3(.15, .18, .2), h * h);
			col = mix(col, mix(vec3(.72, .69, .62), gl, pn), fr * on * k); col = mix(col, mix(col, gl, area * .55), on * (1. - k));
			glow = on * mix(area * .3, pn * step(.5, h) * (.5 + .5 * fract(h * 7.)), k);
		}
	}
	if(!gl_FrontFacing) m = -m;
	o = finish(lit(col, m, w) + vec3(1., .58, .2) * glow * night * 1.25, w);
}
)";
char const* const tree_vs = R"(
layout(location = 0) in vec3 pos; layout(location = 1) in vec4 nrm; layout(location = 2) in vec4 where; layout(location = 3) in vec3 life;
uniform mat4 vp; out vec3 w, n, c;
void main() {
	float up = alive(vec4(life, 0.)); vec3 p = vec3(pos.x * where.w * .1, pos.y * where.z * .1 * up, pos.z * where.w * .1);
	if(up < .004) p.y = -900.;
	w = p + vec3(where.x / 8., life.z > 1.5 ? 8.4 * walls : 0., -where.y / 8.); n = nrm.xyz;
	float k = fract(sin(where.x * 12.9 + where.y * 7.1) * 437.5); c = mix(vec3(.155, .235, .075), vec3(.28, .36, .12), k) * nrm.w; gl_Position = vp * vec4(w, 1.);
}
)";
char const* const plain_fs = R"(
in vec3 w, n, c; out vec4 o;
void main() { o = finish(lit(c, normalize(n), w), w); }
)";
char const* const earth_vs = R"(
layout(location = 0) in vec3 pos; layout(location = 1) in vec3 nrm;
uniform mat4 vp; uniform float rise; out vec3 w, n, c;
void main() { w = vec3(pos.x, pos.y * rise, pos.z); n = nrm; c = mix(vec3(.19, .26, .095), vec3(.29, .35, .13), clamp(pos.y / 8., 0., 1.)); gl_Position = vp * vec4(w, 1.); }
)";
char const* const ground_vs = R"(
layout(location = 0) in vec2 pos; uniform mat4 vp; uniform float extent; out vec3 w;
void main() { w = vec3(pos.x * extent, 0., pos.y * extent); gl_Position = vp * vec4(w, 1.); }
)";
char const* const ground_fs = R"(
in vec3 w; out vec4 o; uniform sampler2D land, town, mask, outer; uniform int wide;
void main() {
	vec3 c; float moat = 0.;
	if(wide == 1) { if(max(abs(w.x), abs(w.z)) < 3399.5) discard; c = texture(outer, clamp((w.xz + 10000.) / 20000., .002, .998)).rgb; }
	else {
		vec2 q = (w.xz + 3400.) / 6800.; c = texture(land, q).rgb; vec3 k = texture(mask, q).rgb; float yr = 1740. + k.r * 255.;
		float t = smoothstep(-2., 2., year - yr) * step(yr, 1990.) * (1. - smoothstep(.15, .6, k.g * walls));
		vec3 tw = texture(town, q).rgb; tw *= .9 + .2 * ns(w.xz * .8); c *= .92 + .16 * ns(w.xz * .35);
		c = mix(c, tw, t); c = mix(c, vec3(.1, .2, .19), smoothstep(.3, .7, k.b) * smoothstep(.3, .9, walls));
	}
	float wet = smoothstep(.03, .085, c.b - c.r); vec3 add = vec3(0.);
	if(wet > .01) {
		vec2 p = w.xz; float fade = 1. - smoothstep(600., 3500., length(w - eye));
		vec3 n = normalize(vec3((ns(p * .16 + time * .5) - ns(p * .16 + vec2(4.1, 0.) + time * .4)) * .22 * fade + .0001, 1., (ns(p.yx * .19 - time * .45) - ns(p.yx * .19 + vec2(3.3, 0.) - time * .5)) * .22 * fade));
		vec3 v = normalize(eye - w), r = reflect(-v, n); float fr = .04 + .8 * pow(1. - max(v.y, 0.), 4.);
		add = wet * (mix(sky_low, sky_top, clamp(r.y * 1.4, 0., 1.)) * fr + sun_col / 3. * min(pow(max(dot(r, sun_dir), 0.), 160.) * .9, .55) * fade); c = mix(c, c * (1. - fr), wet);
	}
	o = finish(lit(c, vec3(0., 1., 0.), w) + add, w);
}
)";
char const* const sky_vs = R"(
uniform mat4 inv; out vec3 d;
void main() { vec2 p = vec2(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1.); vec4 a = inv * vec4(p, 1., 1.); d = a.xyz / a.w - eye_pos; gl_Position = vec4(p, .99999, 1.); }
)";
char const* const sky_fs = R"(
in vec3 d; out vec4 o;
void main() {
	vec3 v = normalize(d); float h = max(v.y, 0.); vec3 c = mix(sky_low, sky_top, pow(smoothstep(0., .42, h), .7)); float s = max(dot(v, sun_dir), 0.); vec3 sc = sun_col / 3.;
	c += sc * (pow(s, 900.) * 3. * (1. - night) + pow(s, 9.) * .22);
	vec2 p = v.xz / (h + .16) * 1.5 + time * .004; float n = ns(p) * .5 + ns(p * 2.3) * .28 + ns(p * 5.1) * .15 + ns(p * 11.) * .07; float cl = smoothstep(.5, .78, n) * smoothstep(.01, .12, h);
	c = mix(c, mix(sky_low * 1.08 + sc * .12, vec3(.1, .12, .2), night * .8), cl * .62); c += step(.9975, hh(floor(v.xz / (h + .3) * 220.))) * night * smoothstep(.1, .4, h) * .7;
	o = vec4(mix(c * 12.92, 1.055 * pow(max(c, vec3(0.)), vec3(1. / 2.4)) - .055, step(.0031308, c)), 1.);
}
)";
char const* const none_fs = "void main() { }\n";

glm::vec3 hex(uint32_t v) {
	auto f = [](uint32_t c) { float x = float(c & 255) / 255.f; return x < .04045f ? x / 12.92f : std::pow((x + .055f) / 1.055f, 2.4f); };
	return glm::vec3(f(v >> 16), f(v >> 8), f(v));
}
void u1(GLuint p, char const* n, float v) { glUniform1f(glGetUniformLocation(p, n), v); }
void u3(GLuint p, char const* n, glm::vec3 v) { glUniform3fv(glGetUniformLocation(p, n), 1, glm::value_ptr(v)); }
void um(GLuint p, char const* n, glm::mat4 const& m) { glUniformMatrix4fv(glGetUniformLocation(p, n), 1, GL_FALSE, glm::value_ptr(m)); }
void ui(GLuint p, char const* n, int32_t v) { glUniform1i(glGetUniformLocation(p, n), v); }
} // namespace

GLuint renderer::program(char const* vs, char const* fs) {
	auto one = [&](GLenum kind, std::string const& src) {
		auto s = glCreateShader(kind); auto t = src.c_str(); glShaderSource(s, 1, &t, nullptr); glCompileShader(s);
		GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if(!ok) { char log[2048]; glGetShaderInfoLog(s, 2048, nullptr, log); message += log; }
		return s;
	};
	bool lights = fs != none_fs;
	std::string v = std::string(head) + (vs == sky_vs ? "uniform vec3 eye_pos;\n" : life_fn) + vs;
	std::string f = std::string(head) + (fs == ground_fs ? "uniform float year, walls;\n" : "") + (lights ? light_fn : "") + fs;
	auto a = one(GL_VERTEX_SHADER, v), b = one(GL_FRAGMENT_SHADER, f); auto p = glCreateProgram(); glAttachShader(p, a); glAttachShader(p, b); glLinkProgram(p);
	GLint ok = 0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if(!ok) { char log[2048]; glGetProgramInfoLog(p, 2048, nullptr, log); message += log; }
	glDeleteShader(a); glDeleteShader(b);
	return p;
}

GLuint renderer::make_texture(picture p, bool srgb) {
	GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, p.w, p.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, p.rgba); glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, srgb ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); if(srgb) glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8.f);
	return t;
}

void renderer::make_trees(int16_t const* t, size_t n) {
	// a ball of leaves made from a twice-split octahedron, on a four-sided trunk
	std::vector<float> v; auto push = [&](glm::vec3 p, glm::vec3 nr, float k) { for(float f : {p.x, p.y, p.z, nr.x, nr.y, nr.z, k}) v.push_back(f); };
	auto crown = [&](glm::vec3 a) { a = glm::normalize(a); push(glm::vec3(a.x, .64f + a.y * .36f, a.z), a, .62f + .38f * (a.y + 1.f) * .5f); };
	auto split = [&](auto&& self, glm::vec3 a, glm::vec3 b, glm::vec3 c, int d) -> void {
		if(d == 0) { crown(a); crown(b); crown(c); return; }
		auto ab = glm::normalize(a + b), bc = glm::normalize(b + c), ca = glm::normalize(c + a); self(self, a, ab, ca, d - 1); self(self, ab, b, bc, d - 1); self(self, ca, bc, c, d - 1); self(self, ab, bc, ca, d - 1);
	};
	for(float y : {1.f, -1.f}) for(int i = 0; i < 4; ++i) { float a = float(i) * 1.5707963f, b = a + 1.5707963f; split(split, {std::cos(a), 0.f, std::sin(a)}, {0.f, y, 0.f}, {std::cos(b), 0.f, std::sin(b)}, 1); }
	for(int i = 0; i < 4; ++i) { float a = float(i) * 1.5707963f, b = a + 1.5707963f; glm::vec3 p(std::cos(a) * .12f, 0.f, std::sin(a) * .12f), q(std::cos(b) * .12f, 0.f, std::sin(b) * .12f), up(0.f, .4f, 0.f), m = glm::normalize(p + q); push(p, m, .45f); push(q, m, .45f); push(q + up, m, .45f); push(p, m, .45f); push(q + up, m, .45f); push(p + up, m, .45f); }
	tree_verts = GLsizei(v.size() / 7); tree_count = GLsizei(n); glGenVertexArrays(1, &tree_vao); glBindVertexArray(tree_vao);
	glGenBuffers(1, &tree_vbo); glBindBuffer(GL_ARRAY_BUFFER, tree_vbo); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * 4), v.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 28, nullptr); glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 28, reinterpret_cast<void*>(12));
	glGenBuffers(1, &tree_inst); glBindBuffer(GL_ARRAY_BUFFER, tree_inst); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(n * 14), t, GL_STATIC_DRAW);
	glVertexAttribPointer(2, 4, GL_SHORT, GL_FALSE, 14, nullptr); glVertexAttribPointer(3, 3, GL_SHORT, GL_FALSE, 14, reinterpret_cast<void*>(8)); glVertexAttribDivisor(2, 1); glVertexAttribDivisor(3, 1);
	for(GLuint i = 0; i < 4; ++i) glEnableVertexAttribArray(i);
}

void renderer::make_earth(earthwork& e, int16_t const* s, size_t nv, uint32_t const* ix, size_t ni) {
	std::vector<glm::vec3> p(nv), n(nv, glm::vec3(0.f));
	for(size_t i = 0; i < nv; ++i) p[i] = glm::vec3(float(s[3 * i]) / 8.f, float(s[3 * i + 2]) / 100.f - .05f, -float(s[3 * i + 1]) / 8.f);
	for(size_t i = 0; i + 2 < ni; i += 3) { auto f = glm::cross(p[ix[i + 1]] - p[ix[i]], p[ix[i + 2]] - p[ix[i]]); for(int k = 0; k < 3; ++k) n[ix[i + size_t(k)]] += f; }
	std::vector<glm::vec3> v; v.reserve(nv * 2); for(size_t i = 0; i < nv; ++i) { auto m = glm::normalize(n[i] + glm::vec3(0.f, 1e-5f, 0.f)); v.push_back(p[i]); v.push_back(m.y < 0.f ? -m : m); }
	glGenVertexArrays(1, &e.vao); glBindVertexArray(e.vao); glGenBuffers(1, &e.vbo); glBindBuffer(GL_ARRAY_BUFFER, e.vbo); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * 12), v.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, nullptr); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, reinterpret_cast<void*>(12)); glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
	glGenBuffers(1, &e.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, e.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(ni * 4), ix, GL_STATIC_DRAW); e.count = GLsizei(ni);
}

bool renderer::load(char const* data, size_t size, picture land, picture town, picture mask, picture far_land) {
	unload(); uint32_t hd[3];
	if(size < 16 || std::memcmp(data, "CITY", 4) != 0) { message = "not a town file"; return false; }
	std::memcpy(hd, data + 4, 12); if(hd[0] != 1 || hd[1] > 4096 || hd[2] != 7) { message = "unknown town file version"; return false; }
	size_t at = 16, need = at + size_t(hd[1]) * sizeof(part) + 7 * 4; if(size < need) { message = "town file is cut short"; return false; }
	parts.resize(hd[1]); std::memcpy(parts.data(), data + at, hd[1] * sizeof(part)); at += hd[1] * sizeof(part);
	uint32_t len[7]; std::memcpy(len, data + at, 28); at += 28; char const* blk[7]; for(int i = 0; i < 7; ++i) { if(len[i] > size - at) { message = "town file is cut short"; parts.clear(); return false; } blk[i] = data + at; at += len[i]; }
	for(auto const& p : parts) if((size_t(p.first) + p.count) * 4 > len[1]) { message = "town file is damaged"; parts.clear(); return false; }
	p_town = program(town_vs, town_fs); p_tree = program(tree_vs, plain_fs); p_earth = program(earth_vs, plain_fs); p_ground = program(ground_vs, ground_fs); p_sky = program(sky_vs, sky_fs);
	p_town_s = program(town_vs, none_fs); p_tree_s = program(tree_vs, none_fs); p_earth_s = program(earth_vs, none_fs); if(!message.empty()) { unload(); return false; }
	glGenVertexArrays(1, &vao); glBindVertexArray(vao); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, len[0], blk[0], GL_STATIC_DRAW);
	glVertexAttribPointer(0, 4, GL_SHORT, GL_FALSE, 28, nullptr); glVertexAttribPointer(1, 4, GL_SHORT, GL_FALSE, 28, reinterpret_cast<void*>(8)); glVertexAttribPointer(2, 4, GL_BYTE, GL_TRUE, 28, reinterpret_cast<void*>(16)); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, 28, reinterpret_cast<void*>(20)); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_FALSE, 28, reinterpret_cast<void*>(24));
	for(GLuint i = 0; i < 5; ++i) glEnableVertexAttribArray(i);
	glGenBuffers(1, &ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, len[1], blk[1], GL_STATIC_DRAW);
	auto copy16 = [&](int i) { std::vector<int16_t> r(len[i] / 2); std::memcpy(r.data(), blk[i], r.size() * 2); return r; }; auto copy32 = [&](int i) { std::vector<uint32_t> r(len[i] / 4); std::memcpy(r.data(), blk[i], r.size() * 4); return r; };
	auto tr = copy16(2); make_trees(tr.data(), tr.size() / 7); { auto v = copy16(3); auto x = copy32(4); make_earth(west, v.data(), v.size() / 3, x.data(), x.size()); } { auto v = copy16(5); auto x = copy32(6); make_earth(east, v.data(), v.size() / 3, x.data(), x.size()); }
	float sq[] = {-1, -1, 1, 1, 1, -1, -1, -1, -1, 1, 1, 1}; GLuint sb; glGenVertexArrays(1, &sheet_vao); glBindVertexArray(sheet_vao); glGenBuffers(1, &sb); glBindBuffer(GL_ARRAY_BUFFER, sb); glBufferData(GL_ARRAY_BUFFER, sizeof(sq), sq, GL_STATIC_DRAW); glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8, nullptr); glEnableVertexAttribArray(0);
	glGenVertexArrays(1, &empty_vao); tex[0] = make_texture(land, true); tex[1] = make_texture(town, true); tex[2] = make_texture(mask, false); tex[3] = make_texture(far_land, true);
	glGenTextures(1, &shadow_tex); glBindTexture(GL_TEXTURE_2D, shadow_tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadow_size, shadow_size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
	GLint old = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old); glGenFramebuffers(1, &shadow_fbo); glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadow_tex, 0); glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE); glBindFramebuffer(GL_FRAMEBUFFER, GLuint(old));
	glBindVertexArray(0); glBindTexture(GL_TEXTURE_2D, 0); first_frame = true; return true;
}

void renderer::unload() {
	for(GLuint* v : {&vao, &tree_vao, &west.vao, &east.vao, &sheet_vao, &empty_vao}) if(*v) { glDeleteVertexArrays(1, v); *v = 0; }
	for(GLuint* b : {&vbo, &ibo, &tree_vbo, &tree_inst, &west.vbo, &west.ibo, &east.vbo, &east.ibo}) if(*b) { glDeleteBuffers(1, b); *b = 0; }
	for(GLuint* t : {&tex[0], &tex[1], &tex[2], &tex[3], &shadow_tex}) if(*t) { glDeleteTextures(1, t); *t = 0; }
	for(GLuint* p : {&p_town, &p_tree, &p_earth, &p_ground, &p_sky, &p_town_s, &p_tree_s, &p_earth_s}) if(*p) { glDeleteProgram(*p); *p = 0; }
	if(shadow_fbo) { glDeleteFramebuffers(1, &shadow_fbo); shadow_fbo = 0; } parts.clear();
}

void renderer::common(GLuint p, glm::mat4 const& vp, look const& l) {
	glUseProgram(p); um(p, "vp", vp); um(p, "shadow_vp", shadow_vp); u1(p, "year", l.year); u1(p, "walls", l.walls); u1(p, "time", l.time); u3(p, "sun_dir", sky.dir); u3(p, "sun_col", sky.sun * sky.sun_i); u3(p, "hemi_up", sky.up * sky.hemi_i); u3(p, "hemi_down", sky.down * sky.hemi_i); u3(p, "sky_top", sky.top); u3(p, "sky_low", sky.low); u3(p, "eye", eye); u1(p, "night", sky.night); u1(p, "fog_near", fog_near); u1(p, "fog_far", fog_far); ui(p, "shadow_map", 4);
}

void renderer::scene(glm::mat4 const& vp, look const& l, bool shadow) {
	auto p = shadow ? p_town_s : p_town; common(p, vp, l); glBindVertexArray(vao); auto at = glGetUniformLocation(p, "at");
	for(auto const& q : parts) { glUniform2f(at, q.x, q.z); glDrawElementsBaseVertex(GL_TRIANGLES, GLsizei(q.count), GL_UNSIGNED_INT, reinterpret_cast<void*>(size_t(q.first) * 4), GLint(q.base)); }
	p = shadow ? p_tree_s : p_tree; common(p, vp, l); glBindVertexArray(tree_vao); glDrawArraysInstanced(GL_TRIANGLES, 0, tree_verts, tree_count);
	p = shadow ? p_earth_s : p_earth; common(p, vp, l); u1(p, "rise", 1.f); glBindVertexArray(east.vao); glDrawElements(GL_TRIANGLES, east.count, GL_UNSIGNED_INT, nullptr);
	if(l.walls > .01f) { u1(p, "rise", l.walls); glBindVertexArray(west.vao); glDrawElements(GL_TRIANGLES, west.count, GL_UNSIGNED_INT, nullptr); }
}

void renderer::draw(int32_t width, int32_t height, camera const& c, look const& l, GLuint target) {
	if(!vao || width <= 0 || height <= 0) return;
	static const sky_state skies[4] = {
		{{.78f, .36f, .42f}, hex(0xffdcae), hex(0xcfdfee), hex(0xa98e66), hex(0x5b94c4), hex(0xe9dfca), 3.1f, 1.5f, 0.f}, {{.25f, .88f, .5f}, hex(0xfff3dd), hex(0xdbe8f3), hex(0xb39f7c), hex(0x4b87bd), hex(0xcfdde2), 3.f, 1.5f, 0.f},
		{{-.9f, .16f, -.1f}, hex(0xff9c52), hex(0xb9a9c4), hex(0x8b6a58), hex(0x4f5b8e), hex(0xf2ad76), 3.f, 1.05f, .55f}, {{-.45f, .55f, .5f}, hex(0x9db4e6), hex(0x5a6c9c), hex(0x2c2b38), hex(0x0b1330), hex(0x27345a), .75f, .62f, 1.f}};
	auto const& s = skies[std::clamp(l.hour, 0, 3)]; float k = first_frame ? 1.f : .06f; first_frame = false; sky.dir = glm::normalize(glm::mix(sky.dir, glm::normalize(s.dir), k));
	for(auto m : {&sky_state::sun, &sky_state::up, &sky_state::down, &sky_state::top, &sky_state::low}) sky.*m = glm::mix(sky.*m, s.*m, k); for(auto m : {&sky_state::sun_i, &sky_state::hemi_i, &sky_state::night}) sky.*m = glm::mix(sky.*m, s.*m, k);

	float h = std::max(6.f, std::sin(c.pitch) * c.distance), back = std::cos(c.pitch) * c.distance; glm::vec3 mid(c.x, std::min(14.f, h * .4f), -c.y); eye = glm::vec3(c.x - std::sin(c.heading) * back, h, -c.y + std::cos(c.heading) * back);
	float near_z = std::clamp(c.distance * .015f, .8f, 40.f); auto view = glm::lookAt(eye, mid, glm::vec3(0.f, 1.f, 0.f)); auto vp = glm::perspective(.733f, float(width) / float(height), near_z, 26000.f) * view; fog_near = std::clamp(c.distance * .9f, 700.f, 4500.f); fog_far = std::clamp(c.distance * 2.f + 6000.f, 6000.f, 14000.f);

	GLboolean had_depth = glIsEnabled(GL_DEPTH_TEST), had_cull = glIsEnabled(GL_CULL_FACE), had_blend = glIsEnabled(GL_BLEND); GLint func = 0, active = 0; glGetIntegerv(GL_DEPTH_FUNC, &func); glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
	glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); glDepthRange(0., 1.); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);

	float r = std::clamp(c.distance * 1.15f, 260.f, 3000.f), px = 8.f * r / float(shadow_size); glm::vec3 look_at(c.x + std::sin(c.heading) * r * .25f, 0.f, -c.y - std::cos(c.heading) * r * .25f); look_at = glm::floor(look_at / px) * px;
	shadow_vp = glm::ortho(-r, r, -r, r, 200.f, 9000.f) * glm::lookAt(look_at + sky.dir * 4000.f, look_at, glm::vec3(0.f, 1.f, 0.f)); glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo); glViewport(0, 0, shadow_size, shadow_size); glClear(GL_DEPTH_BUFFER_BIT); scene(shadow_vp, l, true);

	glBindFramebuffer(GL_FRAMEBUFFER, target); glViewport(0, 0, width, height); glClear(GL_DEPTH_BUFFER_BIT); glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, shadow_tex); scene(vp, l, false);
	common(p_ground, vp, l); char const* names[] = {"land", "town", "mask", "outer"}; for(int i = 0; i < 4; ++i) { glActiveTexture(GLenum(GL_TEXTURE0 + i)); glBindTexture(GL_TEXTURE_2D, tex[i]); ui(p_ground, names[i], i); }
	glBindVertexArray(sheet_vao); u1(p_ground, "extent", half_size); ui(p_ground, "wide", 0); glDrawArrays(GL_TRIANGLES, 0, 6); u1(p_ground, "extent", 22000.f); ui(p_ground, "wide", 1); glDrawArrays(GL_TRIANGLES, 0, 6);
	common(p_sky, vp, l); um(p_sky, "inv", glm::inverse(vp)); u3(p_sky, "eye_pos", eye); glBindVertexArray(empty_vao); glDrawArrays(GL_TRIANGLES, 0, 3);

	for(int i = 0; i < 5; ++i) { glActiveTexture(GLenum(GL_TEXTURE0 + i)); glBindTexture(GL_TEXTURE_2D, 0); } glActiveTexture(GLenum(active)); glBindVertexArray(0); glUseProgram(0); glDepthFunc(GLenum(func)); glClear(GL_DEPTH_BUFFER_BIT);
	if(!had_depth) glDisable(GL_DEPTH_TEST); if(had_cull) glEnable(GL_CULL_FACE); if(had_blend) glEnable(GL_BLEND);
}

} // namespace city_view
