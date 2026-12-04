#include <cassert>
#include <fstream>
#include <iostream>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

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

auto part1() {
	std::uint64_t total = 0;
	for (const auto& code : get()) {
		for (const unsigned width : std::views::iota(1U, 1U + code.size())) {
			// Enum over windows of all sizes
			auto const window = code | std::views::chunk(width);

			std::string pattern(width, '?');
			for (const auto& str : window) {
				for (const auto [i, c] : std::views::enumerate(str)) {
					if (c == '?') {
						continue;
					}

					if (pattern[i] == '?') {
						pattern[i] = c;
					}

					if (pattern[i] != c) {
						goto missmatch;
					}
				}
			}

			total += width;
			break;

		missmatch:
		}
	}

	std::cout << "Part 1: " << total << '\n';
}

auto part2() {
	std::uint64_t total = 0;

	std::string code;
	for (const auto& line : get()) {
		code += line;
	}

	for (const unsigned width : std::views::iota(1U, 1U + code.size())) {
		// Enum over windows of all sizes
		auto const window = code | std::views::chunk(width);

		std::string pattern(width, '?');
		for (const auto& str : window) {
			for (const auto [i, c] : std::views::enumerate(str)) {
				if (c == '?') {
					continue;
				}

				if (pattern[i] == '?') {
					pattern[i] = c;
				}

				if (pattern[i] != c) {
					goto missmatch;
				}
			}
		}

		total += width;
		break;

	missmatch:
	}

	std::cout << "Part 2: " << total << '\n';
}

int main() {
	part1();
	part2();
}
