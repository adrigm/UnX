#include "../UnX/panel_memory.h"

#include <cassert>
#include <cstdio>

using namespace unx::panels;

static void checkRosters ()
{
  const uint16_t rooms [] = { 21, 18, 115, 79, 93, 140, 110, 136, 223, 56, 244, 203, 258 };
  const unsigned counts [] = { 3, 4, 8, 7, 7, 8, 10, 6, 9, 9, 12, 9, 10 };
  bool seen [CaptureSlots] = {};
  for (unsigned i = 0; i < unsigned (Area::Other); ++i)
  {
    const Area area = AreaForRoom (rooms [i]);
    assert (unsigned (area) == i);
    const Roster& list = ForArea (area);
    assert (list.count == counts [i]);
    for (unsigned j = 0; j < list.count; ++j)
    {
      const auto slot = list.slots [j];
      assert (slot < CaptureSlots && !seen [slot]);
      seen [slot] = true;
    }
  }
  for (unsigned slot = 0; slot < CaptureSlots; ++slot)
    assert (seen [slot] == (slot != 43 && slot != 59));
  assert (AreaForRoom (75) == Area::Djose);
  assert (AreaForRoom (225) == Area::Gagazet);
  assert (AreaForRoom (307) == Area::CalmLands);
  assert (AreaForRoom (162) == Area::Thunder);
  assert (AreaForRoom (263) == Area::Thunder);
  assert (AreaForRoom (271) == Area::Omega);
  assert (ForArea (AreaForRoom (211)).count == 0);
}

static void checkControls ()
{
  Buttons pad;
  const auto press = [&] (uint16_t bits, bool trigger = false, uint32_t sony = 0) {
    PadFrame frame;
    frame.add (bits, trigger);
    frame.sony (sony);
    return pad.poll (frame);
  };
  assert (press (PadFrame::L3, true) == Action::None);
  assert (press (PadFrame::L3) == Action::None);
  assert (press (PadFrame::R3 | 0x20) == Action::None);
  assert (press (PadFrame::R3) == Action::None);
  assert (pad.poll ({}) == Action::None);
  assert (press (PadFrame::R3) == Action::None);
  press (0);
  assert (press (PadFrame::R3) == Action::Toggle);
  assert (press (PadFrame::R3) == Action::None);
  assert (press (PadFrame::B) == Action::Close);
  assert (press (PadFrame::L3) == Action::Cycle);

  // Physical DualSense Edge + a separate XInput controller in slot 0.
  assert (SonyPad (0x054c, 0x0df2) && SonyPad (0x054c, 0x0ce6));
  assert (!SonyPad (0x2dc8, 0x310b));
  assert (ScanExtraPads (-1, false));
  assert (!ScanExtraPads (-1, true) && !ScanExtraPads (0, false) && !ScanExtraPads (2, true));
  assert (press (0, false, 1 << 11) == Action::Toggle);
  assert (press (0, false, 1 << 11) == Action::None);
  assert (press (0, false, 1 << 2) == Action::Close);
  assert (press (0, false, 1 << 10) == Action::Cycle);
  assert (press (0, false, (1 << 8) | (1 << 11)) == Action::None);
  assert (press (0, false, 1 << 11) == Action::None);
  assert (press (0, false, (1 << 6) | (1 << 10)) == Action::None);
  assert (press (0, false, 1 << 10) == Action::None);
  assert (press (0, true, 1 << 11) == Action::Toggle);
  // Steam Input's mirror can arrive a frame late.
  assert (press (PadFrame::R3, false, 1 << 11) == Action::None);
  assert (press (PadFrame::R3) == Action::None);
  assert (press (0, false, (1 << 6) | (1 << 2)) == Action::Close);
  assert (press (PadFrame::R3 | 0x1) == Action::Toggle);
  assert (PovButtons (0xffff) == 0 && PovButtons (0) == 1 && PovButtons (9000) == 8);
  assert (PovButtons (13500) == 10 && PovButtons (22500) == 6 && PovButtons (27000) == 4);

  State state;
  Snapshot game;
  game.room = 140;
  game.area = AreaForRoom (game.room);
  assert (state.visibleMode (true, game.area) == Mode::Compact);
  state.update (Action::Cycle, game, true, true);
  assert (state.mode == Mode::Full);
  assert (state.visibleMode (false, game.area) == Mode::Off);
  state.update (Action::Cycle, game, false, true);
  assert (state.mode == Mode::Full);
  state.update (Action::Cycle, game, true, true);
  assert (state.mode == Mode::Off);
  game.area = Area::Besaid;
  state.update (Action::Cycle, game, true, true);
  assert (state.mode == Mode::Off);
  game.area = Area::Thunder;
  state.update (Action::Cycle, game, true, true);
  assert (state.mode == Mode::Compact);
  assert (state.visibleMode (true, Area::Besaid) == Mode::Off);
  state.update (Action::Toggle, game, true, false);
  assert (!state.bestiary);
  state.update (Action::Toggle, game, false, true);
  assert (state.bestiary);
  state.update (Action::Toggle, game, true, true);
  assert (!state.bestiary);
  state.update (Action::Toggle, game, true, true);
  state.update (Action::Close, game, true, true);
  assert (!state.bestiary);
  state.update (Action::Toggle, game, true, true);
  for (int room : { 0, 1, 23, 292, 348, 349, 384, 386 })
  {
    game.room = uint16_t (room);
    state.update (Action::Toggle, game, true, true);
    assert (!state.bestiary);
  }
}

