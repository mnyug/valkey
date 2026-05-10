#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <variant>

#include "valkey/commands/icommand.hpp"
#include "valkey/core/parse.hpp"
#include "valkey/database/interfaces.hpp"

class GeoCommand: public ICommand {
public:
  GeoCommand(IGeoDatabase& db, size_t min_args_count)
      : db_(db), min_args_count_(min_args_count) {}

  Result Execute(const Command& command) override {
    if (command.args.size() < min_args_count_) {
      return Result(true, "(error) wrong number of arguments");
    } else if (auto err = CheckType(command.args[0])) { return *err; }

    return ExecuteImpl(command);
  }

protected:
  IGeoDatabase& db_;

  struct SearchParams {
    double lon;
    double lat;
    double radius_m;
    bool   desc  = false;
    size_t count = std::numeric_limits<size_t>::max();
  };

  static std::optional<double> ToMeters(double radius, const std::string& unit) {
    if (unit == "m")  { return radius;            }
    if (unit == "km") { return radius * 1000.0;   }
    if (unit == "mi") { return radius * 1609.344; }
    if (unit == "ft") { return radius * 0.3048;   }
    return std::nullopt;
  }

  static std::string ToUpper(const std::string& s) {
    std::string out = s;
    for (char& c : out) { c = std::toupper(static_cast<unsigned char>(c)); }
    return out;
  }

  // offset — сколько args пропустить перед FROMLONLAT (0 для GEOSEARCH, 1 для GEOSEARCHSTORE)
  std::variant<SearchParams, Result> ParseSearchArgs(const Command& command, size_t offset) {
    if (ToUpper(command.args[1 + offset]) != "FROMLONLAT") { return Result(true, "(error) syntax error"); }
    if (ToUpper(command.args[4 + offset]) != "BYRADIUS")   { return Result(true, "(error) syntax error"); }

    SearchParams p;
    try {
      p.lon      = std::stod(command.args[2 + offset]);
      p.lat      = std::stod(command.args[3 + offset]);
      double r   = std::stod(command.args[5 + offset]);
      auto   m   = ToMeters(r, command.args[6 + offset]);
      if (!m)    { return Result(true, "(error) unsupported unit"); }
      p.radius_m = *m;
    } catch (const std::exception&) {
      return Result(true, "(error) value is not a valid float");
    }

    for (size_t i = 7 + offset; i < command.args.size(); ++i) {
      std::string kw = ToUpper(command.args[i]);
      if      (kw == "ASC")  { p.desc = false; }
      else if (kw == "DESC") { p.desc = true;  }
      else if (kw == "COUNT") {
        if (i + 1 >= command.args.size()) { return Result(true, "(error) syntax error"); }
        auto n = ParseUInt(command.args[++i]);
        if (!n) { return Result(true, "(error) value is not an integer or out of range"); }
        p.count = static_cast<size_t>(*n);
      }
    }
    return p;
  }

  std::optional<Result> CheckOom() {
    if (db_.ExceedsLimit()) { return Result(true, "(error) OOM command not allowed when used memory > 'maxmemory'"); }
    return std::nullopt;
  }

  std::optional<Result> CheckType(const std::string& key) {
    if (db_.Exists(key) && !db_.IsGeo(key)) { return Result(true, "(error) wrongtype"); }
    return std::nullopt;
  }

  std::vector<std::string> GetValues(const Command& command) {
    std::vector<std::string> values;
    for (size_t i = 1; i < command.args.size(); ++i) {
      values.push_back(command.args[i]);
    }
    return values;
  }

private:
  size_t min_args_count_;

  virtual Result ExecuteImpl(const Command& command) = 0;
};

class GeoAddCommand : public GeoCommand {
public:
  using DatabaseType = IGeoDatabase;

  GeoAddCommand(IGeoDatabase& db) : GeoCommand(db, 4) {}

private:
  Result ExecuteImpl(const Command& command) override {
    std::string key = command.args[0];

    if ((command.args.size() - 1) % 3 != 0) {
      return Result(true, "(error) syntax error");
    }

    std::vector<IGeoDatabase::GeoEntry> entries;
    try {
      for (size_t i = 1; i < command.args.size(); i += 3) {
        double lon = std::stod(command.args[i]);
        double lat = std::stod(command.args[i + 1]);
        entries.emplace_back(lon, lat, command.args[i + 2]);
      }
    } catch (const std::invalid_argument&) {
      return Result(true, "(error) value is not a valid float");
    }

    if (auto err = CheckOom()) { return *err; }
    return Result(false, db_.GeoAdd(key, entries));
  }
};

class GeoPosCommand : public GeoCommand {
public:
  using DatabaseType = IGeoDatabase;

  GeoPosCommand(IGeoDatabase& db) : GeoCommand(db, 2) {}

private:
  Result ExecuteImpl(const Command& command) override {
    return Result(false, db_.GeoPos(command.args[0], GetValues(command)));
  }
};

class GeoSearchCommand : public GeoCommand {
public:
  using DatabaseType = IGeoDatabase;

  GeoSearchCommand(IGeoDatabase& db) : GeoCommand(db, 7) {}

private:
  Result ExecuteImpl(const Command& command) override {
    auto parsed = ParseSearchArgs(command, 0);
    if (std::holds_alternative<Result>(parsed)) { return std::get<Result>(parsed); }

    auto& p      = std::get<SearchParams>(parsed);
    auto  members = db_.GeoSearch(command.args[0], p.lon, p.lat, p.radius_m);

    if (p.desc)                   { std::reverse(members.begin(), members.end()); }
    if (p.count < members.size()) { members.resize(p.count); }

    return Result(false, members);
  }
};

class GeoSearchStoreCommand : public GeoCommand {
public:
  using DatabaseType = IGeoDatabase;

  GeoSearchStoreCommand(IGeoDatabase& db) : GeoCommand(db, 8) {}

  Result Execute(const Command& command) override {
    if (command.args.size() < 8) {
      return Result(true, "(error) wrong number of arguments");
    }
    // For GEOSEARCHSTORE dest source ..., type-check source (args[1]), not dest (args[0])
    if (auto err = CheckType(command.args[1])) { return *err; }
    return ExecuteImpl(command);
  }

private:
  Result ExecuteImpl(const Command& command) override {
    auto parsed = ParseSearchArgs(command, 1);
    if (std::holds_alternative<Result>(parsed)) { return std::get<Result>(parsed); }

    const std::string& dest   = command.args[0];
    const std::string& source = command.args[1];

    auto& p      = std::get<SearchParams>(parsed);
    auto  members = db_.GeoSearch(source, p.lon, p.lat, p.radius_m);

    if (p.desc)                   { std::reverse(members.begin(), members.end()); }
    if (p.count < members.size()) { members.resize(p.count); }

    return Result(false, db_.GeoCopyMembers(dest, source, members));
  }
};

class GeoDistCommand : public GeoCommand {
public:
  using DatabaseType = IGeoDatabase;

  GeoDistCommand(IGeoDatabase& db) : GeoCommand(db, 3) {}

private:
  Result ExecuteImpl(const Command& command) override {
    double dist = db_.GeoDist(command.args[0], command.args[1], command.args[2]);
    if (dist < 0) { return Result(false, "nil"); }

    std::string unit = command.args.size() >= 4 ? command.args[3] : "m";

    if      (unit == "km") { dist /= 1000.0;   }
    else if (unit == "mi") { dist /= 1609.344; }
    else if (unit == "ft") { dist /= 0.3048;   }
    else if (unit != "m")  { return Result(true, "(error) unsupported unit"); }

    return Result(false, std::to_string(dist));
  }
};
