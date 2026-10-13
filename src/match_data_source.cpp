#include "match_data_source.hpp"

#include <algorithm>
#include <map>
#include <unordered_set>
#include <utility>

namespace plainroot::billiards {

DataSourceIterator::DataSourceIterator(
    const std::vector<MatchDataItem>* items) noexcept
    : items_(items) {}

bool DataSourceIterator::next(const MatchDataItem** item) noexcept {
  if (item == nullptr) return false;
  *item = nullptr;
  if (items_ == nullptr || index_ >= items_->size()) return false;
  *item = &(*items_)[index_++];
  return true;
}

void DataSource::reset(const std::vector<Player>& players,
                       const std::vector<Match>& matches,
                       std::uint32_t racks_per_match) {
  std::map<std::size_t, std::vector<MatchDataItem>> grouped_matches;
  std::map<std::size_t, std::unordered_set<std::int64_t>> playing_by_round;
  for (const auto& match : matches) {
    auto& item_list = grouped_matches[match.round];
    auto& playing = playing_by_round[match.round];
    playing.insert(match.player_a_id);
    playing.insert(match.player_b_id);

    MatchDataItem item;
    item.number = match.number;
    item.player_a = match.player_a;
    item.player_b = match.player_b;
    if (match_has_valid_result(match, racks_per_match)) {
      item.score_a = match.score_a;
      item.score_b = match.score_b;
    }
    item_list.push_back(std::move(item));
  }

  std::vector<RoundPage> pages;
  pages.reserve(grouped_matches.size());
  for (auto& [round, items] : grouped_matches) {
    if (players.size() % 2 != 0) {
      const auto& playing = playing_by_round[round];
      const auto bye = std::find_if(
          players.begin(), players.end(), [&](const Player& player) {
            return !playing.contains(player.id);
          });
      if (bye != players.end()) {
        MatchDataItem item;
        item.player_a = bye->name;
        item.bye = true;
        items.push_back(std::move(item));
      }
    }
    pages.push_back({round, std::move(items)});
  }
  pages_ = std::move(pages);
}

std::size_t DataSource::page_count() const noexcept { return pages_.size(); }

std::size_t DataSource::round_number(std::size_t page_index) const noexcept {
  return page_index < pages_.size() ? pages_[page_index].number : 0;
}

DataSourceIterator DataSource::iterator(std::size_t page_index) const noexcept {
  if (page_index >= pages_.size()) return DataSourceIterator(nullptr);
  return DataSourceIterator(&pages_[page_index].items);
}

}  // namespace plainroot::billiards
