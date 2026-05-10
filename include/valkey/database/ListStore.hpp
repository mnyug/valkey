#pragma once

#include "valkey/database/interfaces.hpp"
#include "valkey/database/storage.hpp"


class ListStore : public IListDatabase {
public:
  explicit ListStore(Storage& storage) : storage_(storage) {}


  size_t LPush(const std::string& key,
              const std::vector<std::string>& values) override {
    return PushList(key, values, ListSide::Left);
  }

  size_t RPush(const std::string& key,
              const std::vector<std::string>& values) override {
    return PushList(key, values, ListSide::Right);
  }

  std::string LPop(const std::string& key, size_t count) override {
    return PopList(key, count, ListSide::Left);
  }

  std::string RPop(const std::string& key, size_t count) override {
    return PopList(key, count, ListSide::Right);
  }

  size_t Llen(const std::string& key) override {
    ListValue* list = GetList(key);

    if (list == nullptr) { return 0; }

    return list->size();
  }

    std::string LRange(const std::string& key, long long start, long long stop) override {
    ListValue* list = GetList(key);

    if (list == nullptr) { return ""; }

    auto range = NormalizeRange(start, stop, list->size());

    if (!range.has_value()) { return ""; }

    auto [left, right] = range.value();

    std::string buf;

    for (size_t i = left; i <= right; ++i) {
      if (!buf.empty()) { buf += "\n"; }
      buf += (*list)[i];
    }

    return buf;
  }

  std::string LIndex(const std::string& key, long long index) override {
    ListValue* list = GetList(key);

    if (list == nullptr) { return ""; }

    long long size = static_cast<long long>(list->size());

    if (index < 0) { index += size; }

    if (index < 0 || index >= size) { return ""; }

    return (*list)[static_cast<size_t>(index)];
  }

  bool LSet(const std::string& key, long long index, const std::string& value) override {
    ListValue* list = GetList(key);

    if (list == nullptr) { return false; }

    long long size = static_cast<long long>(list->size());

    if (index < 0) { index += size; }

    if (index < 0 || index >= size) { return false; }

    (*list)[static_cast<size_t>(index)] = value;

    return true;
  }

  bool LInsert(const std::string& key, const std::string& side, const std::string& pivot, const std::string& value) override {
    ListValue* list = GetList(key);

    if (list == nullptr) { return false; }

    std::string upper_side = side;
    for (char& c : upper_side) { c = std::toupper(static_cast<unsigned char>(c)); }
    if (upper_side != "BEFORE" && upper_side != "AFTER") { return false; }

    auto it = list->begin();

    while (it != list->end() && *it != pivot) { ++it; }

    if (it == list->end()) { return false; }

    if (upper_side == "AFTER") { ++it; }

    list->insert(it, value);
    return true;
  }

  bool IsList(const std::string& key) override {
    auto it = storage_.db.find(key);
    if (it == storage_.db.end()) { return false; }
    return std::holds_alternative<ListValue>(it->second);
  }

  bool Exists(const std::string& key) override { return storage_.db.find(key) != storage_.db.end(); }
  bool ExceedsLimit() override { return false; }

private:
  Storage& storage_;

  enum class ListSide {
    Left,
    Right
  };

  template <typename T>
  T* GetValue(const std::string& key) {
    auto it = storage_.db.find(key);

    if (it == storage_.db.end()) { return nullptr; }

    return std::get_if<T>(&it->second);
  }

  ListValue* GetList(const std::string& key) { return GetValue<ListValue>(key); }

  ListValue* GetOrCreateList(const std::string& key) {
    auto it = storage_.db.find(key); // не создаёт                            

    if (it == storage_.db.end()) {
      storage_.db[key].emplace<ListValue>();
      return std::get_if<ListValue>(&storage_.db[key]);
    } else {
      if (IsList(key)) {
        return std::get_if<ListValue>(&it->second);
      } else {
        return nullptr;
      }
    }     
  }

  size_t PushList(const std::string& key,
                  const std::vector<std::string>& values,
                  ListSide side) {
    ListValue* list = GetOrCreateList(key);

    if (list == nullptr) { return 0; }

    for (const std::string& value : values) {
      if (side == ListSide::Left) list->push_front(value);
      else list->push_back(value);
    }

    return list->size();
  }

  std::string PopList(const std::string& key, size_t count, ListSide side) {
    ListValue* list = GetList(key);

    if (list == nullptr) { return ""; }

    if (count > list->size()) { count = list->size(); }

    std::string buf;

    for (size_t i = 0; i < count; ++i) {
      if (!buf.empty()) { buf += "\n"; }

      if (side == ListSide::Left) {
        buf += list->front();
        list->pop_front();
      } else {
        buf += list->back();
        list->pop_back();
      }
    }

    if (list->empty()) { storage_.db.erase(key); }

    return buf;
  }

  static std::optional<std::pair<size_t, size_t>> NormalizeRange(long long start, long long stop, size_t size) {
    if (size == 0) { return std::nullopt; }

    long long n = static_cast<long long>(size);

    if (start < 0) {start += n; }

    if (stop < 0) { stop += n; }

    start = std::max(0LL, start);
    stop = std::min(n - 1, stop);

    if (start > stop) { return std::nullopt; }

    return std::pair<size_t, size_t>{ static_cast<size_t>(start), static_cast<size_t>(stop) };
  }

};