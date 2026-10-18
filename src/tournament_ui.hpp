#pragma once

#include <plainroot/ui/widgets.h>

#include <cstdint>
#include <string>
#include <vector>

#include "player_roster.hpp"
#include "tournament.hpp"

namespace plainroot::billiards {

class TournamentUi final {
 public:
  bool build(plainroot_ui_context* context, TournamentStore* store,
             plainroot_ui_widget* parent, std::string* error);
  void refresh();

 private:
  bool build_setup_page(plainroot_ui_widget* parent, std::string* error);
  bool build_bracket_page(plainroot_ui_widget* parent, std::string* error);
  bool append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
              std::string* error);
  bool add_label(plainroot_ui_widget* parent, const char* text,
                 std::uint32_t color, std::string* error,
                 std::uint32_t typography = PLAINROOT_UI_LABEL_BODY);
  bool ensure_match_row(std::size_t index);
  void save_setup();
  void generate_bracket();
  void add_rack(plainroot_ui_widget* button);
  void show_round(std::uint32_t page_index);
  void set_status(const std::string& message);
  static void on_roster_status(void* data, const std::string& message);
  void set_storage_error(const std::string& detail);

  static void on_setup_changed(void* data, plainroot_ui_widget* widget);
  static void on_save_setup(void* data, plainroot_ui_widget* button);
  static void on_generate(void* data, plainroot_ui_widget* button);
  static void on_add_rack(void* data, plainroot_ui_widget* button);
  static void on_page_changed(void* data, plainroot_ui_widget* pagination,
                              std::uint32_t page_index,
                              std::uint32_t page_count);

  struct MatchRow {
    plainroot_ui_widget* layout = nullptr;
    plainroot_ui_widget* player_a = nullptr;
    plainroot_ui_widget* add_rack_a = nullptr;
    plainroot_ui_widget* score_a = nullptr;
    plainroot_ui_widget* versus = nullptr;
    plainroot_ui_widget* score_b = nullptr;
    plainroot_ui_widget* add_rack_b = nullptr;
    plainroot_ui_widget* player_b = nullptr;
    std::int64_t match_id = 0;
  };

  plainroot_ui_context* context_ = nullptr;
  TournamentStore* store_ = nullptr;
  plainroot_ui_widget* title_ = nullptr;
  PlayerRoster players_;
  plainroot_ui_widget* racks_per_match_ = nullptr;
  plainroot_ui_widget* bracket_status_ = nullptr;
  plainroot_ui_widget* bracket_name_ = nullptr;
  plainroot_ui_widget* bracket_title_ = nullptr;
  plainroot_ui_widget* bracket_list_ = nullptr;
  plainroot_ui_widget* pagination_ = nullptr;
  plainroot_ui_widget* champion_ = nullptr;
  plainroot_ui_widget* status_ = nullptr;
  std::vector<TournamentMatch> matches_;
  std::vector<MatchRow> rows_;
  std::uint32_t rack_count_ = 1;
  bool setup_dirty_ = false;
};

}  // namespace plainroot::billiards
