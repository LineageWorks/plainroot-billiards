#include "tournament.hpp"

#include <plainroot/i18n/i18n.h>

#include <algorithm>
#include <limits>
#include <memory>
#include <string_view>
#include <utility>

#include "league.hpp"
#include "pairing_random.hpp"

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

Statement prepare(sqlite3* database, const char* sql) {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2(database, sql, -1, &statement, nullptr) != SQLITE_OK)
    return Statement(nullptr, sqlite3_finalize);
  return Statement(statement, sqlite3_finalize);
}

void set_message(std::string* error, const char* message) {
  if (error != nullptr) *error = _(message);
}

bool bind_text(sqlite3_stmt* statement, int index, const std::string& value) {
  return sqlite3_bind_text(statement, index, value.c_str(),
                           static_cast<int>(value.size()), SQLITE_TRANSIENT) ==
         SQLITE_OK;
}

}  // namespace

TournamentStore::~TournamentStore() {
  if (database_ != nullptr) sqlite3_close(database_);
}

bool TournamentStore::open(const std::string& path, std::string* error) {
  if (sqlite3_open_v2(path.c_str(), &database_,
                      SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE |
                          SQLITE_OPEN_FULLMUTEX,
                      nullptr) != SQLITE_OK) {
    set_sql_error(error, "open tournament database");
    return false;
  }
  sqlite3_busy_timeout(database_, 3000);
  return execute(
      "PRAGMA foreign_keys = ON;"
      "PRAGMA journal_mode = WAL;"
      "CREATE TABLE IF NOT EXISTS tournament_settings ("
      " id INTEGER PRIMARY KEY CHECK(id = 1),"
      " name TEXT NOT NULL DEFAULT 'Tournament',"
      " racks_per_match INTEGER NOT NULL CHECK(racks_per_match BETWEEN 1 AND "
      "99), started INTEGER NOT NULL DEFAULT 0 CHECK(started IN (0, 1)));"
      "INSERT OR IGNORE INTO tournament_settings(id, name, racks_per_match, "
      "started) VALUES(1, 'Tournament', 1, 0);"
      "CREATE TABLE IF NOT EXISTS tournament_players ("
      " id INTEGER PRIMARY KEY, name TEXT NOT NULL COLLATE NOCASE UNIQUE,"
      " position INTEGER NOT NULL UNIQUE);"
      "CREATE TABLE IF NOT EXISTS tournament_matches ("
      " id INTEGER PRIMARY KEY, round_number INTEGER NOT NULL,"
      " position INTEGER NOT NULL,"
      " player_a_id INTEGER REFERENCES tournament_players(id) ON DELETE "
      "CASCADE,"
      " player_b_id INTEGER REFERENCES tournament_players(id) ON DELETE "
      "CASCADE,"
      " ready_a INTEGER NOT NULL DEFAULT 0 CHECK(ready_a IN (0, 1)),"
      " ready_b INTEGER NOT NULL DEFAULT 0 CHECK(ready_b IN (0, 1)),"
      " score_a INTEGER, score_b INTEGER,"
      " result_finalized INTEGER NOT NULL DEFAULT 0"
      " CHECK(result_finalized IN (0, 1)),"
      " winner_player_id INTEGER REFERENCES tournament_players(id) ON DELETE "
      "CASCADE, UNIQUE(round_number, position));",
      error);
}

bool TournamentStore::execute(const char* sql, std::string* error) const {
  char* message = nullptr;
  if (sqlite3_exec(database_, sql, nullptr, nullptr, &message) == SQLITE_OK)
    return true;
  if (error != nullptr)
    *error = message == nullptr ? sqlite3_errmsg(database_) : message;
  sqlite3_free(message);
  return false;
}

void TournamentStore::set_sql_error(std::string* error,
                                    const char* operation) const {
  if (error == nullptr) return;
  (void)operation;
  *error = _("Tournament storage operation failed");
  *error += ": ";
  *error += database_ == nullptr ? "SQLite is unavailable"
                                 : sqlite3_errmsg(database_);
}

