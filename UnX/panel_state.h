#pragma once

#include <array>
#include <cstdint>

namespace unx { namespace panels {

enum class Area : uint8_t {
  Besaid, Kilika, Miihen, MushroomRock, Djose, Thunder, Macalania, Bikanel,
  CalmLands, Cavern, Gagazet, Sin, Omega, Other
};

// Field numbers are not contiguous. The arena credits the Moonflow to
// Djose and the capturable enemies in Zanarkand to Mt. Gagazet.
inline Area AreaForRoom (uint16_t room)
{
  switch (room)
  {
    case 17: case 19: case 20: case 21: case 22: case 41: case 42:
    case 60: case 67: case 68: case 69: case 70: case 83: case 84:
    case 100: case 103: case 117: case 122: case 133: case 142: case 143:
    case 144: case 145: case 146: case 147: case 252:
      return Area::Besaid;
    case 16: case 18: case 43: case 44: case 45: case 46: case 47:
    case 53: case 65: case 78: case 96: case 98: case 108: case 118:
    case 139: case 151: case 152: case 155: case 156: case 166:
    case 293: case 294:
      return Area::Kilika;
    case 58: case 59: case 95: case 112: case 115: case 116: case 120:
    case 127: case 171: case 334:
      return Area::Miihen;
    case 79: case 92: case 119: case 128: case 131: case 218: case 247:
    case 254: case 289:
      return Area::MushroomRock;
    case 75: case 76: case 81: case 82: case 90: case 91: case 93:
    case 97: case 99: case 105: case 109: case 160: case 161: case 187:
    case 188: case 189: case 190: case 210: case 214: case 234: case 235:
    case 236: case 245: case 291: case 333:
      return Area::Djose;
    case 140: case 162: case 256: case 262: case 263: case 264: case 332:
      return Area::Thunder;
    case 54: case 80: case 102: case 106: case 110: case 153: case 164:
    case 176: case 177: case 178: case 179: case 183: case 192: case 206:
    case 215: case 221: case 238: case 239: case 241: case 242: case 248:
    case 260: case 269: case 273: case 274: case 284: case 329: case 331:
    case 338: case 365: case 391:
      return Area::Macalania;
    case 129: case 130: case 136: case 137: case 138:
      return Area::Bikanel;
    case 223: case 266: case 279: case 307:
      return Area::CalmLands;
    case 56: case 283:
      return Area::Cavern;
    case 222: case 224: case 225: case 244: case 259: case 270: case 272:
    case 285: case 309: case 310: case 311: case 312: case 313: case 314:
    case 315: case 316: case 317: case 318: case 319: case 320: case 361:
    case 362: case 363: case 383:
      return Area::Gagazet;
    case 203: case 204: case 296: case 322: case 324: case 325: case 326:
    case 327: case 341:
      return Area::Sin;
    case 258: case 271:
      return Area::Omega;
    default:
      return Area::Other;
  }
}

constexpr unsigned CaptureSlots = 104;
constexpr unsigned CaptureLimit = 10;

struct Roster {
  unsigned count;
  uint8_t slots [12];
};

// Indices into SaveData.monsters_captured, in the arena's display order.
// 43 and 59 are not arena entries. The two Gemini have distinct counters.
inline const Roster& ForArea (Area area)
{
  static const Roster lists [] = {
    {  3, { 8, 27, 15 } },
    {  4, { 21, 30, 61, 38 } },
    {  8, { 9, 22, 34, 62, 0, 50, 85, 47 } },
    {  7, { 23, 5, 16, 63, 51, 91, 40 } },
    {  7, { 10, 28, 31, 17, 1, 79, 83 } },
    {  8, { 24, 6, 35, 64, 52, 89, 76, 87 } },
    { 10, { 11, 25, 32, 36, 18, 65, 2, 3, 94, 71 } },
    {  6, { 12, 29, 53, 41, 42, 88 } },
    {  9, { 13, 33, 19, 4, 80, 57, 73, 72, 55 } },
    {  9, { 26, 7, 66, 54, 92, 48, 68, 44, 98 } },
    { 12, { 14, 37, 20, 86, 39, 49, 58, 84, 69, 60, 45, 46 } },
    {  9, { 93, 97, 77, 78, 75, 56, 90, 81, 70 } },
    { 10, { 100, 102, 67, 101, 95, 96, 103, 74, 99, 82 } },
    {  0, {} }
  };
  static_assert (sizeof lists / sizeof *lists == unsigned (Area::Other) + 1,
                 "Missing arena roster");
  return lists [unsigned (area)];
}

struct LightningStats {
  uint16_t streak = 0, best = 0, bolts = 0, dodged = 0;
  unsigned hits () const { return bolts >= dodged ? bolts - dodged : 0; }
  bool operator== (const LightningStats& other) const
  {
    return streak == other.streak && best == other.best &&
           bolts == other.bolts && dodged == other.dodged;
  }
};

struct Snapshot {
  uint16_t room = 0;
  uint16_t place = 0;
  Area area = Area::Other;
  LightningStats lightning;
  uint8_t flashFrame = 0;
  bool minimap = false;
  std::array<uint8_t, CaptureSlots> captures = {};

