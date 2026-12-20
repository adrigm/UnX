#include "panel_overlay.h"
#include "panel_memory.h"
#include "panel_render.h"
#include "config.h"
#include "hook.h"
#include "log.h"

#include <atomic>
#include <memory>
#include <atlbase.h>
#include <d3d11.h>
#include <imgui/imgui.h>

__declspec (dllimport) IUnknown* __stdcall SK_Render_GetDevice ();
extern __declspec (dllimport) bool SK_ImGui_Visible;
__declspec (dllimport) void __stdcall SKX_ImGui_RegisterResetCallback (void (__stdcall*) ());

namespace unx { namespace panels {

namespace {

struct Layer {
  CComPtr<ID3D11ShaderResourceView> view;
  float width = 0, height = 0;

  bool upload (ID3D11Device* device, const Image& picture)
  {
    if (picture.empty ()) return false;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = picture.width;
    desc.Height = picture.height;
    desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA pixels = { picture.pixels.data (), desc.Width * 4, 0 };
    CComPtr<ID3D11Texture2D> texture;
    view.Release ();
    if (FAILED (device->CreateTexture2D (&desc, &pixels, &texture)) ||
        FAILED (device->CreateShaderResourceView (texture, nullptr, &view)))
      return false;
    width = float (desc.Width);
    height = float (desc.Height);
    return true;
  }

  void draw (ImDrawList* list, ImVec2 display, Anchor anchor) const
  {
    const auto r = Position (display.x, display.y, width, height, anchor);
    list->AddImage (view.p, ImVec2 (r.x, r.y), ImVec2 (r.x + r.w, r.y + r.h));
  }
};

// At most one job is pending. The worker only sees a snapshot and installed
// files. The render thread owns all live pointers, input, ImGui and D3D calls.
struct Paint {
  std::atomic<bool> ready { false };
  bool ok = false, portraits = false, ps = false, bestiary = false;
  HMODULE module = nullptr;
  std::wstring archive;
  int language = -1;
  Mode mode = Mode::Off;
  Snapshot game;
  std::shared_ptr<Skin> skin;
  Image lightningImage, bestiaryImage;

  void run ()
  {
    if (!skin)
    {
      Archive data;
      if (!data.open (archive)) return;
      skin = std::make_shared<Skin> ();
      if (!skin->load (data, language, ps)) return;
      if (portraits) skin->loadPortraits (data);
    }
    if (mode != Mode::Off)
      lightningImage = DrawLightning (*skin, mode, game.lightning);
    if (bestiary)
      bestiaryImage = DrawBestiary (*skin, game);
    ok = true;
  }

  static void CALLBACK Work (PTP_CALLBACK_INSTANCE instance, void* context)
  {
    auto task = static_cast<Paint*> (context);
    FreeLibraryWhenCallbackReturns (instance, task->module);
    try { task->run (); }
    catch (...) { task->ok = false; }
    task->ready.store (true, std::memory_order_release);
  }

  bool start ()
  {
    // Don't wait under the loader lock, or leave a pending callback into an
    // unloaded plugin when the player exits during the initial resource load.
    if (!GetModuleHandleExW (GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                             reinterpret_cast<LPCWSTR> (&Work), &module))
      return false;
    if (TrySubmitThreadpoolCallback (&Work, this, nullptr)) return true;
    FreeLibrary (module);
    return false;
  }
};

struct Overlay {
  bool enabled = false;
  GameData data;
  std::wstring path;
  Buttons pad;
  Action input = Action::None;
  State state;
  DodgeWindow dodge;
  Layer lightning, bestiary;
  std::unique_ptr<Paint> pending;
  std::shared_ptr<Skin> skin;
  Mode mode = Mode::Off;
  LightningStats stats;
  Snapshot roster;

  void reset ()
  {
    bestiary.view.Release ();
    lightning.view.Release ();
  }

  bool finish (IUnknown* device)
  {
    if (!pending || !pending->ready.load (std::memory_order_acquire)) return true;
    auto task = std::move (pending);
    if (!task->ok) return false;
    if (skin != task->skin)
    {
      reset ();
      skin = task->skin;
      dll_log->Log (L"[Panels] FFX interface language %hs, menu resources ready.", skin->text.labels->locale);
    }
    if (task->mode == Mode::Off && !task->bestiary) return true;
    CComQIPtr<ID3D11Device> d3d (device);
    if (!d3d) return false;
    if (task->mode != Mode::Off)
    {
      if (!lightning.upload (d3d, task->lightningImage)) return false;
      mode = task->mode;
      stats = task->game.lightning;
    }
    if (task->bestiary)
    {
      if (!bestiary.upload (d3d, task->bestiaryImage)) return false;
      roster = task->game;
    }
    return true;
  }