bool TournamentStore::load_settings(TournamentSettings* settings,
                                    std::string* error) const {
  if (database_ == nullptr || settings == nullptr) return false;
  auto statement = prepare(
      database_,
      "SELECT name, racks_per_match, started FROM tournament_settings "
      "WHERE id=1");
  if (!statement) {
    set_sql_error(error, "prepare tournament settings");
    return false;
  }
  if (sqlite3_step(statement.get()) != SQLITE_ROW) {
    set_sql_error(error, "read tournament settings");
    return false;
  }
  const auto* name = reinterpret_cast<const char*>(
      sqlite3_column_text(statement.get(), 0));
  const auto racks = sqlite3_column_int(statement.get(), 1);
  if (racks < 1 || racks > 99) {
    set_sql_error(error, "read tournament settings");
    return false;
  }
  settings->name = name == nullptr ? "Tournament" : name;
  settings->racks_per_match = static_cast<std::uint32_t>(racks);
  settings->started = sqlite3_column_int(statement.get(), 2) != 0;
  return true;
}

bool TournamentStore::load_players(
    std::vector<TournamentPlayer>* players, std::string* error) const {
  if (database_ == nullptr || players == nullptr) return false;
  auto statement = prepare(
      database_,
      "SELECT id, name FROM tournament_players ORDER BY position, id");
  if (!statement) {
    set_sql_error(error, "prepare tournament roster");
    return false;
  }
  std::vector<TournamentPlayer> loaded;
  int status = SQLITE_OK;
  while ((status = sqlite3_step(statement.get())) == SQLITE_ROW) {
    const auto* name = reinterpret_cast<const char*>(
        sqlite3_column_text(statement.get(), 1));
    loaded.push_back({sqlite3_column_int64(statement.get(), 0),
                      name == nullptr ? "" : name});
  }
  if (status != SQLITE_DONE) {
    set_sql_error(error, "read tournament roster");
    return false;
  }
  *players = std::move(loaded);
  return true;
}

bool TournamentStore::load_matches(
    std::vector<TournamentMatch>* matches, std::string* error) const {
  if (database_ == nullptr || matches == nullptr) return false;
  auto statement = prepare(
      database_,
      "SELECT m.id, m.round_number, m.position, m.player_a_id, m.player_b_id,"
      " a.name, b.name, m.winner_player_id, w.name, m.score_a, m.score_b,"
      " m.ready_a, m.ready_b, m.result_finalized"
      " FROM tournament_matches m"
      " LEFT JOIN tournament_players a ON a.id=m.player_a_id"
      " LEFT JOIN tournament_players b ON b.id=m.player_b_id"
      " LEFT JOIN tournament_players w ON w.id=m.winner_player_id"
      " ORDER BY m.round_number, m.position");
  if (!statement) {
    set_sql_error(error, "prepare tournament bracket");
    return false;
  }
  std::vector<TournamentMatch> loaded;
  int status = SQLITE_OK;
  while ((status = sqlite3_step(statement.get())) == SQLITE_ROW) {
    TournamentMatch match;
    match.id = sqlite3_column_int64(statement.get(), 0);
    match.round = static_cast<std::uint32_t>(sqlite3_column_int(statement.get(), 1));
    match.position = static_cast<std::uint32_t>(sqlite3_column_int(statement.get(), 2));
    if (sqlite3_column_type(statement.get(), 3) != SQLITE_NULL)
      match.player_a_id = sqlite3_column_int64(statement.get(), 3);
    if (sqlite3_column_type(statement.get(), 4) != SQLITE_NULL)
      match.player_b_id = sqlite3_column_int64(statement.get(), 4);
    const auto* player_a = reinterpret_cast<const char*>(
        sqlite3_column_text(statement.get(), 5));
    const auto* player_b = reinterpret_cast<const char*>(
        sqlite3_column_text(statement.get(), 6));
    if (sqlite3_column_type(statement.get(), 7) != SQLITE_NULL)
      match.winner_id = sqlite3_column_int64(statement.get(), 7);
    const auto* winner = reinterpret_cast<const char*>(
        sqlite3_column_text(statement.get(), 8));
    match.player_a = player_a == nullptr ? "" : player_a;
    match.player_b = player_b == nullptr ? "" : player_b;
    match.winner = winner == nullptr ? "" : winner;
    if (sqlite3_column_type(statement.get(), 9) != SQLITE_NULL)
      match.score_a = sqlite3_column_int(statement.get(), 9);
    if (sqlite3_column_type(statement.get(), 10) != SQLITE_NULL)
      match.score_b = sqlite3_column_int(statement.get(), 10);
    match.ready_a = sqlite3_column_int(statement.get(), 11) != 0;
    match.ready_b = sqlite3_column_int(statement.get(), 12) != 0;
    match.result_finalized = sqlite3_column_int(statement.get(), 13) != 0;
    loaded.push_back(std::move(match));
  }
  if (status != SQLITE_DONE) {
    set_sql_error(error, "read tournament bracket");
    return false;
  }
  *matches = std::move(loaded);
  return true;
}

