#pragma once

#include "panel_state.h"
#include "game_memory.h"
#include "game_signatures.h"

namespace unx { namespace panels {

// All pointers in the Steam executables are 32-bit. Only the validated
// globals live for the lifetime of the program. The field heap can disappear
// between two frames (or during a room change), so never retain its pointers.
inline uint32_t Operand (const uint8_t* instruction, size_t offset)
{
  uint32_t value = 0;
  if (instruction)
    memcpy (&value, instruction + offset, sizeof value);
  return value;
}

template<typename T>
inline bool ReadField (uintptr_t base, size_t offset, T& result)
{
  if (base < 0x10000 || offset > 0x100000 ||
      base > UINTPTR_MAX - offset - sizeof result)
    return false;
  return ReadProcessMemory (GetCurrentProcess (), reinterpret_cast<const void*> (base + offset),
                            &result, sizeof result, nullptr) != FALSE;
}

struct FieldHeader {
  uint32_t codeLength, map, author, name, end;
  uint16_t types [5], place;
  uint32_t eventData, unknown, places;
};
static_assert (offsetof (FieldHeader, eventData) == 0x20, "ATEL header layout");

inline bool ReadHeader (uintptr_t script, FieldHeader& header)
{
  return ReadField (script, 0, header) && header.end >= sizeof header &&
         header.end <= 0x100000 && header.name < header.end &&
         header.eventData < header.end;
}

inline uint16_t ReadPlace (uintptr_t script, const FieldHeader& header)
{
  if (!(header.place & 0x8000))
    return header.place;
  uint16_t place = 0;
  if ((header.place & 0x7fff) && header.places && header.places <= header.end - 2)
    ReadField (script, header.places, place);
  return place;
}

// The book's record is a save statistic. The active streak is an unsigned
// 16-bit event variable, different in kami0000 (south) and kami0300 (north).
// Only read it when the live script and the current room agree.
inline bool ReadStreak (uintptr_t script, const FieldHeader& header,
                        uint16_t room, uint16_t& result, uint8_t& flash)
{
  result = 0;
  flash = 0;
  const bool north = room == 162;
  if (!north && room != 140 && room != 262)
    return true; // Travel agency and other non-dodging rooms
  const uint32_t timer = north ? 0x0a : 0x08;
  const uint32_t offset = north ? 0x0e : 0x12;
  char name [9] = {};
  uint8_t variables [0x14] = {};
  if (header.end < sizeof header || header.name > header.end - sizeof name ||
      header.eventData < sizeof header || header.eventData > header.end - sizeof variables ||
      !ReadField (script, header.name, name) ||
      memcmp (name, north ? "kami0300" : "kami0000", sizeof name) ||
      !ReadField (script, header.eventData, variables))
    return false;
  memcpy (&result, variables + offset, sizeof result);
  flash = variables [timer];
  return true;
}

struct GameData {
  const uint8_t* save = nullptr;
  const uint8_t* field = nullptr;
  const uint32_t* localization = nullptr;

  bool resolve ()
  {
    using namespace game_signatures;
    using game_memory::FindUniqueExecutableSignature;
    using game_memory::IsWritableImageAddress;
    const auto room = FindUniqueExecutableSignature (room_signature, room_mask, sizeof room_signature);
    const auto captures = FindUniqueExecutableSignature (captures_signature, captures_mask, sizeof captures_signature);
    const auto atel = FindUniqueExecutableSignature (field_signature, field_mask, sizeof field_signature);
    const auto language = FindUniqueExecutableSignature (localization_signature, localization_mask, sizeof localization_signature);

    const uintptr_t start = Operand (room.address, 7);
    const uintptr_t controller = Operand (atel.address, 2);
    const uintptr_t locale = Operand (language.address, 2);
    if (!start || !controller || !locale ||
        Operand (captures.address, 14) != start + 0x420c ||
        Operand (atel.address, 27) != controller ||
        Operand (atel.address, 40) != controller + 0x48 ||
        !IsWritableImageAddress (reinterpret_cast<void*> (start), 0x420c + CaptureSlots) ||
        !IsWritableImageAddress (reinterpret_cast<void*> (controller), 0x4c) ||
        !IsWritableImageAddress (reinterpret_cast<void*> (locale), sizeof (uint32_t)))
      return false;

    save = reinterpret_cast<const uint8_t*> (start);
    field = reinterpret_cast<const uint8_t*> (controller);
    localization = reinterpret_cast<const uint32_t*> (locale);
    return true;
  }

  // LocalizationManager + 4 is the UI language. The two adjacent fields
  // select video and voice, which may be overridden independently by UnX.
  int textLanguage () const
  {
    int32_t id = -1;
    return localization && ReadField (*localization, 4, id) ? id : -1;
  }

  bool sample (Snapshot& out, bool needCaptures, bool needLightning) const
  {
    if (!save || !field)
      return false;
    out = {};
    memcpy (&out.room, save, sizeof out.room);
    out.area = AreaForRoom (out.room);
    const bool thunder = needLightning && out.area == Area::Thunder;
    if (needCaptures)
      memcpy (out.captures.data (), save + 0x420c, out.captures.size ());
    if (!thunder && (!needCaptures || out.area != Area::Other))
      return true;

    const uintptr_t script = Operand (field, 0x48);
    FieldHeader header = {};
    if (!(*field & 1) || !ReadHeader (script, header))
      return false;
    out.place = ReadPlace (script, header);
    if (thunder)
    {
      out.minimap = (save [0x3d0c] & 0x40) != 0;
      uint16_t book [3];
      memcpy (book, save + 0x3fc, sizeof book);
      out.lightning.bolts  = book [0];
      out.lightning.dodged = book [1];
      out.lightning.best   = book [2];
      if (!ReadStreak (script, header, out.room, out.lightning.streak, out.flashFrame))
        return false;
    }
    return script == Operand (field, 0x48) && !memcmp (save, &out.room, sizeof out.room);
  }
};

} }
