#pragma once

#include "store.hpp"

#include <plainroot/ui/widgets.h>

#include <cstdint>
#include <string>
#include <vector>

namespace plainroot::billiards {

class LeagueUi final {
 public:
  LeagueUi() = default;
  ~LeagueUi();
  LeagueUi(const LeagueUi&) = delete;
  LeagueUi& operator=(const LeagueUi&) = delete;

  bool initialize(const std::string& font_path, const char* language_tag,
                  Store* store, std::string* error);
  plainroot_ui_context* context() const noexcept { return context_; }

 private:
  bool build(std::string* error);
  bool append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
              std::string* error);
  bool add_label(plainroot_ui_widget* parent, const char* text,
                 std::uint32_t color_role, std::string* error);
  void save_roster();
  void generate_schedule();
  void record_result();
  void refresh();
  void set_status(const std::string& message);
  void set_storage_error(const std::string& detail);
  std::string schedule_text(const std::vector<Player>& players,
                            const std::vector<Match>& matches) const;
  std::string standings_text(const std::vector<Player>& players,
                             const std::vector<Match>& matches) const;

  static void on_save_roster(void* data, plainroot_ui_widget* button);
  static void on_generate_schedule(void* data, plainroot_ui_widget* button);
  static void on_record_result(void* data, plainroot_ui_widget* button);

  Store* store_ = nullptr;
  plainroot_ui_context* context_ = nullptr;
  std::vector<char> font_data_;
  plainroot_ui_widget* roster_ = nullptr;
  plainroot_ui_widget* schedule_ = nullptr;
  plainroot_ui_widget* standings_ = nullptr;
  plainroot_ui_widget* match_number_ = nullptr;
  plainroot_ui_widget* score_a_ = nullptr;
  plainroot_ui_widget* score_b_ = nullptr;
  plainroot_ui_widget* status_ = nullptr;
};

}  // namespace plainroot::billiards
