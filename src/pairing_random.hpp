#pragma once

#include <algorithm>
#include <mutex>
#include <random>

namespace plainroot::billiards::detail {

inline std::mt19937_64& pairing_random_engine() {
  static std::mt19937_64 engine = [] {
    std::random_device source;
    std::seed_seq seed{source(), source(), source(), source(),
                       source(), source(), source(), source()};
    return std::mt19937_64(seed);
  }();
  return engine;
}

inline std::mutex& pairing_random_mutex() {
  static std::mutex mutex;
  return mutex;
}

template <typename RandomAccessRange>
void shuffle_pairings(RandomAccessRange& values) {
  const std::lock_guard lock(pairing_random_mutex());
  std::shuffle(values.begin(), values.end(), pairing_random_engine());
}

}  // namespace plainroot::billiards::detail