bool TournamentStore::save_setup(const std::string& name,
                                 const std::vector<std::string>& players,
                                 std::uint32_t racks_per_match,
                                 std::string* error) {
  if (database_ == nullptr) return false;
  if (name.empty() || name.size() > 128) {
    set_message(error, "Tournament names must be from 1 to 128 UTF-8 bytes.");
    return false;
  }
  if (players.size() < 2) {
    set_message(error, "Add at least two tournament players.");
    return false;
  }
  if (players.size() > 256) {
    set_message(error, "A tournament can have at most 256 players.");
    return false;
  }
  if (!valid_rack_count(racks_per_match) || racks_per_match % 2 == 0) {
    set_message(error, "Tournament matches require an odd rack count from 1 to 99.");
    return false;
  }
  if (!execute("BEGIN IMMEDIATE", error)) return false;
  const auto rollback = [this] { (void)execute("ROLLBACK", nullptr); };
  if (!execute("DELETE FROM tournament_matches; DELETE FROM tournament_players;",
               error)) {
    rollback();
    return false;
  }
  auto settings = prepare(
      database_,
      "UPDATE tournament_settings SET name=?1, racks_per_match=?2, started=0 "
      "WHERE id=1");
  if (!settings || !bind_text(settings.get(), 1, name)) {
    set_sql_error(error, "prepare tournament settings update");
    rollback();
    return false;
  }
  sqlite3_bind_int(settings.get(), 2, static_cast<int>(racks_per_match));
  if (sqlite3_step(settings.get()) != SQLITE_DONE) {
    set_sql_error(error, "save tournament settings");
    rollback();
    return false;
  }
  auto insert = prepare(
      database_,
      "INSERT INTO tournament_players(name, position) VALUES(?1, ?2)");
  if (!insert) {
    set_sql_error(error, "prepare tournament player save");
    rollback();
    return false;
  }
  for (std::size_t index = 0; index < players.size(); ++index) {
    if (!bind_text(insert.get(), 1, players[index])) {
      set_sql_error(error, "save tournament player");
      rollback();
      return false;
    }
    sqlite3_bind_int64(insert.get(), 2, static_cast<sqlite3_int64>(index));
    if (sqlite3_step(insert.get()) != SQLITE_DONE) {
      set_sql_error(error, "save tournament player");
      rollback();
      return false;
    }
    sqlite3_reset(insert.get());
    sqlite3_clear_bindings(insert.get());
  }
  if (!execute("COMMIT", error)) {
    rollback();
    return false;
  }
  return true;
}

