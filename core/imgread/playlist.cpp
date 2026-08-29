#include "imgread/playlist.h"
#include "stdclass.h"
#include "oslib/storage.h"

#include <sstream>
#include <algorithm>

namespace {

// Trim leading/trailing ASCII whitespace.
std::string trim(const std::string& s)
{
	size_t start = s.find_first_not_of(" \t\v\f");
	if (start == std::string::npos)
		return "";
	size_t end = s.find_last_not_of(" \t\v\f");
	return s.substr(start, end - start + 1);
}

// An entry escapes the playlist directory if any of its path components is "..".
// getSubPath only concatenates, so such an entry keeps the ".." verbatim in the
// resolved path; rejecting it here keeps every disc under the playlist's folder.
bool escapesPlaylistDir(const std::string& entry)
{
	size_t start = 0;
	while (start <= entry.size())
	{
		size_t slash = entry.find_first_of("/\\", start);
		std::string component = entry.substr(start,
				slash == std::string::npos ? std::string::npos : slash - start);
		if (component == "..")
			return true;
		if (slash == std::string::npos)
			break;
		start = slash + 1;
	}
	return false;
}

bool isBootableExtension(const std::string& ext)
{
	return ext == "chd" || ext == "gdi" || ext == "cdi" || ext == "cue" || ext == "elf";
}

} // namespace

std::vector<std::string> parseM3u(const std::string& path)
{
	// Read the playlist through hostfs (mirrors cue_parse in cue.cpp) so it works
	// on Android SAF / content-URI storage where a raw std::ifstream cannot open
	// the descriptor even though the discs themselves resolve fine.
	hostfs::File *file = hostfs::storage().openFile(path.c_str(), "rb");
	if (file == nullptr)
		return {};

	std::string buffer;
	try {
		buffer.resize(hostfs::storage().getFileInfo(path).size);
	} catch (const hostfs::StorageException&) {
		delete file;
		return {};
	}
	if (!buffer.empty())
		buffer.resize(file->read(&buffer[0], 1, buffer.size()));
	delete file;

	std::istringstream stream(buffer);
	stream.imbue(std::locale::classic());

	const std::string basepath = hostfs::storage().getParentPath(path);

	std::vector<std::string> discs;
	std::string line;
	bool firstLine = true;
	while (std::getline(stream, line))
	{
		if (firstLine)
		{
			// Strip a leading UTF-8 BOM from the very start of the file.
			if (line.size() >= 3 && (u8)line[0] == 0xEF && (u8)line[1] == 0xBB && (u8)line[2] == 0xBF)
				line.erase(0, 3);
			firstLine = false;
		}
		// Strip a trailing CR from CRLF line endings.
		if (!line.empty() && line.back() == '\r')
			line.pop_back();

		std::string entry = trim(line);
		if (entry.empty() || entry[0] == '#')
			continue;

		// Strip a matching pair of surrounding double quotes.
		if (entry.size() >= 2 && entry.front() == '"' && entry.back() == '"')
			entry = entry.substr(1, entry.size() - 2);
		entry = trim(entry);
		if (entry.empty())
			continue;

		const std::string ext = get_file_extension(entry);
		// The standalone deliberately restricts playlist entries to bootable
		// Dreamcast disc extensions; libretro's read_m3u applies no such filter.
		// This is a conscious divergence, not an oversight.
		if (ext == "m3u" || !isBootableExtension(ext))
			continue;

		std::string resolved;
		if (isAbsolutePath(entry))
		{
			// libretro's read_m3u uses an absolute entry verbatim (no relative
			// resolution). We allow it too, for parity, still requiring the
			// bootable extension and the existence check below. The
			// escapesPlaylistDir "sandbox" only applies to relative entries.
			resolved = entry;
		}
		else
		{
			if (escapesPlaylistDir(entry))
				continue;
			resolved = hostfs::storage().getSubPath(basepath, entry);
		}
		try {
			hostfs::storage().getFileInfo(resolved);
		} catch (const hostfs::StorageException&) {
			// Missing/unreadable disc: skip it.
			continue;
		}
		discs.push_back(resolved);
	}
	return discs;
}

std::string encodeDiscInfo(int index, const std::string& path)
{
	// [s32 index][u32 pathLen][pathLen bytes], little-endian.
	std::string block;
	s32 idx = (s32)index;
	u32 len = (u32)path.size();
	block.reserve(8 + path.size());
	for (int i = 0; i < 4; i++)
		block.push_back((char)((u32)idx >> (i * 8)));
	for (int i = 0; i < 4; i++)
		block.push_back((char)(len >> (i * 8)));
	block.append(path);
	return block;
}

std::optional<DiscRef> decodeDiscInfo(const std::string& block)
{
	if (block.size() < 8)
		return std::nullopt;
	const u8 *p = (const u8 *)block.data();
	u32 rawIndex = (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
	u32 len = (u32)p[4] | ((u32)p[5] << 8) | ((u32)p[6] << 16) | ((u32)p[7] << 24);
	if (block.size() - 8 < len)
		return std::nullopt;               // pathLen overruns the buffer
	return DiscRef{(int)(s32)rawIndex, block.substr(8, len)};
}

std::optional<int> resolveRemount(const DiscRef& saved,
                                  const std::vector<std::string>& discPaths,
                                  int currentIndex)
{
	if (saved.index < 0 || saved.index >= (int)discPaths.size())
		return std::nullopt;
	if (discPaths[saved.index] != saved.path)
		return std::nullopt;              // playlist changed/reordered
	if (saved.index == currentIndex)
		return std::nullopt;              // already mounted
	return saved.index;
}
