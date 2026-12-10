#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <queue>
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

std::uint64_t solve_region(std::vector<std::string>& map) {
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
		for (vec2 pos = end; pos != start; pos = path[pos]) {
			++dist;
		}
		sum += dist;
	}

	return sum;
}

auto part1() {
	const auto& input = get();

	std::uint64_t sum = 1;

	std::vector<std::string> map;
	for (const auto& line : input) {
		if (line.empty()) {
			sum *= solve_region(map);
			map.clear();
			continue;
		}

		map.emplace_back(line);
	}
	sum *= solve_region(map);

	std::cout << "Part 1: " << sum << '\n';
}

struct StateHash {
	size_t operator()(const std::vector<vec2>& v) const {
		size_t h = 0;
		for (const auto& p : v)
			h = h * 31 + std::hash<vec2>{}(p);
		return h;
	}
};

std::uint64_t A_STAR(std::vector<std::string>& map) {
	// Re-impl of the BFS to calculate cost
	std::vector<vec2> starts;
	std::deque<vec2> q;
	std::unordered_map<vec2, std::uint64_t> dist;

	for (int y = 0; y < (int)map.size(); ++y) {
		for (int x = 0; x < (int)map[y].size(); ++x) {
			if (map[y][x] == '@') {
				starts.push_back(vec2{x, y});
			}
			if (map[y][x] == 'S') {
				dist[vec2{x, y}] = 0;
				q.push_back(vec2{x, y});
			}
		}
	}

	while (!q.empty()) {
		auto cur = q.front();
		q.pop_front();
		for (const auto& dir : {UP, DOWN, LEFT, RIGHT}) {
			auto n = cur + dir;
			if (valid(map, n) && at(map, n) != '#' && !dist.contains(n)) {
				dist[n] = dist[cur] + 1;
				q.push_back(n);
			}
		}
	}

	const auto h = [&](const std::vector<vec2>& s) {
		std::uint64_t m = 0;
		for (const auto& p : s)
			m = std::max(m, dist.at(p));
		return m;
	};
	const auto done = [&](const std::vector<vec2>& s) {
		for (const auto& p : s)
			if (at(map, p) != 'S')
				return false;
		return true;
	};

	using Node = std::pair<std::uint64_t, std::vector<vec2>>; // (f, state)
	const auto cmp = [](const Node& a, const Node& b) { return a.first > b.first; };
	std::priority_queue<Node, std::vector<Node>, decltype(cmp)> frontier(cmp);
	std::unordered_map<std::vector<vec2>, std::uint64_t, StateHash> cost_till_now;

	cost_till_now[starts] = 0;
	frontier.emplace(h(starts), starts);

	// True A*
	while (!frontier.empty()) {
		auto [f, cur] = frontier.top();
		frontier.pop();

		const auto current_cost = cost_till_now[cur];
		if (f > current_cost + h(cur))
			continue;
		if (done(cur))
			return current_cost;

		for (const auto& dir : {UP, DOWN, LEFT, RIGHT}) {
			auto next = cur;

			for (auto& p : next) {
				if (valid(map, p + dir) && at(map, p + dir) != '#') {
					p = p + dir;
				}
			}

			if (next == cur) {
				continue;
			}

			auto it = cost_till_now.find(next);
			if (it == cost_till_now.end() || current_cost + 1 < it->second) {
				cost_till_now[next] = current_cost + 1;
				frontier.emplace(current_cost + 1 + h(next), std::move(next));
			}
		}
	}
	return 0;
}

auto part2() {
	const auto& input = get();

	std::vector<std::vector<std::string>> maps(1);
	for (const auto& line : input) {
		if (line.empty()) {
			maps.emplace_back(std::vector<std::string>());
			continue;
		}

		maps.back().emplace_back(line);
	}

	// Run A*
	std::uint64_t tsum = 1;
	for (auto& map : maps) {
		tsum *= A_STAR(map);
	}

	std::cout << "Part 2: " << tsum << '\n';
}

int main() {
	part1();
	part2();
}
