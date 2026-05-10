#pragma once

#include <chrono>
#include <unordered_map>

#include "valkey/database/value.hpp"

struct Storage {
  std::unordered_map<std::string, Value> db;
  std::unordered_map<std::string, std::chrono::steady_clock::time_point> expires;
  size_t memory_limit = 0;
  size_t memory_used  = 0;

  void PurgeIfExpired(const std::string& key) {
    auto it = expires.find(key);
    if (it == expires.end()) { return; }
    if (std::chrono::steady_clock::now() >= it->second) {
      db.erase(key);
      expires.erase(it);
    }
  }

  void PurgeAllExpired() {
    auto now = std::chrono::steady_clock::now();
    for (auto it = expires.begin(); it != expires.end(); ) {
      if (now >= it->second) {
        db.erase(it->first);
        it = expires.erase(it);
      } else {
        ++it;
      }
    }
  }
};