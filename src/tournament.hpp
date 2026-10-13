#pragma once

#include <cstdint>
#include <optional>
#include <sqlite3.h>
#include <string>
#include <vector>

namespace plainroot::billiards {

struct TournamentSettings {
  std::string name = "Tournament";
  std::uint32_t racks_per_match = 1;
  bool started = false;
};

struct TournamentPlayer {
  std::int64_t id = 0;
  std::string name;
};

struct TournamentMatch {
  std::int64_t id = 0;
  std::uint32_t round = 0;
  std::uint32_t position = 0;
  std::int64_t player_a_id = 0;
  std::int64_t player_b_id = 0;
  std::int64_t winner_id = 0;
  std::string player_a;
  std::string player_b;
  std::string winner;
  std::optional<int> score_a;
  std::optional<int> score_b;
  bool ready_a = false;
  bool ready_b = false;
  bool result_finalized = false;
};

class TournamentStore final {
 public:
  TournamentStore() = default;
  ~TournamentStore();
  TournamentStore(const TournamentStore&) = delete;
  TournamentStore& operator=(const TournamentStore&) = delete;

  bool open(const std::string& path, std::string* error);
  bool load_settings(TournamentSettings* settings, std::string* error) const;
  bool load_players(std::vector<TournamentPlayer>* players,
                    std::string* error) const;
  bool load_matches(std::vector<TournamentMatch>* matches,
                    std::string* error) const;
  bool save_setup(const std::string& name,
                  const std::vector<std::string>& players,
                  std::uint32_t racks_per_match, std::string* error);
  bool generate_bracket(std::string* error);
  bool add_rack(std::int64_t match_id, bool player_a, std::string* error);

 private:
  bool execute(const char* sql, std::string* error) const;
  void set_sql_error(std::string* error, const char* operation) const;

  sqlite3* database_ = nullptr;
};

}  // namespace plainroot::billiards
