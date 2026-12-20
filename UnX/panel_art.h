#pragma once

#include "game_archive.h"

namespace unx { namespace panels {

struct Pixel {
  uint8_t r, g, b, a;
};
static_assert (sizeof (Pixel) == 4, "RGBA8");

struct Image {
  int width = 0, height = 0;
  std::vector<Pixel> pixels;

  Image () = default;
  Image (int w, int h) : width (w), height (h), pixels (w * h) {}
  bool empty () const { return pixels.empty (); }
  const Pixel& at (int x, int y) const { return pixels [y * width + x]; }
  Pixel& at (int x, int y) { return pixels [y * width + x]; }

  static Image texture (const Bytes& phyre);
};

Image Portrait (const Archive& archive, uint16_t model);

} }
