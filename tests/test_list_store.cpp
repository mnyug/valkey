#include <gtest/gtest.h>
#include "valkey/database/storage.hpp"
#include "valkey/database/ListStore.hpp"

struct ListStoreTest : testing::Test {
  Storage   storage;
  ListStore store{storage};
};

TEST_F(ListStoreTest, RPushAndLlen) {
  EXPECT_EQ(store.RPush("k", {"a", "b", "c"}), 3u);
  EXPECT_EQ(store.Llen("k"), 3u);
}

TEST_F(ListStoreTest, LPushPrependsInOrder) {
  store.LPush("k", {"a", "b", "c"});
  EXPECT_EQ(store.LIndex("k", 0), "c");
  EXPECT_EQ(store.LIndex("k", 1), "b");
  EXPECT_EQ(store.LIndex("k", 2), "a");
}

TEST_F(ListStoreTest, RPushAppendsInOrder) {
  store.RPush("k", {"a", "b", "c"});
  EXPECT_EQ(store.LIndex("k", 0), "a");
  EXPECT_EQ(store.LIndex("k", 2), "c");
}

TEST_F(ListStoreTest, LPopRemovesFromFront) {
  store.RPush("k", {"a", "b", "c"});
  store.LPop("k", 1);
  EXPECT_EQ(store.Llen("k"), 2u);
  EXPECT_EQ(store.LIndex("k", 0), "b");
}

TEST_F(ListStoreTest, RPopRemovesFromBack) {
  store.RPush("k", {"a", "b", "c"});
  store.RPop("k", 1);
  EXPECT_EQ(store.Llen("k"), 2u);
  EXPECT_EQ(store.LIndex("k", 1), "b");
}

TEST_F(ListStoreTest, LlenNonExistentReturnsZero) {
  EXPECT_EQ(store.Llen("missing"), 0u);
}

TEST_F(ListStoreTest, LRangeFullList) {
  store.RPush("k", {"a", "b", "c"});
  std::string result = store.LRange("k", 0, -1);
  EXPECT_EQ(result, "a\nb\nc");
}

TEST_F(ListStoreTest, LRangePartial) {
  store.RPush("k", {"a", "b", "c", "d"});
  std::string result = store.LRange("k", 1, 2);
  EXPECT_EQ(result, "b\nc");
}

TEST_F(ListStoreTest, LIndexNegative) {
  store.RPush("k", {"a", "b", "c"});
  EXPECT_EQ(store.LIndex("k", -1), "c");
  EXPECT_EQ(store.LIndex("k", -2), "b");
}

TEST_F(ListStoreTest, LIndexOutOfRange) {
  store.RPush("k", {"a"});
  EXPECT_EQ(store.LIndex("k", 5), "");
}

TEST_F(ListStoreTest, LSet) {
  store.RPush("k", {"a", "b", "c"});
  EXPECT_TRUE(store.LSet("k", 1, "X"));
  EXPECT_EQ(store.LIndex("k", 1), "X");
}

TEST_F(ListStoreTest, LSetOutOfRange) {
  store.RPush("k", {"a"});
  EXPECT_FALSE(store.LSet("k", 5, "X"));
}

TEST_F(ListStoreTest, LInsertBefore) {
  store.RPush("k", {"a", "b", "c"});
  store.LInsert("k", "BEFORE", "b", "X");
  EXPECT_EQ(store.LIndex("k", 1), "X");
  EXPECT_EQ(store.LIndex("k", 2), "b");
}

TEST_F(ListStoreTest, LInsertAfter) {
  store.RPush("k", {"a", "b", "c"});
  store.LInsert("k", "AFTER", "b", "X");
  EXPECT_EQ(store.LIndex("k", 2), "X");
}

TEST_F(ListStoreTest, ExistsAndIsList) {
  EXPECT_FALSE(store.Exists("k"));
  store.RPush("k", {"a"});
  EXPECT_TRUE(store.Exists("k"));
  EXPECT_TRUE(store.IsList("k"));
}
