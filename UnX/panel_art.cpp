#include "panel_art.h"

#include <algorithm>
#include <cmath>

namespace unx { namespace panels {

namespace {

Pixel Rgb565 (uint16_t bits)
{
  return { uint8_t ((bits >> 11) * 255 / 31), uint8_t (((bits >> 5) & 63) * 255 / 63),
           uint8_t ((bits & 31) * 255 / 31), 255 };
}

Pixel Mix (Pixel first, Pixel second, int weight)
{
  return { uint8_t ((first.r * weight + second.r) / (weight + 1)),
           uint8_t ((first.g * weight + second.g) / (weight + 1)),
           uint8_t ((first.b * weight + second.b) / (weight + 1)), 255 };
}

// Expand one BC1 or BC3 block. The archive only needs reading once, on a
// worker. The game never sees an extra draw call per triangle or character.
void DecodeBlock (Image& image, int x, int y, const uint8_t* src, bool bc3)
{
  uint8_t alpha [8] = { 255 };
  uint64_t opacity = 0;
  if (bc3)
  {
    alpha [0] = src [0];
    alpha [1] = src [1];
    const int steps = alpha [0] > alpha [1] ? 7 : 5;
    for (int i = 1; i < steps; i++)
      alpha [i + 1] = uint8_t (((steps - i) * alpha [0] + i * alpha [1]) / steps);
    if (steps == 5)
      alpha [7] = 255;
    memcpy (&opacity, src, 8);
    opacity >>= 16;
    src += 8;
  }
  uint16_t endpoints [2];
  uint32_t colors;
  memcpy (endpoints, src, 4);
  memcpy (&colors, src + 4, 4);
  Pixel palette [4] = { Rgb565 (endpoints [0]), Rgb565 (endpoints [1]) };
  if (bc3 || endpoints [0] > endpoints [1])
  {
    palette [2] = Mix (palette [0], palette [1], 2);
    palette [3] = Mix (palette [1], palette [0], 2);
  }
  else
    palette [2] = Mix (palette [0], palette [1], 1);

  for (int row = y; row < y + 4; ++row)
    for (int col = x; col < x + 4; ++col)
    {
      Pixel color = palette [colors & 3];
      if (bc3) color.a = alpha [opacity & 7];
      image.at (col, row) = color;
      colors >>= 2;
      opacity >>= 3;
    }
}

} // namespace

Image Image::texture (const Bytes& file)
{
  // Steam's Phyre DX11 container puts the base level before the mip chain.
  if (file.size () < 128 || memcmp (file.data (), "RYHP", 4) ||
      memcmp (file.data () + 12, "11XD", 4))
    return {};
  const char name [] = "PTexture2D";
  auto end = file.begin () + (std::min) (file.size (), size_t (4096));
  auto record = std::search (file.begin () + (std::min) (size_t (2400), file.size ()), end, name, name + sizeof name);
  if (record == end) return {};
  const size_t tag = record - file.begin () + sizeof name;
  if (!file.contains (tag, 43)) return {};
  const uint32_t w = file.get<uint32_t> (tag - 99), h = file.get<uint32_t> (tag - 95);
  if (w < 4 || h < 4 || w > 4096 || h > 4096 || w * h > 4194304 || (w | h) % 4)
    return {};
  const auto* fmt = file.data () + tag;
  const bool argb = !memcmp (fmt, "ARGB8", 6);
  const bool bc3 = !memcmp (fmt, "DXT5", 5);
  if (!argb && !bc3 && memcmp (fmt, "DXT1", 5)) return {};
  const size_t start = tag + (argb ? 43 : 42);
  const size_t length = argb ? w * h * 4 : bc3 ? w * h : w * h / 2;
  if (length != file.get<uint32_t> (80) || !file.contains (start, length))
    return {};

  Image image { int (w), int (h) };
  const uint8_t* src = file.data () + start;
  if (argb)
  {
    for (auto& pixel : image.pixels)
    {
      pixel = { src [2], src [1], src [0], src [3] };
      src += 4;
    }
  }
  else
    for (int y = 0; y < image.height; y += 4)
      for (int x = 0; x < image.width; x += 4)
      {
        DecodeBlock (image, x, y, src, bc3);
        src += bc3 ? 16 : 8;
      }
  return image;
}

} }
