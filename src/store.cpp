#include "store.hpp"

#include <plainroot/i18n/i18n.h>
#include <sqlite3.h>

#include <limits>
#include <memory>
#include <string_view>
#include <utility>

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

}  // namespace

Store::~Store() {
  if (database_ != nullptr) sqlite3_close(database_);
}

bool Store::open(const std::string& path, std::string* error) {
  if (sqlite3_open_v2(
          path.c_str(), &database_,
          SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
          nullptr) != SQLITE_OK) {
    set_error(error, "open database");
    return false;
  }
  sqlite3_busy_timeout(database_, 3000);
  if (!execute("PRAGMA foreign_keys = ON;"
               "PRAGMA journal_mode = WAL;"
               "CREATE TABLE IF NOT EXISTS players ("
               " id INTEGER PRIMARY KEY,"
               " name TEXT NOT NULL COLLATE NOCASE UNIQUE,"
               " position INTEGER NOT NULL UNIQUE);"
               "CREATE TABLE IF NOT EXISTS matches ("
               " id INTEGER PRIMARY KEY,"
               " round_number INTEGER NOT NULL,"
               " player_a_id INTEGER NOT NULL REFERENCES players(id) ON DELETE "
               "CASCADE,"
               " player_b_id INTEGER NOT NULL REFERENCES players(id) ON DELETE "
               "CASCADE,"
               " score_a INTEGER, score_b INTEGER,"
               " result_finalized INTEGER NOT NULL DEFAULT 0"
               " CHECK(result_finalized IN (0, 1)),"
               " UNIQUE(round_number, player_a_id, player_b_id));"
               "CREATE TABLE IF NOT EXISTS league_settings ("
               " id INTEGER PRIMARY KEY CHECK(id = 1),"
               " racks_per_match INTEGER NOT NULL"
               " CHECK(racks_per_match BETWEEN 1 AND 99));"
               "INSERT OR IGNORE INTO league_settings(id, racks_per_match)"
               " VALUES(1, 1);",
               error))
    return false;

  bool has_finalized_column = false;
  {
    auto statement = prepare(database_, "PRAGMA table_info(matches)");
    if (!statement) {
      set_error(error, "prepare match schema check");
      return false;
    }
    int status = SQLITE_OK;
    while ((status = sqlite3_step(statement.get())) == SQLITE_ROW) {
      const auto* name = reinterpret_cast<const char*>(
          sqlite3_column_text(statement.get(), 1));
      if (name != nullptr && std::string_view(name) == "result_finalized")
        has_finalized_column = true;
    }
    if (status != SQLITE_DONE) {
      set_error(error, "read match schema");
      return false;
    }
  }
  bool needs_settings_migration = false;
  {
    auto statement = prepare(database_,
                             "SELECT sql FROM sqlite_master WHERE type='table' "
                             "AND name='league_settings'");
    if (!statement) {
      set_error(error, "prepare league settings");
      return false;
    }
    if (sqlite3_step(statement.get()) == SQLITE_ROW) {
      const auto* sql = reinterpret_cast<const char*>(
          sqlite3_column_text(statement.get(), 0));
      needs_settings_migration =
          sql != nullptr &&
          std::string_view(sql).find("% 2 = 1") != std::string_view::npos;
    } else {
      set_error(error, "read league settings");
      return false;
    }
  }

  if (!execute("BEGIN IMMEDIATE", error)) return false;
  const auto rollback = [this] { (void)execute("ROLLBACK", nullptr); };
  if (needs_settings_migration &&
      !execute("ALTER TABLE league_settings RENAME TO league_settings_legacy;"
               "CREATE TABLE league_settings ("
               " id INTEGER PRIMARY KEY CHECK(id = 1),"
               " racks_per_match INTEGER NOT NULL"
               " CHECK(racks_per_match BETWEEN 1 AND 99));"
               "INSERT INTO league_settings(id, racks_per_match)"
               " SELECT id, racks_per_match FROM league_settings_legacy;"
               "DROP TABLE league_settings_legacy;",
               error)) {
    rollback();
    return false;
  }
  if (!has_finalized_column &&
      !execute(
          "ALTER TABLE matches ADD COLUMN result_finalized INTEGER NOT NULL "
          "DEFAULT 0 CHECK(result_finalized IN (0, 1))",
          error)) {
    rollback();
    return false;
  }
  LeagueSettings settings;
  if (!load_settings(&settings, error)) {
    rollback();
    return false;
  }
  const auto target = static_cast<int>(settings.racks_per_match / 2 + 1);
  const auto rack_count = static_cast<int>(settings.racks_per_match);
  auto migration =
      prepare(database_,
              "UPDATE matches SET result_finalized=CASE"
              " WHEN score_a IS NOT NULL AND score_b IS NOT NULL"
              " AND score_a >= 0 AND score_b >= 0"
              " AND ((score_a=?1 AND score_b < ?1 AND score_a+score_b <= ?2)"
              " OR (score_b=?1 AND score_a < ?1 AND score_a+score_b <= ?2)"
              " OR (score_a=score_b AND score_a+score_b=?2))"
              " THEN 1 ELSE 0 END");
  if (!migration) {
    set_error(error, "prepare match state migration");
    rollback();
    return false;
  }
  sqlite3_bind_int(migration.get(), 1, target);
  sqlite3_bind_int(migration.get(), 2, rack_count);
  if (sqlite3_step(migration.get()) != SQLITE_DONE) {
    set_error(error, "migrate match states");
    rollback();
    return false;
  }
  if (!execute("COMMIT", error)) {
    rollback();
    return false;
  }
  return true;
}

