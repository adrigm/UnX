#include "panel_text.h"

#include <Windows.h>
#include <cwctype>

namespace unx { namespace panels {

// Only UI introduced by UnX needs translating. All creature and location
// names below come from the same language tables FFX ships with.
const Labels* Language (int id)
{
  static const Labels translations [] = {
    { 0, "jp", L"モンスターリスト", L"つかまえた数", L"この地域にはつかまえられるモンスターがいません。", L"とじる", L"表示変更",
      L"連続回避", L"最高記録", L"落雷数", L"回避数", L"受けた雷", L"剣", L"こんぼう" },
    { 1, "us", L"Bestiary", L"Captures", L"No fiends to capture in this area.", L"Close", L"Change mode",
      L"Current streak", L"Best streak", L"Lightning bolts", L"Dodged", L"Hits", L"Sword", L"Club" },
    { 2, "fr", L"Bestiaire", L"Captures", L"Aucun monstre à capturer dans cette zone.", L"Fermer", L"Changer de mode",
      L"Série en cours", L"Meilleure série", L"Éclairs", L"Éclairs évités", L"Impacts", L"Épée", L"Massue" },
    { 3, "sp", L"Bestiario", L"Capturas", L"No hay monstruos que capturar en esta zona.", L"Cerrar", L"Cambiar modo",
      L"Racha actual", L"Mejor racha", L"Rayos caídos", L"Esquivados", L"Impactos", L"Espada", L"Maza" },
    { 4, "de", L"Bestiarium", L"Gefangen", L"Hier gibt es keine Monster zu fangen.", L"Schließen", L"Modus wechseln",
      L"Aktuelle Serie", L"Beste Serie", L"Blitze", L"Ausgewichen", L"Treffer", L"Schwert", L"Keule" },
    { 5, "it", L"Bestiario", L"Catture", L"Nessun mostro da catturare in questa zona.", L"Chiudi", L"Cambia modalità",
      L"Serie attuale", L"Serie migliore", L"Fulmini caduti", L"Schivati", L"Colpi subiti", L"Spada", L"Clava" },
    { 9, "kr", L"몬스터 도감", L"포획 수", L"이 지역에는 포획할 수 있는 몬스터가 없습니다.", L"닫기", L"모드 변경",
      L"연속 회피", L"최고 기록", L"낙뢰 횟수", L"회피 횟수", L"피격 횟수", L"검", L"곤봉" },
    { 10, "ch", L"魔物一覽", L"捕捉數", L"此區域沒有可捕捉的魔物。", L"關閉", L"切換模式",
      L"連續閃避", L"最高紀錄", L"落雷次數", L"閃避次數", L"被擊中次數", L"劍", L"棍棒" }
  };
  for (const auto& text : translations)
    if (text.id == id) return &text;
  return nullptr;
}

namespace {

// FFX's western and CJK tables are UTF-8 lists of characters. In field
// strings, pages of 208 characters extend the single-byte alphabet.
std::wstring Decode (const Bytes& data, size_t pos, const std::wstring& alphabet)
{
  std::wstring text;
  while (pos < data.size () && text.size () < 128)
  {
    size_t code = data [pos++];
    if (!code) return text;
    size_t index = 0;
    if (code == 4 && pos < data.size ())
    {
      index = 0x410;
      code = data [pos++];
    }
    if (code >= 0x2c && code < 0x30 && pos < data.size ())
    {
      index += (code - 0x2b) * 0xd0;
      code = data [pos++];
    }
    if (code < 0x30 || index + code - 0x30 >= alphabet.size ())
      return {};
    text += alphabet [index + code - 0x30];
  }
  return {};
}

std::vector<std::wstring> Dictionary (const Bytes& data, size_t group,
                                      const std::wstring& alphabet)
{
  std::vector<std::wstring> names;
  const size_t start = data.get<uint32_t> (group * 4);
  if (!start || !data.contains (start, 2)) return names;
  const size_t length = data.get<uint16_t> (start);
  if (length % 4 || !data.contains (start, length)) return names;
  for (size_t i = 0; i < length; i += 4)
    names.push_back (Decode (data, start + data.get<uint16_t> (start + i), alphabet));
  return names;
}

bool ReadMonsters (Text& text, const Bytes& monsters)
{
  const unsigned first = monsters.get<uint16_t> (8);
  const unsigned last = monsters.get<uint16_t> (10);
  const size_t stride = monsters.get<uint16_t> (12);
  const size_t base = monsters.get<uint32_t> (16);
  if (last < first || last > 511 || stride != 128 || base != 20 ||
      !monsters.contains (base, stride * (last - first + 1)))
    return false;
  const size_t strings = base + stride * (last - first + 1);
  for (unsigned id = first; id <= last; ++id)
  {
    const size_t row = base + stride * (id - first);
    const unsigned slot = monsters.get<uint16_t> (row + 0x78);
    // Skip the dummy m000, non-arena records and duplicate battle variants.
    if (!id || slot >= CaptureSlots || slot == 43 || slot == 59 || text.fiends [slot].model)
      continue;
    auto& fiend = text.fiends [slot];
    fiend.model = static_cast<uint16_t> (id);
    fiend.name = Decode (monsters, strings + monsters.get<uint16_t> (row), text.alphabet);
    if (fiend.name.empty ()) return false;
    if (slot == 77 || slot == 78)
      fiend.name += std::wstring (L" (") + (slot == 77 ? text.labels->sword : text.labels->club) + L")";
  }
  return true;
}

} // namespace

bool Text::load (const Archive& archive, int language)
{
  *this = {};
  labels = Language (language);
  if (!labels) return false;
  const std::string root = "ffx_ps2/ffx/master/";
  const std::string locale = root + "new_" + labels->locale + "pc/";
  const char* table = language == 0 || language >= 9 ? labels->locale : "us";
  const Bytes map = archive.read (root + "jppc/ffx_encoding/ffxsjistbl_" + table + ".bin", 65536);
  if (map.empty ()) return false;
  alphabet.resize (map.size ());
  const int count = MultiByteToWideChar (CP_UTF8, MB_ERR_INVALID_CHARS,
    reinterpret_cast<const char*> (map.data ()), int (map.size ()), &alphabet [0], int (alphabet.size ()));
  if (count <= 0) return false;
  alphabet.resize (count);

  const Bytes dict = archive.read (locale + "menu/macrodic.dcp", 262144);
  places = Dictionary (dict, 11, alphabet);
  const auto regions = Dictionary (dict, 13, alphabet);
  if (places.size () <= 317 || regions.size () <= 59) return false;
  const auto sin = places [309].substr (0, places [309].find_first_of (L"/-・"));
  areas = { regions [8], regions [15], regions [28], regions [33],
            places [132], regions [40], regions [41], regions [46],
            regions [57], places [274], regions [59], sin, places [317] };
  for (auto& name : areas)
  {
    while (!name.empty () && name.back () == L' ') name.pop_back ();
    if (name.empty ()) return false;
    name [0] = wchar_t (towupper (name [0]));
  }
  for (int i = 1; i <= 3; ++i)
    if (!ReadMonsters (*this, archive.read (locale + "battle/kernel/monster" +
                                           std::to_string (i) + ".bin", 262144)))
      return false;
  for (unsigned slot = 0; slot < CaptureSlots; ++slot)
    if (slot != 43 && slot != 59 && !fiends [slot].model)
      return false;
  return true;
}

const std::wstring& Text::title (const Snapshot& game) const
{
  static const std::wstring empty;
  if (game.area != Area::Other)
    return areas [unsigned (game.area)];
  return game.place && game.place < places.size () ? places [game.place] : empty;
}

} }
