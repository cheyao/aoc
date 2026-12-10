#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../algorithms.hpp"
#include "../vec2.hpp"

// WARN: COPY ANOTHER DAY - GET CHANGED

static const std::vector<std::string>& get() {
	static std::vector<std::string> out;

	if (out.empty()) {
		std::ifstream file(__FILE__ ".txt");
		std::string line;

		while (std::getline(file, line)) {
			out.emplace_back(std::move(line));
		}
	}

	return out;
}

static std::unordered_map<vec2, char> dtoc = {
	{RIGHT, 'R'},
	{LEFT, 'L'},
	{UP, 'U'},
	{DOWN, 'D'},
};
static std::unordered_map<char, vec2> ctod = {
	{'R', RIGHT},
	{'L', LEFT},
	{'U', UP},
	{'D', DOWN},
};

std::pair<std::uint64_t, std::vector<std::string>> solve_region(std::vector<std::string>& map) {
	std::vector<vec2> starts;
	std::vector<vec2> ends;

	for (int x = 0; x < map[0].size(); ++x) {
		if (map[1][x] == '@') {
			starts.emplace_back(vec2{x, 1});
		}
		if (map[map.size() - 2][x] == 'S') {
			ends.emplace_back(vec2{x, map.size() - 2});
		}
	}

	assert(starts.size() == ends.size());

	std::uint64_t sum = 0;
	std::vector<std::string> commands;

	for (const auto& [start, end] : std::views::zip(starts, ends)) {
		auto path = BFS(
			start, end,
			[&map](const vec2& pos) {
				std::vector<vec2> neighbors;
				for (const auto& dir : {UP, DOWN, LEFT, RIGHT}) {
					if (valid(map, pos + dir) && at(map, pos + dir) != '#') {
						neighbors.emplace_back(pos + dir);
					}
				}
				return neighbors;
			},
			true);

		std::uint64_t dist = 0;
		commands.emplace_back("");
		for (vec2 pos = end; pos != start; pos = path[pos]) {
			++dist;
			commands.back() += dtoc[pos - path[pos]];
		}
		sum += dist;
	}

	return std::make_pair(sum, commands);
}

auto part1() {
	const auto& input = get();

	std::uint64_t sum = 1;

	std::vector<std::string> map;
	for (const auto& line : input) {
		if (line.empty()) {
			sum *= solve_region(map).first;
			map.clear();
			continue;
		}

		map.emplace_back(line);
	}
	sum *= solve_region(map).first;

	std::cout << "Part 1: " << sum << '\n';
}

// WARN: All command strings are in reverse
std::uint64_t find_least(std::vector<std::string>& map, std::vector<std::string> commands) {
	std::vector<vec2> starts;
	std::vector<vec2> ends;

	for (int x = 0; x < map[0].size(); ++x) {
		if (map[1][x] == '@') {
			starts.emplace_back(vec2{x, 1});
		}
		if (map[map.size() - 2][x] == 'S') {
			ends.emplace_back(vec2{x, map.size() - 2});
		}
	}

	std::string least_seq;
	std::unordered_map<char, std::uint64_t> weights;

	std::uint64_t c_count = 0;

	bool clear = false;
	while (!clear) {
		// Find max weight
		weights.clear();
		for (const auto& command : commands) {
			if (command.empty()) {
				continue;
			}

			weights[command.back()] += 1;
		}

		// Sort by max
		std::vector<std::pair<char, std::uint64_t>> v_weights;
		for (const auto& [ch, count] : weights) {
			v_weights.emplace_back(ch, count);
		}
		std::ranges::sort(v_weights,
						  [](const auto& a, const auto& b) { return a.second > b.second; });

		// Go from best to worst to find best one
		for (const auto& c : v_weights | std::views::keys) {
			bool valid = true;
			for (const auto& [i, command] : std::views::enumerate(commands)) {
				if (!command.empty() && command.back() == c) {
					continue;
				}

				// Verify that we are ramming against a wall
				if (at(map, starts[i] + ctod[c]) != '#') {
					valid = false;
					break;
				}
			}

			// Pass if invalid
			if (!valid) {
				continue;
			}

			// Now we proceed with popping c until
			bool changed = false;
			while (!changed) {
				for (const auto& [i, command] : std::views::enumerate(commands)) {
					if (command.empty()) {
						continue;
					}

					if (command.back() != c) {
						continue;
					}

					assert(at(map, starts[i] + ctod[c]) != '#');
					starts[i] += ctod[c];
					command.pop_back();

					if (command.empty() || command.back() != c) {
						changed = true;
					}
				}
				c_count += 1;
			}

            break;
		}

		bool has_filled = false;
		for (const auto& command : commands) {
			if (!command.empty()) {
				has_filled = true;
				break;
			}
		}
		clear = !has_filled;
	}

	return c_count;
}

auto part2() {
	const auto& input = get();

	std::uint64_t sum = 1;

	std::vector<std::string> map;
	for (const auto& line : input) {
		if (line.empty()) {
			std::cout << find_least(map, solve_region(map).second) << '\n';
			map.clear();
			break;
		}

		map.emplace_back(line);
	}

	std::cout << "Part 2: " << sum << '\n';
}

int main() {
	part1();
	part2();
}
