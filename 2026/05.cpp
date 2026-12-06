#include <algorithm>
#include <cassert>
#include <fstream>
#include <functional>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_set>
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

int oct(int n) {
	int result = 0;
	int i = 1;
	while (n > 0) {
		result = result + (n % 8) * i;
		n /= 8;
		i *= 10;
	}
	return result;
}

int bksp(int n) { return n /= 10; }

int app(int num, int n) { return n * 10 + num; }

int rep(int src, int dst, int n) {
	if (n == 0)
		return src == 0 ? dst : 0;

	int result = 0;
	int i = 1;

	while (n > 0) {
		result = result + ((n % 10) == src ? dst : n % 10) * i;
		n /= 10;
		i *= 10;
	}

	return result;
}
auto part1() {
	std::vector<std::function<int(int)>> funcs;

	for (const auto op : get()[0] | std::views::split(' ')) {
		switch (op[1]) {
			case 'o':
				funcs.emplace_back(oct);
				break;
			case 'b':
				funcs.emplace_back(bksp);
				break;
			case '*':
				funcs.emplace_back(std::bind_front(std::multiplies<int>(), op[2] - '0'));
				break;
			case '/':
				funcs.emplace_back(std::bind_back(std::divides<int>(), op[2] - '0'));
				break;
			default:
				if (op[2] == '-') {
					funcs.emplace_back(std::bind_front(rep, op[1] - '0', op[4] - '0'));
				} else {
					funcs.emplace_back(std::bind_front(app, op[1] - '0'));
				}
				break;
		}
	}

	std::unordered_set<int> results;
	for (auto f1 : funcs) {
		for (auto f2 : funcs) {
			for (auto f3 : funcs) {
				results.emplace(f3(f2(f1(0))));
			}
		}
	}
	for (auto f1 : funcs) {
		for (auto f2 : funcs) {
			results.emplace(f2(f1(0)));
		}
	}
	for (auto f1 : funcs) {
		results.emplace(f1(0));
	}

	std::cout << "Part 1: " << std::ranges::fold_left(results, 0LL, std::plus<int>()) << '\n';
}

std::vector<std::function<int(int)>> funcs;
std::unordered_map<int, bool> cache;
// std::unordered_set<int> results;
void get_sum(int n) {
	if (cache.contains(n)) {
		return;
	}
	cache[n] = true;

	for (const auto& f : funcs) {
		const auto res = f(n);

		if (res >= 10000) {
			// Overflow - it does nothing
			continue;
		}

		get_sum(res);
	}
}

auto part2() {
	for (const auto op : get()[0] | std::views::split(' ')) {
		switch (op[1]) {
			case 'o':
				funcs.emplace_back(oct);
				break;
			case 'b':
				funcs.emplace_back(bksp);
				break;
			case '*':
				funcs.emplace_back(std::bind_front(std::multiplies<int>(), op[2] - '0'));
				break;
			case '/':
				funcs.emplace_back(std::bind_back(std::divides<int>(), op[2] - '0'));
				break;
			default:
				if (op[2] == '-') {
					funcs.emplace_back(std::bind_front(rep, op[1] - '0', op[4] - '0'));
				} else {
					funcs.emplace_back(std::bind_front(app, op[1] - '0'));
				}
				break;
		}
	}

	get_sum(0);

	std::cout << "Part 2: "
			  << std::ranges::fold_left(cache | std::views::keys, 0LL, std::plus<int>()) << '\n';
}

int main() {
	part1();
	part2();
}
