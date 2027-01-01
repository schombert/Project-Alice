#include "city_life.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>

namespace city_view {

// One thing per line: a word and then its numbers, or yes or no. A name ends with its text. Everything after # is a remark.
bool read_places(std::string_view text, layout& l, std::string& wrong) {
	l = layout{};
	if(text.substr(0, 3) == "\xEF\xBB\xBF") // some editors put this first
		text.remove_prefix(3);

	struct { std::string_view word; std::vector<spot>& list; } const spots[] = {
		{"works", l.works}, {"yard", l.yards}, {"quay", l.quay}, {"crane", l.cranes}, {"navy", l.navy}, {"anchorage", l.anchorage}, {"blockade", l.blockade},
		{"bastion", l.bastions}, {"outwork", l.outworks}, {"fire", l.fires}, {"friends", l.friends}, {"foes", l.foes}};
	struct { std::string_view word; bool& value; } const choices[] = {{"ramparts", l.ramparts}, {"mills", l.mills}};

	int32_t number = 0;
	auto fail = [&](std::string const& why) {
		wrong = "line " + std::to_string(number) + ": " + why;
		return false;
	};
	while(!text.empty()) {
		++number;
		auto end = text.find('\n');
		auto line = text.substr(0, end);
		text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
		line = line.substr(0, line.find('#'));

		std::vector<std::string_view> parts;
		for(size_t at = 0; (at = line.find_first_not_of(" \t\r", at)) != std::string_view::npos;) {
			auto stop = std::min(line.size(), line.find_first_of(" \t\r", at));
			parts.push_back(line.substr(at, stop - at));
			at = stop;
		}
		if(parts.empty())
			continue;
		auto word = parts[0];

		bool done = false;
		for(auto const& c : choices) {
			if(word != c.word)
				continue;
			if(parts.size() != 2 || (parts[1] != "yes" && parts[1] != "no"))
				return fail(std::string(word) + " must be yes or no");
			c.value = parts[1] == "yes";
			done = true;
		}
		if(done)
			continue;

		bool named = word == "name";
		if(named && parts.size() < 7)
			return fail("name takes east, north, up, a year, always, with_walls or without_walls, and then the name");
		std::vector<float> n;
		for(size_t i = 1; i < (named ? 5 : parts.size()); ++i) {
			float f = 0.f;
			auto stop = parts[i].data() + parts[i].size();
			auto r = std::from_chars(parts[i].data(), stop, f);
			if(r.ec != std::errc{} || r.ptr != stop || !std::isfinite(f))
				return fail("\"" + std::string(parts[i]) + "\" is not a number");
			n.push_back(f);
		}
		for(auto const& s : spots) {
			if(word != s.word)
				continue;
			if(n.size() != 3)
				return fail(std::string(word) + " takes east, north and a direction");
			s.list.push_back(spot{n[0], n[1], n[2]});
			done = true;
		}
		if(done)
			continue;

		if(named) {
			auto when = name_tag::when::always;
			if(parts[5] == "with_walls")
				when = name_tag::when::with_walls;
			else if(parts[5] == "without_walls")
				when = name_tag::when::without_walls;
			else if(parts[5] != "always")
				return fail("\"" + std::string(parts[5]) + "\" must be always, with_walls or without_walls");
			auto last = parts.back(); // the name may hold spaces, so it runs to the end of the line
			std::string called(parts[6].data(), last.data() + last.size());
			l.names.push_back(name_tag{std::move(called), n[0], n[1], n[2], n[3], when});
		} else if(word == "rail" || word == "lane") {
			std::vector<glm::vec2> points;
			for(size_t i = 0; i + 1 < n.size(); i += 2)
				points.emplace_back(n[i], n[i + 1]);
			if(n.size() % 2 != 0 || points.size() < 2)
				return fail(std::string(word) + " takes two points or more, each east and north");
			for(size_t i = 1; i < points.size(); ++i) {
				if(points[i] == points[i - 1]) // a stretch without a direction
					return fail(std::string(word) + " has the same point twice in a row");
			}
			if(word == "rail")
				l.rails.push_back(std::move(points));
			else if(l.lane.empty())
				l.lane = std::move(points);
			else
				return fail("there can only be one lane");
		} else if(word == "people") {
			if(n.size() != 2)
				return fail("people takes a number of townspeople and a year");
			if(!l.growth.empty() && (n[0] <= l.growth.back().x || n[1] < l.growth.back().y))
				return fail("people must go from the smallest to the largest, and the years with them");
			l.growth.emplace_back(n[0], n[1]);
		} else if(word == "wall_top") {
			if(n.size() != 1)
				return fail("wall_top takes one height");
			l.wall_top = n[0];
		} else {
			return fail("\"" + std::string(word) + "\" is not something a town can have");
		}
	}
	if(l.growth.empty()) {
		wrong = "no line with people, so the size of the town is not known";
		return false;
	}
	return true;
}

float year_of(std::vector<glm::vec2> const& growth, float people) {
	if(people <= growth.front().x)
		return growth.front().y;
	for(size_t i = 1; i < growth.size(); ++i) {
		auto a = growth[i - 1], b = growth[i];
		if(people <= b.x)
			return a.y + (b.y - a.y) * (people - a.x) / (b.x - a.x);
	}
	return growth.back().y;
}

} // namespace city_view