  unsigned captured (unsigned slot) const
  {
    return captures [slot] > CaptureLimit ? CaptureLimit : captures [slot];
  }
};

// The field counts a bolt as soon as the screen flashes, then allows 12
// frames to dodge it. Publish the outcome and the total together so the hit
// counter never goes up and back down on a successful dodge. The initial
// flash frame shares timer value zero with the idle state.
struct DodgeWindow {
  uint16_t room = 0, bolts = 0, dodged = 0;

  void settle (Snapshot& frame)
  {
    auto& book = frame.lightning;
    const bool start = frame.room == room && book.bolts == bolts + 1 && book.dodged == dodged;
    room = frame.room;
    bolts = book.bolts;
    dodged = book.dodged;
    if (bolts > dodged && frame.flashFrame < 12 && (frame.flashFrame || start))
      --book.bolts;
  }
};

enum class Mode { Off, Compact, Full };
enum class Action { None, Cycle, Toggle, Close };

struct Rect { float x, y, w, h; };

enum class Anchor { TopLeft, NextToMap, TopRight, Book };

inline Anchor LightningAnchor (bool right, bool bookOpen, bool minimap)
{
  if (right && !bookOpen) return Anchor::TopRight;
  return minimap ? Anchor::NextToMap : Anchor::TopLeft;
}

// Anchor to the same 16:9 canvas on letterboxed, ultrawide and 4:3 screens.
inline Rect Position (float width, float height, float w, float h, Anchor anchor)
{
  const float scale = width / 1920 < height / 1080 ? width / 1920 : height / 1080;
  // The minimap ends at x=507. The native booster icons occupy y=18..78.
  const float x = anchor == Anchor::TopLeft ? -914 : anchor == Anchor::NextToMap ? -432 : 914 - w;
  const float y = anchor == Anchor::Book ? -h / 2 : anchor == Anchor::TopLeft ? -446 : -501;
  return { width / 2 + x * scale, height / 2 + y * scale, w * scale, h * scale };
}

// Keep Proton on the controller Steam Input assigned to UnX. Its virtual
// devices must not be polled a second time through the Windows joystick API.
inline bool ScanExtraPads (int slot, bool wine)
{
  return slot == -1 && !wine;
}

// WinMM reports an angle in hundredths of a degree, or 0xffff at rest.
inline uint16_t PovButtons (uint32_t angle)
{
  constexpr uint16_t directions [] = { 1, 9, 8, 10, 2, 6, 4, 5 };
  return angle >= 36000 ? 0 : directions [((angle + 2250) / 4500) % 8];
}

// Aggregate only panel buttons. Steam Input can expose the same DualSense
// twice, as a physical joystick and an emulated XInput pad. One physical
// press must still yield one edge. Check chords separately for each pad.
struct PadFrame {
  static constexpr uint16_t L3 = 0x0040, R3 = 0x0080, B = 0x2000;
  bool connected = false;
  uint16_t held = 0, allowed = 0;

  void add (uint16_t bits, bool trigger)
  {
    connected = true;
    held |= bits & (L3 | R3 | B);
    allowed |= bits & B;
    bits &= 0xfff0; // Walking with the D-pad is not a shortcut modifier.
    if (!trigger && (bits == L3 || bits == R3)) allowed |= bits;
  }

  void sony (uint32_t buttons)
  {
    // WinMM numbers the face buttons square, cross, circle, triangle.
    const uint32_t circle = 1u << 2, left = 1u << 10, right = 1u << 11;
    add (uint16_t ((buttons & circle ? B : 0) | (buttons & left ? L3 : 0) |
                   (buttons & right ? R3 : 0)), (buttons & ~(circle | left | right)) != 0);
  }
};

inline bool SonyPad (uint16_t vendor, uint16_t product)
{
  return vendor == 0x054c && (product == 0x0ce6 || product == 0x0df2 || // DualSense / Edge
                              product == 0x05c4 || product == 0x09cc || product == 0x0ba0); // DS4
}

// Track down edges even during a chord, so releasing Select before R3
// (screenshot) or L2 before L3 (fullscreen) cannot toggle a panel.
struct Buttons {
  uint16_t previous = 0;

  void reset () { previous = PadFrame::L3 | PadFrame::R3 | PadFrame::B; }

  Action poll (const PadFrame& pad)
  {
    if (!pad.connected)
    {
      reset ();
      return Action::None;
    }
    const uint16_t pressed = pad.allowed & ~previous;
    previous = pad.held;
    if (pressed & PadFrame::B) return Action::Close;
    if (pressed & PadFrame::R3) return Action::Toggle;
    if (pressed & PadFrame::L3) return Action::Cycle;
    return Action::None;
  }
};

struct State {
  bool bestiary = false;
  Mode mode = Mode::Compact;

  Mode visibleMode (bool enabled, Area area) const
  {
    return enabled && area == Area::Thunder ? mode : Mode::Off;
  }

  void update (Action action, const Snapshot& game, bool lightningEnabled, bool bestiaryEnabled)
  {
    if (game.room <= 2 || game.room == 23 || game.room == 292 || game.room == 348 ||
        game.room == 349 || (game.room >= 384 && game.room <= 390))
    {
      bestiary = false;
      return;
    }

    if (!bestiaryEnabled || action == Action::Close)
      bestiary = false;
    else if (action == Action::Toggle)
      bestiary = !bestiary;

    if (lightningEnabled && game.area == Area::Thunder && action == Action::Cycle)
      mode = static_cast<Mode> ((int (mode) + 1) % 3);
  }
};

} }
