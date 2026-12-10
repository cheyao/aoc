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

static std::unordered_map<char, std::vector<vec2>> ndir = {
	{'F', {DOWN, RIGHT}}, {'J', {UP, LEFT}}, {'L', {UP, RIGHT}}, {'7', {DOWN, LEFT}},
	{'-', {LEFT, RIGHT}}, {'|', {UP, DOWN}}, {'#', {}},
};
static std::unordered_map<char, std::vector<vec2>> odir = {
	{'F', {LEFT, UP}},
	{'J', {RIGHT, DOWN}},
	{'L', {LEFT, DOWN}},
	{'7', {UP, RIGHT}},
	{'-', {UP, DOWN}},
	{'|', {LEFT, RIGHT}},
	{'#', {UP, DOWN, LEFT, RIGHT}},
};
static std::unordered_map<vec2, std::vector<char>> ndirc = {{RIGHT, {'L', '|', 'F'}},
															{LEFT, {'7', '|', 'J'}},
															{DOWN, {'7', '-', 'F'}},
															{UP, {'L', '-', 'J'}}};
static std::unordered_map<vec2, std::vector<char>> odirc = {{RIGHT, {'7', '-', 'J'}},
															{LEFT, {'F', '-', 'L'}},
															{DOWN, {'L', '|', 'J'}},
															{UP, {'7', '|', 'F'}}};

typedef std::vector<std::vector<std::vector<char>>> DependencyMap;
std::vector<std::string> map;
DependencyMap dmap;

void pop(std::vector<char>& v, const char elem) {
	if (auto it = std::ranges::find(v, elem); it != v.end()) {
		*it = v.back();
		v.pop_back();
	}
}

void resolve_dependencies(const vec2 pos) {
	char c = at(map, pos);

	[[unlikely]] if (c == '.') { std::cout << "ERROR! Shouldn't have .\n"; }

	// Here are directions where this must connect to
	// Remove not possible dirs from the thing
	for (const auto& dir : ndir[c]) {
		const vec2 npos = pos + dir;
		if (!valid(map, npos)) {
			continue;
		}

		for (const auto invalid : ndirc[dir]) {
			pop(at(dmap, npos), invalid);
		}

		if (at(dmap, npos).size() == 1) {
			at(map, npos) = at(dmap, npos)[0];
			at(dmap, npos).clear();
			resolve_dependencies(npos);
		}
	}

	// Now here they cannot connect to this side
	for (const auto& dir : odir[c]) {
		const vec2 npos = pos + dir;
		if (!valid(map, npos)) {
			continue;
		}

		for (const auto invalid : odirc[dir]) {
			pop(at(dmap, npos), invalid);
		}

		if (at(dmap, npos).size() == 1) {
			at(map, npos) = at(dmap, npos)[0];
			at(dmap, npos).clear();
			resolve_dependencies(npos);
		}
	}
}

auto part1() {
	map = get();
	dmap.assign(map.size(), DependencyMap::value_type(map[0].size(), std::vector<char>()));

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

	// Build up dependencies
	for (const auto& [y, l] : std::views::enumerate(map)) {
		for (const auto& [x, c] : std::views::enumerate(l)) {
			if (c != '.') {
				continue;
			}

			vec2 pos = {x, y};
			at(dmap, pos) = {'-', '|', 'F', '7', 'L', 'J'};
			if (x == 0) {
				pop(at(dmap, pos), '-');
				pop(at(dmap, pos), '7');
				pop(at(dmap, pos), 'J');
			}
			if (x == map[0].size() - 1) {
				pop(at(dmap, pos), '-');
				pop(at(dmap, pos), 'F');
				pop(at(dmap, pos), 'L');
			}
			if (y == 0) {
				pop(at(dmap, pos), '|');
				pop(at(dmap, pos), 'L');
				pop(at(dmap, pos), 'J');
			}
			if (y == map.size() - 1) {
				pop(at(dmap, pos), '|');
				pop(at(dmap, pos), '7');
				pop(at(dmap, pos), 'F');
			}
		}
	}

	// Resolve all dependencies
	for (const auto& [y, l] : std::views::enumerate(map)) {
		for (const auto& [x, c] : std::views::enumerate(l)) {
			if (c == '.') {
				continue;
			}

			resolve_dependencies(vec2{x, y});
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

std::vector<std::string> tmap;

void consume(vec2 last, vec2& pos) {
	while (valid(map, pos) && at(tmap, pos) != '.' && at(tmap, pos) != '#') {
		for (const auto& dir : ndir[at(tmap, pos)]) {
			if (pos + dir != last) {
				last = pos;
				pos += dir;

				at(tmap, last) = '.';

				break;
			}
		}
	}

	pos = last;
}

auto part2() {
	// Here we pick out all loops
	std::vector<std::pair<vec2, vec2>> loops;
	std::vector<std::string> lmap;

	bool b = false;
	while (loops.size() != 1 && !b) {
		tmap = map;
		lmap = map;
        loops.clear();

		for (auto y = 0; y < map.size(); ++y) {
			for (auto x = 0; x < map[0].size(); ++x) {
				vec2 pos{x, y};

				if (at(tmap, pos) != '.' && at(tmap, pos) != '#') {
					loops.emplace_back(pos + ndir[at(tmap, pos)][0], pos + ndir[at(tmap, pos)][1]);

					at(tmap, pos) = '.';

					consume(pos, loops.back().first);
					consume(pos, loops.back().second);
				}
			}
		}

		// Expand pairs as much s possible
		for (const auto& [a, b] : loops) {
			// Find next element in loop
			vec2 a_next = ZERO, b_next = ZERO;
			for (const auto& dir : ndir[at(map, a)]) {
				if (at(map, a + dir) == '.') {
					a_next = a + dir;
					break;
				}
			}
			for (const auto& dir : ndir[at(map, b)]) {
				if (at(map, b + dir) == '.' && b + dir != a_next) {
					b_next = b + dir;
					break;
				}
			}

			if (a_next == ZERO || b_next == ZERO) {
				continue;
			}

			// They aren't next to each other
			if (dist(a_next, b_next) != 1) {
				continue;
			}

			// Now we treat one as a wall and re-run the p1 algo

			// A_next and b_next correct?
			for (const auto invalid : odirc[a_next - b_next]) {
				pop(at(dmap, a_next), invalid);
			}
			if (at(dmap, a_next).size() == 1) {
				at(map, a_next) = at(dmap, a_next)[0];
				at(dmap, a_next).clear();
				resolve_dependencies(a_next);
			}

			for (const auto invalid : odirc[b_next - a_next]) {
				pop(at(dmap, b_next), invalid);
			}
			if (at(dmap, b_next).size() == 1) {
				at(map, b_next) = at(dmap, b_next)[0];
				at(dmap, b_next).clear();
				resolve_dependencies(b_next);
			}
		}

        b = (map == lmap);
	}

	std::uint64_t sum = 0;
	std::unordered_map<char, int> ptime = {
		{'|', 2}, {'-', 3}, {'F', 5}, {'7', 7}, {'L', 11}, {'J', 13},
	};
	for (auto y = 0; y < map.size(); ++y) {
		for (auto x = 0; x < map[0].size(); ++x) {
			assert(map[y][x] != '.');

			sum += ptime[map[y][x]] * (1 + y + x * 1000);
		}
	}

	std::cout << "Part 2: " << sum << '\n';
}

int main() {
	part1();
	part2();
}
