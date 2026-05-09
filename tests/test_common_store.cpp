#include <gtest/gtest.h>
#include <algorithm>
#include <thread>
#include <chrono>
#include "valkey/database/storage.hpp"
#include "valkey/database/CommonStore.hpp"
#include "valkey/database/StringStore.hpp"
#include "valkey/database/ListStore.hpp"
#include "valkey/database/SetStore.hpp"
#include "valkey/database/GeoStore.hpp"

struct CommonStoreTest : testing::Test {
  Storage     storage;
  StringStore strings{storage};
  ListStore   lists{storage};
  SetStore    sets{storage};
  GeoStore    geos{storage};
  CommonStore store{storage};
};

TEST_F(CommonStoreTest, TypeString) {
  strings.Set("k", "v");
  EXPECT_EQ(store.Type("k"), "string");
}

TEST_F(CommonStoreTest, TypeList) {
  lists.RPush("k", {"a"});
  EXPECT_EQ(store.Type("k"), "list");
}

TEST_F(CommonStoreTest, TypeSet) {
  sets.SAdd("k", {"a"});
  EXPECT_EQ(store.Type("k"), "set");
}

TEST_F(CommonStoreTest, TypeGeo) {
  geos.GeoAdd("k", {{1.0, 2.0, "p"}});
  EXPECT_EQ(store.Type("k"), "zset");
}

TEST_F(CommonStoreTest, TypeNone) {
  EXPECT_EQ(store.Type("missing"), "none");
}

TEST_F(CommonStoreTest, DelExistingKeys) {
  strings.Set("a", "1");
  strings.Set("b", "2");
  EXPECT_EQ(store.Del({"a", "b", "ghost"}), 2u);
  EXPECT_EQ(store.DbSize(), 0u);
}

TEST_F(CommonStoreTest, DelNonExistentReturnsZero) {
  EXPECT_EQ(store.Del({"ghost"}), 0u);
}

TEST_F(CommonStoreTest, ExistsCountsMultiple) {
  strings.Set("a", "1");
  strings.Set("b", "2");
  EXPECT_EQ(store.Exists({"a", "b", "ghost"}), 2u);
}

TEST_F(CommonStoreTest, ExistsSameKeyMultipleTimes) {
  strings.Set("a", "1");
  EXPECT_EQ(store.Exists({"a", "a", "a"}), 3u);
}

TEST_F(CommonStoreTest, KeysMatchAll) {
  strings.Set("foo", "1");
  strings.Set("bar", "2");
  auto keys = store.Keys("*");
  EXPECT_EQ(keys.size(), 2u);
}

TEST_F(CommonStoreTest, KeysMatchPrefix) {
  strings.Set("foo", "1");
  strings.Set("foobar", "2");
  strings.Set("bar", "3");
  auto keys = store.Keys("foo*");
  EXPECT_EQ(keys.size(), 2u);
}

TEST_F(CommonStoreTest, KeysMatchQuestion) {
  strings.Set("foo", "1");
  strings.Set("fo", "2");
  auto keys = store.Keys("f?o");
  ASSERT_EQ(keys.size(), 1u);
  EXPECT_EQ(keys[0], "foo");
}

TEST_F(CommonStoreTest, KeysNoMatch) {
  strings.Set("foo", "1");
  EXPECT_TRUE(store.Keys("xyz").empty());
}

TEST_F(CommonStoreTest, FlushDb) {
  strings.Set("a", "1");
  strings.Set("b", "2");
  store.FlushDb();
  EXPECT_EQ(store.DbSize(), 0u);
}

TEST_F(CommonStoreTest, DbSize) {
  EXPECT_EQ(store.DbSize(), 0u);
  strings.Set("a", "1");
  strings.Set("b", "2");
  EXPECT_EQ(store.DbSize(), 2u);
}

TEST_F(CommonStoreTest, MemoryUsageGrowsOnAdd) {
  strings.Set("k", "x");
  size_t before = store.MemoryUsage("k");
  strings.Set("k", std::string(100, 'x'));
  size_t after = store.MemoryUsage("k");
  EXPECT_GT(after, before);
}

TEST_F(CommonStoreTest, MemoryUsageNonExistentReturnsZero) {
  EXPECT_EQ(store.MemoryUsage("missing"), 0u);
}

TEST_F(CommonStoreTest, ConfigSetAndGet) {
  store.ConfigSet("maxmemory", "1048576");
  EXPECT_EQ(store.ConfigGet("maxmemory"), "1048576");
}

TEST_F(CommonStoreTest, ConfigGetDefaultZero) {
  EXPECT_EQ(store.ConfigGet("maxmemory"), "0");
}

TEST_F(CommonStoreTest, ConfigGetUnknownReturnsEmpty) {
  EXPECT_EQ(store.ConfigGet("unknown"), "");
}

TEST_F(CommonStoreTest, ExpireAndTtl) {
  strings.Set("k", "v");
  EXPECT_EQ(store.Ttl("k"), -1LL);
  EXPECT_TRUE(store.Expire("k", 10));
  EXPECT_GE(store.Ttl("k"), 9LL);
}

TEST_F(CommonStoreTest, TtlNonExistentReturnsMinusTwo) {
  EXPECT_EQ(store.Ttl("missing"), -2LL);
}

TEST_F(CommonStoreTest, ExpireNonExistentReturnsFalse) {
  EXPECT_FALSE(store.Expire("missing", 10));
}

TEST_F(CommonStoreTest, ExpireKeyDisappearsAfterTimeout) {
  strings.Set("k", "v");
  store.Expire("k", 1);
  std::this_thread::sleep_for(std::chrono::seconds(2));
  storage.PurgeIfExpired("k");
  EXPECT_FALSE(strings.Exists("k"));
}

TEST_F(CommonStoreTest, ExceedsLimitFalseWhenNoLimit) {
  strings.Set("k", "v");
  EXPECT_FALSE(store.ExceedsLimit());
}

TEST_F(CommonStoreTest, ExceedsLimitTrueWhenOverLimit) {
  store.ConfigSet("maxmemory", "1");
  strings.Set("k", std::string(200, 'x'));
  EXPECT_TRUE(store.ExceedsLimit());
}

TEST_F(CommonStoreTest, ExceedsLimitFalseWhenUnderLimit) {
  store.ConfigSet("maxmemory", "1000000");
  strings.Set("k", "v");
  EXPECT_FALSE(store.ExceedsLimit());
}
