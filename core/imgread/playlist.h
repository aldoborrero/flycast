#pragma once
#include <string>
#include <vector>
#include <optional>

// Parse an .m3u playlist into an ordered list of resolved, bootable disc paths.
// Entries are resolved relative to the playlist's own directory (like cue.cpp
// resolves track files). Blank lines, '#' comments and a UTF-8 BOM are skipped;
// surrounding quotes are stripped. Entries that escape the playlist directory,
// are themselves an .m3u, or lack a bootable disc extension
// (.chd/.gdi/.cdi/.cue/.elf) are refused. Empty on unreadable/empty playlist.
std::vector<std::string> parseM3u(const std::string& path);

// A disc reference persisted alongside a savestate.
struct DiscRef {
    int index = 0;
    std::string path;
};
// Serialize/parse the mounted playlist disc for the savestate header block:
//   [s32 index][u32 pathLen][pathLen bytes]  (little-endian, path not NUL-terminated).
// decodeDiscInfo returns nullopt on a malformed/too-short block.
std::string encodeDiscInfo(int index, const std::string& path);
std::optional<DiscRef> decodeDiscInfo(const std::string& block);
std::optional<int> resolveRemount(const DiscRef& saved,
                                  const std::vector<std::string>& discPaths,
                                  int currentIndex);
