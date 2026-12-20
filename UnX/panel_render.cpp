#include "panel_render.h"

#include <algorithm>
#include <cmath>

namespace unx { namespace panels {

namespace {

const std::string menuRoot = "ffx_data/gamedata/ps3data/menu";

Image Menu (const Archive& archive, const std::string& path)
{
  auto image = Image::texture (archive.read (menuRoot + path + ".dds.phyre"));
  // Menu UVs in Phyre start at the bottom of the texture.
  for (int y = 0; y < image.height / 2; ++y)
    for (int x = 0; x < image.width; ++x)
      std::swap (image.at (x, y), image.at (x, image.height - 1 - y));
  return image;
}

Image Region (const Image& image, int x, int y, int width, int height)
{
  if (image.width < x + width || image.height < y + height)
    return {};
  Image copy (width, height);
  for (int i = 0; i < height; ++i)
    std::copy_n (&image.at (x, y + i), width, &copy.at (0, i));
  return copy;
}

} // namespace

bool Font::load (const Archive& archive, const Text& text)
{
  if (!text.labels) return false;
  asian = text.labels->id == 0 || text.labels->id >= 9;
  const std::string language = asian ? text.labels->locale : "us";
  const std::string directory = (asian ? "new_" : "") + language;
  const auto table = archive.read ("ffx_ps2/ffx/master/" + directory + "pc/menu/base.ftc", 65536);
  const size_t count = table.get<uint32_t> (52);
  const size_t start = table.get<uint32_t> (48);
  // The atlas rounds its last row up. Chinese and Korean only store
  // advance widths for the characters actually used.
  if (!count || count > 2304 || count % 18 || count < text.alphabet.size () ||
      !table.contains (start, text.alphabet.size ()) || memcmp (table.data (), "FTCX", 4))
    return false;
  alphabet = text.alphabet;
  widths.assign (table.begin () + start, table.begin () + start + alphabet.size ());
  rows = int (count / 18);

  for (int i = 0; i < 2; ++i)
  {
    const std::string suffix = language == "jp" ? "" : "_" + language;
    pages [i] = Menu (archive, suffix + "/base_ftc/d3d11/font_0_" + std::to_string (i));
    if (pages [i].width != 512 || pages [i].height != (asian ? 4096 : 1024))
      return false;
  }
  return true;
}

size_t Font::glyph (wchar_t character) const
{
  if (asian && character >= 32 && character <= 126)
    character = character == ' ' ? L'　' : wchar_t (character + 0xfee0);
  return alphabet.find (character);
}

bool Font::supports (const std::wstring& string) const
{
  for (wchar_t c : string)
    if (glyph (c) == std::wstring::npos) return false;
  return true;
}

bool Skin::load (const Archive& archive, int language, bool ps)
{
  if (!text.load (archive, language) || !font.load (archive, text)) return false;
  playstation = ps;
  stone = Menu (archive, "/d3d11/stonetexture");
  frame = Region (Menu (archive, "/d3d11/meswin"), 385, 415, 65, 65);
  title = Region (Menu (archive, "/d3d11/menu_new"), 1120, 0, 474, 60);
  const auto icons = Menu (archive, "/d3d11/icon");
  book = Region (icons, 541, 152, 55, 59);
  circle = Region (icons, 96, 224, 44, 44);
  const auto pad = Menu (archive, "/d3d11/pad_icon");
  button = Region (pad, 68, 0, 34, 34);
  stick = Region (icons, 895, 222, 70, 70);
  return !stone.empty () && !frame.empty () && !title.empty () && !book.empty () &&
         !circle.empty () && !button.empty () && !stick.empty ();
}

void Skin::loadPortraits (const Archive& archive)
{
  for (size_t i = 0; i < portraits.size (); ++i)
    if (text.fiends [i].model)
      portraits [i] = Portrait (archive, text.fiends [i].model);
}

namespace {

constexpr Pixel White = { 255, 255, 255, 255 };
constexpr Pixel Aqua  = { 141, 244, 255, 255 };
constexpr Pixel Gold  = { 255, 223, 104, 255 };
constexpr Pixel Ink   = { 10, 9, 29, 225 };

void Over (Pixel& dest, Pixel src)
{
  if (!src.a) return;
  if (!dest.a || src.a == 255)
  {
    dest = src;
    return;
  }
  const int old = dest.a * (255 - src.a) / 255;
  const int opacity = old + src.a;
  dest = { uint8_t ((src.r * src.a + dest.r * old) / opacity),
           uint8_t ((src.g * src.a + dest.g * old) / opacity),
           uint8_t ((src.b * src.a + dest.b * old) / opacity), uint8_t (opacity) };
}

Pixel Lerp (Pixel a, Pixel b, int weight)
{
  return { uint8_t (a.r + ((b.r - a.r) * weight >> 8)), uint8_t (a.g + ((b.g - a.g) * weight >> 8)),
           uint8_t (a.b + ((b.b - a.b) * weight >> 8)), uint8_t (a.a + ((b.a - a.a) * weight >> 8)) };
}

Pixel Sample (const Image& image, float x, float y)
{
  x = (std::max) (0.f, (std::min) (float (image.width - 1), x));
  y = (std::max) (0.f, (std::min) (float (image.height - 1), y));
  const int i = int (x), j = int (y);
  const int u = (std::min) (image.width - 1, i + 1), v = (std::min) (image.height - 1, j + 1);
  const int t = int ((x - i) * 256);
  return Lerp (Lerp (image.at (i, j), image.at (u, j), t),
               Lerp (image.at (i, v), image.at (u, v), t), int ((y - j) * 256));
}

struct Canvas : Image {
  const Skin& skin;

