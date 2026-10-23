#include "league.hpp"

#include <limits>
#include <numeric>
#include <stdexcept>

#include "pairing_random.hpp"

namespace plainroot::billiards {

std::vector<Round> make_round_robin(std::size_t player_count) {
  if (player_count < 2) return {};
  if (player_count > std::numeric_limits<std::size_t>::max() - 1)
    throw std::length_error("player count is too large");

  const std::size_t slot_count = player_count + (player_count % 2);
  const std::size_t rounds = slot_count - 1;
  std::vector<std::size_t> slots(slot_count);
  std::iota(slots.begin(), slots.end(), 0);
  detail::shuffle_pairings(slots);

  std::vector<Round> result;
  result.reserve(rounds);
  for (std::size_t round = 0; round < rounds; ++round) {
    Round games;
    games.reserve(slot_count / 2);
    for (std::size_t i = 0; i < slot_count / 2; ++i) {
      const auto first = slots[i];
      const auto second = slots[slot_count - 1 - i];
      if (first < player_count && second < player_count)
        games.emplace_back(first, second);
    }
    result.push_back(std::move(games));

    // Keep slot zero fixed; rotate the remaining slots by one position.
    const auto last = slots.back();
    for (std::size_t i = slot_count - 1; i > 1; --i)
      slots[i] = slots[i - 1];
    slots[1] = last;
  }
  return result;
}

}  // namespace plainroot::billiards
