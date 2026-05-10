#pragma once

#include "valkey/database/interfaces.hpp"
#include "valkey/database/storage.hpp"

class CommonStore : public ICommonDatabase {
public:
  explicit CommonStore(Storage& storage) : storage_(storage) {}

  void FlushDb() override {
    storage_.db.clear();
    storage_.expires.clear();
  }

  size_t DbSize() override {
    storage_.PurgeAllExpired();
    return storage_.db.size();
  }

  bool ExceedsLimit() override {
    if (storage_.memory_limit == 0) { return false; }
    storage_.PurgeAllExpired();
    size_t used = 0;
    for (const auto& [key, _] : storage_.db) {
      used += MemoryUsage(key);
    }
    return used >= storage_.memory_limit;
  }

  bool Expire(const std::string& key, long long seconds) override {
    if (storage_.db.count(key) == 0) { return false; }
    storage_.expires[key] = std::chrono::steady_clock::now()
                          + std::chrono::seconds(seconds);
    return true;
  }

  long long Ttl(const std::string& key) override {
    storage_.PurgeIfExpired(key);
    if (storage_.db.count(key) == 0) { return -2; }
    auto it = storage_.expires.find(key);
    if (it == storage_.expires.end()) { return -1; }
    auto remaining = std::chrono::duration_cast<std::chrono::seconds>(
                       it->second - std::chrono::steady_clock::now()).count();
    if (remaining <= 0) {
      storage_.db.erase(key);
      storage_.expires.erase(it);
      return -2;
    }
    return remaining;
  }

  void ConfigSet(const std::string& param, const std::string& value) override {
    if (param == "maxmemory") {
      storage_.memory_limit = std::stoull(value); // throws std::invalid_argument / std::out_of_range
    }
  }

  std::string ConfigGet(const std::string& param) override {
    if (param == "maxmemory") {
      return std::to_string(storage_.memory_limit);
    }
    return "";
  }

  size_t MemoryUsage(const std::string& key) override {
    storage_.PurgeIfExpired(key);
    auto it = storage_.db.find(key);
    if (it == storage_.db.end()) { return 0; }

    constexpr size_t kMapNodeOverhead  = 96; // sizeof(string) + sizeof(variant) + hash map node
    constexpr size_t kListElemOverhead = 32; // sizeof(string) + deque node ptr
    constexpr size_t kSetElemOverhead  = 40; // sizeof(string) + unordered_set node
    constexpr size_t kGeoElemOverhead  = 56; // sizeof(string) + sizeof(GeoPoint) + map node

    size_t size = key.size() + kMapNodeOverhead;

    size += std::visit([](const auto& v) -> size_t {
      using T = std::decay_t<decltype(v)>;
      if constexpr (std::is_same_v<T, StringValue>) {
        return v.size();
      }
      if constexpr (std::is_same_v<T, ListValue>) {
        size_t s = sizeof(ListValue);
        for (const auto& e : v) { s += e.size() + kListElemOverhead; }
        return s;
      }
      if constexpr (std::is_same_v<T, SetValue>) {
        size_t s = sizeof(SetValue);
        for (const auto& e : v) { s += e.size() + kSetElemOverhead; }
        return s;
      }
      if constexpr (std::is_same_v<T, GeoValue>) {
        size_t s = sizeof(GeoValue);
        for (const auto& [member, _] : v) { s += member.size() + kGeoElemOverhead; }
        return s;
      }
    }, it->second);

    return size;
  }

  std::vector<std::string> Keys(const std::string& pattern) override {
    storage_.PurgeAllExpired();
    std::vector<std::string> result;
    for (const auto& [key, _] : storage_.db) {
      if (GlobMatch(pattern, key)) {
        result.push_back(key);
      }
    }
    return result;
  }

  size_t Exists(const std::vector<std::string>& keys) override {
    size_t count = 0;
    for (const auto& key : keys) {
      storage_.PurgeIfExpired(key);
      count += storage_.db.count(key);
    }
    return count;
  }

  size_t Del(const std::vector<std::string>& keys) override {
    size_t deleted = 0;
    for (const auto& key : keys) {
      deleted += storage_.db.erase(key);
      storage_.expires.erase(key);
    }
    return deleted;
  }

  std::string Type(const std::string& key) override {
    storage_.PurgeIfExpired(key);
    auto it = storage_.db.find(key);
    if (it == storage_.db.end()) { return "none"; }

    return std::visit([](const auto& v) -> std::string {
      using T = std::decay_t<decltype(v)>;
      if constexpr (std::is_same_v<T, StringValue>) { return "string"; }
      if constexpr (std::is_same_v<T, ListValue>)   { return "list";   }
      if constexpr (std::is_same_v<T, SetValue>)    { return "set";    }
      if constexpr (std::is_same_v<T, GeoValue>)    { return "zset";   }
    }, it->second);
  }

private:
  Storage& storage_;

  static bool GlobMatch(std::string_view pattern, std::string_view str) {
    if (pattern.empty())    { return str.empty(); }
    if (pattern[0] == '*')  {
      return GlobMatch(pattern.substr(1), str) ||
             (!str.empty() && GlobMatch(pattern, str.substr(1)));
    }
    if (str.empty())        { return false; }
    if (pattern[0] == '?' || pattern[0] == str[0]) {
      return GlobMatch(pattern.substr(1), str.substr(1));
    }
    return false;
  }
};
