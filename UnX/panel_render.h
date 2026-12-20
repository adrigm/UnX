#pragma once

#include "panel_art.h"
#include "panel_text.h"

namespace unx { namespace panels {

struct Font {
  Image pages [2];
  std::wstring alphabet;
  Bytes widths;
  int rows = 0;
  bool asian = false;

  bool load (const Archive& archive, const Text& text);
  size_t glyph (wchar_t character) const;
  bool supports (const std::wstring& string) const;
};

// Resources are immutable once published to the swap chain thread.
struct Skin {
  Text text;
  Font font;
  Image stone, frame, title, book, circle, button, stick;
  std::array<Image, CaptureSlots> portraits;
  bool playstation = false;

  bool load (const Archive& archive, int language, bool ps);
  void loadPortraits (const Archive& archive);
};

Image DrawLightning (const Skin& skin, Mode mode, const LightningStats& stats);
Image DrawBestiary (const Skin& skin, const Snapshot& game);

} }
