#pragma once

#include <plainroot/toolkit/toolkit.h>
#include <plainroot/ui/widgets.h>

#include <cstdint>
#include <string>
#include <vector>

#include "match_data_source.hpp"
#include "player_roster.hpp"
#include "store.hpp"
#include "tournament.hpp"
#include "tournament_ui.hpp"

namespace plainroot::billiards {

class LeagueUi final {
 public:
  LeagueUi() = default;
  ~LeagueUi();
  LeagueUi(const LeagueUi&) = delete;
  LeagueUi& operator=(const LeagueUi&) = delete;

  bool initialize(const std::string& font_path, const char* language_tag,
                  Store* store, TournamentStore* tournament_store,
                  std::string* error);
  plainroot_ui_context* context() const noexcept { return context_; }
  plainroot_toolkit_navigation_host* navigation_host() const noexcept {
    return navigation_host_;
  }

 private:
  bool build(std::string* error);
  bool build_setup_page(plainroot_ui_widget* parent, std::string* error);
  bool build_matches_page(plainroot_ui_widget* parent, std::string* error);
  bool build_standings_page(plainroot_ui_widget* parent, std::string* error);
  plainroot_ui_widget* create_tab_page(plainroot_ui_widget* tab,
                                       std::string* error);
  bool append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
              std::string* error);
  bool add_label(plainroot_ui_widget* parent, const char* text,
                 std::uint32_t color_role, std::string* error,
                 std::uint32_t typography = PLAINROOT_UI_LABEL_BODY);
  bool load_league_setup(std::string* error);
  void save_league();
  void generate_schedule();
  void record_result();
  void add_rack(plainroot_ui_widget* button);
  void refresh_views();
  void refresh_rounds(const std::vector<Player>& players,
                      const std::vector<Match>& matches);
  bool ensure_match_row(std::size_t index);
  void show_round_page(std::uint32_t page_index);
  void set_status(const std::string& message);
  static void on_roster_status(void* data, const std::string& message);
  void set_storage_error(const std::string& detail);

  static void on_save_league(void* data, plainroot_ui_widget* button);
  static void on_setup_changed(void* data, plainroot_ui_widget* widget);
  static void on_generate_schedule(void* data, plainroot_ui_widget* button);
  static void on_record_result(void* data, plainroot_ui_widget* button);
  static void on_add_rack(void* data, plainroot_ui_widget* button);
  static void on_round_page_changed(void* data, plainroot_ui_widget* pagination,
                                    std::uint32_t page_index,
                                    std::uint32_t page_count);
  static void on_open_league(void* data, plainroot_ui_widget* button);
  static void on_open_tournament(void* data, plainroot_ui_widget* button);

  struct MatchRowWidgets {
    plainroot_ui_widget* layout = nullptr;
    plainroot_ui_widget* number = nullptr;
    plainroot_ui_widget* player_a = nullptr;
    plainroot_ui_widget* add_rack_a = nullptr;
    plainroot_ui_widget* score_a = nullptr;
    plainroot_ui_widget* versus = nullptr;
    plainroot_ui_widget* score_b = nullptr;
    plainroot_ui_widget* add_rack_b = nullptr;
    plainroot_ui_widget* player_b = nullptr;
    std::size_t match_number = 0;
  };

  Store* store_ = nullptr;
  TournamentStore* tournament_store_ = nullptr;
  plainroot_ui_context* context_ = nullptr;
  plainroot_toolkit_navigation_host* navigation_host_ = nullptr;
  plainroot_ui_widget* league_tabs_ = nullptr;
  PlayerRoster roster_;
  plainroot_ui_widget* racks_per_match_selector_ = nullptr;
  plainroot_ui_widget* rounds_status_ = nullptr;
  plainroot_ui_widget* rounds_title_ = nullptr;
  plainroot_ui_widget* rounds_list_ = nullptr;
  plainroot_ui_widget* rounds_pagination_ = nullptr;
  std::vector<MatchRowWidgets> match_rows_;
  plainroot_ui_widget* match_format_ = nullptr;
  plainroot_ui_widget* standings_table_ = nullptr;
  plainroot_ui_widget* match_number_ = nullptr;
  plainroot_ui_widget* score_a_ = nullptr;
  plainroot_ui_widget* score_b_ = nullptr;
  plainroot_ui_widget* status_ = nullptr;
  std::uint32_t racks_per_match_ = 1;
  DataSource matches_source_;
  TournamentUi tournament_ui_;
  bool setup_dirty_ = false;
};

}  // namespace plainroot::billiards
