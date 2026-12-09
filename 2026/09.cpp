#include <algorithm>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../vec2.hpp"

static const std::vector<std::string>& get() {
	static std::vector<std::string> out;

	if (out.empty()) {
		std::ifstream file(__FILE__ ".txt");
		std::string line;

		while (std::getline(file, line)) {
			if (!line.empty()) {
				out.emplace_back(std::move(line));
			}
		}
	}

	return out;
}

typedef std::vector<std::vector<std::vector<vec2>>> DependencyMap;

void resolve_dependencies(std::vector<std::string>& map, DependencyMap& dmap, const vec2 pos);

void pop(DependencyMap::value_type::value_type& deps, const vec2& pos) {
	if (auto it = std::ranges::find(deps, pos); it != deps.end()) {
		*it = deps.back();
		deps.pop_back();
	}
}

void check_direct(std::vector<std::string>& map, DependencyMap& dmap, const vec2 pos) {
	if (at(map, pos) != '.') {
		return;
	}

	vec2 top = pos + UP, bot = pos + DOWN;
	vec2 l = pos + LEFT, r = pos + RIGHT;

	const static std::vector<char> tops = {'F', '|', '7'};
	const static std::vector<char> bots = {'J', '|', 'L'};
	const static std::vector<char> ls = {'F', '-', 'L'};
	const static std::vector<char> rs = {'J', '-', '7'};

	auto check = [&](const auto& a, const auto& b, const auto& c, const auto& d, const auto& av,
					 const auto& bv, const char ch) {
		if (valid(map, a) && valid(map, b) && std::ranges::contains(av, at(map, a)) &&
			std::ranges::contains(bv, at(map, b))) {
			at(map, pos) = ch;
			at(dmap, pos).clear();

			// Update dependencies

			resolve_dependencies(map, dmap, pos);

			return true;
		}

		return false;
	};

	if (check(top, bot, l, r, tops, bots, '|')) {
		return;
	}
	if (check(l, r, top, bot, ls, rs, '-')) {
		return;
	}

	if (check(top, r, l, bot, tops, rs, 'L')) {
		return;
	}
	if (check(top, l, r, bot, tops, ls, 'J')) {
		return;
	}
	if (check(bot, r, l, top, bots, rs, 'F')) {
		return;
	}
	if (check(bot, l, r, top, bots, ls, '7')) {
		return;
	}
}

void resolve_dependencies(std::vector<std::string>& map, DependencyMap& dmap, const vec2 pos) {
	std::vector<vec2> dirs;
	std::vector<vec2> diffdirs;

	switch (map[pos.second][pos.first]) {
		case '#':
			dirs = {UP, DOWN, LEFT, RIGHT};
			diffdirs.clear();
			break;
		case '7':
			dirs = {UP, RIGHT};
			diffdirs = {DOWN, LEFT};
			break;
		case 'L':
			dirs = {DOWN, LEFT};
			diffdirs = {UP, RIGHT};
			break;
		case 'F':
			dirs = {UP, LEFT};
			diffdirs = {DOWN, RIGHT};
			break;
		case 'J':
			dirs = {DOWN, RIGHT};
			diffdirs = {UP, LEFT};
			break;
		case '-':
			dirs = {UP, DOWN};
			diffdirs = {LEFT, RIGHT};
			break;
		case '|':
			dirs = {LEFT, RIGHT};
			diffdirs = {UP, DOWN};
			break;
		default:
			dirs.clear();
			diffdirs = {UP, DOWN, LEFT, RIGHT};
			break;
	}

	for (const auto& dir : dirs) {
		vec2 npos = pos + dir;

		if (!valid(map, pos + dir)) {
			continue;
		}

		auto& deps = at(dmap, npos);
		pop(deps, pos);

		if (deps.size() == 0 && at(map, npos) == '.') {
			at(map, npos) = '#';
		}
		if (deps.size() == 1) {
			std::cout << "ERROR " << npos << '\n';
		}
		if (deps.size() == 2) {
			// Now we can fill it and re-dep it
			for (auto& dep : deps) {
				dep -= npos;
			}
			const auto ndir = deps[0] + deps[1];
			if (ndir == vec2{1, 1}) {
				map[npos.second][npos.first] = 'F';
			} else if (ndir == vec2{-1, 1}) {
				map[npos.second][npos.first] = '7';
			} else if (ndir == vec2{-1, -1}) {
				map[npos.second][npos.first] = 'J';
			} else if (ndir == vec2{1, -1}) {
				map[npos.second][npos.first] = 'L';
			} else if (deps[0].first == 0) {
				map[npos.second][npos.first] = '|';
			} else {
				map[npos.second][npos.first] = '-';
			}
			deps.clear();

			resolve_dependencies(map, dmap, npos);
		}
	}

	for (const auto& dir : diffdirs) {
		vec2 npos = pos + dir;

		if (!valid(map, pos + dir)) {
			continue;
		}

		check_direct(map, dmap, npos);
	}
}