bool TournamentStore::generate_bracket(std::string* error) {
  TournamentSettings settings;
  std::vector<TournamentPlayer> players;
  if (!load_settings(&settings, error) || !load_players(&players, error))
    return false;
  if (players.size() < 2) {
    set_message(error, "Add and save at least two players first.");
    return false;
  }
  if (players.size() > 256) {
    set_message(error, "A tournament can have at most 256 players.");
    return false;
  }
  detail::shuffle_pairings(players);

  std::size_t bracket_size = 1;
  std::uint32_t rounds = 0;
  while (bracket_size < players.size()) {
    bracket_size *= 2;
    ++rounds;
  }
  if (!execute("BEGIN IMMEDIATE; DELETE FROM tournament_matches;", error))
    return false;
  const auto rollback = [this] { (void)execute("ROLLBACK", nullptr); };
  auto insert = prepare(
      database_,
      "INSERT INTO tournament_matches(round_number, position, player_a_id, "
      "player_b_id, ready_a, ready_b) VALUES(?1, ?2, ?3, ?4, ?5, ?6)");
  if (!insert) {
    set_sql_error(error, "prepare tournament bracket generation");
    rollback();
    return false;
  }
  for (std::uint32_t round = 1; round <= rounds; ++round) {
    const std::size_t match_count = bracket_size >> round;
    for (std::size_t position = 0; position < match_count; ++position) {
      sqlite3_bind_int(insert.get(), 1, static_cast<int>(round));
      sqlite3_bind_int64(insert.get(), 2,
                         static_cast<sqlite3_int64>(position));
      if (round == 1) {
        const auto player_a = position * 2;
        const auto player_b = player_a + 1;
        if (player_a < players.size())
          sqlite3_bind_int64(insert.get(), 3, players[player_a].id);
        else
          sqlite3_bind_null(insert.get(), 3);
        if (player_b < players.size())
          sqlite3_bind_int64(insert.get(), 4, players[player_b].id);
        else
          sqlite3_bind_null(insert.get(), 4);
        sqlite3_bind_int(insert.get(), 5, 1);
        sqlite3_bind_int(insert.get(), 6, 1);
      } else {
        sqlite3_bind_null(insert.get(), 3);
        sqlite3_bind_null(insert.get(), 4);
        sqlite3_bind_int(insert.get(), 5, 0);
        sqlite3_bind_int(insert.get(), 6, 0);
      }
      if (sqlite3_step(insert.get()) != SQLITE_DONE) {
        set_sql_error(error, "write tournament bracket");
        rollback();
        return false;
      }
      sqlite3_reset(insert.get());
      sqlite3_clear_bindings(insert.get());
    }
  }

  // Propagate first-round byes (and empty padded slots) until real matches
  // need a score. Later results use the same rule in add_rack().
  for (std::uint32_t round = 1; round <= rounds; ++round) {
    auto current = prepare(
        database_,
        "SELECT id, position, player_a_id, player_b_id, ready_a, ready_b, "
        "result_finalized FROM tournament_matches WHERE round_number=?1 "
        "ORDER BY position");
    if (!current) {
      set_sql_error(error, "prepare tournament bye propagation");
      rollback();
      return false;
    }
    sqlite3_bind_int(current.get(), 1, static_cast<int>(round));
    struct ReadyMatch {
      std::int64_t id;
      std::uint32_t position;
      std::int64_t player_a;
      std::int64_t player_b;
      bool ready_a;
      bool ready_b;
      bool finalized;
    };
    std::vector<ReadyMatch> pending;
    int status = SQLITE_OK;
    while ((status = sqlite3_step(current.get())) == SQLITE_ROW) {
      ReadyMatch item{};
      item.id = sqlite3_column_int64(current.get(), 0);
      item.position = static_cast<std::uint32_t>(sqlite3_column_int(current.get(), 1));
      if (sqlite3_column_type(current.get(), 2) != SQLITE_NULL)
        item.player_a = sqlite3_column_int64(current.get(), 2);
      if (sqlite3_column_type(current.get(), 3) != SQLITE_NULL)
        item.player_b = sqlite3_column_int64(current.get(), 3);
      item.ready_a = sqlite3_column_int(current.get(), 4) != 0;
      item.ready_b = sqlite3_column_int(current.get(), 5) != 0;
      item.finalized = sqlite3_column_int(current.get(), 6) != 0;
      pending.push_back(item);
    }
    if (status != SQLITE_DONE) {
      set_sql_error(error, "read tournament bracket");
      rollback();
      return false;
    }
    for (const auto& match : pending) {
      if (match.finalized || !match.ready_a || !match.ready_b ||
          (match.player_a != 0 && match.player_b != 0))
        continue;
      const auto winner = match.player_a != 0 ? match.player_a : match.player_b;
      auto finalize = prepare(
          database_,
          "UPDATE tournament_matches SET result_finalized=1, "
          "winner_player_id=?1 WHERE id=?2");
      if (!finalize) {
        set_sql_error(error, "prepare tournament bye");
        rollback();
        return false;
      }
      if (winner != 0)
        sqlite3_bind_int64(finalize.get(), 1, winner);
      else
        sqlite3_bind_null(finalize.get(), 1);
      sqlite3_bind_int64(finalize.get(), 2, match.id);
      if (sqlite3_step(finalize.get()) != SQLITE_DONE) {
        set_sql_error(error, "advance tournament bye");
        rollback();
        return false;
      }
      if (round == rounds) continue;
      auto advance = prepare(
          database_,
          "UPDATE tournament_matches SET "
          "player_a_id=CASE WHEN ?1=0 THEN ?2 ELSE player_a_id END, "
          "player_b_id=CASE WHEN ?1=1 THEN ?2 ELSE player_b_id END, "
          "ready_a=CASE WHEN ?1=0 THEN 1 ELSE ready_a END, "
          "ready_b=CASE WHEN ?1=1 THEN 1 ELSE ready_b END "
          "WHERE round_number=?3 AND position=?4");
      if (!advance) {
        set_sql_error(error, "prepare tournament bye advancement");
        rollback();
        return false;
      }
      const int slot = static_cast<int>(match.position % 2);
      if (winner != 0)
        sqlite3_bind_int64(advance.get(), 2, winner);
      else
        sqlite3_bind_null(advance.get(), 2);
      sqlite3_bind_int(advance.get(), 1, slot);
      sqlite3_bind_int(advance.get(), 3, static_cast<int>(round + 1));
      sqlite3_bind_int64(advance.get(), 4,
                         static_cast<sqlite3_int64>(match.position / 2));
      if (sqlite3_step(advance.get()) != SQLITE_DONE) {
        set_sql_error(error, "advance tournament bye");
        rollback();
        return false;
      }
    }
  }
  if (!execute("UPDATE tournament_settings SET started=1 WHERE id=1", error) ||
      !execute("COMMIT", error)) {
    rollback();
    return false;
  }
  return true;
}

