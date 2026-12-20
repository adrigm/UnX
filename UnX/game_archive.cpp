#include "game_archive.h"

#include <algorithm>
#include <share.h>
#include <miniz/miniz.h>

namespace unx { namespace panels {

bool Archive::open (const std::wstring& path)
{
  if (file)
    return false;
  file = _wfsopen (path.c_str (), L"rb", _SH_DENYNO);
  if (!file || _fseeki64 (file, 0, SEEK_END))
    return false;
  const int64_t size = _ftelli64 (file);
  if (size < 16 || _fseeki64 (file, 0, SEEK_SET))
    return false;
  length = size;

  Bytes prefix (16);
  if (fread (prefix.data (), 1, 16, file) != 16 || memcmp (prefix.data (), "SRYK", 4))
    return false;
  const size_t header = prefix.get<uint32_t> (4);
  const uint64_t count = prefix.get<uint64_t> (8);
  if (!count || count > 250000 || header < 20 + count * 48 ||
      header > length || header > 32 * 1024 * 1024)
    return false;

  // Skip the lookup hashes. The 32-byte records also reference the full
  // names in the string table, followed by 16-bit compressed block lengths.
  const size_t start = 16 + size_t (count) * 16;
  const size_t strings = size_t (count) * 32;
  index.resize (header - start);
  if (_fseeki64 (file, start, SEEK_SET) ||
      fread (index.data (), 1, index.size (), file) != index.size ())
    return false;
  const size_t stringBytes = index.get<uint32_t> (strings);
  if (stringBytes < 4 || !index.contains (strings, stringBytes))
    return false;
  blocks = strings + stringBytes;
  for (size_t row = 0; row < strings; row += 32)
  {
    const uint64_t key = index.get<uint64_t> (row + 24);
    if (key >= stringBytes - 4)
      continue;
    const char* name = reinterpret_cast<const char*> (index.data () + strings + 4 + size_t (key));
    const size_t available = (std::min) (size_t (512), stringBytes - 4 - size_t (key));
    if (!memchr (name, 0, available))
      continue;
    if (strstr (name, "/chr/mon/") || strstr (name, "/menu") ||
        strstr (name, "/ffx_encoding/") || strstr (name, "/battle/kernel/monster"))
      entries.emplace (name, row);
  }
  return !entries.empty ();
}

Bytes Archive::read (const std::string& path, size_t limit) const
{
  const auto found = entries.find (path);
  if (found == entries.end ())
    return {};
  const size_t row = found->second;
  const uint64_t block = index.get<uint32_t> (row);
  const uint64_t size = index.get<uint64_t> (row + 8);
  const uint64_t offset = index.get<uint64_t> (row + 16);
  constexpr size_t chunk = 65536;
  if (!size || size > limit || offset >= length ||
      block + (size + chunk - 1) / chunk > (index.size () - blocks) / 2 ||
      _fseeki64 (file, int64_t (offset), SEEK_SET))
    return {};

  Bytes bytes (size_t (size), 0);
  Bytes compressed (chunk);
  size_t cursor = blocks + 2 * size_t (block);
  for (size_t out = 0; out < bytes.size (); out += chunk, cursor += 2)
  {
    const size_t expected = (std::min) (chunk, bytes.size () - out);
    const size_t packed = index.get<uint16_t> (cursor);
    const size_t n = packed ? packed : chunk;
    uint8_t* dest = bytes.data () + out;
    if (fread (n == expected ? dest : compressed.data (), 1, n, file) != n)
      return {};
    if (n != expected && tinfl_decompress_mem_to_mem (dest, expected, compressed.data (), n,
                                                     TINFL_FLAG_PARSE_ZLIB_HEADER) != expected)
      return {};
  }
  return bytes;
}

} }
