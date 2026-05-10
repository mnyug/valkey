#pragma once

#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "valkey/database/interfaces.hpp"
#include "valkey/database/value.hpp"
#include "valkey/database/storage.hpp"
#include "valkey/database/StringStore.hpp"
#include "valkey/database/ListStore.hpp"
#include "valkey/database/SetStore.hpp"
#include "valkey/database/GeoStore.hpp"
#include "valkey/database/CommonStore.hpp"


//написать общий логер, вынести лишнюю логику кроме самой реализации и разбить на отдельные классы


class DataBase: public IStringDatabase,
                public IListDatabase,
                public ISetDatabase,
                public IGeoDatabase,
                public ICommonDatabase {
public:
  DataBase() : string_store_(storage_),
               list_store_(storage_),
               set_store_(storage_),
               geo_store_(storage_),
               common_store_(storage_) {}
  
  void Set(const std::string& k, const std::string& v) override {
    return string_store_.Set(k, v);
  }
  
  std::optional<std::string> Get(const std::string& k) override {
    return string_store_.Get(k);
  }

  size_t Strlen(const std::string& k) override {
    return string_store_.Strlen(k);
  }

  size_t Append(const std::string& k, const std::string& v) override {
    return string_store_.Append(k, v);
  }

  size_t LPush(const std::string& k, 
                     const std::vector<std::string>& v) override {
    return list_store_.LPush(k, v);
  }

  size_t RPush(const std::string& k,
              const std::vector<std::string>& v) override {
    return list_store_.RPush(k, v);
  }

  std::string LPop(const std::string& k, size_t c) override {
    return list_store_.LPop(k, c);
  }

  std::string RPop(const std::string& k, size_t c) override {
    return list_store_.RPop(k, c);
  }

  size_t Llen(const std::string& k) override {
    return list_store_.Llen(k);
  }

  std::string LRange(const std::string& k, long long start, long long stop) override {
    return list_store_.LRange(k, start, stop);
  }

  std::string LIndex(const std::string& k, long long i) override {
    return list_store_.LIndex(k, i);
  }

  bool LSet(const std::string& k, long long i, const std::string& v) override {
    return list_store_.LSet(k, i, v);
  }

  bool LInsert(const std::string& k, const std::string& s, const std::string& p, const std::string& v) override {
    return list_store_.LInsert(k, s, p, v);
  }

  bool Exists(const std::string& k) override {
    storage_.PurgeIfExpired(k);
    return storage_.db.count(k) > 0;
  }

  bool ExceedsLimit() override {
    return common_store_.ExceedsLimit();
  }

  bool IsString(const std::string& k) override {
    auto it = storage_.db.find(k);
    return it != storage_.db.end() && std::holds_alternative<StringValue>(it->second);
  }

  bool IsList(const std::string& k) override {
    auto it = storage_.db.find(k);
    return it != storage_.db.end() && std::holds_alternative<ListValue>(it->second);
  }

  bool IsSet(const std::string& k) override {
    auto it = storage_.db.find(k);
    return it != storage_.db.end() && std::holds_alternative<SetValue>(it->second);
  }

  std::string SAdd(const std::string& k, const std::vector/*may be std::span*/<std::string>& m) override {
    return set_store_.SAdd(k, m);
  }

  std::string SRem(const std::string& k, const std::vector/*may be std::span*/<std::string>& m) override {
    return set_store_.SRem(k, m);
  }

  std::string SisMember(const std::string& k, const std::string& m) override {
    return set_store_.SisMember(k, m);
  }

  std::vector<std::string> SMembers(const std::string& k ) override {
    return set_store_.SMembers(k);
  }
  std::string Scard(const std::string& k) override {
    return set_store_.Scard(k);
  }

  std::vector<std::string> SUnion(const std::string& key, const std::vector<std::string>& keys) override {
    return set_store_.SUnion(key, keys);
  }

  std::vector<std::string> SInter(const std::string& key, const std::vector<std::string>& keys) override {
    return set_store_.SInter(key, keys);
  }

  std::vector<std::string> SDiff(const std::string& key, const std::vector<std::string>& keys) override {
    return set_store_.SDiff(key, keys);
  }

  std::string SMove(const std::string& source, const std::string& destination, const std::string& member) override {
    return set_store_.SMove(source, destination, member);
  }

  bool IsGeo(const std::string& k) override {
    auto it = storage_.db.find(k);
    return it != storage_.db.end() && std::holds_alternative<GeoValue>(it->second);
  }

  std::string GeoAdd(const std::string& key, const std::vector<IGeoDatabase::GeoEntry>& entries) override {
    return geo_store_.GeoAdd(key, entries);
  }

  std::vector<std::optional<GeoPoint>> GeoPos(const std::string& key, const std::vector<std::string>& members) override {
    return geo_store_.GeoPos(key, members);
  }

  double GeoDist(const std::string& key, const std::string& member1, const std::string& member2) override {
    return geo_store_.GeoDist(key, member1, member2);
  }

  std::vector<std::string> GeoSearch(const std::string& key, double lon, double lat, double radius_m) override {
    return geo_store_.GeoSearch(key, lon, lat, radius_m);
  }

  std::string GeoCopyMembers(const std::string& dest, const std::string& source,
                             const std::vector<std::string>& members) override {
    return geo_store_.GeoCopyMembers(dest, source, members);
  }

  size_t Exists(const std::vector<std::string>& keys) override {
    return common_store_.Exists(keys);
  }

  std::vector<std::string> Keys(const std::string& pattern) override {
    return common_store_.Keys(pattern);
  }

  void FlushDb() override {
    common_store_.FlushDb();
  }

  size_t DbSize() override {
    return common_store_.DbSize();
  }

  size_t MemoryUsage(const std::string& key) override {
    return common_store_.MemoryUsage(key);
  }

  bool Expire(const std::string& key, long long seconds) override {
    return common_store_.Expire(key, seconds);
  }

  long long Ttl(const std::string& key) override {
    return common_store_.Ttl(key);
  }

  void ConfigSet(const std::string& param, const std::string& value) override {
    common_store_.ConfigSet(param, value);
  }

  std::string ConfigGet(const std::string& param) override {
    return common_store_.ConfigGet(param);
  }

  size_t Del(const std::vector<std::string>& keys) override {
    return common_store_.Del(keys);
  }

  std::string Type(const std::string& key) override {
    return common_store_.Type(key);
  }

private:
  Storage     storage_;
  StringStore string_store_;
  ListStore   list_store_;
  SetStore    set_store_;
  GeoStore    geo_store_;
  CommonStore common_store_;

};