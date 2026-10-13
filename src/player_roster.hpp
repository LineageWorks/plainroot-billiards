#pragma once

#include <plainroot/ui/widgets.h>

#include <string>
#include <vector>

namespace plainroot::billiards {

class PlayerRoster final {
 public:
  using StatusCallback = void (*)(void* user_data, const std::string& message);

  bool build(plainroot_ui_context* context, plainroot_ui_widget* parent,
             plainroot_ui_value_changed_fn changed,
             StatusCallback status, void* user_data, std::string* error);
  bool set_names(const std::vector<std::string>& names, std::string* error);
  std::vector<std::string> names() const { return names_; }

 private:
  struct Entry {
    plainroot_ui_widget* item = nullptr;
    plainroot_ui_widget* remove_button = nullptr;
  };

  bool append(plainroot_ui_widget* parent, plainroot_ui_widget* child,
              std::string* error);
  bool append_player(const std::string& name, std::string* error);
  bool clear_rows();
  void add_player();
  void remove_player(plainroot_ui_widget* button);
  void clear_players();
  void notify_changed();
  void show_status(const std::string& message);

  static void on_name_changed(void* data, plainroot_ui_widget* widget);
  static void on_add(void* data, plainroot_ui_widget* button);
  static void on_remove(void* data, plainroot_ui_widget* button);
  static void on_clear(void* data, plainroot_ui_widget* button);

  plainroot_ui_context* context_ = nullptr;
  plainroot_ui_widget* name_field_ = nullptr;
  plainroot_ui_widget* list_ = nullptr;
  std::vector<std::string> names_;
  std::vector<Entry> entries_;
  plainroot_ui_value_changed_fn changed_ = nullptr;
  StatusCallback status_ = nullptr;
  void* user_data_ = nullptr;
};

}  // namespace plainroot::billiards
