#include <algorithm>
#include <cassert>
#include <cstdint>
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
	const auto& input = get();
	std::string seed = input[0] | std::views::drop(6) | std::ranges::to<std::string>();
	const std::uint64_t start =
		std::atoi((input[1] | std::views::drop(16) | std::ranges::to<std::string>()).data());
	const std::uint64_t len =
		std::atoi((input[2] | std::views::drop(17) | std::ranges::to<std::string>()).data());
	const std::uint64_t end = start + len;

	std::uint64_t i = 0;
	while (++i, seed.length() <= end) {
		seed += seed | std::views::drop(i - 1) | std::views::take(i) | std::views::reverse |
				std::ranges::to<std::string>();
	}

	std::cout << "Part 1: "
			  << (seed | std::views::drop(start - 1) | std::views::take(len) |
				  std::ranges::to<std::string>())
			  << '\n';
}

/*
char nth_letter(const std::string& s, std::uint64_t n) {
	std::uint64_t offset = n - s.length();
}
*/

auto part2() {
	const auto& input = get();
	std::string seed = input[0] | std::views::drop(6) | std::ranges::to<std::string>();
	const std::uint64_t start =
		std::atoi((input[1] | std::views::drop(16) | std::ranges::to<std::string>()).data()) +
		100000000000000;
	const std::uint64_t len =
		std::atoi((input[2] | std::views::drop(17) | std::ranges::to<std::string>()).data());

	std::cout << "Part 2: ";

	std::vector<char> output(len);
	for (int i = 0; i < len; ++i) {
		std::uint64_t pos = start + i;

		while (pos > seed.size()) {
			std::uint64_t step = 0;
			while ((seed.size() + step * (step + 1) / 2) < pos) {
				++step;
			}
			std::uint64_t prev = seed.size() + (step - 1) * step / 2;
			pos = 2 * step + prev - pos;
		}

		std::cout << seed[pos - 1];
	}

	std::cout << '\n';
}

int main() {
	part1();
	part2();
}
