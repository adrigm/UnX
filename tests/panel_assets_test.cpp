#include "../UnX/panel_render.h"

#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace unx::panels;

static void checkTexture ()
{
  // A single, solid red BC1 block in a synthetic Phyre container.
  constexpr size_t tag = 2432;
  Bytes data (tag + 42 + 8);
  memcpy (data.data (), "RYHP", 4);
  memcpy (data.data () + 12, "11XD", 4);
  memcpy (data.data () + tag - 11, "PTexture2D", 11);
  data [tag - 99] = data [tag - 95] = 4;
  memcpy (data.data () + tag, "DXT1", 5);
  data [80] = 8;
  data [tag + 43] = 0xf8;
  const auto image = Image::texture (data);
  assert (image.width == 4 && image.height == 4);
  for (const auto& pixel : image.pixels)
    assert (pixel.r == 255 && !pixel.g && !pixel.b && pixel.a == 255);
  data.pop_back ();
  assert (Image::texture (data).empty ());
  data [tag - 99] = 255;
  assert (Image::texture (data).empty ());
  assert (Image::texture ({}).empty ());
}

static void checkArt (const Skin& skin)
{
  const auto& ui = *skin.text.labels;
  for (auto line : { ui.bestiary, ui.captures, ui.empty, ui.close, ui.mode, ui.streak,
                     ui.best, ui.bolts, ui.dodged, ui.hits, L"L3 R3 0123456789/10" })
    assert (skin.font.supports (line));
  for (const auto& area : skin.text.areas) assert (skin.font.supports (area));
  for (const auto& monster : skin.text.fiends) assert (skin.font.supports (monster.name));

  const LightningStats stats { 200, 201, 321, 302 };
  assert (DrawLightning (skin, Mode::Off, stats).empty ());
  const auto compact = DrawLightning (skin, Mode::Compact, stats);
  const auto full = DrawLightning (skin, Mode::Full, stats);
  assert (compact.width == 172 && compact.height == 82);
  assert (full.width == 430 && full.height == 326);
  Snapshot frame;
  for (unsigned i = 0; i <= unsigned (Area::Other); ++i)
  {
    frame.area = static_cast<Area> (i);
    const auto panel = DrawBestiary (skin, frame);
    assert (panel.width == 748 && panel.height <= 986 && panel.height >= 240);
    const auto& list = ForArea (frame.area);
    if (!list.count) continue;
    frame.captures [list.slots [0]] = CaptureLimit;
    const auto updated = DrawBestiary (skin, frame);
    assert (panel.pixels.size () == updated.pixels.size ());
    assert (memcmp (panel.pixels.data (), updated.pixels.data (), panel.pixels.size () * sizeof (Pixel)));
  }
}

int wmain (int argc, wchar_t** argv)
{
  checkTexture ();
  assert (!Language (-1) && !Language (11));
  assert (std::wstring (Language (3)->streak) == L"Racha actual");
  assert (std::wstring (Language (0)->bestiary) == L"モンスターリスト");

  Archive missing;
  assert (missing.read ("missing").empty ());
  Skin skin;
  assert (!skin.load (missing, 3, true));
  assert (Portrait (missing, 0).empty () && Portrait (missing, 1).empty ());
  if (argc == 1)
  {
    puts ("Panel language and missing archive checks passed. Supply -GameDirectory for local assets.");
    return 0;
  }

  Archive game;
  assert (game.open (argv [1]));
  assert (game.read ("ffx_ps2/ffx/master/new_uspc/battle/kernel/monster1.bin", 16).empty ());
  for (int id : { 0, 1, 2, 3, 4, 5, 9, 10 })
  {
    assert (skin.load (game, id, id != 1));
    const auto& text = skin.text;
    if (id == 0)
    {
      skin.loadPortraits (game);
      for (unsigned i = 0; i < CaptureSlots; ++i)
      {
        const auto& image = skin.portraits [i];
        if (i == 43 || i == 59) { assert (image.empty ()); continue; }
        assert (image.width == 88 && image.height == 88);
        assert (std::count_if (image.pixels.begin (), image.pixels.end (),
                                [] (Pixel p) { return p.a > 0; }) > 100);
      }
      puts ("All 102 capture portraits rendered.");
    }
    for (const auto& area : text.areas) assert (!area.empty ());
    for (unsigned i = 0; i < CaptureSlots; i++)
      if (i != 43 && i != 59)
        assert (!text.fiends [i].name.empty () && text.fiends [i].model);
    assert (text.fiends [77].name != text.fiends [78].name);
    assert (text.fiends [3].model == 4 && text.fiends [60].model == 71);
    if (id == 3)
    {
      assert (text.areas [unsigned (Area::Thunder)] == L"Llanura de los Rayos");
      assert (text.fiends [24].name == L"Gecko");
      assert (text.fiends [89].name == L"Máscara");
      assert (text.fiends [87].name == L"Cactilio X");
    }
    if (id == 1) assert (text.fiends [24].name == L"Melusine");
    checkArt (skin);
    printf ("FFX %s: all 13 areas, 102 localized fiends, glyphs and panel layouts passed.\n", text.labels->locale);
  }
}
