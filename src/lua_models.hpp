#pragma once

#include <plainroot/toolkit_lua/toolkit_lua.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace plainroot::billiards {

/* Owns a complete immutable snapshot for one synchronous Lua model update. */
class TextCollection final {
 public:
  TextCollection(const plainroot_toolkit_lua_application_manifest* manifest,
                 std::string_view model_id)
      : name_(model_id) {
    if (manifest == nullptr || model_id.empty()) return;
    const auto model_count =
        plainroot_toolkit_lua_application_manifest_model_count_v1(manifest);
    for (uint32_t index = 0; index < model_count; ++index) {
      plainroot_toolkit_lua_manifest_model_v1 model{};
      model.struct_size = sizeof(model);
      if (plainroot_toolkit_lua_application_manifest_get_model_v1(
              manifest, index, &model) != PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
          model.id_utf8 == nullptr)
        return;
      if (model.id_length != model_id.size() ||
          std::string_view(model.id_utf8, model.id_length) != model_id)
        continue;
      if (model.key_type != PLAINROOT_TOOLKIT_LUA_MODEL_VALUE_U64 ||
          model.maximum_items == 0 || model.field_count == 0)
        return;
      maximum_items_ = model.maximum_items;
      field_names_.reserve(model.field_count);
      for (uint32_t field_index = 0; field_index < model.field_count;
           ++field_index) {
        plainroot_toolkit_lua_manifest_model_field_v1 field{};
        field.struct_size = sizeof(field);
        if (plainroot_toolkit_lua_application_manifest_get_model_field_v1(
                manifest, index, field_index, &field) !=
                PLAINROOT_TOOLKIT_LUA_RESULT_OK ||
            field.id_utf8 == nullptr ||
            field.value_type != PLAINROOT_TOOLKIT_LUA_MODEL_VALUE_TEXT)
          return;
        field_names_.emplace_back(field.id_utf8, field.id_length);
      }
      valid_ = true;
      return;
    }
  }

  void add(uint64_t key, std::vector<std::string> fields) {
    if (!valid_ || fields.size() != field_names_.size() ||
        records_.size() >= maximum_items_) {
      valid_ = false;
      return;
    }
    records_.push_back({key, std::move(fields)});
  }

  bool valid() const { return valid_; }

  plainroot_toolkit_lua_model_collection_v1 prepare() {
    field_definitions_.clear();
    field_definitions_.reserve(field_names_.size());
    for (auto& name : field_names_) {
      plainroot_toolkit_lua_model_field_definition_v1 field{};
      field.struct_size = sizeof(field);
      field.name_utf8 = name.data();
      field.name_length = static_cast<uint32_t>(name.size());
      field.value_type = PLAINROOT_TOOLKIT_LUA_MODEL_VALUE_TEXT;
      field_definitions_.push_back(field);
    }

    values_.clear();
    items_.clear();
    values_.reserve(records_.size());
    items_.reserve(records_.size());
    for (const auto& record : records_) {
      if (record.fields.size() != field_names_.size()) continue;
      auto& row = values_.emplace_back();
      row.reserve(record.fields.size());
      for (const auto& text : record.fields) {
        plainroot_toolkit_lua_model_value_v1 value{};
        value.struct_size = sizeof(value);
        value.value_type = PLAINROOT_TOOLKIT_LUA_MODEL_VALUE_TEXT;
        value.value.text.data = text.data();
        value.value.text.size = static_cast<uint32_t>(text.size());
        row.push_back(value);
      }
      plainroot_toolkit_lua_model_item_v1 item{};
      item.struct_size = sizeof(item);
      item.key.struct_size = sizeof(item.key);
      item.key.value_type = PLAINROOT_TOOLKIT_LUA_MODEL_VALUE_U64;
      item.key.value.u64 = record.key;
      item.fields = row.data();
      item.field_count = static_cast<uint32_t>(row.size());
      items_.push_back(item);
    }

    plainroot_toolkit_lua_model_collection_v1 collection{};
    collection.struct_size = sizeof(collection);
    collection.name_utf8 = name_.data();
    collection.name_length = static_cast<uint32_t>(name_.size());
    collection.key_type = PLAINROOT_TOOLKIT_LUA_MODEL_VALUE_U64;
    collection.fields = field_definitions_.data();
    collection.field_count = static_cast<uint32_t>(field_definitions_.size());
    collection.items = items_.data();
    collection.item_count = static_cast<uint32_t>(items_.size());
    return collection;
  }

 private:
  struct Record {
    uint64_t key = 0;
    std::vector<std::string> fields;
  };

  std::string name_;
  std::vector<std::string> field_names_;
  std::vector<Record> records_;
  uint32_t maximum_items_ = 0;
  bool valid_ = false;
  std::vector<plainroot_toolkit_lua_model_field_definition_v1>
      field_definitions_;
  std::vector<std::vector<plainroot_toolkit_lua_model_value_v1>> values_;
  std::vector<plainroot_toolkit_lua_model_item_v1> items_;
};

}  // namespace plainroot::billiards
