#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_map>
#include <unordered_set>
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

std::unordered_map<int, int> map;
std::unordered_map<int, std::vector<int>> edges;
int get_node(int corner, int x, int y) {
	// Find middle of one edge
	// Start form an edge
	int last = 0;
	int node = corner;
	for (int k = 0; k < x; ++k) {
		for (const auto& i : edges[node]) {
			if (map[i] != 3 || last == i) {
				continue;
			}
			last = node;
			node = i;
			break;
		}
	}

	// Now node contains the center of an edge

	// We now repeat with last as the guardrail
	// The direction is the orthogonal compliment of the edge when
	// the next node of last and next shares an edge
	int back = 0;
	for (int i = 0; i < y; ++i) {
		for (const auto& i : edges[node]) {
			if (i == back || i == last) {
				continue;
			}

			// We go through all of em
			for (const auto& j : edges[last]) {
				if (j == node) {
					continue;
				}

				if (std::ranges::contains(edges[j], i)) {
					back = node;
					node = i;
					last = j;
					goto found;
				}
			}
		}

	found:
	}

	return node;
}

auto part1() {
	for (const auto& line : get()) {
		const auto s1 = line | std::views::split('-') | std::ranges::to<std::vector<std::string>>();
		const auto dests =
			s1[1] | std::views::split(',') |
			std::views::transform([](const auto& s) { return std::atoi(s.data()); }) |
			std::ranges::to<std::vector<int>>();

		const auto src = std::atoi(s1[0].data());
		map[src] += dests.size();
		edges[src].append_range(dests);
		for (const auto dest : dests) {
			map[dest] += 1;
			edges[dest].emplace_back(src);
		}
	}

	const int center =
		std::ranges::count_if(map, [](const auto& c) { return c.second == 3; }) / 8 + 1;

	int node = std::ranges::find_if(map, [](const auto& c) { return c.second == 2; })->first;
	std::cout << "Part 1: " << get_node(node, center, center) << '\n';
}

auto part2() {
	int corner = std::ranges::find_if(map, [](const auto& c) { return c.second == 2; })->first;

	std::vector<std::vector<int>> grid(1);
	std::unordered_set<int> placed;
	placed.emplace(corner);
	grid[0].push_back(corner);

	int last = corner, node = edges[corner][0];
	while (true) {
		grid[0].push_back(node);
		placed.emplace(node);
		if (map[node] == 2) {
			break;
		}
		for (const int next : edges[node]) {
			if (next == last || map[next] == 4) {
				continue;
			}
			last = node;
			node = next;
			break;
		}
	}

	for (size_t y = 1; y < grid[0].size(); ++y) {
		grid.emplace_back();
		for (const int up : grid[y - 1]) {
			for (const int next : edges[up]) {
				if (!placed.contains(next)) {
					grid[y].push_back(next);
					placed.insert(next);
					break;
				}
			}
		}
	}

	vec2 c1, c2, c3, cd;
	for (int x = 0; x < grid[0].size(); ++x) {
		for (int y = 0; y < grid[0].size(); ++y) {
			switch (grid[y][x]) {
				case 1:
					c1 = vec2{x, y};
					break;
				case 2:
					c2 = vec2{x, y};
					break;
				case 3:
					c3 = vec2{x, y};
					break;
				case 2026:
					cd = vec2{x, y};
					break;
			}
		}
	}

	const vec2 v1 = c2 - c1, v2 = c3 - c1;
	const vec2 vd = cd - c1;
	// We have currently [cd]B where B = {c1, c2, c3}.
	// We want to transform this into the base B'={(47, 30), (29, 59), (56, 35)}
	const double det =
		v1.first * v2.second - v1.second * v2.first; // 0 => c1,c2,c3 collinear, can't solve
	const double a = (vd.first * v2.second - vd.second * v2.first) / det;
	const double b = (v1.first * vd.second - v1.second * vd.first) / det;

	// same weights on the target points
	const double t1x = 47, t1y = 30, t2x = 29, t2y = 59, t3x = 56, t3y = 35;
	const long rx = std::lround(t1x + a * (t2x - t1x) + b * (t3x - t1x));
	const long ry = std::lround(t1y + a * (t2y - t1y) + b * (t3y - t1y));

	std::cout << "Part 2: " << rx << ',' << ry << '\n';
}

int main() {
	part1();
	part2();
}