bool Store::execute(const char* sql, std::string* error) const {
  char* message = nullptr;
  if (sqlite3_exec(database_, sql, nullptr, nullptr, &message) == SQLITE_OK)
    return true;
  if (error != nullptr)
    *error = message == nullptr ? sqlite3_errmsg(database_) : message;
  sqlite3_free(message);
  return false;
}

bool Store::load_settings(LeagueSettings* settings, std::string* error) const {
  if (database_ == nullptr || settings == nullptr) return false;
  auto statement = prepare(
      database_, "SELECT racks_per_match FROM league_settings WHERE id = 1");
  if (!statement) {
    set_error(error, "prepare league settings");
    return false;
  }
  if (sqlite3_step(statement.get()) != SQLITE_ROW) {
    set_error(error, "read league settings");
    return false;
  }
  const auto racks = sqlite3_column_int(statement.get(), 0);
  if (racks < 1 || racks > 99) {
    set_error(error, "read league settings");
    return false;
  }
  settings->racks_per_match = static_cast<std::uint32_t>(racks);
  return true;
}

void Store::set_error(std::string* error, const char* operation) const {
  if (error == nullptr) return;
  *error = _(operation);
  *error += ": ";
  *error += database_ == nullptr ? "SQLite is unavailable"
                                 : sqlite3_errmsg(database_);
}

bool Store::load_players(std::vector<Player>* players,
                         std::string* error) const {
  if (database_ == nullptr || players == nullptr) return false;
  auto statement =
      prepare(database_, "SELECT id, name FROM players ORDER BY position, id");
  if (!statement) {
    set_error(error, "prepare player list");
    return false;
  }
  std::vector<Player> loaded;
  int status = SQLITE_OK;
  while ((status = sqlite3_step(statement.get())) == SQLITE_ROW) {
    const auto* name =
        reinterpret_cast<const char*>(sqlite3_column_text(statement.get(), 1));
    loaded.push_back({sqlite3_column_int64(statement.get(), 0),
                      name == nullptr ? "" : name});
  }
  if (status != SQLITE_DONE) {
    set_error(error, "read player list");
    return false;
  }
  *players = std::move(loaded);
  return true;
}

bool Store::load_matches(std::vector<Match>* matches,
                         std::string* error) const {
  if (database_ == nullptr || matches == nullptr) return false;
  auto statement =
      prepare(database_,
              "SELECT m.id, m.round_number, m.player_a_id, m.player_b_id,"
              " a.name, b.name, m.score_a, m.score_b, m.result_finalized"
              " FROM matches m JOIN players a ON a.id=m.player_a_id"
              " JOIN players b ON b.id=m.player_b_id"
              " ORDER BY m.round_number, m.id");
  if (!statement) {
    set_error(error, "prepare match list");
    return false;
  }
  std::vector<Match> loaded;
  int status = SQLITE_OK;
  while ((status = sqlite3_step(statement.get())) == SQLITE_ROW) {
    const auto* a_name =
        reinterpret_cast<const char*>(sqlite3_column_text(statement.get(), 4));
    const auto* b_name =
        reinterpret_cast<const char*>(sqlite3_column_text(statement.get(), 5));
    Match match;
    match.id = sqlite3_column_int64(statement.get(), 0);
    match.number = loaded.size() + 1;
    match.round =
        static_cast<std::size_t>(sqlite3_column_int64(statement.get(), 1));
    match.player_a_id = sqlite3_column_int64(statement.get(), 2);
    match.player_b_id = sqlite3_column_int64(statement.get(), 3);
    match.player_a = a_name == nullptr ? "" : a_name;
    match.player_b = b_name == nullptr ? "" : b_name;
    if (sqlite3_column_type(statement.get(), 6) != SQLITE_NULL)
      match.score_a = sqlite3_column_int(statement.get(), 6);
    if (sqlite3_column_type(statement.get(), 7) != SQLITE_NULL)
      match.score_b = sqlite3_column_int(statement.get(), 7);
    match.result_finalized = sqlite3_column_int(statement.get(), 8) != 0;
    loaded.push_back(std::move(match));
  }
  if (status != SQLITE_DONE) {
    set_error(error, "read match list");
    return false;
  }
  *matches = std::move(loaded);
  return true;
}

