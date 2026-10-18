#include "tournament_ui.hpp"

#include <plainroot/i18n/i18n.h>
#include <plainroot/ui/style.h>

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace plainroot::billiards {
namespace {

#define _(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)
#define _F(message) plainroot_i18n_gettext_v1("plainroot-billiards", message)

std::uint32_t length(const char* text) {
  return static_cast<std::uint32_t>(std::string_view(text).size());
}

std::string format_round(std::uint32_t round) {
  const auto* format = _F("Round %u");
  const int size = std::snprintf(nullptr, 0, format, round);
  if (size < 0) return format;
  std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
  std::snprintf(buffer.data(), buffer.size(), format, round);
  return {buffer.data(), static_cast<std::size_t>(size)};
}

bool set_text(plainroot_ui_widget* widget, const std::string& value) {
  return plainroot_ui_widget_set_text_v1(
             widget, value.c_str(), static_cast<std::uint32_t>(value.size())) ==
         PLAINROOT_UI_RESULT_OK;
}

bool set_rack_button(plainroot_ui_widget* button, bool active) {
  return plainroot_ui_widget_set_visible_v1(button, active ? 1 : 0) ==
             PLAINROOT_UI_RESULT_OK &&
         plainroot_ui_widget_set_enabled_v1(button, active ? 1 : 0) ==
             PLAINROOT_UI_RESULT_OK;
}

}  // namespace

bool TournamentUi::ensure_match_row(std::size_t index) {
  if (index < rows_.size()) return true;
  MatchRow row;
  auto* layout = plainroot_ui_list_item_create_v1(context_, 0.0F);
  row.layout = layout;
  auto* left = plainroot_ui_alignment_create_v1(
      context_, PLAINROOT_UI_ALIGN_START, PLAINROOT_UI_ALIGN_STRETCH, 1.0F);
  auto* center = plainroot_ui_alignment_create_v1(
      context_, PLAINROOT_UI_ALIGN_CENTER, PLAINROOT_UI_ALIGN_STRETCH, 0.0F);
  auto* right = plainroot_ui_alignment_create_v1(
      context_, PLAINROOT_UI_ALIGN_END, PLAINROOT_UI_ALIGN_STRETCH, 1.0F);
  auto* score_row = plainroot_ui_box_create_v1(
      context_, PLAINROOT_UI_AXIS_HORIZONTAL, 8.0F, 0.0F);
  row.player_a = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 1.0F);
  row.add_rack_a = plainroot_ui_icon_button_create_v1(
      context_, PLAINROOT_UI_ICON_ADD, _("Add a rack to player A"),
      length(_("Add a rack to player A")), 0.0F, on_add_rack, this);
  row.score_a = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  row.versus = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_VARIANT_V3, 0.0F);
  row.score_b = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_PRIMARY_V3, 0.0F);
  row.add_rack_b = plainroot_ui_icon_button_create_v1(
      context_, PLAINROOT_UI_ICON_ADD, _("Add a rack to player B"),
      length(_("Add a rack to player B")), 0.0F, on_add_rack, this);
  row.player_b = plainroot_ui_label_create_v1(
      context_, "", 0, PLAINROOT_UI_COLOR_ON_SURFACE_V3, 1.0F);
  std::string error;
  if (layout == nullptr || left == nullptr || center == nullptr ||
      right == nullptr || score_row == nullptr || row.player_a == nullptr ||
      row.add_rack_a == nullptr || row.score_a == nullptr ||
      row.versus == nullptr || row.score_b == nullptr ||
      row.add_rack_b == nullptr || row.player_b == nullptr ||
      !append(bracket_list_, layout, &error) ||
      !append(layout, left, &error) || !append(layout, center, &error) ||
      !append(layout, right, &error) ||
      !append(center, score_row, &error) ||
      !append(left, row.player_a, &error) ||
      !append(score_row, row.add_rack_a, &error) ||
      !append(score_row, row.score_a, &error) ||
      !append(score_row, row.versus, &error) ||
      !append(score_row, row.score_b, &error) ||
      !append(score_row, row.add_rack_b, &error) ||
      !append(right, row.player_b, &error)) {
    set_storage_error(error.empty() ? _("Unable to refresh the tournament bracket.")
                                    : error);
    return false;
  }
  (void)plainroot_ui_widget_set_visible_v1(layout, 0);
  (void)plainroot_ui_label_set_typography_v1(
      row.score_a, PLAINROOT_UI_LABEL_TITLE_LARGE);
  (void)plainroot_ui_label_set_typography_v1(
      row.versus, PLAINROOT_UI_LABEL_LABEL_LARGE);
  (void)plainroot_ui_label_set_typography_v1(
      row.score_b, PLAINROOT_UI_LABEL_TITLE_LARGE);
  (void)set_rack_button(row.add_rack_a, false);
  (void)set_rack_button(row.add_rack_b, false);
  rows_.push_back(row);
  return true;
}

