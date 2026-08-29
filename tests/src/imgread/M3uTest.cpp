#include "gtest/gtest.h"
#include "imgread/playlist.h"
#include <fstream>
#include <cstdio>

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
TEST_F(M3uTest, AcceptsAbsolutePathEntry)
{
    // libretro's read_m3u uses an absolute entry verbatim; parity means an
    // absolute path must survive parsing resolved as-is, not dropped.
    const std::string absDisc = FLYCAST_TEST_FILES "/test_m3u/disc1.chd";
    const std::string m3uPath = FLYCAST_TEST_FILES "/test_m3u/generated_abs.m3u";
    {
        std::ofstream out(m3uPath, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(out.is_open());
        out << absDisc << "\n";
    }

    std::vector<std::string> discs = parseM3u(m3uPath);
    std::remove(m3uPath.c_str());

    ASSERT_EQ(1u, discs.size());
    EXPECT_EQ(absDisc, discs[0]);
}


TEST_F(M3uTest, ResolveRemountReturnsIndexWhenPathMatchesAndDiffers)
{
    std::vector<std::string> discs { "/r/d1.chd", "/r/d2.chd" };
    auto r = resolveRemount(DiscRef{1, "/r/d2.chd"}, discs, /*currentIndex=*/0);
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(1, *r);
}

TEST_F(M3uTest, ResolveRemountSkipsWhenAlreadyMounted)
{
    std::vector<std::string> discs { "/r/d1.chd", "/r/d2.chd" };
    EXPECT_FALSE(resolveRemount(DiscRef{1, "/r/d2.chd"}, discs, /*currentIndex=*/1).has_value());
}

TEST_F(M3uTest, ResolveRemountSkipsWhenPathNoLongerMatches)
{
    std::vector<std::string> discs { "/r/d1.chd", "/r/OTHER.chd" };  // playlist changed
    EXPECT_FALSE(resolveRemount(DiscRef{1, "/r/d2.chd"}, discs, 0).has_value());
}

TEST_F(M3uTest, ResolveRemountSkipsWhenIndexOutOfRange)
{
    std::vector<std::string> discs { "/r/d1.chd" };
    EXPECT_FALSE(resolveRemount(DiscRef{5, "/r/d2.chd"}, discs, 0).has_value());
}

TEST_F(M3uTest, DiscInfoRoundTrip)
{
    std::string enc = encodeDiscInfo(1, "/roms/Skies of Arcadia (Disc 2).chd");
    auto ref = decodeDiscInfo(enc);
    ASSERT_TRUE(ref.has_value());
    EXPECT_EQ(1, ref->index);
    EXPECT_EQ("/roms/Skies of Arcadia (Disc 2).chd", ref->path);
}

TEST_F(M3uTest, DiscInfoRoundTripEmptyPathNegativeIndex)
{
    auto ref = decodeDiscInfo(encodeDiscInfo(-1, ""));
    ASSERT_TRUE(ref.has_value());
    EXPECT_EQ(-1, ref->index);
    EXPECT_EQ("", ref->path);
}

TEST_F(M3uTest, DiscInfoRoundTripPreservesSpaces)
{
    auto ref = decodeDiscInfo(encodeDiscInfo(3, "/roms/My Game (Disc 4).chd"));
    ASSERT_TRUE(ref.has_value());
    EXPECT_EQ(3, ref->index);
    EXPECT_EQ("/roms/My Game (Disc 4).chd", ref->path);
}

TEST_F(M3uTest, DecodeDiscInfoRejectsTooShortBlock)
{
    // Fewer than the fixed 8 header bytes (s32 index + u32 pathLen).
    EXPECT_FALSE(decodeDiscInfo("").has_value());
    EXPECT_FALSE(decodeDiscInfo(std::string(7, '\0')).has_value());
}

TEST_F(M3uTest, DecodeDiscInfoRejectsPathLenExceedingBuffer)
{
    // 8 header bytes claiming a 100-byte path, but no path bytes follow.
    std::string enc = encodeDiscInfo(0, "/r/d.chd");
    enc.resize(8 + 3);   // truncate the path so pathLen overruns the buffer
    EXPECT_FALSE(decodeDiscInfo(enc).has_value());
}
