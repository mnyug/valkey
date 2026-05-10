#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>
#include <unordered_set>

#include "valkey/database/value.hpp"

class IStringDatabase {
public:
  virtual ~IStringDatabase() = default;
  virtual std::optional<std::string> Get(const std::string& key) = 0;
  virtual void Set(const std::string& key, const std::string& value) = 0;
  virtual size_t Strlen(const std::string& key) = 0;
  virtual size_t Append(const std::string& key, const std::string& value) = 0;
  virtual bool IsString(const std::string& key) = 0;
  virtual bool Exists(const std::string& key) = 0;
  virtual bool ExceedsLimit() = 0;
};

class IListDatabase {
public:
  using ListValue = std::deque<std::string>;
  virtual ~IListDatabase() = default;
  virtual size_t RPush(const std::string& key, const std::vector/*may be std::span*/<std::string>& values ) = 0;
  virtual size_t LPush(const std::string& key, const std::vector/*may be std::span*/<std::string>& values ) = 0;
  virtual std::string RPop(const std::string& key, size_t count) = 0;
  virtual std::string LPop(const std::string& key, size_t count) = 0;
  virtual size_t Llen(const std::string& key) = 0;
  virtual std::string LRange(const std::string& key, long long start, long long stop) = 0;
  virtual std::string LIndex(const std::string& key, long long index) = 0;
  virtual bool Exists(const std::string& key) = 0;
  virtual bool IsList(const std::string& key) = 0;
  virtual bool LSet(const std::string& key, long long index, const std::string& value) = 0;
  virtual bool LInsert(const std::string& key, const std::string& side, const std::string& pivot, const std::string& value) = 0;
  virtual bool ExceedsLimit() = 0;
};

class ISetDatabase {
public:
  using SetValue = std::unordered_set<std::string>;
  virtual ~ISetDatabase() = default;
  virtual std::string SAdd(const std::string& key, const std::vector/*may be std::span*/<std::string>& members) = 0;
  virtual std::string SRem(const std::string& key, const std::vector/*may be std::span*/<std::string>& members) = 0;
  virtual std::string SisMember(const std::string& key, const std::string& member ) = 0;
  virtual std::vector<std::string> SMembers(const std::string& key) = 0;
  virtual std::string Scard(const std::string& key) = 0;
  virtual std::vector<std::string> SUnion(const std::string& key, const std::vector<std::string>& keys) = 0;
  virtual std::vector<std::string> SInter(const std::string& key, const std::vector<std::string>& keys) = 0;
  virtual std::vector<std::string> SDiff(const std::string& key, const std::vector<std::string>& keys) = 0;
  virtual std::string SMove(const std::string& source, const std::string& destination, const std::string& member) = 0;

  virtual bool IsSet(const std::string& key) = 0;
  virtual bool Exists(const std::string& key) = 0;
  virtual bool ExceedsLimit() = 0;
};

class IGeoDatabase {
public:
  virtual ~IGeoDatabase() = default;
  using GeoEntry = std::tuple<double, double, std::string>;
  virtual std::string GeoAdd(const std::string& key, const std::vector<GeoEntry>& entries) = 0;
  virtual std::vector<std::optional<GeoPoint>> GeoPos(const std::string& key, const std::vector<std::string>& members) = 0;
  virtual double GeoDist(const std::string& key, const std::string& member1, const std::string& member2) = 0;
  virtual std::vector<std::string> GeoSearch(const std::string& key, double lon, double lat, double radius_m) = 0;
  virtual std::string GeoCopyMembers(const std::string& dest, const std::string& source, const std::vector<std::string>& members) = 0;
  virtual bool IsGeo(const std::string& key) = 0;
  virtual bool Exists(const std::string& key) = 0;
  virtual bool ExceedsLimit() = 0;
};

class ICommonDatabase {
public:
  virtual ~ICommonDatabase() = default;
  virtual std::string Type(const std::string& key) = 0;
  virtual size_t Del(const std::vector<std::string>& keys) = 0;
  virtual size_t Exists(const std::vector<std::string>& keys) = 0;
  virtual std::vector<std::string> Keys(const std::string& pattern) = 0;
  virtual void FlushDb() = 0;
  virtual size_t DbSize() = 0;
  virtual size_t MemoryUsage(const std::string& key) = 0;
  virtual void        ConfigSet(const std::string& param, const std::string& value) = 0;
  virtual std::string ConfigGet(const std::string& param) = 0;
  virtual bool        Expire(const std::string& key, long long seconds) = 0;
  virtual long long   Ttl(const std::string& key) = 0;
  virtual bool        ExceedsLimit() = 0;
};