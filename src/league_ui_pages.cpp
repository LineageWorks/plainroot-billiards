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
  auto* card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_OUTLINED, 0.0F);
  if (!append(parent, card, error) ||
      !add_label(card, _("League setup"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error, PLAINROOT_UI_LABEL_HEADLINE_SMALL) ||
      !add_label(card,
                 _("Add players and choose the best-of rack count. Saving the "
                   "league resets its schedule and results."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error) ||
      !add_label(card, _("Players"), PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_TITLE_MEDIUM))
    return false;

  if (!roster_.build(context_, card, on_setup_changed,
                     on_roster_status, this, error) ||
      !add_label(card,
                 _("Racks per match (best of). Choose a count from 1 to 99."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  racks_per_match_selector_ = plainroot_ui_number_stepper_create_v1(
      context_, _("Racks per match"), length(_("Racks per match")), 1, 99, 1, 1,
      0.0F, on_setup_changed, this);
  if (!append(card, racks_per_match_selector_, error)) return false;

  auto* save = plainroot_ui_button_create_v1(context_, _("Save league setup"),
                                             length(_("Save league setup")),
                                             0.0F, on_save_league, this);
  if (plainroot_ui_button_set_style_v1(
          save, PLAINROOT_UI_BUTTON_STYLE_FILLED) != PLAINROOT_UI_RESULT_OK) {
    if (error != nullptr) *error = _("Unable to assemble the league view.");
    return false;
  }
  return append(card, save, error);
}

bool LeagueUi::build_matches_page(plainroot_ui_widget* parent,
                                  std::string* error) {
  auto* schedule_card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_FILLED, 0.0F);
  if (!append(parent, schedule_card, error) ||
      !add_label(schedule_card, _("Schedule"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_HEADLINE_SMALL) ||
      !add_label(schedule_card,
                 _("Create a round-robin schedule for the saved roster."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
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
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 0.0F);
  if (rounds_title_ != nullptr)
    (void)plainroot_ui_label_set_typography_v1(
        rounds_title_, PLAINROOT_UI_LABEL_TITLE_LARGE);
  rounds_list_ = plainroot_ui_list_create_v1(context_, 0.0F);
  rounds_pagination_ = plainroot_ui_pagination_create_v1(
      context_, _("Previous"), length(_("Previous")), _("Next"),
      length(_("Next")), _("Round navigation"), length(_("Round navigation")),
      0.0F, on_round_page_changed, this);
  (void)plainroot_ui_button_set_style_v1(
      generate, PLAINROOT_UI_BUTTON_STYLE_FILLED_TONAL);
  if (!append(schedule_card, generate, error) ||
      !append(schedule_card, rounds_status_, error))
    return false;

  auto* rounds_card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_OUTLINED, 0.0F);
  if (!append(parent, rounds_card, error) ||
      !add_label(rounds_card, _("Rounds"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error, PLAINROOT_UI_LABEL_HEADLINE_SMALL) ||
      !append(rounds_card, rounds_title_, error) ||
      !append(rounds_card, rounds_list_, error) ||
      !append(rounds_card, rounds_pagination_, error))
    return false;

  auto* result_card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_OUTLINED, 0.0F);
  if (!append(parent, result_card, error) ||
      !add_label(result_card, _("Record a result"),
                 PLAINROOT_UI_COLOR_ON_SURFACE_V3, error,
                 PLAINROOT_UI_LABEL_HEADLINE_SMALL))
    return false;

  match_format_ = plainroot_ui_label_create_v1(
      context_, _("Save league setup to configure match length."),
      length(_("Save league setup to configure match length.")),
      PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  if (!append(result_card, match_format_, error) ||
      !add_label(result_card,
                 _("Odd rack counts produce a winner. Even counts draw only "
                   "when all racks are played and the score is tied."),
                 PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, error))
    return false;

  auto* score_row = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 10.0F, 0.0F);
  if (!append(result_card, score_row, error)) return false;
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
  (void)plainroot_ui_button_set_style_v1(
      record, PLAINROOT_UI_BUTTON_STYLE_FILLED);
  return append(result_card, record, error);
}

bool LeagueUi::build_standings_page(plainroot_ui_widget* parent,
                                    std::string* error) {
  auto* card = plainroot_ui_card_create_v1(
      context_, PLAINROOT_UI_CARD_OUTLINED, 0.0F);
  if (!append(parent, card, error) ||
      !add_label(card, _("Standings"), PLAINROOT_UI_COLOR_ON_SURFACE_V3,
                 error, PLAINROOT_UI_LABEL_HEADLINE_SMALL) ||
      !add_label(card,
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
  return append(card, standings_table_, error);
}

}  // namespace plainroot::billiards
