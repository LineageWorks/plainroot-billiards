#pragma once

#include "league.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace plainroot::billiards {

struct MatchDataItem {
  std::size_t number = 0;
  std::string player_a;
  std::string player_b;
  std::optional<int> score_a;
  std::optional<int> score_b;
  bool bye = false;
};

class DataSource;

/* Iterates the match items in one round. Returned item pointers are borrowed
 * from the source and remain valid until its next reset. */
class DataSourceIterator final {
 public:
  bool next(const MatchDataItem** item) noexcept;

 private:
  friend class DataSource;
  explicit DataSourceIterator(const std::vector<MatchDataItem>* items) noexcept;

  const std::vector<MatchDataItem>* items_ = nullptr;
  std::size_t index_ = 0;
};

/* A presentation-ready schedule grouped into the round pages shown by the
 * Matches view. UI widgets consume it through DataSourceIterator. */
class DataSource final {
 public:
  void reset(const std::vector<Player>& players,
             const std::vector<Match>& matches,
             std::uint32_t racks_per_match);

  std::size_t page_count() const noexcept;
  std::size_t round_number(std::size_t page_index) const noexcept;
  DataSourceIterator iterator(std::size_t page_index) const noexcept;

 private:
  struct RoundPage {
    std::size_t number = 0;
    std::vector<MatchDataItem> items;
  };

  std::vector<RoundPage> pages_;
};

}  // namespace plainroot::billiards
