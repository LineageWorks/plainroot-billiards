#include <plainroot/i18n/i18n.h>

#include <iterator>
#include <string>
#include <string_view>

#include "league_ui.hpp"

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

}  // namespace

bool LeagueUi::build_setup_page(plainroot_ui_widget* parent,
                                std::string* error) {
  if (!add_label(parent, _("League setup"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error) ||
      !add_label(parent,
                 _("Add players and choose the best-of rack count. Saving the "
                   "league resets its schedule and results."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(parent, _("Players"), PLAINROOT_UI_COLOR_ON_SURFACE_V3, error))
    return false;

  roster_ = plainroot_ui_text_area_create_v1(
      context_, "", 0, _("One player per line"),
      length(_("One player per line")), 0, 6, 0.0F, on_setup_changed, this);
  if (!append(parent, roster_, error) ||
      !add_label(parent,
                 _("Racks per match (best of). Choose a count from 1 to 99."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  racks_per_match_selector_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Racks per match"), length(_("Racks per match")), 1, 99, 1, 1,
      0.0F, on_setup_changed, this);
  if (!append(parent, racks_per_match_selector_, error)) return false;

  auto* save = plainroot_ui_button_create_v1(context_, _("Save league setup"),
                                             length(_("Save league setup")),
                                             0.0F, on_save_league, this);
  return append(parent, save, error);
}

bool LeagueUi::build_matches_page(plainroot_ui_widget* parent,
                                  std::string* error) {
  if (!add_label(parent, _("Schedule"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error))
    return false;
  auto* generate = plainroot_ui_button_create_v1(
      context_, _("Generate round-robin schedule"),
      length(_("Generate round-robin schedule")), 0.0F, on_generate_schedule,
      this);
  rounds_status_ = plainroot_ui_label_create_v1(
      context_, _("Save at least two players to begin."),
      length(_("Save at least two players to begin.")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  rounds_title_ = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  rounds_list_ = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_VERTICAL, 0.0F, 0.0F);
  rounds_pagination_ = plainroot_ui_pagination_create_v1(
      context_, _("Previous"), length(_("Previous")), _("Next"),
      length(_("Next")), _("Round navigation"), length(_("Round navigation")),
      0.0F, on_round_page_changed, this);
  if (!append(parent, generate, error) ||
      !append(parent, rounds_status_, error) ||
      !append(parent, rounds_title_, error) ||
      !append(parent, rounds_list_, error) ||
      !append(parent, rounds_pagination_, error) ||
      !add_label(parent, _("Record a result"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error))
    return false;

  match_format_ = plainroot_ui_label_create_v1(
      context_, _("Save league setup to configure match length."),
      length(_("Save league setup to configure match length.")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  if (!append(parent, match_format_, error) ||
      !add_label(parent,
                 _("Odd rack counts produce a winner. Even counts draw only "
                   "when all racks are played and the score is tied."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  auto* score_row = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 10.0F, 0.0F);
  if (!append(parent, score_row, error)) return false;
  match_number_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Match number"), length(_("Match number")), 1,
      9007199254740991.0, 1, 1, 1.0F, nullptr, nullptr);
  score_a_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Player A racks"), length(_("Player A racks")), 0, 50, 1, 0,
      1.0F, nullptr, nullptr);
  score_b_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Player B racks"), length(_("Player B racks")), 0, 50, 1, 0,
      1.0F, nullptr, nullptr);
  if (!append(score_row, match_number_, error) ||
      !append(score_row, score_a_, error) ||
      !append(score_row, score_b_, error))
    return false;

  auto* record = plainroot_ui_button_create_v1(context_, _("Save match score"),
                                               length(_("Save match score")),
                                               0.0F, on_record_result, this);
  return append(parent, record, error);
}

bool LeagueUi::build_standings_page(plainroot_ui_widget* parent,
                                    std::string* error) {
  if (!add_label(parent, _("Standings"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error) ||
      !add_label(parent,
                 _("Wins earn 3 points, draws earn 1, and losses earn 0. "
                   "Rankings use points, rack difference, racks won, and "
                   "player name."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;
  const char* headers[] = {
      _("Rank"),  _("Player"), _("Points"),          _("Wins"),
      _("Draws"), _("Losses"), _("Rack difference"),
  };
  const float weights[] = {0.6F, 2.0F, 0.75F, 0.65F, 0.65F, 0.85F, 1.2F};
  plainroot_ui_table_column_v1 columns[std::size(headers)]{};
  for (std::size_t index = 0; index < std::size(headers); ++index) {
    columns[index].struct_size = sizeof(columns[index]);
    columns[index].header_utf8 = headers[index];
    columns[index].header_length = length(headers[index]);
    columns[index].width_weight = weights[index];
  }
  standings_table_ = plainroot_ui_table_create_v1(
      context_, columns, static_cast<std::uint32_t>(std::size(columns)),
      _("League standings"), length(_("League standings")), 0.0F);
  return append(parent, standings_table_, error);
}

}  // namespace plainroot::billiards
