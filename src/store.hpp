#pragma once

#include <sqlite3.h>

#include <string>
#include <vector>

#include "league.hpp"

namespace plainroot::billiards {

class Store final {
 public:
  Store() = default;
  ~Store();
  Store(const Store&) = delete;
  Store& operator=(const Store&) = delete;

  bool open(const std::string& path, std::string* error);
  bool load_settings(LeagueSettings* settings, std::string* error) const;
  bool load_players(std::vector<Player>* players, std::string* error) const;
  bool load_matches(std::vector<Match>* matches, std::string* error) const;
  bool replace_players(const std::vector<std::string>& names,
                       std::uint32_t racks_per_match, std::string* error);
  bool generate_schedule(std::string* error);
  bool record_result(std::size_t match_number, int score_a, int score_b,
                     std::string* error);
  bool add_rack(std::size_t match_number, bool player_a, std::string* error);

 private:
  bool execute(const char* sql, std::string* error) const;
  void set_error(std::string* error, const char* operation) const;

  sqlite3* database_ = nullptr;
};

}  // namespace plainroot::billiards