void TournamentUi::show_round(std::uint32_t page_index) {
  std::uint32_t round_number = page_index + 1;
  std::vector<const TournamentMatch*> round_matches;
  for (const auto& match : matches_) {
    if (match.round == round_number &&
        !(match.result_finalized && match.player_a_id == 0 &&
          match.player_b_id == 0))
      round_matches.push_back(&match);
  }

  if (!set_text(bracket_title_, round_matches.empty()
                                    ? std::string()
                                    : format_round(round_number))) {
    set_status(_("Unable to refresh the tournament bracket."));
    return;
  }
  for (auto& row : rows_) {
    if (plainroot_ui_widget_set_visible_v1(row.layout, 0) !=
            PLAINROOT_UI_RESULT_OK ||
        !set_text(row.player_a, "") || !set_text(row.score_a, "") ||
        !set_text(row.versus, "") || !set_text(row.score_b, "") ||
        !set_text(row.player_b, "") ||
        !set_rack_button(row.add_rack_a, false) ||
        !set_rack_button(row.add_rack_b, false)) {
      set_status(_("Unable to refresh the tournament bracket."));
      return;
    }
    row.match_id = 0;
  }
  for (std::size_t index = 0; index < round_matches.size(); ++index) {
    if (!ensure_match_row(index)) return;
    auto& row = rows_[index];
    const auto& match = *round_matches[index];
    const bool bye_a = match.ready_a && match.player_a_id == 0;
    const bool bye_b = match.ready_b && match.player_b_id == 0;
    const bool bye = bye_a || bye_b;
    const bool playable = match.ready_a && match.ready_b &&
                          match.player_a_id != 0 && match.player_b_id != 0;
    const std::string name_a = match.player_a.empty()
                                   ? (bye_a ? "" : _("TBD"))
                                   : match.player_a;
    const std::string name_b = match.player_b.empty()
                                   ? (bye_b ? "" : _("TBD"))
                                   : match.player_b;
    const std::string score_a = match.score_a
                                    ? std::to_string(*match.score_a)
                                    : (playable ? "0" : "");
    const std::string score_b = match.score_b
                                    ? std::to_string(*match.score_b)
                                    : (playable ? "0" : "");
    if (!set_text(row.player_a, name_a) ||
        !set_text(row.score_a, score_a) ||
        !set_text(row.versus, bye ? _("Bye") : _("vs")) ||
        !set_text(row.score_b, score_b) || !set_text(row.player_b, name_b) ||
        !set_rack_button(row.add_rack_a,
                         playable && !match.result_finalized) ||
        !set_rack_button(row.add_rack_b,
                         playable && !match.result_finalized)) {
      set_status(_("Unable to refresh the tournament bracket."));
      return;
    }
    if (plainroot_ui_widget_set_visible_v1(row.layout, 1) !=
        PLAINROOT_UI_RESULT_OK) {
      set_status(_("Unable to refresh the tournament bracket."));
      return;
    }
    row.match_id = playable && !match.result_finalized ? match.id : 0;
  }
}

}  // namespace plainroot::billiards
