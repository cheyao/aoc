#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

static std::vector<std::string> get() {
	static std::vector<std::string> out;

	if (out.empty()) {
		std::ifstream file(__FILE__ ".txt");
		std::string line;

		while (getline(file, line)) {
			if (!line.empty()) {
				out.emplace_back(std::move(line));
			}
		}
	}

	return out;
}

auto part1() {
	std::unordered_map<int, int> map;

	for (const auto& line : get()) {
		int id = std::atoi(line.data());

		if (!map.contains(id)) {
			map[id] = 0;
		}

		map[id] += 1;
	}

	std::vector<std::pair<int, int>> items(map.begin(), map.end());
	std::ranges::sort(items, [](const auto& l, const auto& r) { return l.second > r.second; });

	std::cout << "Part 1: " << items[0].first * items[1].first * items[2].first << '\n';

	const auto rv = std::ranges::reverse_view(items);
	std::cout << "Part 2: " << rv[0].first * rv[1].first * rv[2].first << '\n';
}

int main() { part1(); }
