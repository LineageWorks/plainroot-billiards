#ifndef PLAINROOT_BILLIARDS_APPLICATION_TRANSLATION_HPP
#define PLAINROOT_BILLIARDS_APPLICATION_TRANSLATION_HPP

#include <string>
#include <string_view>
#include <utility>

namespace plainroot::billiards::internal {

template <typename ContextualLookup, typename PlainLookup>
std::string translate_with_context_fallback(
    std::string_view message, std::string_view context,
    ContextualLookup &&contextual_lookup, PlainLookup &&plain_lookup) {
  if (!context.empty()) {
    std::string contextual =
        std::forward<ContextualLookup>(contextual_lookup)(context, message);
    if (!contextual.empty() && contextual != message) return contextual;
  }
  return std::forward<PlainLookup>(plain_lookup)(message);
}

}  // namespace plainroot::billiards::internal

#endif
