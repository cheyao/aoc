#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <functional>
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

std::unordered_map<std::string, vec2> cache;

vec2 tovec2(const std::string& str) {
	const auto& comp = str | std::views::split(',') |
					   std::views::transform([](const auto& s) { return std::atoi(s.data()); }) |
					   std::ranges::to<std::vector<int>>();
	return vec2{comp[0], comp[1]};
}

std::pair<vec2, vec2> solve_linear() {
	std::unordered_map<std::string, int> id;
	auto ix = [&](const std::string& s) {
		const int n = (int)id.size();
		return id.try_emplace(s, n).first->second;
	};
	struct Row {
		std::vector<std::pair<int, double>> c;
		double x, y;
	};
	std::vector<Row> rows;

	for (const auto& line : get()) {
		const auto v = line | std::views::split(' ') | std::ranges::to<std::vector<std::string>>();
		switch (v[2][0]) {
			case 'a': {
				vec2 p = tovec2(v[3]);
				rows.push_back({{{ix(v[0]), 1}}, (double)p.first, (double)p.second});
				break;
			}
			case 'b':
				rows.push_back({{{ix(v[0]), 2}, {ix(v[3]), -1}, {ix(v[5]), -1}}, 0, 0});
				break;
			default: {
				vec2 d = tovec2(v[2]);
				rows.push_back(
					{{{ix(v[0]), 1}, {ix(v[4]), -1}}, (double)d.first, (double)d.second});
				break;
			}
		}
	}

	const int n = (int)id.size(), m = (int)rows.size();
	std::vector<std::vector<double>> M(m, std::vector<double>(n + 2, 0));
	for (int i = 0; i < m; ++i) {
		for (auto [c, k] : rows[i].c)
			M[i][c] += k;
		M[i][n] = rows[i].x;
		M[i][n + 1] = rows[i].y;
	}

	int rank = 0;
	for (int c = 0; c < n && rank < m; ++c) {
		int p = rank;
		for (int r = rank; r < m; ++r)
			if (std::abs(M[r][c]) > std::abs(M[p][c]))
				p = r;
		if (std::abs(M[p][c]) < 1e-9)
			continue;
		std::swap(M[p], M[rank]);
		const double pv = M[rank][c];
		for (auto& x : M[rank])
			x /= pv;
		for (int r = 0; r < m; ++r) {
			if (r == rank || std::abs(M[r][c]) < 1e-12)
				continue;
			const double f = M[r][c];
			for (int k = 0; k < n + 2; ++k)
				M[r][k] -= f * M[rank][k];
		}
		++rank;
	}

	auto get_point = [&](const std::string& name) {
		const int c = id.at(name);
		for (int r = 0; r < m; ++r) {
			if (std::abs(M[r][c] - 1) > 1e-9)
				continue;
			bool only = true;
			for (int k = 0; k < n; ++k)
				if (k != c && std::abs(M[r][k]) > 1e-9)
					only = false;
			if (only)
				return vec2{std::llround(M[r][n]), std::llround(M[r][n + 1])};
		}
		throw std::runtime_error(name + " is not uniquely determined");
	};
	return {get_point("SHOVEL"), get_point("X")};
}

auto part1() {
	auto [shovel, x] = solve_linear();
	std::cout << "Part 1: " << shovel.first << ',' << shovel.second << '\n';
	std::cout << "Part 2: " << x.first << ',' << x.second << '\n';
}

auto part2() {}

int main() {
	part1();
	part2();
}
