#pragma once

#include "valkey/database/interfaces.hpp"
#include "valkey/database/storage.hpp"

class SetStore : public ISetDatabase {
public:
  explicit SetStore(Storage& storage): storage_(storage) {}

  std::string SAdd(const std::string& key, const std::vector/*may be std::span*/<std::string>& members) override {
    SetValue* set = GetOrCreateSet(key);

    if (set == nullptr) { return "0"; }

    size_t added = 0;
    for (auto& v : members) {
      if (set->insert(v).second) { ++added; }
    }
    return std::to_string(added);
  }

  std::string SRem(const std::string& key, const std::vector/*may be std::span*/<std::string>& members) override {
    SetValue* set = GetValue<SetValue>(key);

    if (set == nullptr) { return "0"; }
    size_t removed = 0;
    for (auto& v : members) {
      removed += set->erase(v);
    }
    if (set->empty()) { storage_.db.erase(key); }
    return std::to_string(removed);
  }

  std::string SisMember(const std::string& key, const std::string& member) override {
    SetValue* set = GetValue<SetValue>(key);

    if (set == nullptr) { return "0"; }
    if (set->contains(member)) { return "1"; }
    return "0";
  }

  std::vector<std::string> SMembers(const std::string& key) override {
    SetValue* set = GetValue<SetValue>(key);
    if (set == nullptr) return std::vector<std::string>();
    std::vector<std::string> elem;
    for (auto& v : *set) {
      elem.push_back(v);
    }
    return elem;
  }

  std::string Scard(const std::string& key) override {
    SetValue* set = GetValue<SetValue>(key);
    if (set == nullptr) { return "0"; }
    return std::to_string(set->size());
  }

  std::vector<std::string> SUnion(const std::string& key, const std::vector<std::string>& keys) override {
    SetValue result{};
    std::vector<std::string> vec_res;
    SetValue* set = GetValue<SetValue>(key);
    if (set != nullptr) {
      for (auto& v : *set) { if (result.insert(v).second) { vec_res.push_back(v); } }
    }
    for (auto& k : keys) {
      SetValue* inner_set = GetValue<SetValue>(k);
      if (inner_set == nullptr) { continue; }
      for (auto v : *inner_set) { if (result.insert(v).second) { vec_res.push_back(v); } }
    }
    return vec_res;
  }

  std::vector<std::string> SInter(const std::string& key, const std::vector<std::string>& keys) override {
    SetValue result{};
    SetValue new_result{};
    std::vector<std::string> vec_res;
    SetValue* set = GetValue<SetValue>(key);
    if (set != nullptr) { for (auto& v : *set) { result.insert(v); } }
    for (auto& k : keys) {
      new_result.clear();
      SetValue* inner_set = GetValue<SetValue>(k);
      if (inner_set == nullptr) { continue; }
      for (auto v : result ) {
        if (inner_set->find(v) != inner_set->end() ) { new_result.insert(v); } }
        result = new_result;
    }
    for (auto& v : result) { vec_res.push_back(v); }

    return vec_res;
  }

  std::vector<std::string> SDiff(const std::string& key, const std::vector<std::string>& keys) override {
    SetValue result{};
    std::vector<std::string> vec_res;
    std::vector<std::string> to_erase;
    SetValue* set = GetValue<SetValue>(key);
    if (set != nullptr) { for (auto& v : *set) { result.insert(v); } }
    for (auto& k : keys) {
      SetValue* inner_set = GetValue<SetValue>(k);
      if (inner_set == nullptr) { continue; }
      for (auto v : result ) {
        if (inner_set->find(v) != inner_set->end() ) { to_erase.push_back(v); }
      }
    }
    for (auto& v : to_erase) { result.erase(v); }
    for (auto& v : result) { vec_res.push_back(v); }
    return vec_res;
  }

  std::string SMove(const std::string& source, const std::string& destination, const std::string& member) override {
    if (source == destination) {
      SetValue* set = GetValue<SetValue>(source);
      if (set == nullptr || set->find(member) == set->end()) { return "0"; }
      return "1";
    }

    SetValue* source_set = GetValue<SetValue>(source);
    if (source_set == nullptr) { return "0"; }
    if (source_set->find(member) == source_set->end()) { return "0"; }

    SetValue* destination_set = GetOrCreateSet(destination);
    if (destination_set == nullptr) { return "0"; }

    destination_set->insert(member);
    source_set->erase(member);
    if (source_set->empty()) { storage_.db.erase(source); }

    return "1";
  }

  bool IsSet(const std::string& k) override {
    auto it = storage_.db.find(k);
    return it != storage_.db.end() && std::holds_alternative<SetValue>(it->second);
  }

  bool Exists(const std::string& k) override {
    return storage_.db.count(k) > 0;
  }
  bool ExceedsLimit() override { return false; }

private:
  Storage& storage_;

  template <typename T>
  T* GetValue(const std::string& key) {
    auto it = storage_.db.find(key);

    if (it == storage_.db.end()) {
      return nullptr;
    }

    return std::get_if<T>(&it->second);
  }

  SetValue* GetOrCreateSet(const std::string& key) {
    auto it = storage_.db.find(key); // не создаёт                            

    if (it == storage_.db.end()) {
      storage_.db[key].emplace<SetValue>();
      return std::get_if<SetValue>(&storage_.db[key]);
    } else {
      if (IsSet(key)) {
        return std::get_if<SetValue>(&it->second);
      } else {
        return nullptr;
      }
    }   
  }
};