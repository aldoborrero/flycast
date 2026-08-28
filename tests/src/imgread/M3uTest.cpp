#include "gtest/gtest.h"
#include "imgread/playlist.h"

class M3uTest : public ::testing::Test {};

TEST_F(M3uTest, BasicTwoDiscsResolvedRelative)
{
    std::vector<std::string> discs = parseM3u(FLYCAST_TEST_FILES "/test_m3u/basic.m3u");
    ASSERT_EQ(2u, discs.size());
    EXPECT_NE(std::string::npos, discs[0].find("disc1.chd"));
    EXPECT_NE(std::string::npos, discs[1].find("disc2.chd"));
    EXPECT_NE(std::string::npos, discs[0].find("test_m3u"));
}

TEST_F(M3uTest, SkipsBomCommentsBlanksAndStripsQuotesAndCRLF)
{
    std::vector<std::string> discs = parseM3u(FLYCAST_TEST_FILES "/test_m3u/messy.m3u");
    ASSERT_EQ(2u, discs.size());
    EXPECT_NE(std::string::npos, discs[0].find("disc1.chd"));
    EXPECT_NE(std::string::npos, discs[1].find("disc2.chd"));
}

TEST_F(M3uTest, ResolvesSubdirectoryEntry)
{
    std::vector<std::string> discs = parseM3u(FLYCAST_TEST_FILES "/test_m3u/subdir.m3u");
    ASSERT_EQ(1u, discs.size());
    EXPECT_NE(std::string::npos, discs[0].find("disc3.gdi"));
}

TEST_F(M3uTest, RefusesEntryEscapingPlaylistDir)
{
    EXPECT_TRUE(parseM3u(FLYCAST_TEST_FILES "/test_m3u/escape.m3u").empty());
}

TEST_F(M3uTest, RefusesNestedPlaylist)
{
    EXPECT_TRUE(parseM3u(FLYCAST_TEST_FILES "/test_m3u/nested.m3u").empty());
}

TEST_F(M3uTest, EmptyOrCommentsOnlyReturnsEmpty)
{
    EXPECT_TRUE(parseM3u(FLYCAST_TEST_FILES "/test_m3u/empty.m3u").empty());
}

TEST_F(M3uTest, DropsNonBootableExtension)
{
    std::vector<std::string> discs = parseM3u(FLYCAST_TEST_FILES "/test_m3u/extfilter.m3u");
    ASSERT_EQ(1u, discs.size());
    EXPECT_NE(std::string::npos, discs[0].find("disc1.chd"));
}

TEST_F(M3uTest, MissingFileReturnsEmpty)
{
    EXPECT_TRUE(parseM3u(FLYCAST_TEST_FILES "/test_m3u/does_not_exist.m3u").empty());
}
