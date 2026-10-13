#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plainroot::billiards {

struct Player {
  std::int64_t id = 0;
  std::string name;
};

struct Match {
  std::int64_t id = 0;
  std::size_t number = 0;
  std::size_t round = 0;
  std::int64_t player_a_id = 0;
  std::int64_t player_b_id = 0;
  std::string player_a;
  std::string player_b;
  std::optional<int> score_a;
  std::optional<int> score_b;
  bool result_finalized = false;
};

struct LeagueSettings {
  std::uint32_t racks_per_match = 1;
};

struct Standing {
  std::int64_t player_id = 0;
  std::string name;
  std::size_t played = 0;
  std::size_t wins = 0;
  std::size_t draws = 0;
  std::size_t losses = 0;
  std::size_t points = 0;
  std::int64_t racks_for = 0;
  std::int64_t racks_against = 0;
};

using Round = std::vector<std::pair<std::size_t, std::size_t>>;

bool valid_rack_count(std::uint32_t racks_per_match);
bool score_completes_match(int score_a, int score_b,
                           std::uint32_t racks_per_match);
bool match_has_valid_result(const Match& match, std::uint32_t racks_per_match);
std::vector<Round> make_round_robin(std::size_t player_count);
std::vector<Standing> calculate_standings(const std::vector<Player>& players,
                                          const std::vector<Match>& matches,
                                          std::uint32_t racks_per_match);

}  // namespace plainroot::billiards
