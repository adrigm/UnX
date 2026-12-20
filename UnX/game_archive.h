#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace unx { namespace panels {

// Small, bounded views of little-endian records in the installed game.
struct Bytes : std::vector<uint8_t> {
  using std::vector<uint8_t>::vector;

  bool contains (size_t pos, size_t count) const
  {
    return pos <= size () && count <= size () - pos;
  }

  template<typename T>
  T get (size_t pos) const
  {
    T value = {};
    if (contains (pos, sizeof value))
      memcpy (&value, data () + pos, sizeof value);
    return value;
  }
};

// Read-only VBF reader. No game resource is installed, exported or modified.
class Archive {
public:
  Archive () = default;
  Archive (const Archive&) = delete;
  Archive& operator= (const Archive&) = delete;
  ~Archive () { if (file) fclose (file); }

  bool open (const std::wstring& path);
  Bytes read (const std::string& path, size_t limit = 8 * 1024 * 1024) const;

private:
  FILE* file = nullptr;
  uint64_t length = 0;
  Bytes index;
  size_t blocks = 0;
  std::unordered_map<std::string, size_t> entries;
};

} }