  Canvas (const Skin& style, int w, int h) : Image (w, h), skin (style) {}

  void put (int x, int y, Pixel color)
  {
    if (unsigned (x) < unsigned (width) && unsigned (y) < unsigned (height))
      Over (at (x, y), color);
  }

  void sprite (const Image& source, int x, int y, int w, int h, bool shadow = false)
  {
    if (source.empty ()) return;
    for (int j = 0; j < h; ++j)
      for (int i = 0; i < w; ++i)
      {
        const auto color = Sample (source, (i + .5f) * source.width / w - .5f,
                                   (j + .5f) * source.height / h - .5f);
        if (shadow && color.a)
          put (x + i + 2, y + j + 3, { 8, 8, 28, uint8_t (color.a / 2) });
        put (x + i, y + j, color);
      }
  }

  void label (const std::wstring& line, int x, int center, int heightPx, int available,
              Pixel tint = White, bool right = false);
  void background (int header);
  void rule (int y, int margin, int alpha);
  void hint (const wchar_t* key, const wchar_t* text, int y, bool close);
  void bolt (int x, int y);
};

// The two atlases interleave even and odd glyphs. Each logical row has
// 18 cells of 56 units. The row height differs across all four typefaces.
void Canvas::label (const std::wstring& line, int x, int center, int heightPx, int available,
                    Pixel tint, bool right)
{
  const auto& font = skin.font;
  std::vector<size_t> letters;
  int units = 0;
  for (const wchar_t c : line)
  {
    auto index = font.glyph (c);
    if (index >= font.widths.size ()) continue;
    units += font.widths [index] + 2;
    letters.push_back (index);
  }
  if (!units) return;
  const float scale = (std::min) (float (heightPx) / 76, float (available) / units);
  const float lineHeight = float (font.pages [0].height) / font.rows;
  const int widthPx = int (std::ceil (56 * scale));
  const int start = right ? x - int (units * scale) : x;
  const int top = center - heightPx / 2 - (font.asian ? heightPx / 14 : 0);

  for (int pass = 0; pass <= 1; ++pass)
  {
    int advance = 0;
    for (auto index : letters)
    {
      const auto& page = font.pages [index & 1];
      const int origin = start + int (advance * scale + .5f);
      advance += font.widths [index] + 2;
      if (index == 10) continue;
      const int col = int (index % 18 / 2) * 56;
      const float row = int (index / 18) * lineHeight;
      for (int j = 0; j < heightPx; ++j)
        for (int i = 0; i < widthPx; ++i)
        {
          const auto pixel = Sample (page, col + (i + .5f) * 56 / widthPx - .5f,
                                     row + (j + .5f) * lineHeight / heightPx - .5f);
          if (!pixel.a) continue;
          const int px = origin + i, py = top + j;
          if (!pass)
          {
            const Pixel shadow = { Ink.r, Ink.g, Ink.b, uint8_t (pixel.a * Ink.a / 255) };
            put (px + 1, py + 2, shadow);
            put (px - 1, py, shadow);
            put (px + 1, py, shadow);
            put (px, py - 1, shadow);
          }
          else
            put (px, py, { uint8_t (pixel.r * tint.r / 255), uint8_t (pixel.g * tint.g / 255),
                           uint8_t (pixel.b * tint.b / 255), uint8_t (pixel.a * tint.a / 255) });
        }
    }
  }
}

void Canvas::background (int header)
{
  const int w = width - 6, h = height - 6;
  for (int y = 0; y < h; ++y)
  {
    const Pixel gradient = Lerp ({ 117, 106, 176, 229 }, { 46, 37, 85, 227 }, 256 * y / h);
    for (int x = 0; x < w; ++x)
    {
      if (x + 6 >= w || y + 6 >= h) at (x + 6, y + 6) = { 5, 5, 17, 128 };
      const auto stone = skin.stone.at (x % skin.stone.width, y % skin.stone.height);
      const int light = (int (stone.r) - 138) / 3;
      at (x, y) = { uint8_t (gradient.r + light), uint8_t (gradient.g + light),
                    uint8_t (gradient.b + light), gradient.a };
    }
  }
  if (header) sprite (skin.title, 3, 3, w - 6, header);
  // Nine-slice the native message window: the frame stays sharp even for
  // a full twelve-row roster and never stretches the four corner ornaments.
  auto edge = [] (int p, int size) { return p < 9 ? p : p >= size - 9 ? 65 - (size - p) : 32; };
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      if (x < 9 || x >= w - 9 || y < 9 || y >= h - 9)
        put (x, y, skin.frame.at (edge (x, w), edge (y, h)));
}

void Canvas::rule (int y, int margin, int alpha)
{
  const int end = width - 6 - margin;
  for (int x = margin; x < end; ++x)
  {
    const int a = alpha * (std::min) ({ 36, x - margin, end - x }) / 36;
    put (x, y, { 11, 9, 41, uint8_t (a) });
    put (x, y + 1, { 219, 220, 247, uint8_t (a) });
  }
}

void Canvas::hint (const wchar_t* key, const wchar_t* text, int y, bool close)
{
  const int x = 22;
  sprite (skin.stick, x, y - 19, 38, 38);
  label (key, x + 5, y, 27, 29);
  if (close)
  {
    label (L"/", x + 45, y, 32, 16);
    sprite (skin.playstation ? skin.circle : skin.button, x + 63, y - 19, 38, 38);
  }
  const int start = close ? x + 111 : x + 49;
  label (text, start, y, 34, width - start - 24);
}

void Canvas::bolt (int x, int y)
{
  // Gold elemental symbol, outlined to remain readable during a flash.
  for (int pass = 0; pass <= 1; ++pass)
    for (int row = 0; row < 48; ++row)
    {
      const int left = row < 27 ? 14 - row / 2 : 20 - row / 4;
      const int right = row < 20 ? 32 - row * 2 / 3 : 32 - (row - 20) * 5 / 6;
      for (int col = left; col < right; ++col)
      {
        const int px = x + col, py = y + row;
        if (!pass)
        {
          put (px - 1, py, Ink); put (px + 1, py, Ink);
          put (px, py - 1, Ink); put (px + 1, py + 2, Ink);
        }
        else
          put (px, py, Lerp ({ 255, 255, 172, 255 }, { 255, 146, 12, 255 }, row * 5));
      }
    }
}

std::wstring Ratio (unsigned captured, unsigned target)
{
  return std::to_wstring (captured) + L"/" + std::to_wstring (target);
}

} // namespace

Image DrawLightning (const Skin& skin, Mode mode, const LightningStats& stats)
{
  if (mode == Mode::Off || !skin.text.labels || skin.frame.empty ()) return {};
  const auto& ui = *skin.text.labels;
  const auto current = std::to_wstring (stats.streak);
  const auto accent = stats.streak >= 200 ? Gold : White;
  if (mode == Mode::Compact)
  {
    Canvas panel (skin, 172, 82);
    panel.background (70);
    panel.bolt (18, 14);
    panel.label (current, 145, 38, 58, 84, accent, true);
    return panel;
  }

  Canvas panel (skin, 430, 326);
  panel.background (67);
  panel.bolt (22, 12);
  panel.label (ui.streak, 68, 36, 42, 212);
  panel.label (current, 398, 36, 52, 110, accent, true);
  const wchar_t* labels [] = { ui.best, ui.bolts, ui.dodged, ui.hits };
  const unsigned values [] = { stats.best, stats.bolts, stats.dodged, stats.hits () };
  for (int i = 0; i < 4; ++i)
  {
    const int center = 101 + i * 44;
    panel.label (labels [i], 27, center, 39, 242, Aqua);
    panel.label (std::to_wstring (values [i]), 398, center, 40, 116, i == 0 ? Gold : White, true);
  }
  panel.rule (258, 8, 151);
  panel.hint (L"L3", ui.mode, 286, false);
  return panel;
}

Image DrawBestiary (const Skin& skin, const Snapshot& game)
{
  if (!skin.text.labels || skin.frame.empty ()) return {};
  const auto& ui = *skin.text.labels;
  const auto& list = ForArea (game.area);
  constexpr int row = 66;
  const int count = int (list.count);
  const int bottom = count ? 126 + count * row : 174;
  Canvas panel (skin, 748, bottom + 68);
  panel.background (66);
  panel.sprite (skin.book, 22, 12, 46, 49, true);
  panel.label (ui.bestiary, 82, 36, 44, 196, Gold);
  panel.label (skin.text.title (game), 713, 36, 43, 418, White, true);
  if (!count)
    panel.label (ui.empty, 31, 119, 39, 680);
  else
  {
    unsigned total = 0;
    for (int i = 0; i < count; ++i) total += game.captured (list.slots [i]);
    panel.label (ui.captures, 31, 95, 37, 365, Aqua);
    panel.label (Ratio (total, count * CaptureLimit), 707, 95, 37, 174, Aqua, true);
    panel.rule (119, 8, 158);
    for (int i = 0; i < count; ++i)
    {
      const auto slot = list.slots [i];
      const unsigned n = game.captured (slot);
      const int y = 124 + row * i + row / 2;
      if (i) panel.rule (y - row / 2, 20, 53);
      panel.sprite (skin.portraits [slot], 34, y - 30, 62, 60, true);
      panel.label (skin.text.fiends [slot].name, 120, y, 42, 435);
      panel.label (Ratio (n, CaptureLimit), 707, y, 43, 128, n == CaptureLimit ? Gold : White, true);
    }
  }
  panel.rule (bottom, 8, 162);
  panel.hint (L"R3", ui.close, bottom + 29, true);
  return panel;
}

} }