bool TournamentStore::add_rack(std::int64_t match_id, bool player_a,
                               std::string* error) {
  if (database_ == nullptr || match_id <= 0) {
    set_message(error, "This tournament match is not available.");
    return false;
  }
  if (!execute("BEGIN IMMEDIATE", error)) return false;
  const auto rollback = [this] { (void)execute("ROLLBACK", nullptr); };
  TournamentSettings settings;
  if (!load_settings(&settings, error)) {
    rollback();
    return false;
  }
  auto statement = prepare(
      database_,
      "SELECT round_number, position, player_a_id, player_b_id, ready_a, "
      "ready_b, score_a, score_b, result_finalized FROM tournament_matches "
      "WHERE id=?1");
  if (!statement) {
    set_sql_error(error, "prepare tournament rack update");
    rollback();
    return false;
  }
  sqlite3_bind_int64(statement.get(), 1, match_id);
  if (sqlite3_step(statement.get()) != SQLITE_ROW) {
    set_message(error, "This tournament match is not available.");
    rollback();
    return false;
  }
  const auto round = static_cast<std::uint32_t>(sqlite3_column_int(statement.get(), 0));
  const auto position = static_cast<std::uint32_t>(sqlite3_column_int(statement.get(), 1));
  const bool ready_a = sqlite3_column_int(statement.get(), 4) != 0;
  const bool ready_b = sqlite3_column_int(statement.get(), 5) != 0;
  const bool has_a = sqlite3_column_type(statement.get(), 2) != SQLITE_NULL;
  const bool has_b = sqlite3_column_type(statement.get(), 3) != SQLITE_NULL;
  int score_a = sqlite3_column_type(statement.get(), 6) == SQLITE_NULL
                    ? 0
                    : sqlite3_column_int(statement.get(), 6);
  int score_b = sqlite3_column_type(statement.get(), 7) == SQLITE_NULL
                    ? 0
                    : sqlite3_column_int(statement.get(), 7);
  const bool finalized = sqlite3_column_int(statement.get(), 8) != 0;
  if (finalized || !ready_a || !ready_b || !has_a || !has_b) {
    set_message(error, "This tournament match is not ready for scoring.");
    rollback();
    return false;
  }
  const int target = static_cast<int>(settings.racks_per_match / 2 + 1);
  const auto total = static_cast<std::int64_t>(score_a) + score_b;
  if (score_a >= target || score_b >= target ||
      total >= settings.racks_per_match) {
    set_message(error, "This tournament match has already ended.");
    rollback();
    return false;
  }
  if (player_a) ++score_a;
  else ++score_b;
  const bool finished = score_a == target || score_b == target;
  const auto winner = score_a > score_b ?
      (finished ? sqlite3_column_int64(statement.get(), 2) : 0) :
      (finished ? sqlite3_column_int64(statement.get(), 3) : 0);
  auto update = prepare(
      database_,
      "UPDATE tournament_matches SET score_a=?1, score_b=?2, "
      "result_finalized=?3, winner_player_id=?4 WHERE id=?5");
  if (!update) {
    set_sql_error(error, "prepare tournament score save");
    rollback();
    return false;
  }
  sqlite3_bind_int(update.get(), 1, score_a);
  sqlite3_bind_int(update.get(), 2, score_b);
  sqlite3_bind_int(update.get(), 3, finished ? 1 : 0);
  if (winner != 0)
    sqlite3_bind_int64(update.get(), 4, winner);
  else
    sqlite3_bind_null(update.get(), 4);
  sqlite3_bind_int64(update.get(), 5, match_id);
  if (sqlite3_step(update.get()) != SQLITE_DONE) {
    set_sql_error(error, "save tournament score");
    rollback();
    return false;
  }

  if (finished) {
    // Each completed match fills one side of its parent. Automatically carry
    // the player through any parent made up of one or zero entrants.
    std::uint32_t next_round = round;
    std::uint32_t source_position = position;
    std::int64_t advancing = winner;
    while (true) {
      auto total_matches = prepare(
          database_,
          "SELECT COUNT(*) FROM tournament_matches WHERE round_number=?1");
      if (!total_matches) {
        set_sql_error(error, "prepare tournament progression");
        rollback();
        return false;
      }
      sqlite3_bind_int(total_matches.get(), 1, static_cast<int>(next_round + 1));
      if (sqlite3_step(total_matches.get()) != SQLITE_ROW ||
          sqlite3_column_int(total_matches.get(), 0) == 0)
        break;
      const int slot = static_cast<int>(source_position % 2);
      auto advance = prepare(
          database_,
          "UPDATE tournament_matches SET "
          "player_a_id=CASE WHEN ?1=0 THEN ?2 ELSE player_a_id END, "
          "player_b_id=CASE WHEN ?1=1 THEN ?2 ELSE player_b_id END, "
          "ready_a=CASE WHEN ?1=0 THEN 1 ELSE ready_a END, "
          "ready_b=CASE WHEN ?1=1 THEN 1 ELSE ready_b END "
          "WHERE round_number=?3 AND position=?4");
      if (!advance) {
        set_sql_error(error, "prepare tournament progression");
        rollback();
        return false;
      }
      if (advancing != 0)
        sqlite3_bind_int64(advance.get(), 2, advancing);
      else
        sqlite3_bind_null(advance.get(), 2);
      sqlite3_bind_int(advance.get(), 1, slot);
      sqlite3_bind_int(advance.get(), 3, static_cast<int>(next_round + 1));
      sqlite3_bind_int64(advance.get(), 4,
                         static_cast<sqlite3_int64>(source_position / 2));
      if (sqlite3_step(advance.get()) != SQLITE_DONE ||
          sqlite3_changes(database_) == 0) {
        set_sql_error(error, "advance tournament winner");
        rollback();
        return false;
      }
      auto parent = prepare(
          database_,
          "SELECT id, position, player_a_id, player_b_id, ready_a, ready_b, "
          "result_finalized FROM tournament_matches WHERE round_number=?1 "
          "AND position=?2");
      if (!parent) {
        set_sql_error(error, "prepare tournament progression");
        rollback();
        return false;
      }
      sqlite3_bind_int(parent.get(), 1, static_cast<int>(next_round + 1));
      sqlite3_bind_int64(parent.get(), 2,
                         static_cast<sqlite3_int64>(source_position / 2));
      if (sqlite3_step(parent.get()) != SQLITE_ROW) {
        set_sql_error(error, "read tournament progression");
        rollback();
        return false;
      }
      const auto parent_id = sqlite3_column_int64(parent.get(), 0);
      std::int64_t parent_a = 0;
      std::int64_t parent_b = 0;
      if (sqlite3_column_type(parent.get(), 2) != SQLITE_NULL)
        parent_a = sqlite3_column_int64(parent.get(), 2);
      if (sqlite3_column_type(parent.get(), 3) != SQLITE_NULL)
        parent_b = sqlite3_column_int64(parent.get(), 3);
      const bool parent_ready_a = sqlite3_column_int(parent.get(), 4) != 0;
      const bool parent_ready_b = sqlite3_column_int(parent.get(), 5) != 0;
      const bool parent_finalized = sqlite3_column_int(parent.get(), 6) != 0;
      if (parent_finalized || !parent_ready_a || !parent_ready_b ||
          (parent_a != 0 && parent_b != 0))
        break;
      const auto bye_winner = parent_a != 0 ? parent_a : parent_b;
      auto finalize_parent = prepare(
          database_,
          "UPDATE tournament_matches SET result_finalized=1, "
          "winner_player_id=?1 WHERE id=?2");
      if (!finalize_parent) {
        set_sql_error(error, "prepare tournament bye progression");
        rollback();
        return false;
      }
      if (bye_winner != 0)
        sqlite3_bind_int64(finalize_parent.get(), 1, bye_winner);
      else
        sqlite3_bind_null(finalize_parent.get(), 1);
      sqlite3_bind_int64(finalize_parent.get(), 2, parent_id);
      if (sqlite3_step(finalize_parent.get()) != SQLITE_DONE) {
        set_sql_error(error, "finalize tournament bye");
        rollback();
        return false;
      }
      advancing = bye_winner;
      source_position = static_cast<std::uint32_t>(sqlite3_column_int(parent.get(), 1));
      next_round += 1;
    }
  }
  if (!execute("COMMIT", error)) {
    rollback();
    return false;
  }
  return true;
}

}  // namespace plainroot::billiards