  bool frame (IUnknown* device)
  {
    if (!finish (device)) return false;
    const auto& options = config.panels;
    const auto action = input;
    input = Action::None;
    Snapshot game;
    const bool valid = data.sample (game, options.bestiary && (state.bestiary || action == Action::Toggle),
                                    options.lightning);
    dodge.settle (game);
    const Mode previous = state.mode;
    state.update (action, game, options.lightning, options.bestiary);
    if (previous != state.mode) UNX_SaveLightningMode (int (state.mode));

    const int language = data.textLanguage ();
    if (!Language (language)) return true;
    const bool localized = skin && skin->text.labels->id == language;
    const auto current = state.visibleMode (options.lightning && valid, game.area);
    // A known arena roster only needs save data. Don't make it disappear
    // while the field script for the lightning minigame is being reloaded.
    const bool showBook = state.bestiary && (valid || game.area != Area::Other);
    const bool haveLightning = localized && lightning.view && mode == current;
    const bool haveRoster = localized && bestiary.view && game.area == roster.area &&
                            (game.area != Area::Other || game.place == roster.place);
    const bool changeLightning = current != Mode::Off &&
      (!haveLightning || stats.streak != game.lightning.streak ||
       (current == Mode::Full && !(stats == game.lightning)));
    const bool changeRoster = showBook && (!haveRoster || game.captures != roster.captures);

    if (!pending && (!localized || changeLightning || changeRoster))
    {
      pending = std::make_unique<Paint> ();
      pending->language = language;
      if (localized)
        pending->skin = skin;
      else
      {
        pending->archive = path;
        pending->ps = _wcsnicmp (config.textures.gamepad.c_str (), L"Xbox", 4) != 0;
        pending->portraits = options.bestiary;
      }
      pending->game = game;
      if (changeLightning) pending->mode = current;
      pending->bestiary = changeRoster;
      if (!pending->start ()) return false;
    }

    const bool showLightning = current != Mode::Off && haveLightning;
    if (!showLightning && !(showBook && haveRoster)) return true;

    const auto display = ImGui::GetIO ().DisplaySize;
    if (display.x <= 0 || display.y <= 0) return true;
    constexpr int flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
      ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing |
      ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::SetNextWindowPos (ImVec2 (0, 0));
    ImGui::SetNextWindowSize (display);
    if (ImGui::Begin ("###UnXFieldPanels", nullptr, display, 0.f, flags))
    {
      auto list = ImGui::GetWindowDrawList ();
      const bool bookOpen = showBook && haveRoster;
      const bool right = !_wcsicmp (options.lightning_corner.c_str (), L"right");
      if (showLightning) lightning.draw (list, display, LightningAnchor (right, bookOpen, game.minimap));
      if (bookOpen) bestiary.draw (list, display, Anchor::Book);
    }
    ImGui::End ();
    return true;
  }
};

Overlay overlay;
void (__cdecl* newFrame) () = nullptr;

void __stdcall Reset ()
{
  overlay.reset ();
}

void __cdecl OnFrame ()
{
  newFrame ();
  IUnknown* device = SK_Render_GetDevice ();
  if (!overlay.enabled || !device || SK_ImGui_Visible) return;
  try
  {
    if (overlay.frame (device)) return;
  }
  catch (...) {}
  overlay.enabled = false;
  dll_log->Log (L"[Panels] Failed to load or display FFX resources. Panels disabled for this session.");
}

} // namespace

void Install ()
{
  if (!config.panels.lightning && !config.panels.bestiary) return;
  wchar_t file [MAX_PATH];
  const DWORD length = GetModuleFileNameW (nullptr, file, MAX_PATH);
  if (!length || length >= MAX_PATH) return;
  auto name = wcsrchr (file, L'\\');
  if (!name || _wcsicmp (name + 1, L"FFX.exe")) return;
  name [1] = 0;
  overlay.path = std::wstring (file) + L"data\\FFX_Data.vbf";
  if (!overlay.data.resolve ())
  {
    dll_log->Log (L"[Panels] Unknown FFX memory layout. Field panels disabled.");
    return;
  }

  // Draw after Special K starts its DX11 ImGui frame. Leave its single
  // external draw callback available to ReShade and other plug-ins.
  if (UNX_CreateDLLHook2 (config.system.injector.c_str (), "?ImGui_ImplDX11_NewFrame@@YAXXZ",
                          OnFrame, reinterpret_cast<void**> (&newFrame)) != MH_OK)
  {
    dll_log->Log (L"[Panels] Special K DX11 frame hook unavailable.");
    return;
  }
  SKX_ImGui_RegisterResetCallback (Reset);
  overlay.state.mode = static_cast<Mode> (config.panels.lightning_mode);
  overlay.enabled = true;
  dll_log->Log (L"[Panels] FFX lightning=%d, bestiary=%d.", config.panels.lightning, config.panels.bestiary);
}

bool Enabled () { return overlay.enabled; }

void Poll (const PadFrame& frame)
{
  if (!overlay.enabled) return;
  if (SK_ImGui_Visible)
  {
    overlay.pad.reset ();
    overlay.input = Action::None;
    return;
  }
  overlay.input = overlay.pad.poll (frame);
}

} }
