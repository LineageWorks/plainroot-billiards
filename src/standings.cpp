#include <algorithm>
#include <unordered_map>

#include "league.hpp"

namespace plainroot::billiards {
namespace {

std::int64_t rack_difference(const Standing& standing) {
  return standing.racks_for - standing.racks_against;
}

}  // namespace

bool valid_rack_count(std::uint32_t racks_per_match) {
  return racks_per_match >= 1 && racks_per_match <= 99;
}

bool score_completes_match(int score_a, int score_b,
                           std::uint32_t racks_per_match) {
  if (!valid_rack_count(racks_per_match) || score_a < 0 || score_b < 0)
    return false;
  const auto racks_played = static_cast<std::int64_t>(score_a) + score_b;
  if (racks_played > racks_per_match) return false;
  if (score_a == score_b) return racks_played == racks_per_match;
  const auto target = static_cast<int>(racks_per_match / 2 + 1);
  return (score_a == target && score_b < target) ||
         (score_b == target && score_a < target);
}

bool match_has_valid_result(const Match& match, std::uint32_t racks_per_match) {
  return match.result_finalized && match.score_a && match.score_b &&
         score_completes_match(*match.score_a, *match.score_b, racks_per_match);
}

std::vector<Standing> calculate_standings(const std::vector<Player>& players,
                                          const std::vector<Match>& matches,
                                          std::uint32_t racks_per_match) {
  std::vector<Standing> result;
  result.reserve(players.size());
  std::unordered_map<std::int64_t, std::size_t> index;
  index.reserve(players.size());
  for (const auto& player : players) {
    index.emplace(player.id, result.size());
    result.push_back(Standing{.player_id = player.id, .name = player.name});
  }

  for (const auto& match : matches) {
    if (!match_has_valid_result(match, racks_per_match)) continue;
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

  std::sort(result.begin(), result.end(),
            [](const Standing& a, const Standing& b) {
              if (a.points != b.points) return a.points > b.points;
              if (rack_difference(a) != rack_difference(b))
                return rack_difference(a) > rack_difference(b);
              if (a.racks_for != b.racks_for) return a.racks_for > b.racks_for;
              return a.name < b.name;
            });
  return result;
}

}  // namespace plainroot::billiards