static void checkPlacement ()
{
  for (float width : { 800.f, 1280.f, 1920.f, 2560.f, 3440.f, 3840.f })
    for (float height : { 600.f, 720.f, 800.f, 1080.f, 1440.f, 2160.f })
    {
      const auto left = Position (width, height, 430, 326, LightningAnchor (false, false, false));
      const auto right = Position (width, height, 430, 326, LightningAnchor (true, false, true));
      const auto moved = Position (width, height, 430, 326, LightningAnchor (true, true, false));
      const auto beside = Position (width, height, 430, 326, LightningAnchor (false, false, true));
      const auto book = Position (width, height, 748, 986, Anchor::Book);
      assert (left.x >= 0 && left.y >= 0 && left.x + left.w < book.x);
      assert (beside.x > left.x + left.w && beside.x + beside.w <= width / 2);
      assert (LightningAnchor (true, true, true) == Anchor::NextToMap);
      assert (right.x + right.w <= width && right.x > width / 2 && moved.x == left.x);
      assert (book.x > width / 2 && book.x + book.w <= width);
      assert (book.y >= 0 && book.y + book.h <= height && book.y + book.h / 2 == height / 2);
    }
}

static void checkLiveData ()
{
  uint8_t save [0x420c + CaptureSlots] = {}, field [0x4c] = { 1 }, script [256] = {};
  uint32_t language [] = { 0, 3, 1 };
  uint32_t locale = reinterpret_cast<uint32_t> (language);
  const uint32_t ptr = reinterpret_cast<uint32_t> (script);
  memcpy (field + 0x48, &ptr, 4);
  GameData data { save, field, &locale };
  assert (data.textLanguage () == 3);
  const uint16_t book [] = { 501, 420, 211 };
  memcpy (save + 0x3fc, book, sizeof book);
  save [0] = 140;
  save [0x420c + 24] = 3;
  save [0x420c + 6] = 99;
  save [0x3d0c] = 0x40;
  FieldHeader header = {};
  header.name = 64;
  header.end = sizeof script;
  header.eventData = 96;
  header.place = 0x8002;
  header.places = 80;
  memcpy (script, &header, sizeof header);
  memcpy (script + 64, "kami0000", 9);
  script [80] = 179;
  script [96 + 0x12] = 17;
  script [96 + 0x0e] = 25;
  script [96 + 0x08] = 3;
  script [96 + 0x0a] = 11;
  Snapshot game;
  assert (data.sample (game, true, true));
  assert (game.area == Area::Thunder && game.place == 179 && game.minimap);
  assert (game.captured (24) == 3 && game.captured (6) == 10);
  assert (game.lightning.streak == 17 && game.lightning.best == 211);
  assert (game.lightning.hits () == 81 && game.flashFrame == 3);
  save [0] = 162;
  assert (!data.sample (game, true, true)); // Transition with the old script
  memcpy (script + 64, "kami0300", 9);
  assert (data.sample (game, false, true));
  assert (game.lightning.streak == 25 && game.flashFrame == 11);
  script [96 + 0x0e] = 0;
  assert (data.sample (game, false, true));
  assert (!game.lightning.streak && game.lightning.best == 211);
  header.eventData = 255;
  memcpy (script, &header, sizeof header);
  assert (!data.sample (game, false, true));
  memset (field + 0x48, 0xff, 4);
  assert (!data.sample (game, false, true));
  assert (data.sample (game, true, false)); // Capture-only never reads the streak
  locale = 0;
  assert (data.textLanguage () == -1);
}

static void checkDodgeWindow ()
{
  DodgeWindow window;
  Snapshot frame;
  frame.room = 140;
  frame.area = Area::Thunder;
  frame.lightning = { 7, 231, 431, 244 };
  window.settle (frame);
  assert (frame.lightning.hits () == 187);
  for (uint8_t tick = 0; tick < 12; ++tick)
  {
    frame.lightning.bolts = 432;
    frame.flashFrame = tick;
    window.settle (frame);
    assert (frame.lightning.hits () == 187 && frame.lightning.bolts == 431);
  }
  frame.lightning = { 8, 231, 432, 245 };
  frame.flashFrame = 12;
  window.settle (frame);
  assert (frame.lightning.hits () == 187 && frame.lightning.bolts == 432);
  frame.lightning = { 0, 231, 433, 245 };
  window.settle (frame);
  assert (frame.lightning.hits () == 188 && !frame.lightning.streak);
  frame.room = 162;
  frame.flashFrame = 0;
  frame.lightning.bolts = 434;
  window.settle (frame);
  assert (frame.lightning.hits () == 189);
  frame.lightning.bolts = 0;
  assert (frame.lightning.hits () == 0);
}

int main ()
{
  checkRosters ();
  checkControls ();
  checkPlacement ();
  checkLiveData ();
  checkDodgeWindow ();
  puts ("FFX rosters, gamepad edges, independent switches and live field variables passed.");
}
