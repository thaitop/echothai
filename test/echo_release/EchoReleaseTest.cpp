#include <gtest/gtest.h>

#include "network/EchoRelease.h"

TEST(EchoRelease, FromTag) {
  EXPECT_EQ(echo_release::fromTag("et-4"), 4);
  EXPECT_EQ(echo_release::fromTag("et-10"), 10);
  EXPECT_EQ(echo_release::fromTag("et-0"), 0);
}

TEST(EchoRelease, TagMustBeExact) {
  for (const char* tag : {"et-", "et-4-plus", "et-4x", "et-2026.11.28", "2.1.0", "v2.1.0", ""}) {
    EXPECT_EQ(echo_release::fromTag(tag), -1) << tag;
  }
  EXPECT_EQ(echo_release::fromTag(nullptr), -1);
}

TEST(EchoRelease, FromVersion) {
  EXPECT_EQ(echo_release::fromVersion("2.0.0-et4"), 4);
  EXPECT_EQ(echo_release::fromVersion("2.1.0-et12"), 12);
  EXPECT_EQ(echo_release::fromVersion("2.0.0-et4-rc+abc1234"), 4);
  EXPECT_EQ(echo_release::fromVersion("2.0.0-et4-slim"), 4);
  for (const char* version : {"2.0.0", "2.0.0-x4pro", "2.0.0-et"}) {
    EXPECT_EQ(echo_release::fromVersion(version), -1) << version;
  }
  EXPECT_EQ(echo_release::fromVersion(nullptr), -1);
}

TEST(EchoRelease, IsNewer) {
  EXPECT_TRUE(echo_release::isNewer("et-5", "2.0.0-et4"));
  EXPECT_FALSE(echo_release::isNewer("et-4", "2.0.0-et4"));
  EXPECT_FALSE(echo_release::isNewer("et-3", "2.0.0-et4"));
  EXPECT_TRUE(echo_release::isNewer("et-4", "2.0.0-et4-rc+abc"));
  EXPECT_FALSE(echo_release::isNewer(nullptr, "2.0.0-et4"));
  EXPECT_FALSE(echo_release::isNewer("et-5", nullptr));
}

TEST(EchoRelease, UpstreamTagNeverNewer) {
  EXPECT_FALSE(echo_release::isNewer("2.1.0", "2.0.0-et4"));
  EXPECT_FALSE(echo_release::isNewer("v9.9.9", "2.0.0-et4"));
}

// A CrossPoint Thai release would remove read aloud, so its tags never count.
TEST(EchoRelease, CrossPointThaiTagNeverNewer) {
  EXPECT_FALSE(echo_release::isNewer("th-99", "2.1.0-et1"));
  EXPECT_EQ(echo_release::fromVersion("2.1.0-th5"), -1);
}

TEST(EchoRelease, DevBuildNeverNewer) { EXPECT_FALSE(echo_release::isNewer("et-5", "2.0.0-dev-thai-2.0.0-abc1234")); }

TEST(EchoRelease, MultiDigit) { EXPECT_TRUE(echo_release::isNewer("et-10", "2.0.0-et9")); }
