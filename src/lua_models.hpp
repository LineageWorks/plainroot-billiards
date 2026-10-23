#pragma once

#include <plainroot/toolkit_lua/toolkit_lua.h>

#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace plainroot::billiards {

/* Owns a complete immutable snapshot for one synchronous Lua model update. */
class TextCollection final {
 public:
  TextCollection(std::string name,
                 std::initializer_list<std::string_view> field_names)
      : name_(std::move(name)) {
    field_names_.reserve(field_names.size());
    for (const auto field : field_names) field_names_.emplace_back(field);
  }

  void add(uint64_t key, std::vector<std::string> fields) {
    records_.push_back({key, std::move(fields)});
  }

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
  std::vector<plainroot_toolkit_lua_model_field_definition_v1>
      field_definitions_;
  std::vector<std::vector<plainroot_toolkit_lua_model_value_v1>> values_;
  std::vector<plainroot_toolkit_lua_model_item_v1> items_;
};

}  // namespace plainroot::billiards