std::vector<std::string> map;
DependencyMap dmap(map.size(), DependencyMap::value_type(map[0].size(), std::vector<vec2>()));
auto part1() {
	map = get();

	if (map[0][0] == '.') {
		map[0][0] = 'F';
	}
	if (map[0][map[0].size() - 1] == '.') {
		map[0][map[0].size() - 1] = '7';
	}
	if (map[map.size() - 1][map[0].size() - 1] == '.') {
		map[map.size() - 1][map[0].size() - 1] = 'J';
	}
	if (map[map.size() - 1][0] == '.') {
		map[map.size() - 1][0] = 'L';
	}

	// Fill in - and |s
	for (auto y = 0; y < map.size(); ++y) {
		for (auto x = 0; x < map[0].size(); ++x) {
			vec2 top{x, y - 1}, bot{x, y + 1};
			if (valid(map, top) && valid(map, bot)) {
				const static std::vector<char> tops = {'F', '|', '7'};
				const static std::vector<char> bots = {'J', '|', 'L'};
				if (std::ranges::contains(tops, at(map, top)) &&
					std::ranges::contains(bots, at(map, bot))) {
					map[y][x] = '|';
				}
			}

			vec2 l{x - 1, y}, r{x + 1, y};
			if (valid(map, l) && valid(map, r)) {
				const static std::vector<char> ls = {'F', '-', 'L'};
				const static std::vector<char> rs = {'J', '-', '7'};
				if (std::ranges::contains(ls, at(map, l)) &&
					std::ranges::contains(rs, at(map, r))) {
					map[y][x] = '-';
				}
			}
		}
	}

	// Build up dependencies
	for (const auto& [y, l] : std::views::enumerate(map)) {
		for (const auto& [x, c] : std::views::enumerate(l)) {
			if (c != '.') {
				continue;
			}

			const auto pos = vec2{x, y};

			for (const auto& dir : {UP, LEFT, RIGHT, DOWN}) {
				if (!valid(map, pos + dir)) {
					continue;
				}

				dmap[y][x].emplace_back(pos + dir);
			}
		}
	}

	// Resolve all dependencies
	for (const auto& [y, l] : std::views::enumerate(map)) {
		for (const auto& [x, c] : std::views::enumerate(l)) {
			if (c == '.') {
				continue;
			}

			const auto pos = vec2{x, y};
			resolve_dependencies(map, dmap, pos);
		}
	}

	std::uint64_t sum = 0;
	std::unordered_map<char, int> ptime = {
		{'|', 2}, {'-', 3}, {'F', 5}, {'7', 7}, {'L', 11}, {'J', 13},
	};
	for (auto y = 0; y < map.size(); ++y) {
		for (auto x = 0; x < map[0].size(); ++x) {
			sum += ptime[map[y][x]] * (1 + y + x * 1000);
		}
	}

	std::cout << "Part 1: " << sum << '\n';
}

std::unordered_map<char, std::vector<vec2>> mdirs = {{'7', {LEFT, DOWN}},  {'F', {RIGHT, DOWN}},
													 {'J', {UP, LEFT}},	   {'L', {UP, RIGHT}},
													 {'-', {LEFT, RIGHT}}, {'|', {UP, DOWN}}};

bool loop(vec2 last, vec2 pos) {
	const vec2 disp = pos - last;
	if (!std::ranges::contains(mdirs[at(map, last)], disp) ||
		!std::ranges::contains(mdirs[at(map, pos)], -disp)) {
		return false;
	}

	while (pos != vec2{0, 0} && at(map, pos) != '.') {
		vec2 next = pos + mdirs[at(map, pos)][0];

		if (!valid(map, next) ||
			(at(map, next) != '.' && !std::ranges::contains(mdirs[at(map, next)], pos - next))) {
			return false;
		}

		if (next == last) {
			next = pos + mdirs[at(map, pos)][1];
		}

		last = pos;
		pos = next;
	}

	if (pos == vec2{0, 0}) {
		for (auto y = 0; y < map.size(); ++y) {
			for (auto x = 0; x < map[0].size(); ++x) {
				if (map[y][x] == '.') {
					return false;
				}
			}
		}

		return true;
	}

	assert(at(map, pos) == '.');

	at(map, pos) = '-';
	if (loop(last, pos)) {
		return true;
	}
	at(map, pos) = '|';
	if (loop(last, pos)) {
		return true;
	}
	at(map, pos) = '7';
	if (loop(last, pos)) {
		return true;
	}
	at(map, pos) = 'J';
	if (loop(last, pos)) {
		return true;
	}
	at(map, pos) = 'L';
	if (loop(last, pos)) {
		return true;
	}
	at(map, pos) = 'F';
	if (loop(last, pos)) {
		return true;
	}
	at(map, pos) = '.';

	return false;
}

auto part2() {
	vec2 last = {0, 0};
	vec2 pos = {0, 1};

	for (const auto& l : map) {
		std::cout << l << '\n';
	}
	std::cout << '\n';

	// Do a loop
	if (!loop(last, pos)) {
		std::cout << "ERROR! NO SOLUTION FOUND!\n";
	}

	std::uint64_t sum = 0;
	std::unordered_map<char, int> ptime = {
		{'|', 2}, {'-', 3}, {'F', 5}, {'7', 7}, {'L', 11}, {'J', 13},
	};
	for (auto y = 0; y < map.size(); ++y) {
		for (auto x = 0; x < map[0].size(); ++x) {
			sum += ptime[map[y][x]] * (1 + y + x * 1000);
		}
	}

	for (const auto& l : map) {
		std::cout << l << '\n';
	}

	std::cout << "Part 2: " << sum << '\n';
}

int main() {
	part1();
	part2();
}
