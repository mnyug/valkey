#include <gtest/gtest.h>
#include <cmath>
#include "valkey/database/storage.hpp"
#include "valkey/database/GeoStore.hpp"

struct GeoStoreTest : testing::Test {
  Storage  storage;
  GeoStore store{storage};

  void AddSicily() {
    store.GeoAdd("Sicily", {
      {13.361389, 38.115556, "Palermo"},
      {15.087269, 37.502669, "Catania"},
    });
  }
};

TEST_F(GeoStoreTest, GeoAddReturnsAddedCount) {
  EXPECT_EQ(store.GeoAdd("k", {{1.0, 2.0, "p1"}, {3.0, 4.0, "p2"}}), "2");
}

TEST_F(GeoStoreTest, GeoAddDuplicateNotCounted) {
  store.GeoAdd("k", {{1.0, 2.0, "p1"}});
  EXPECT_EQ(store.GeoAdd("k", {{5.0, 6.0, "p1"}}), "0");
}

TEST_F(GeoStoreTest, GeoAddUpdatesCoords) {
  store.GeoAdd("k", {{1.0, 2.0, "p1"}});
  store.GeoAdd("k", {{5.0, 6.0, "p1"}});
  auto pts = store.GeoPos("k", {"p1"});
  ASSERT_EQ(pts.size(), 1u);
  ASSERT_TRUE(pts[0].has_value());
  EXPECT_DOUBLE_EQ(pts[0]->longitude, 5.0);
  EXPECT_DOUBLE_EQ(pts[0]->latitude,  6.0);
}

TEST_F(GeoStoreTest, GeoPosFound) {
  AddSicily();
  auto pts = store.GeoPos("Sicily", {"Palermo"});
  ASSERT_EQ(pts.size(), 1u);
  ASSERT_TRUE(pts[0].has_value());
  EXPECT_NEAR(pts[0]->longitude, 13.361389, 1e-6);
  EXPECT_NEAR(pts[0]->latitude,  38.115556, 1e-6);
}

TEST_F(GeoStoreTest, GeoPosNotFound) {
  AddSicily();
  auto pts = store.GeoPos("Sicily", {"Ghost"});
  ASSERT_EQ(pts.size(), 1u);
  EXPECT_FALSE(pts[0].has_value());
}

TEST_F(GeoStoreTest, GeoPosPreservesOrder) {
  AddSicily();
  auto pts = store.GeoPos("Sicily", {"Palermo", "Ghost", "Catania"});
  ASSERT_EQ(pts.size(), 3u);
  EXPECT_TRUE(pts[0].has_value());
  EXPECT_FALSE(pts[1].has_value());
  EXPECT_TRUE(pts[2].has_value());
}

TEST_F(GeoStoreTest, GeoPosNonExistentKey) {
  auto pts = store.GeoPos("missing", {"Palermo"});
  ASSERT_EQ(pts.size(), 1u);
  EXPECT_FALSE(pts[0].has_value());
}

TEST_F(GeoStoreTest, GeoDistKnownDistance) {
  AddSicily();
  double dist = store.GeoDist("Sicily", "Palermo", "Catania");
  EXPECT_NEAR(dist, 166274.0, 500.0);
}

TEST_F(GeoStoreTest, GeoDistMissingMemberReturnsNegative) {
  AddSicily();
  EXPECT_LT(store.GeoDist("Sicily", "Palermo", "Ghost"), 0.0);
}

TEST_F(GeoStoreTest, GeoDistNonExistentKeyReturnsNegative) {
  EXPECT_LT(store.GeoDist("missing", "a", "b"), 0.0);
}

TEST_F(GeoStoreTest, GeoSearchByRadius) {
  AddSicily();
  auto members = store.GeoSearch("Sicily", 15.0, 37.0, 300000.0);
  ASSERT_EQ(members.size(), 2u);
  EXPECT_EQ(members[0], "Catania");
  EXPECT_EQ(members[1], "Palermo");
}

TEST_F(GeoStoreTest, GeoSearchSmallRadius) {
  AddSicily();
  auto members = store.GeoSearch("Sicily", 15.087269, 37.502669, 1000.0);
  ASSERT_EQ(members.size(), 1u);
  EXPECT_EQ(members[0], "Catania");
}

TEST_F(GeoStoreTest, GeoSearchNonExistentKeyReturnsEmpty) {
  auto members = store.GeoSearch("missing", 0.0, 0.0, 1000000.0);
  EXPECT_TRUE(members.empty());
}

TEST_F(GeoStoreTest, GeoCopyMembers) {
  AddSicily();
  store.GeoCopyMembers("dest", "Sicily", {"Palermo"});
  auto pts = store.GeoPos("dest", {"Palermo"});
  ASSERT_EQ(pts.size(), 1u);
  EXPECT_TRUE(pts[0].has_value());
  EXPECT_NEAR(pts[0]->longitude, 13.361389, 1e-6);
}

TEST_F(GeoStoreTest, ExistsAndIsGeo) {
  EXPECT_FALSE(store.Exists("k"));
  store.GeoAdd("k", {{1.0, 2.0, "p"}});
  EXPECT_TRUE(store.Exists("k"));
  EXPECT_TRUE(store.IsGeo("k"));
}



