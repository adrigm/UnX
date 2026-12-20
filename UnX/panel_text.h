#pragma once

#include "panel_state.h"
#include "game_archive.h"

namespace unx { namespace panels {

struct Labels {
  int id;
  const char* locale;
  const wchar_t *bestiary, *captures, *empty, *close, *mode;
  const wchar_t *streak, *best, *bolts, *dodged, *hits;
  const wchar_t *sword, *club;
};

const Labels* Language (int id);

struct Fiend {
  std::wstring name;
  uint16_t model = 0;
};

struct Text {
  const Labels* labels = nullptr;
  std::wstring alphabet;
  std::array<Fiend, CaptureSlots> fiends;
  std::array<std::wstring, unsigned (Area::Other)> areas;
  std::vector<std::wstring> places;

  bool load (const Archive& archive, int language);
  const std::wstring& title (const Snapshot& game) const;
};

} }
