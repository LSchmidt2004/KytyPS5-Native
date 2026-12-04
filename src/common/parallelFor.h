#ifndef KYTY_COMMON_PARALLELFOR_H_
#define KYTY_COMMON_PARALLELFOR_H_

#include <cstdlib>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

namespace Common {

// Half the hardware threads, at least one.
inline size_t ParallelThreads() {
	// Deck: KYTY_DECK_PARALLEL_THREADS=<n> overrides the default (half the hardware threads), e.g. for
	// the shader cache warm-up, whose parallel pipeline compiles exhausted the Deck's RAM inside RADV.
	static const size_t threads = [] {
		const char* v = std::getenv("KYTY_DECK_PARALLEL_THREADS");
		const long  n = v != nullptr ? std::strtol(v, nullptr, 10) : 0L;
		return n > 0 ? static_cast<size_t>(n) : static_cast<size_t>(std::max(1u, std::thread::hardware_concurrency() / 2));
	}();
	return threads;
}

// Calls job(i) for every i below count on up to ParallelThreads() threads, the caller included.
template <typename Job>
void ParallelFor(size_t count, const Job& job) {
	std::atomic_size_t next = 0;
	const auto         work = [&] {
		for (auto i = next++; i < count; i = next++) {
			job(i);
		}
	};
	std::vector<std::jthread> helpers;
	for (auto i = std::min(count, ParallelThreads()); i > 1; i--) {
		helpers.emplace_back(work);
	}
	work();
}

} // namespace Common

#endif // KYTY_COMMON_PARALLELFOR_H_
