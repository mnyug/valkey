#include <gtest/gtest.h>
#include "valkey/database/storage.hpp"
#include "valkey/database/StringStore.hpp"

struct StringStoreTest : testing::Test {
  Storage     storage;
  StringStore store{storage};
};

TEST_F(StringStoreTest, SetAndGet) {
  store.Set("key", "value");
  EXPECT_EQ(store.Get("key"), "value");
}

TEST_F(StringStoreTest, GetNonExistentReturnsNullopt) {
  EXPECT_EQ(store.Get("missing"), std::nullopt);
}

TEST_F(StringStoreTest, GetEmptyStringReturnsEmptyOptional) {
  store.Set("k", "");
  EXPECT_EQ(store.Get("k"), std::optional<std::string>(""));
}

TEST_F(StringStoreTest, SetOverwritesExisting) {
  store.Set("key", "first");
  store.Set("key", "second");
  EXPECT_EQ(store.Get("key"), "second");
}

TEST_F(StringStoreTest, Strlen) {
  store.Set("key", "hello");
  EXPECT_EQ(store.Strlen("key"), 5u);
}

TEST_F(StringStoreTest, StrlenNonExistentReturnsZero) {
  EXPECT_EQ(store.Strlen("missing"), 0u);
}

TEST_F(StringStoreTest, AppendToExisting) {
  store.Set("key", "hello");
  size_t len = store.Append("key", " world");
  EXPECT_EQ(len, 11u);
  EXPECT_EQ(store.Get("key"), "hello world");
}

TEST_F(StringStoreTest, AppendToNonExistentCreatesKey) {
  size_t len = store.Append("key", "hello");
  EXPECT_EQ(len, 5u);
  EXPECT_EQ(store.Get("key"), "hello");
}

TEST_F(StringStoreTest, ExistsAfterSet) {
  EXPECT_FALSE(store.Exists("key"));
  store.Set("key", "val");
  EXPECT_TRUE(store.Exists("key"));
}

TEST_F(StringStoreTest, IsStringAfterSet) {
  store.Set("key", "val");
  EXPECT_TRUE(store.IsString("key"));
}

TEST_F(StringStoreTest, IsStringFalseForNonExistent) {
  EXPECT_FALSE(store.IsString("missing"));
}
