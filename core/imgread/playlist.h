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

// A disc reference persisted alongside a savestate (implemented in a later task).
struct DiscRef {
    int index = 0;
    std::string path;
};
std::string encodeDiscSidecar(int index, const std::string& path);
std::optional<DiscRef> decodeDiscSidecar(const std::string& contents);
std::optional<int> resolveRemount(const DiscRef& saved,
                                  const std::vector<std::string>& discPaths,
                                  int currentIndex);
