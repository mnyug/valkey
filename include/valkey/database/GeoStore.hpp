#pragma once

#include <optional>
#include <cmath>

#include "valkey/database/interfaces.hpp"
#include "valkey/database/storage.hpp"

class GeoStore : public IGeoDatabase {
public:
  explicit GeoStore(Storage& storage) : storage_(storage) {}

  bool IsGeo(const std::string& k) override {
    auto it = storage_.db.find(k);
    return it != storage_.db.end() && std::holds_alternative<GeoValue>(it->second);
  }

  bool Exists(const std::string& k) override {
    return storage_.db.count(k) > 0;
  }
  bool ExceedsLimit() override { return false; }

  std::string GeoAdd(const std::string& key, const std::vector<GeoEntry>& entries) override {
    GeoValue* geo = GetOrCreateGeo(key);
    if (geo == nullptr) { return "0"; }

    size_t added = 0;
    for (const auto& [lon, lat, member] : entries) {
      if (geo->count(member) == 0) { ++added; }
      (*geo)[member] = {lon, lat};
    }
    return std::to_string(added);
  }

  std::vector<std::optional<GeoPoint>> GeoPos(const std::string& key, const std::vector<std::string>& members) override {
    GeoValue* geo = GetValue<GeoValue>(key);
    std::vector<std::optional<GeoPoint>> res;
    res.reserve(members.size());

    for (auto& m : members) {
      if (geo == nullptr) {
        res.push_back(std::nullopt);
        continue;
      }
      auto it = geo->find(m);
      if (it != geo->end()) {
        res.push_back(it->second);
      } else {
        res.push_back(std::nullopt);
      }
    }
    return res;
  }

  double GeoDist(const std::string& key, const std::string& member1, const std::string& member2) override {
    GeoValue* geo = GetValue<GeoValue>(key);
    if (geo == nullptr) { return -1.0; }

    auto it1 = geo->find(member1);
    auto it2 = geo->find(member2);
    if (it1 == geo->end() || it2 == geo->end()) { return -1.0; }

    return Haversine(it1->second.longitude, it1->second.latitude,
                     it2->second.longitude, it2->second.latitude);
  }

  std::vector<std::string> GeoSearch(const std::string& key, double lon, double lat, double radius_m) override {
    GeoValue* geo = GetValue<GeoValue>(key);
    if (geo == nullptr) { return {}; }

    std::vector<std::pair<std::string, double>> matches;
    for (const auto& [member, point] : *geo) {
      double dist = Haversine(lon, lat, point.longitude, point.latitude);
      if (dist <= radius_m) {
        matches.emplace_back(member, dist);
      }
    }

    std::sort(matches.begin(), matches.end(),
              [](const auto& a, const auto& b) { return a.second < b.second; });

    std::vector<std::string> result;
    result.reserve(matches.size());
    for (auto& [member, _] : matches) {
      result.push_back(std::move(member));
    }
    return result;
  }


  std::string GeoCopyMembers(const std::string& dest, const std::string& source,
                             const std::vector<std::string>& members) override {
    GeoValue* src = GetValue<GeoValue>(source);

    // Collect entries before touching dest — avoids clobbering dest when nothing to copy,
    // and also prevents src pointer invalidation when dest == source.
    std::vector<std::pair<std::string, GeoPoint>> to_copy;
    if (src != nullptr) {
      for (const auto& member : members) {
        auto it = src->find(member);
        if (it != src->end()) { to_copy.emplace_back(member, it->second); }
      }
    }

    if (to_copy.empty()) { return "0"; }

    storage_.db[dest].emplace<GeoValue>();
    GeoValue* dst = std::get_if<GeoValue>(&storage_.db[dest]);
    for (auto& [member, point] : to_copy) { (*dst)[member] = point; }

    return std::to_string(to_copy.size());
  }

private:
  Storage& storage_;

  static double Haversine(double lon1, double lat1, double lon2, double lat2) {
    constexpr double R   = 6371000.0;
    constexpr double kPi = M_PI / 180.0;
    double dLat = (lat2 - lat1) * kPi;
    double dLon = (lon2 - lon1) * kPi;
    double a = std::sin(dLat / 2) * std::sin(dLat / 2)
             + std::cos(lat1 * kPi) * std::cos(lat2 * kPi)
             * std::sin(dLon / 2) * std::sin(dLon / 2);
    return R * 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
  }

  template <typename T>
  T* GetValue(const std::string& key) {
    auto it = storage_.db.find(key);

    if (it == storage_.db.end()) {
      return nullptr;
    }

    return std::get_if<T>(&it->second);
  }

  GeoValue* GetOrCreateGeo(const std::string& key) {
    auto it = storage_.db.find(key); // не создаёт                            

    if (it == storage_.db.end()) {
      storage_.db[key].emplace<GeoValue>();
      return std::get_if<GeoValue>(&storage_.db[key]);
    } else {
      if (IsGeo(key)) {
        return std::get_if<GeoValue>(&it->second);
      } else {
        return nullptr;
      }
    }   
  }
};

