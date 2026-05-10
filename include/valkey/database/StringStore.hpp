#pragma once

#include "valkey/database/interfaces.hpp"
#include "valkey/database/value.hpp"
#include "valkey/database/storage.hpp"

class StringStore : public IStringDatabase {
public:
  explicit StringStore(Storage& storage) : storage_(storage) {}

  std::optional<std::string> Get(const std::string& key) override {
    std::string* value = GetValue<std::string>(key);
    if (value == nullptr) { return std::nullopt; }
    return *value;
  }

  void Set(const std::string& key, const std::string& value) override {
    storage_.db[key].emplace<std::string>(value);
  }

  size_t Strlen(const std::string& key) override { // переписать
    std::string* value = GetValue<std::string>(key);
    if (value == nullptr) { return 0 /* написать что ошибка*/; }

    return value->size();
  }

  size_t Append(const std::string& key, const std::string& value) override {
    std::string* old_value = GetValue<std::string>(key);

    if (old_value == nullptr) {
      storage_.db[key].emplace<std::string>(value);
      return value.size();
    }

    old_value->append(value);
    return old_value->size();
  }
  bool Exists(const std::string& key) override { return storage_.db.find(key) != storage_.db.end(); }
  bool ExceedsLimit() override { return false; }

  bool IsString(const std::string& key) override {
    auto it = storage_.db.find(key);
    if (it == storage_.db.end()) { return false; }
    return std::holds_alternative<std::string>(it->second);
  }

private:
  Storage& storage_;

  template <typename T>
  T* GetValue(const std::string& key) {
    auto it = storage_.db.find(key);
    if (it == storage_.db.end()) { return nullptr; }
    return std::get_if<T>(&it->second);
  }


};