bool Store::replace_players(const std::vector<std::string>& names,
                            std::uint32_t racks_per_match, std::string* error) {
  if (database_ == nullptr) return false;
  if (!valid_rack_count(racks_per_match)) {
    if (error != nullptr) *error = "Choose a rack count from 1 to 99.";
    return false;
  }
  if (!execute("BEGIN IMMEDIATE; DELETE FROM matches; DELETE FROM players;",
               error))
    return false;
  auto settings =
      prepare(database_,
              "UPDATE league_settings SET racks_per_match = ?1 WHERE id = 1");
  if (!settings) {
    set_error(error, "prepare league settings update");
    (void)execute("ROLLBACK", nullptr);
    return false;
  }
  sqlite3_bind_int(settings.get(), 1, static_cast<int>(racks_per_match));
  if (sqlite3_step(settings.get()) != SQLITE_DONE ||
      sqlite3_changes(database_) == 0) {
    set_error(error, "save league settings");
    (void)execute("ROLLBACK", nullptr);
    return false;
  }
  auto statement =
      prepare(database_, "INSERT INTO players(name, position) VALUES(?1, ?2)");
  if (!statement) {
    set_error(error, "prepare player save");
    (void)execute("ROLLBACK", nullptr);
    return false;
  }
  for (std::size_t i = 0; i < names.size(); ++i) {
    sqlite3_bind_text(statement.get(), 1, names[i].c_str(),
                      static_cast<int>(names[i].size()), SQLITE_TRANSIENT);
    sqlite3_bind_int64(statement.get(), 2, static_cast<sqlite3_int64>(i));
    if (sqlite3_step(statement.get()) != SQLITE_DONE) {
      set_error(error, "save player");
      (void)execute("ROLLBACK", nullptr);
      return false;
    }
    sqlite3_reset(statement.get());
    sqlite3_clear_bindings(statement.get());
  }
  if (!execute("COMMIT", error)) {
    (void)execute("ROLLBACK", nullptr);
    return false;
  }
  return true;
}

bool Store::generate_schedule(std::string* error) {
  std::vector<Player> players;
  if (!load_players(&players, error)) return false;
  if (players.size() < 2) {
    if (error != nullptr) *error = "At least two players are required.";
    return false;
  }
  const auto rounds = make_round_robin(players.size());
  if (!execute("BEGIN IMMEDIATE; DELETE FROM matches;", error)) return false;
  auto statement =
      prepare(database_,
              "INSERT INTO matches(round_number, player_a_id, player_b_id)"
              " VALUES(?1, ?2, ?3)");
  if (!statement) {
    set_error(error, "prepare schedule generation");
    (void)execute("ROLLBACK", nullptr);
    return false;
  }
  for (std::size_t round = 0; round < rounds.size(); ++round) {
    for (const auto& [a, b] : rounds[round]) {
      sqlite3_bind_int64(statement.get(), 1,
                         static_cast<sqlite3_int64>(round + 1));
      sqlite3_bind_int64(statement.get(), 2, players[a].id);
      sqlite3_bind_int64(statement.get(), 3, players[b].id);
      if (sqlite3_step(statement.get()) != SQLITE_DONE) {
        set_error(error, "write schedule");
        (void)execute("ROLLBACK", nullptr);
        return false;
      }
      sqlite3_reset(statement.get());
      sqlite3_clear_bindings(statement.get());
    }
  }
  if (!execute("COMMIT", error)) {
    (void)execute("ROLLBACK", nullptr);
    return false;
  }
  return true;
}

