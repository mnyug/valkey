#pragma once

#include <string>
#include <deque>
#include <unordered_set>
#include <unordered_map>
#include <variant>

struct GeoPoint {
  double longitude;
  double latitude;
  std::string ToString() const {
    return std::to_string(longitude) + " " + std::to_string(latitude);
  }
};

using StringValue = std::string;
using ListValue = std::deque<std::string>;
using SetValue = std::unordered_set<std::string>;
using GeoValue = std::unordered_map<std::string, GeoPoint>;   

using Value = std::variant< StringValue, ListValue, SetValue, GeoValue >;