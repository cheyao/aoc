#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../vec2.hpp"

static std::vector<std::string> get() {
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

auto part1() {
	const auto map = get();
	std::unordered_set<vec2> tree_map;

	const auto t1 = std::chrono::high_resolution_clock::now();

	for (const auto [y, row] : std::views::enumerate(map)) {
		for (const auto [x, col] : std::views::enumerate(row)) {
			if (col != '#') {
				continue;
			}

			tree_map.emplace(x, y);
		}
	}

	uint64_t squares = 0;
	for (const auto& [i, a] : std::views::enumerate(tree_map)) {
		for (const auto& b : tree_map | std::views::drop(i + 1)) {
			// Only the pos diag
			if ((a.first - b.first) != (a.second - b.second)) {
				continue;
			}

			if (tree_map.contains(vec2{a.first, b.second}) &&
				tree_map.contains(vec2{b.first, a.second})) {
				squares += 1;
			}
		}
	}
	const auto t2 = std::chrono::high_resolution_clock::now();

	std::cout << "Part 1: " << squares << '\n';

	const auto ns_int = duration_cast<std::chrono::nanoseconds>(t2 - t1);
    const std::chrono::duration<double, std::milli> ms_double = t2 - t1;

	std::cout << ns_int.count() << "ns\n";
	std::cout << ms_double.count() << "ms\n";
}

auto part2() {
	const auto map = get();
	std::unordered_set<vec2> tree_map;

	const auto t1 = std::chrono::high_resolution_clock::now();
	for (const auto [y, row] : std::views::enumerate(map)) {
		for (const auto [x, col] : std::views::enumerate(row)) {
			if (col != '#') {
				continue;
			}

			tree_map.emplace(x, y);
		}
	}

	uint64_t squares = 0;
	for (const auto& [i, a] : std::views::enumerate(tree_map)) {
		for (const auto& b : tree_map | std::views::drop(i + 1)) {
			const auto mid = (a + b);
			const auto diff = (a - b);
			const auto rot = vec2{-diff.second, diff.first};

			const auto c1 = mid + rot;
			const auto c2 = mid - rot;

			if (c1.first % 2 || c1.second % 2) {
				continue;
			}

			if (tree_map.contains(c1 / 2) && tree_map.contains(c2 / 2)) {
				squares += 1;
			}
		}
	}
	const auto t2 = std::chrono::high_resolution_clock::now();

	// Double counted
	std::cout << "Part 2: " << squares / 2 << '\n';

	const auto ns_int = duration_cast<std::chrono::nanoseconds>(t2 - t1);
    const std::chrono::duration<double, std::milli> ms_double = t2 - t1;

	std::cout << ns_int.count() << "ns\n";
	std::cout << ms_double.count() << "ms\n";
}

int main() {
	part1();
	part2();
}