bool Store::record_result(std::size_t match_number, int score_a, int score_b,
                          std::string* error) {
  if (database_ == nullptr || match_number == 0 ||
      match_number >
          static_cast<std::size_t>(std::numeric_limits<sqlite3_int64>::max())) {
    if (error != nullptr)
      *error = "The match number is outside the valid range.";
    return false;
  }
  LeagueSettings settings;
  if (!load_settings(&settings, error)) return false;
  if (!score_completes_match(score_a, score_b, settings.racks_per_match)) {
    if (error != nullptr)
      *error = "The score does not complete the configured match format.";
    return false;
  }
  auto statement = prepare(
      database_,
      "UPDATE matches SET score_a=?1, score_b=?2, result_finalized=1 WHERE id=("
      " SELECT id FROM matches ORDER BY round_number, id LIMIT 1 OFFSET ?3)");
  if (!statement) {
    set_error(error, "prepare result update");
    return false;
  }
  sqlite3_bind_int(statement.get(), 1, score_a);
  sqlite3_bind_int(statement.get(), 2, score_b);
  sqlite3_bind_int64(statement.get(), 3,
                     static_cast<sqlite3_int64>(match_number - 1));
  if (sqlite3_step(statement.get()) != SQLITE_DONE) {
    set_error(error, "save result");
    return false;
  }
  if (sqlite3_changes(database_) == 0) {
    if (error != nullptr) *error = "No match has that number.";
    return false;
  }
  return true;
}

bool Store::add_rack(std::size_t match_number, bool player_a,
                     std::string* error) {
  if (database_ == nullptr || match_number == 0 ||
      match_number >
          static_cast<std::size_t>(std::numeric_limits<sqlite3_int64>::max())) {
    if (error != nullptr)
      *error = "The match number is outside the valid range.";
    return false;
  }
  if (!execute("BEGIN IMMEDIATE", error)) return false;
  const auto rollback = [this] { (void)execute("ROLLBACK", nullptr); };

  LeagueSettings settings;
  if (!load_settings(&settings, error)) {
    rollback();
    return false;
  }

  sqlite3_int64 match_id = 0;
  bool result_finalized = false;
  int score_a = 0;
  int score_b = 0;
  bool has_score_a = false;
  bool has_score_b = false;
  {
    auto statement =
        prepare(database_,
                "SELECT id, result_finalized, score_a, score_b FROM matches"
                " ORDER BY round_number, id LIMIT 1 OFFSET ?1");
    if (!statement) {
      set_error(error, "prepare match rack update");
      rollback();
      return false;
    }
    sqlite3_bind_int64(statement.get(), 1,
                       static_cast<sqlite3_int64>(match_number - 1));
    const int status = sqlite3_step(statement.get());
    if (status != SQLITE_ROW) {
      if (status == SQLITE_DONE) {
        if (error != nullptr) *error = "No match has that number.";
      } else {
        set_error(error, "read match rack score");
      }
      rollback();
      return false;
    }
    match_id = sqlite3_column_int64(statement.get(), 0);
    result_finalized = sqlite3_column_int(statement.get(), 1) != 0;
    has_score_a = sqlite3_column_type(statement.get(), 2) != SQLITE_NULL;
    has_score_b = sqlite3_column_type(statement.get(), 3) != SQLITE_NULL;
    if (has_score_a) score_a = sqlite3_column_int(statement.get(), 2);
    if (has_score_b) score_b = sqlite3_column_int(statement.get(), 3);
  }

  const auto target = static_cast<int>(settings.racks_per_match / 2 + 1);
  const auto total_racks = static_cast<std::int64_t>(score_a) + score_b;
  if (result_finalized || score_a < 0 || score_b < 0 || score_a >= target ||
      score_b >= target || total_racks >= settings.racks_per_match) {
    if (error != nullptr) *error = "The match has already ended.";
    rollback();
    return false;
  }

  if (player_a) ++score_a;
  else ++score_b;
  const bool finished =
      score_completes_match(score_a, score_b, settings.racks_per_match);
  auto statement =
      prepare(database_,
              "UPDATE matches SET score_a=?1, score_b=?2, result_finalized=?3 "
              "WHERE id=?4");
  if (!statement) {
    set_error(error, "prepare match rack update");
    rollback();
    return false;
  }
  sqlite3_bind_int(statement.get(), 1, score_a);
  sqlite3_bind_int(statement.get(), 2, score_b);
  sqlite3_bind_int(statement.get(), 3, finished ? 1 : 0);
  sqlite3_bind_int64(statement.get(), 4, match_id);
  if (sqlite3_step(statement.get()) != SQLITE_DONE) {
    set_error(error, "save match rack");
    rollback();
    return false;
  }
  if (!execute("COMMIT", error)) {
    rollback();
    return false;
  }
  return true;
}

}  // namespace plainroot::billiards
