#include "application.hpp"
#include "application_helpers.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

namespace plainroot::billiards {
using detail::translated;

void BilliardsApplication::add_rack(bool tournament, uint64_t match_id,
                                    bool player_a) {
  if (match_id == 0 || match_id >
                           static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))
    return;
  std::string error;
  const bool success = tournament
                           ? tournament_store_->add_rack(
                                 static_cast<int64_t>(match_id), player_a,
                                 &error)
                           : [&] {
                               const auto match = std::find_if(
                                   league_matches_.begin(), league_matches_.end(),
                                   [match_id](const Match& candidate) {
                                     return candidate.id ==
                                            static_cast<int64_t>(match_id);
                                   });
                               return match != league_matches_.end() &&
                                      league_store_->add_rack(match->number,
                                                              player_a, &error);
                             }();
  if (!success) {
    if (error == "The match has already ended.") {
      set_status(tournament ? StateKey::tournament_bracket_status
                            : StateKey::league_matches_status,
                 translated("This match has already ended."));
    } else if (!error.empty()) {
      set_storage_error(tournament ? StateKey::tournament_bracket_status
                                   : StateKey::league_matches_status,
                        error);
    }
    if (tournament) {
      if (refresh_tournament_data(&error)) update_tournament_matches();
    } else if (refresh_league_data(&error)) {
      update_league_matches();
      update_standings();
    }
    return;
  }
  if (tournament) {
    if (!refresh_tournament_data(&error)) {
      set_storage_error(StateKey::tournament_bracket_status, error);
      return;
    }
    update_tournament_matches();
    set_status(StateKey::tournament_bracket_status,
               translated("Rack added to the tournament match."));
  } else {
    if (!refresh_league_data(&error)) {
      set_storage_error(StateKey::league_matches_status, error);
      return;
    }
    update_league_matches();
    update_standings();
    set_status(StateKey::league_matches_status,
               translated("Rack added to the match."));
  }
}

void BilliardsApplication::set_storage_error(StateKey key,
                                             const std::string& detail) {
  const std::string format(translated("Storage error: %s"));
  const int size = std::snprintf(nullptr, 0, format.c_str(), detail.c_str());
  if (size < 0) {
    set_status(key, format);
    return;
  }
  std::string message(static_cast<std::size_t>(size) + 1, '\0');
  std::snprintf(message.data(), message.size(), format.c_str(), detail.c_str());
  message.resize(static_cast<std::size_t>(size));
  set_status(key, message);
}

}  // namespace plainroot::billiards
