#include <gtest/gtest.h>
#include <algorithm>
#include "valkey/database/storage.hpp"
#include "valkey/database/SetStore.hpp"

struct SetStoreTest : testing::Test {
  Storage  storage;
  SetStore store{storage};
};

static std::vector<std::string> Sorted(std::vector<std::string> v) {
  std::sort(v.begin(), v.end());
  return v;
}

TEST_F(SetStoreTest, SAddReturnsAddedCount) {
  EXPECT_EQ(store.SAdd("k", {"a", "b", "c"}), "3");
}

TEST_F(SetStoreTest, SAddDuplicateNotCounted) {
  store.SAdd("k", {"a", "b"});
  EXPECT_EQ(store.SAdd("k", {"b", "c"}), "1");
}

TEST_F(SetStoreTest, SRemReturnsRemovedCount) {
  store.SAdd("k", {"a", "b", "c"});
  EXPECT_EQ(store.SRem("k", {"a", "x"}), "1");
}

TEST_F(SetStoreTest, SisMemberFound) {
  store.SAdd("k", {"a"});
  EXPECT_EQ(store.SisMember("k", "a"), "1");
}

TEST_F(SetStoreTest, SisMemberNotFound) {
  store.SAdd("k", {"a"});
  EXPECT_EQ(store.SisMember("k", "b"), "0");
}

TEST_F(SetStoreTest, ScardReturnsSize) {
  store.SAdd("k", {"a", "b", "c"});
  EXPECT_EQ(store.Scard("k"), "3");
}

TEST_F(SetStoreTest, SMembersReturnsAll) {
  store.SAdd("k", {"a", "b", "c"});
  EXPECT_EQ(Sorted(store.SMembers("k")), (std::vector<std::string>{"a", "b", "c"}));
}

TEST_F(SetStoreTest, SUnion) {
  store.SAdd("k1", {"a", "b"});
  store.SAdd("k2", {"b", "c"});
  EXPECT_EQ(Sorted(store.SUnion("k1", {"k2"})), (std::vector<std::string>{"a", "b", "c"}));
}

TEST_F(SetStoreTest, SInter) {
  store.SAdd("k1", {"a", "b", "c"});
  store.SAdd("k2", {"b", "c", "d"});
  EXPECT_EQ(Sorted(store.SInter("k1", {"k2"})), (std::vector<std::string>{"b", "c"}));
}

TEST_F(SetStoreTest, SDiff) {
  store.SAdd("k1", {"a", "b", "c"});
  store.SAdd("k2", {"b", "c"});
  EXPECT_EQ(Sorted(store.SDiff("k1", {"k2"})), (std::vector<std::string>{"a"}));
}

TEST_F(SetStoreTest, SMove) {
  store.SAdd("src", {"a", "b"});
  store.SAdd("dst", {"c"});
  EXPECT_EQ(store.SMove("src", "dst", "a"), "1");
  EXPECT_EQ(store.SisMember("src", "a"), "0");
  EXPECT_EQ(store.SisMember("dst", "a"), "1");
}

TEST_F(SetStoreTest, SMoveNonExistentMember) {
  store.SAdd("src", {"a"});
  EXPECT_EQ(store.SMove("src", "dst", "x"), "0");
}

TEST_F(SetStoreTest, ExistsAndIsSet) {
  EXPECT_FALSE(store.Exists("k"));
  store.SAdd("k", {"a"});
  EXPECT_TRUE(store.Exists("k"));
  EXPECT_TRUE(store.IsSet("k"));
}
