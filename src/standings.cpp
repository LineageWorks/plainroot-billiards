#include "league.hpp"

#include <algorithm>
#include <unordered_map>

namespace plainroot::billiards {
namespace {

std::int64_t rack_difference(const Standing& standing) {
  return standing.racks_for - standing.racks_against;
}

}  // namespace

std::vector<Standing> calculate_standings(
    const std::vector<Player>& players, const std::vector<Match>& matches) {
  std::vector<Standing> result;
  result.reserve(players.size());
  std::unordered_map<std::int64_t, std::size_t> index;
  index.reserve(players.size());
  for (const auto& player : players) {
    index.emplace(player.id, result.size());
    result.push_back(Standing{.player_id = player.id, .name = player.name});
  }

  for (const auto& match : matches) {
    if (!match.score_a || !match.score_b) continue;
    const auto a = index.find(match.player_a_id);
    const auto b = index.find(match.player_b_id);
    if (a == index.end() || b == index.end()) continue;
    auto& first = result[a->second];
    auto& second = result[b->second];
    ++first.played;
    ++second.played;
    first.racks_for += *match.score_a;
    first.racks_against += *match.score_b;
    second.racks_for += *match.score_b;
    second.racks_against += *match.score_a;
    if (*match.score_a > *match.score_b) {
      ++first.wins;
      ++second.losses;
      first.points += 3;
    } else if (*match.score_a < *match.score_b) {
      ++second.wins;
      ++first.losses;
      second.points += 3;
    } else {
      ++first.draws;
      ++second.draws;
      ++first.points;
      ++second.points;
    }
  }

  std::sort(result.begin(), result.end(), [](const Standing& a,
                                             const Standing& b) {
    if (a.points != b.points) return a.points > b.points;
    if (rack_difference(a) != rack_difference(b))
      return rack_difference(a) > rack_difference(b);
    if (a.racks_for != b.racks_for) return a.racks_for > b.racks_for;
    return a.name < b.name;
  });
  return result;
}

}  // namespace plainroot::billiards
