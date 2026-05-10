#pragma once

#include <charconv>
#include <optional>
#include <string>

inline std::optional<long long> ParseInt(const std::string& s) {
  long long val;
  auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), val);
  if (ec != std::errc{} || ptr != s.data() + s.size()) { return std::nullopt; }
  return val;
}

inline std::optional<unsigned long long> ParseUInt(const std::string& s) {
  unsigned long long val;
  auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), val);
  if (ec != std::errc{} || ptr != s.data() + s.size()) { return std::nullopt; }
  return val;
}
