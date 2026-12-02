#include <algorithm>
#include <cassert>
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

inline auto to_index(const char c) {
	switch (c) {
		case 'r':
			return 0;
		case 'o':
			return 1;
		case 'y':
			return 2;
		case 'g':
			return 3;
		case 'b':
			return 4;
		case 'v':
			return 5;
	}

	std::unreachable();
}

auto part1() {
	const auto program = get()[0] | std::ranges::to<std::vector<char>>();

	std::uint64_t total = to_index(program[0]);
	total += (total <= 0 ? 6 : 0);

	for (const auto& [last, next] : (program | std::views::adjacent<2>)) {
		int offset = (to_index(next) - to_index(last));
		offset += (offset <= 0 ? 6 : 0);

		total += offset;
	}

	std::cout << "Part 1: " << total << '\n';
}

auto part2() {
	const auto program = get()[0] | std::ranges::to<std::vector<char>>();

	std::array<int, 6> counts = {};

	for (const auto& c : program) {
		counts[to_index(c)] += 1;
	}

	int total = (counts[0] == 0) ? 0 : 1;
	int skipped = 0;

	for (const auto& i : {0, 5, 4, 3, 2, 1}) {
		if (counts[i] == 0) {
			skipped += 1;
			continue;
		}

		total += 5;
		total += 6 * (counts[i] - 1);
        total -= skipped;
        skipped = 0;
	}

	std::cout << "Part 2: " << total << '\n';
}

int main() {
	part1();
	part2();
}
