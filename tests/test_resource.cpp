// Standalone fixture. Never run game code. Use the real panel bytes in private heap storage.
#include "scaleform/scaleform_resource_patch.cpp"
#include "features/navigation_search/search_keyboard.cpp"
#include "features/radio/catalog.h"
#include "compatibility/game_builds.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace edui_plus::scaleform_resource_patch;
namespace fs = std::filesystem;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

struct Movie {
  void *bytes;
  DWORD count;
  unsigned char padding[52]{};
};

resource_entry fixture{};
__declspec(noinline) resource_entry *__fastcall lookup(void *, cobra_string **, uint32_t id) {
  return id == 42 ? &fixture : nullptr;
}
void print(std::wstring_view message) noexcept { std::wcout << message << '\n'; }

// Read the method id used to create the function BEFORE SetMember(name).
// The next id belongs to the next name, even when the two are adjacent.
unsigned registered_method(HMODULE image, const char *expected) {
  auto *base = reinterpret_cast<const unsigned char *>(image);
  auto *dos = reinterpret_cast<IMAGE_DOS_HEADER const *>(base);
  CHECK(dos->e_magic == IMAGE_DOS_SIGNATURE);
  auto *nt = reinterpret_cast<IMAGE_NT_HEADERS64 const *>(base + dos->e_lfanew);
  CHECK(nt->Signature == IMAGE_NT_SIGNATURE && nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC);
  auto *section = IMAGE_FIRST_SECTION(const_cast<IMAGE_NT_HEADERS64 *>(nt));
  unsigned char const *text_section{};
  size_t text_size{};
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
    if (memcmp(section->Name, ".text", 5) == 0) {
      text_section = base + section->VirtualAddress;
      text_size = section->Misc.VirtualSize;
      break;
    }
  }
  CHECK(text_section && text_size);
  auto dword = [](const unsigned char *p) {
    int32_t value{};
    memcpy(&value, p, sizeof(value));
    return value;
  };
  int slot = -1;
  for (auto *pc = text_section; pc < text_section + text_size; ++pc) {
    if (!memcmp(pc, "\x41\xb9", 2)) slot = dword(pc + 2);  // mov r9d, id
    if (memcmp(pc, "\xff\x90\x28\x01\x00\x00", 6) || slot < 0) continue;
    for (auto *name = pc + 6; name < pc + 45; ++name) {
      if (memcmp(name, "\x4c\x8d\x05", 3)) continue;
      auto *method_name = reinterpret_cast<const char *>(name + 7 + dword(name + 3));
      if (!strcmp(method_name, expected)) {
        CHECK(slot < 34);
        std::cout << expected << " registered slot " << slot << std::endl;
        return static_cast<unsigned>(slot);
      }
      break;
    }
    slot = -1;
  }
  throw std::runtime_error("reviewed GFx binding missing");
}

unsigned param_slot{}, event_slot{}, font_slot{};
void test_binding(HMODULE image, edui_plus::compatibility::game_build_profile const &build) {
  namespace kb = edui_plus::search_keyboard;
  param_slot = registered_method(image, "GetGenericParam");
  event_slot = registered_method(image, "SendEventToGame");
  font_slot = registered_method(image, "GetMappedFontName");
  CHECK(param_slot == build.get_generic_param_method);
  kb::get_parameter_method = param_slot;
  CHECK(font_slot != param_slot && event_slot != param_slot);
  // Both the binding and the dispatcher's number-return case must agree.
  auto *base = reinterpret_cast<const unsigned char *>(image);
  uint32_t branch{};
  memcpy(&branch, base + build.communication_dispatch_rva + 0x850 + 4 * param_slot, sizeof(branch));
  CHECK(branch == build.communication_dispatch_rva + 0x6f9);
  CHECK(!memcmp(base + branch, "\x48\x8b\x42\x20\x8b\x48\x18\x48\x8b\x50\x20", 11));
  CHECK(!memcmp(base + build.communication_dispatch_rva + 0x798,
                "\xf2\x0f\x11\x77\x20\xba\x05\x00\x00\x00", 10));
}

namespace kb = edui_plus::search_keyboard;
unsigned forwarded{};
HWND fixture_window{};
HWND WINAPI private_foreground() { return fixture_window; }
void __fastcall count_forward(void *, kb::GfxCall const *) { ++forwarded; }

#ifdef EDUI_PLUS_RADIO
void test_radio_bridge() {
  namespace radio = edui_plus::radio::bridge;
  auto dir = fs::temp_directory_path() / ("EDUI-Plus-bridge-" + std::to_string(GetCurrentProcessId()));
  CHECK(fs::create_directory(dir));
  const auto ini = dir / "EDUI-Plus.ini";
  auto path = dir.u8string();
  std::ofstream(ini, std::ios::binary)
      << "[Radio]\ndefault_source=local\nvolume=0\ninclude_default_stations=0\n"
         "[Radio.Station.1]\nname=ABC Private\nurl=https://example.invalid/stream\n"
         "[Radio.Folder.1]\npath=" << reinterpret_cast<char const *>(path.c_str()) << '\n';
  static std::atomic<unsigned> logs{};
  static std::atomic<bool> unexpected_log{};
  radio::configure(ini.native(), [](std::wstring_view line) noexcept {
    ++logs;
    if (line != L"radio: native panel requested a catalog refresh") unexpected_log = true;
  });
  auto const saved_method = kb::get_parameter_method;
  auto const saved_dispatch = kb::original_communication_dispatch;
  kb::get_parameter_method = 27;
  kb::original_communication_dispatch = count_forward;
  int owner{};
  kb::GfxValue arg{}, result{};
  char const *key = "EDUI-Plus.Radio.Refresh";
  arg.type = 0x46;
  arg.managed_string = &key;
  kb::GfxCall call{&result, nullptr, nullptr, nullptr, &arg, 1, 0, kb::get_parameter_method};
  auto passthrough = [&] {
    const auto before = forwarded;
    const auto type = result.type;
    result.number = 42;
    kb::communication_dispatch(&owner, &call);
    CHECK(forwarded == before + 1 && result.type == type && result.number == 42 && !logs);
  };
  call.method = 4;
  passthrough();
  call.method = kb::get_parameter_method;
  call.argument_count = 2;
  passthrough();
  call.argument_count = 1;
  call.result = nullptr;
  passthrough();
  call.result = &result;
  result.type = 0x46;
  passthrough();
  result.type = 0;
  arg.type = 5;
  passthrough();
  arg.type = 0x46;
  for (auto name : {"EDUI-Plus.Radio", "EDUI-Plus.Radio.", "EDUI-Plus.Radio.Unknown",
                    "EDUI-Plus.Radio.Open", "EDUI-Plus.Search.Refresh", "EDUI-Plus.radio.Refresh",
                    "EDUI-Plus.Radio.Play.bad", "EDUI-Plus.Radio.RefreshExtra",
                    "EDUI-Plus.Radio.Play.222222222222222222222222222222222222222222222222"}) {
    key = name;
    passthrough();
  }
  const auto before = forwarded;
  auto request = [&](char const *name) {
    key = name;
    result = {};
    kb::communication_dispatch(&owner, &call);
    CHECK(result.type == 5 && forwarded == before);
    return result.number;
  };
  CHECK(request("EDUI-Plus.Search.PanelVersion") == 1);
  CHECK(request("EDUI-Plus.Radio.Version") == 1);
  CHECK(request("EDUI-Plus.Radio.Revision") == 0 && !logs);
  CHECK(request("EDUI-Plus.Radio.Refresh") == 1);
  const auto deadline = GetTickCount64() + 5000;
  while (request("EDUI-Plus.Radio.Loading")) {
    CHECK(GetTickCount64() < deadline);
    Sleep(5);
  }
  CHECK(request("EDUI-Plus.Radio.Default") == 2 && request("EDUI-Plus.Radio.Revision") == 1);
  CHECK(request("EDUI-Plus.Radio.Count.1") == 1 && request("EDUI-Plus.Radio.Count.2") == 0);
  CHECK(request("EDUI-Plus.Radio.Last.1") == -1 && request("EDUI-Plus.Radio.Last.2") == -1);
  CHECK(request("EDUI-Plus.Radio.Browse.0") && request("EDUI-Plus.Radio.Browse.1"));
  CHECK(request("EDUI-Plus.Radio.Title.1.0.0") == 0x004300420041ULL);
  CHECK(!request("EDUI-Plus.Radio.State") && !request("EDUI-Plus.Radio.Failed"));
  CHECK(request("EDUI-Plus.Radio.VolumeUp") && request("EDUI-Plus.Radio.Volume") == 5);
  CHECK(request("EDUI-Plus.Radio.Stop") && !kb::editing_owner && !kb::message_hook);
  CHECK(!request("EDUI-Plus.Radio.Restart") && request("EDUI-Plus.Radio.ResumeLocal") == 1);
  CHECK(request("EDUI-Plus.Radio.ToggleResume") && !request("EDUI-Plus.Radio.ResumeLocal"));
  CHECK(request("EDUI-Plus.Radio.NextMode") && request("EDUI-Plus.Radio.LocalMode") == 1);
  CHECK(!request("EDUI-Plus.Radio.PlayOnFoot") && request("EDUI-Plus.Radio.ToggleOnFoot"));
  CHECK(request("EDUI-Plus.Radio.PlayOnFoot"));
  CHECK(logs == 1 && !unexpected_log);
  // Start a silent local track and deliver the menu action through the real
  // communication dispatcher. The original game must still receive it once.
  const auto wav = dir / "A.wav";
  {
    std::ofstream file(wav, std::ios::binary);
    auto word = [&](unsigned n, int bytes = 4) {
      for (int k = 0; k < bytes; ++k) file.put(static_cast<char>(n >> (k*8)));
    };
    constexpr auto length = 44100 * 2 * 10;
    file << "RIFF"; word(length + 36); file << "WAVEfmt "; word(16);
    word(1,2); word(1,2); word(44100); word(88200); word(2,2); word(16,2);
    file << "data"; word(length); file << std::string(length, '\0');
    CHECK(file.good());
  }
  auto read = [&](char const *op) {
    double value{};
    CHECK(radio::request(op, value));
    return value;
  };
  auto send = [&](char const *name) {
    auto old = forwarded;
    key = name;
    call.method = 4;
    kb::communication_dispatch(&owner, &call);
    CHECK(forwarded == old + 1);
  };
  CHECK(read("Refresh"));
  auto until = GetTickCount64() + 5000;
  while (read("Loading")) { CHECK(GetTickCount64() < until); Sleep(5); }
  CHECK(read("Play.2.0"));
  while (read("State") != 1) { CHECK(GetTickCount64() < until); Sleep(5); }
  send("ExitOptions");
  send("Confirmed Quit To Game");
  send("Confirmed Quit Game Cancelled");
  CHECK(read("State") == 1);
  send("Confirmed Quit Game");
  CHECK(read("State") == 0 && !read("Source"));
  CHECK(read("Play.2.0"));
  send("Confirmed Quit To Main Menu");
  CHECK(!read("State") && !read("Source"));
  radio::shutdown();
  CHECK(fs::remove(wav));
  fs::remove(dir / "EDUI-Plus.radio-history.ini");
  edui_plus::radio::Catalog restored;
  CHECK(edui_plus::radio::refresh_catalog(ini, restored));
  CHECK(restored.default_source == edui_plus::radio::Source::network && restored.volume == 5 && restored.play_on_foot);
  kb::get_parameter_method = saved_method;
  kb::original_communication_dispatch = saved_dispatch;
  forwarded = 0;
  CHECK(fs::remove(ini) && fs::remove(dir));
  std::cout << "PASS radio bridge, numeric guards, forwarding, settings, quit cancellation, active and pending stop\n";
}
#endif

// Supply private CF_UNICODETEXT-shaped allocations without reading or changing
// the desktop clipboard. The Windows message pump runs on a hidden test window.
HGLOBAL fixture_text{};
unsigned clipboard_reads{};
kb::Paste fixture_clipboard() noexcept {
  ++clipboard_reads;
  return kb::copy_search_line(fixture_text);
}

void test_dispatch_delivery() {
  kb::original_communication_dispatch = count_forward;
  kb::foreground_window = private_foreground;
  kb::module = GetModuleHandleW(nullptr);
  int owner{};
  const char *key = "EDUI-Plus.Search.Open";
  kb::GfxValue argument{}, result{};
  argument.type = 0x46;
  argument.managed_string = &key;
  kb::GfxCall call{&result, nullptr, nullptr, nullptr, &argument, 1, 0, param_slot};
  auto request = [&](char const *name) {
    key = name;
    result = {};
    kb::communication_dispatch(&owner, &call);
    CHECK(result.type == 5);
    return result.number;
  };
  CHECK(request("EDUI-Plus.Search.Open") == 0);
  CHECK(request("EDUI-Plus.Search.PanelVersion") == 1);
  CHECK(!kb::editing_owner && !kb::message_hook);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$gold_name;|GOLD") == 1);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$gold_name;|G\xe9\xbb\x84\xe9\x87\x91OLD") == 0);
  CHECK(request("EDUI-Plus.Search.MarketMatch.Gold scrap|GOLD") == 2);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$gold_name;|NAME") == 0);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$powergenerators_name;|Power Gen") == 1);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$opal_name;|VOID OPAL") == 1);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$gold_name;|---") == 0);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$gold_name;") == 0);
  CHECK(request("EDUI-Plus.Search.MarketMatch.|GOLD") == 0);
  CHECK(request("EDUI-Plus.Search.MarketMatch.$hydrogenfuel_name;|HYDROGEN") == 1);
  CHECK(!kb::editing_owner);
  fixture_window = CreateWindowExW(0, L"STATIC", L"EDUI-Plus fixture", WS_POPUP, 0, 0, 10, 10,
                                  nullptr, nullptr, kb::module, nullptr);
  CHECK(fixture_window);
  for (auto slot : {font_slot, event_slot, 0u}) {
    call.method = slot;
    kb::communication_dispatch(&owner, &call);
  }
  call.method = param_slot;
  key = "NormalGameQuery";
  kb::communication_dispatch(&owner, &call);
  key = "EDUI-Plus.Search.Open";
  result.type = 0x46;
  kb::communication_dispatch(&owner, &call);
  CHECK(forwarded == 5 && !kb::editing_owner && result.type == 0x46);
  const auto layout = LoadKeyboardLayoutW(L"00000409", KLF_ACTIVATE);
  CHECK(layout);
  BYTE saved[256]{}, clean[256]{};
  CHECK(GetKeyboardState(saved) && SetKeyboardState(clean));
  for (unsigned round = 0; round < 2; ++round) {
    clean[VK_CAPITAL] = static_cast<BYTE>(round);
    CHECK(SetKeyboardState(clean));
    CHECK(request("EDUI-Plus.Search.Open") == 1 && kb::message_hook);
    CHECK(request("EDUI-Plus.Search.Read") == 0);
    const auto scan = MapVirtualKeyExW('K', MAPVK_VK_TO_VSC, layout);
    CHECK(PostMessageW(fixture_window, WM_KEYDOWN, 'K', 1 | (scan << 16)));
    MSG msg{};
    CHECK(PeekMessageA(&msg, fixture_window, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE));
    CHECK(msg.message == WM_NULL);
    CHECK(request("EDUI-Plus.Search.Read") == (round ? 'K' : 'k'));
    CHECK(request("EDUI-Plus.Search.Read") == 0);
    CHECK(request("EDUI-Plus.Search.Close") == 0);
    CHECK(request("EDUI-Plus.Search.Read") == -1);
    CHECK(PostMessageW(fixture_window, WM_KEYDOWN, 'K', 1 | (scan << 16)));
    CHECK(PeekMessageA(&msg, fixture_window, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE));
    CHECK(msg.message == WM_KEYDOWN);
  }
  // Numeric editing uses the original session. Only explicit text searches
  // opt into handling Ctrl+V, and only once per physical key press.
  clean[VK_CONTROL] = 0x80;
  CHECK(SetKeyboardState(clean));
  kb::clipboard_line = fixture_clipboard;
  const wchar_t sample[] = L"Go\u9ec4ld\t-42!\r\nskip";
  fixture_text = GlobalAlloc(GMEM_MOVEABLE, sizeof(sample));
  CHECK(fixture_text);
  auto *destination = GlobalLock(fixture_text);
  CHECK(destination);
  memcpy(destination, sample, sizeof(sample));
  GlobalUnlock(fixture_text);
  auto paste_key = [&](LPARAM flags) {
    CHECK(PostMessageW(fixture_window, WM_KEYDOWN, 'V', flags));
    MSG msg{};
    CHECK(PeekMessageW(&msg, fixture_window, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE));
    return msg.message;
  };
  CHECK(request("EDUI-Plus.Search.Open") == 1);
  CHECK(paste_key(1) == WM_KEYDOWN);
  CHECK(request("EDUI-Plus.Search.Read") == 0);
  CHECK(request("EDUI-Plus.Search.Close") == 0);
  CHECK(request("EDUI-Plus.Search.OpenQuery") == 1);
  clean[VK_MENU] = 0x80;
  CHECK(SetKeyboardState(clean));
  CHECK(paste_key(1) == WM_KEYDOWN);
  clean[VK_MENU] = 0;
  CHECK(SetKeyboardState(clean));
  CHECK(paste_key(1) == WM_NULL);
  CHECK(paste_key((1L << 30) | 3) == WM_NULL);
  CHECK(clipboard_reads == 0);
  CHECK(request("EDUI-Plus.Search.Read") == 512 + 9);
  for (char ch : std::string_view("Gold -42!")) CHECK(request("EDUI-Plus.Search.Read") == ch);
  CHECK(request("EDUI-Plus.Search.Read") == 0 && clipboard_reads == 1);
  CHECK(paste_key(1) == WM_NULL);
  CHECK(request("EDUI-Plus.Search.Close") == 0);
  CHECK(paste_key(1) == WM_KEYDOWN);
  CHECK(request("EDUI-Plus.Search.Read") == -1 && clipboard_reads == 1);
  CHECK(request("EDUI-Plus.Search.OpenQuery") == 1);
  CHECK(paste_key(1) == WM_NULL);
  const auto hidden = fixture_window;
  fixture_window = nullptr;
  CHECK(request("EDUI-Plus.Search.Read") == -1 && clipboard_reads == 1);
  fixture_window = hidden;
  CHECK(GlobalFree(fixture_text) == nullptr);
  fixture_text = nullptr;
  CHECK(request("EDUI-Plus.Search.OpenQuery") == 1);
  CHECK(paste_key(1) == WM_NULL);
  CHECK(request("EDUI-Plus.Search.Read") == 512); // unavailable clipboard, no selection deletion
  CHECK(request("EDUI-Plus.Search.Read") == 0);
  fixture_text = GlobalAlloc(GMEM_MOVEABLE, 100 * sizeof(wchar_t));
  CHECK(fixture_text);
  auto *long_text = static_cast<wchar_t *>(GlobalLock(fixture_text));
  CHECK(long_text);
  std::fill_n(long_text, 100, L'Z');
  GlobalUnlock(fixture_text);
  CHECK(paste_key(1) == WM_NULL);
  CHECK(request("EDUI-Plus.Search.Read") == 512 + 80);
  CHECK(request("EDUI-Plus.Search.Read") == 'Z');
  CHECK(request("EDUI-Plus.Search.Open") == 1);
  CHECK(request("EDUI-Plus.Search.Read") == 0); // no text leaks to numeric entry
  CHECK(request("EDUI-Plus.Search.Close") == 0);
  CHECK(request("EDUI-Plus.Search.OpenQuery") == 1);
  CHECK(paste_key(1) == WM_NULL);
  kb::clipboard_line = +[]() noexcept {
    // Simulate a focus change during delayed rendering, without touching the OS clipboard.
    fixture_window = nullptr;
    return fixture_clipboard();
  };
  CHECK(request("EDUI-Plus.Search.Read") == -1);
  fixture_window = hidden;
  CHECK(request("EDUI-Plus.Search.OpenQuery") == 1);
  CHECK(request("EDUI-Plus.Search.Read") == 0);
  CHECK(request("EDUI-Plus.Search.Close") == 0);
  CHECK(GlobalFree(fixture_text) == nullptr);
  fixture_text = nullptr;
  kb::clipboard_line = kb::read_clipboard_line;
  CHECK(SetKeyboardState(saved));
  CHECK(forwarded == 5);
  if (kb::message_hook) CHECK(UnhookWindowsHookEx(kb::message_hook));
  kb::message_hook = nullptr;
  kb::window_thread = 0;
  kb::foreground_window = GetForegroundWindow;
  DestroyWindow(fixture_window);
  std::cout << "PASS real registration -> Open -> WH_GETMESSAGE -> single K -> Read -> Close, CapsLock off/on\n";
  std::cout << "PASS search-only Ctrl+V, first line, ASCII, repeat suppression, limit, unavailable clipboard, close and numeric isolation\n";
}

void test_keyboard_messages() {
  namespace keyboard = edui_plus::search_keyboard;
  HWND window = CreateWindowExW(0, L"STATIC", L"EDUI-Plus test", WS_POPUP, 0, 0, 100, 100,
                                nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
  CHECK(window);
  const auto now = GetTickCount64();
  int owner{};
  keyboard::module = GetModuleHandleW(nullptr);
  CHECK(keyboard::begin_session(&owner, window));
  CHECK(keyboard::window_thread == GetCurrentThreadId() && keyboard::message_hook);
  CHECK(UnhookWindowsHookEx(keyboard::message_hook));
  keyboard::message_hook = nullptr;
  keyboard::last_poll = now;

  // A Windows message queued for this fixture's private window exercises the translator.
  // The user's active window and physical keyboard are outside the fixture.
  const HKL original_layout = GetKeyboardLayout(0);
  const HKL test_layout = LoadKeyboardLayoutW(L"00000409", KLF_ACTIVATE);
  CHECK(test_layout);
  BYTE original_state[256]{};
  CHECK(GetKeyboardState(original_state));
  MSG message{};
  auto send = [&](unsigned key, unsigned repeats = 1) {
    const auto scan = MapVirtualKeyExW(key, MAPVK_VK_TO_VSC, test_layout);
    CHECK(PostMessageW(window, WM_KEYDOWN, key, repeats | (scan << 16)));
    CHECK(PeekMessageW(&message, window, WM_KEYDOWN, WM_KEYDOWN, PM_REMOVE));
    keyboard::process_window_message(message, window, now);
    CHECK(message.message == WM_NULL);
  };
  BYTE state[256]{};
  CHECK(SetKeyboardState(state));
  for (const auto ch : {L'\u9ec4', L'\u91d1', L'\u0416'}) {
    CHECK(PostMessageW(window, WM_CHAR, ch, 1));
    CHECK(PeekMessageW(&message, window, WM_CHAR, WM_CHAR, PM_REMOVE));
    keyboard::process_window_message(message, window, now);
    CHECK(keyboard::read_index == keyboard::write_index);
  }
  send('K');
  send('A');
  send('L');
  send('I');
  send(VK_SPACE);
  send('2');
  send(VK_BACK);
  state[VK_NUMLOCK] = 1;
  CHECK(SetKeyboardState(state));
  send(VK_NUMPAD1);
  send(VK_NUMPAD2);
  send(VK_NUMPAD5);
  send(VK_RETURN);
  send(VK_ESCAPE);
  state[VK_SHIFT] = 0x80;
  CHECK(SetKeyboardState(state));
  send('3', 2);
  CHECK(PostMessageW(window, WM_CHAR, '_', 1));
  CHECK(PeekMessageW(&message, window, WM_CHAR, WM_CHAR, PM_REMOVE));
  keyboard::process_window_message(message, window, now);
  CHECK(message.message == WM_NULL);

  const unsigned expected[] = {'k','a','l','i',' ','2',256 + VK_BACK,
                               '1','2','5',256 + VK_RETURN,256 + VK_ESCAPE,'#','#','_'};
  for (auto code : expected) {
    CHECK(keyboard::read_index != keyboard::write_index);
    CHECK(keyboard::pending[keyboard::read_index] == code);
    keyboard::read_index = (keyboard::read_index + 1) % keyboard::pending.size();
  }
  CHECK(keyboard::read_index == keyboard::write_index);

  message.message = WM_KEYDOWN;
  message.wParam = 'X';
  keyboard::process_window_message(message, nullptr, now);
  CHECK(message.message == WM_KEYDOWN && keyboard::editing_owner == nullptr);

  keyboard::editing_owner = &owner;
  keyboard::game_window = window;
  keyboard::last_poll = now;
  keyboard::process_window_message(message, window, now + keyboard::lease_ms + 1);
  CHECK(message.message == WM_KEYDOWN && keyboard::editing_owner == nullptr);
  CHECK(SetKeyboardState(original_state));
  ActivateKeyboardLayout(original_layout, 0);
  DestroyWindow(window);

}

void test_build_profiles() {
  using namespace edui_plus::compatibility;
  // A matching size alone must never authorize an unfamiliar executable.
  for (auto const &profile : supported_game_builds) {
    CHECK(profile.executable_sha256.size() == 64);
    CHECK(find_game_build(profile.executable_size, profile.executable_sha256) == &profile);
    CHECK(!find_game_build(profile.executable_size + 1, profile.executable_sha256));
    auto other = std::string(profile.executable_sha256);
    other[0] = other[0] == '0' ? '1' : '0';
    CHECK(!find_game_build(profile.executable_size, other));
  }
  std::cout << "PASS exact executable profiles: " << supported_game_builds.size() << std::endl;
}

void test_ui_compatibility(wchar_t const *path, HMODULE image,
                           edui_plus::compatibility::game_build_profile const &known) {
  using namespace edui_plus::compatibility;
  CHECK(inspect(path, image));
  CHECK(inspect(L"not-a-game.exe", image, {}).reason == failure::client);
  CHECK(check_interfaces({}).reason == failure::image);

  // 4.5.0.2 is the source of the reviewed ABI fingerprint. Earlier exact
  // builds are still supported without assuming their other code is equal.
  if (known.version != "Odyssey 4.5.0.2 (r337764/r0)") return;
  auto hidden = inspect(path, image, {});
  CHECK(hidden && hidden.profile.executable_sha256.empty());
  CHECK(hidden.profile.resource_lookup_rva == known.resource_lookup_rva);
  CHECK(hidden.profile.communication_dispatch_rva == known.communication_dispatch_rva);
  CHECK(hidden.profile.get_generic_param_method == known.get_generic_param_method);

  // All mutations below are on synthetic views of a private, non-executable
  // byte vector. The file and the read-only mapping are untouched.
  auto sample = read_ui_image(image);
  Bytes code(sample.code.data.begin(), sample.code.data.end());
  std::vector<RUNTIME_FUNCTION> functions(sample.functions.begin(), sample.functions.end());
  sample.code.data = code;
  sample.functions = functions;
  const auto lookup = known.resource_lookup_rva - sample.code.rva;
  const auto dispatch = known.communication_dispatch_rva - sample.code.rva;
  const auto move = [&](size_t offset, DWORD delta) {
    const auto value = word_at(code, offset) + delta;
    std::memcpy(code.data() + offset, &value, sizeof(value));
  };
  constexpr DWORD shift = 0x1000;
  sample.code.rva += shift;
  sample.names.rva += shift;
  sample.globals.rva += shift;
  for (auto &fn : functions) {
    fn.BeginAddress += shift;
    fn.EndAddress += shift;
  }
  move(dispatch + 36, 0u - shift); // The pointer to the image base.
  move(dispatch + 58, shift);      // The dispatch table and all branch RVAs.
  for (unsigned i = 0; i < 34; ++i) move(dispatch + 0x850 + 4 * i, shift);
  auto relocated = check_interfaces(sample);
  CHECK(relocated && relocated.profile.resource_lookup_rva == known.resource_lookup_rva + shift);
  CHECK(relocated.profile.communication_dispatch_rva == known.communication_dispatch_rva + shift);
  CHECK(check_interfaces(sample, &known).reason == failure::resource);

  auto corrupt = [&](size_t offset, failure expected) {
    code.at(offset) ^= 1;
    CHECK(check_interfaces(sample).reason == expected);
    code.at(offset) ^= 1;
  };
  corrupt(lookup + 96, failure::resource); // Beyond the original pattern.
  corrupt(dispatch + 0x798, failure::dispatcher);
  corrupt(dispatch + 0x850 + 4 * 27, failure::dispatcher);
  const auto registration = std::find_if(functions.begin(), functions.end(), [&](auto const &fn) {
    return fn.EndAddress - fn.BeginAddress == 2607 && registered_names(sample, fn.BeginAddress);
  });
  CHECK(registration != functions.end());
  corrupt(registration->BeginAddress - sample.code.rva + 2180, failure::methods); // Wrong method name.
  corrupt(registration->BeginAddress - sample.code.rva + 2128, failure::methods); // Wrong method ID.
  std::copy_n(code.begin() + lookup, kFindPattern.size(), code.begin());
  CHECK(check_interfaces(sample).reason == failure::resource); // Ambiguous entry point.
  std::cout << "PASS automatic checks, hidden profile, relocated UI, ambiguity, methods and return contract\n";
}

void test_market_aliases() {
  namespace market = edui_plus::market_search;
  const auto fixture_path = fs::temp_directory_path() /
      (L"EDUI-Plus-Market-" + std::to_wstring(GetCurrentProcessId()) + L".json");
  CHECK(!fs::exists(fixture_path));
  std::ofstream(fixture_path, std::ios::binary) << "\xef\xbb\xbf" << R"({"Items":[
    {"Name":"$gold_name;","Name_Localised":"\u9ec4\u91d1"},
    {"Name":"$powergenerators_name;","Name_Localised":"\u53d1\u7535\u673a\u7ec4"},
    {"Name":"$silver_name;","Name_Localised":"ambiguous"},
    {"Name":"$gold_name;","Name_Localised":"ambiguous"},
    {"Name":"$silver_name;"}, null, {"Name":"$bad;","Name_Localised":"bad"}]})";
  CHECK(market::refresh(fixture_path.c_str()) == 2);
  CHECK(!market::matches("ambiguous|SILVER") && !market::matches("ambiguous|GOLD"));
  CHECK(market::matches("\xe9\xbb\x84\xe9\x87\x91|goLd"));
  CHECK(!market::matches("\xe9\xbb\x84\xe9\x87\x91|SILVER"));
  CHECK(market::matches("\xe5\x8f\x91\xe7\x94\xb5\xe6\x9c\xba\xe7\xbb\x84|power-gen"));
  std::ofstream(fixture_path, std::ios::binary) << R"({"Items":[{"Name":"$silver_name;","Name_Localised":"Ag"}]})";
  CHECK(market::refresh(fixture_path.c_str()) == 1);
  CHECK(!market::matches("\xe9\xbb\x84\xe9\x87\x91|GOLD") && market::matches("Ag|SILVER"));
  std::ofstream(fixture_path, std::ios::binary) << R"({"Items":[)";
  CHECK(!market::refresh(fixture_path.c_str()));
  CHECK(!market::matches("Ag|SILVER"));
  CHECK(fs::remove(fixture_path));
  CHECK(!market::refresh(fixture_path.c_str()));
  CHECK(market::matches("$gold_name;|GOLD"));
  CHECK(market::matches("$skimercomponents_name;|Skimmer Components"));
  CHECK(market::matches("$unocuppiedescapepod_name;|Unoccupied Escape Pod"));
  std::cout << "PASS localized market aliases, stale, partial and missing snapshot\n";
}

// Check a new local game build before starting it. This path never invokes
// the loader, the game, or either installation routine.
int check_offline(wchar_t const *path) {
  using namespace edui_plus::compatibility;
  HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  CHECK(file != INVALID_HANDLE_VALUE);
  HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
  CloseHandle(file);
  CHECK(mapping);
  auto image = static_cast<HMODULE>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0));
  CloseHandle(mapping);
  CHECK(image);
  // Deliberately hide the entire table to exercise compatibility independently.
  const auto candidate = inspect(path, image, {});
  UnmapViewOfFile(image);
  if (!candidate) {
    std::wcerr << L"NO MATCH: " << failure_text(candidate.reason) << std::endl;
    return 1;
  }
  if (auto *known = identify_game_build(path)) {
    CHECK(candidate.profile.resource_lookup_rva == known->resource_lookup_rva);
    CHECK(candidate.profile.communication_dispatch_rva == known->communication_dispatch_rva);
    CHECK(candidate.profile.get_generic_param_method == known->get_generic_param_method);
  }
  std::cout << "PASS offline UI interface checks with all profiles hidden. Panel resources still need validation.\n";
  return 0;
}

int wmain(int argc, wchar_t **argv) try {
  if (argc == 3 && std::wstring_view(argv[1]) == L"--check-compatibility") return check_offline(argv[2]);
#ifdef EDUI_PLUS_RADIO
  test_radio_bridge();
  if (argc == 2 && std::wstring_view(argv[1]) == L"--radio-bridge") return 0;
#endif
  test_market_aliases();
  if (argc == 2 && std::wstring_view(argv[1]) == L"--local-market") {
    const auto rows = edui_plus::market_search::refresh();
    std::cout << rows << " local market aliases\n";
    CHECK(rows > 0);
    CHECK(edui_plus::market_search::matches("\xe9\xbb\x84\xe9\x87\x91|GOLD"));
    CHECK(edui_plus::market_search::matches("\xe5\x8f\x91\xe7\x94\xb5\xe6\x9c\xba\xe7\xbb\x84|POWER GEN"));
    return 0;
  }
#ifdef EDUI_PLUS_MARKET_RESOURCE
  CHECK(argc == 6 || argc == 8);
#else
  CHECK(argc == 4);
#endif
  test_build_profiles();
  auto const *build = edui_plus::compatibility::identify_game_build(argv[1]);
  CHECK(build);
  CHECK(!edui_plus::compatibility::identify_game_build(argv[0]));
  std::wcout << L"PASS reviewed game " << build->version.data() << std::endl;
  // Read-only image mapping, no Windows loader or entry point.
  auto file = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  auto mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
  CHECK(mapping);
  auto image = static_cast<HMODULE>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0));
  CHECK(image);
  CHECK(!memcmp(reinterpret_cast<unsigned char *>(image) + build->communication_dispatch_rva,
                edui_plus::search_keyboard::communication_dispatch_entry,
                sizeof(edui_plus::search_keyboard::communication_dispatch_entry)));
  test_ui_compatibility(argv[1], image, *build);
  test_binding(image, *build);
  UnmapViewOfFile(image);
  CloseHandle(mapping);
  CloseHandle(file);
  CHECK(cfx_bytes.empty());
  std::vector<unsigned char> stock(stock_size);
  CHECK(std::ifstream(fs::path(argv[2]), std::ios::binary).read(reinterpret_cast<char *>(stock.data()), stock.size()));
  CHECK(digest_matches(stock.data(), static_cast<ULONG>(stock.size()), stock_sha256));
  Bytes original(original_length), expected(target_length), actual(target_length);
  CHECK(unpack(stock, original));
  std::ifstream reference(fs::path(argv[3]), std::ios::binary);
  CHECK(reference);
  const Bytes packed_reference(std::istreambuf_iterator<char>{reference}, {});
  CHECK(unpack(packed_reference, expected));
  CHECK(apply_delta(original, segments, literals, actual) && actual == expected);
  auto bad = std::vector<Segment>(std::begin(segments), std::end(segments));
  bad.front().offset = 0xffffffffU;
  CHECK(!apply_delta(original, bad, literals, actual));
  Bytes tampered(std::begin(literals), std::end(literals));
  tampered[0] ^= 1;
  CHECK(!apply_delta(original, segments, tampered, actual));
  CHECK(!reconstruct_panel(std::span(stock).first(20)));
  auto too_small = cockpit_recipe;
  too_small.stock_size = 1024;
  bool exceeded{};
  CHECK(!reconstruct_panel(stock, too_small, cfx_bytes, &exceeded) && exceeded);
  CHECK(cfx_bytes.empty());
  auto buffer = stock;
  CHECK(replace_movie(nullptr) == result::not_ready);
  Movie movie{buffer.data(), static_cast<DWORD>(stock_size)};
  fixture.data_ptr = reinterpret_cast<uintptr_t>(&movie);
  alignas(8) unsigned char str[64]{};
  auto *name = reinterpret_cast<cobra_string *>(str);
  name->length = 24;
  memcpy(str + 20, "cockpitexternalpanel:gfx", 25);
  log_line = print;
  CHECK(MH_Initialize() == MH_OK);
  auto *target = reinterpret_cast<void *>(&lookup);
  // A rejected UI bridge must not leave even a disabled resource hook behind.
  auto invalid = *build;
  invalid.communication_dispatch_rva = 0; // Test EXE header, never game code.
  CHECK(!install_hooks(GetModuleHandleW(nullptr), nullptr, target, invalid));
  CHECK(MH_RemoveHook(target) == MH_ERROR_NOT_CREATED);
  CHECK(buffer == stock && cfx_bytes.empty());
  CHECK(MH_CreateHook(target, reinterpret_cast<void *>(&hook_find_resource),
                      reinterpret_cast<void **>(&original_find)) == MH_OK);
  CHECK(MH_EnableHook(target) == MH_OK);
  find_resource_fn volatile call = lookup;
  CHECK(call(nullptr, &name, 0) == nullptr);
  str[20] = 'x';
  CHECK(call(nullptr, &name, 42) == &fixture && buffer == stock);
  str[20] = 'C';
  fixture.data_ptr |= 1;
  CHECK(replace_movie(&fixture) == result::bad_header);
  CHECK(call(nullptr, &name, 42) == &fixture && buffer == stock);
  fixture.data_ptr &= ~1ULL;
  --movie.count;
  CHECK(replace_movie(&fixture) == result::no_matching_length && buffer == stock);
  ++movie.count;
  movie.bytes = nullptr;
  CHECK(replace_movie(&fixture) == result::unwritable);
  movie.bytes = buffer.data();
  buffer[400] ^= 1;
  CHECK(replace_movie(&fixture) == result::content_mismatch && buffer[400] != stock[400]);
  CHECK(cfx_bytes.empty());
  buffer[400] ^= 1;
  CHECK(call(nullptr, &name, 42) == &fixture);
  CHECK(movie.bytes == buffer.data() && movie.count == cfx_bytes.size());
  CHECK(!cfx_bytes.empty() && cfx_bytes.size() <= stock_size);
  CHECK(unpack(std::span(buffer).first(movie.count), actual) && actual == expected);
  std::cout << "PASS local reconstruction: " << movie.count << " bytes packed, "
            << actual.size() << " bytes match FFDec output" << std::endl;
  CHECK(std::equal(cfx_bytes.begin(), cfx_bytes.end(), buffer.begin()));
  CHECK(std::equal(buffer.begin()+movie.count, buffer.end(), stock.begin()+movie.count));
  CHECK(replace_movie(&fixture) == result::current);
#ifdef EDUI_PLUS_MARKET_RESOURCE
  const auto cockpit_cache = cfx_bytes;
  std::ifstream market_input(fs::path(argv[4]), std::ios::binary);
  CHECK(market_input);
  const Bytes market_stock(std::istreambuf_iterator<char>{market_input}, {});
  CHECK(market_stock.size() == market_recipe.stock_size);
  std::ifstream market_reference(fs::path(argv[5]), std::ios::binary);
  CHECK(market_reference);
  const Bytes packed_market(std::istreambuf_iterator<char>{market_reference}, {});
  Bytes expected_market(market_recipe.target_length), actual_market(market_recipe.target_length);
  CHECK(unpack(packed_market, expected_market));
  auto market_buffer = market_stock;
  movie = {market_buffer.data(), static_cast<DWORD>(market_buffer.size())};
  CHECK(call(nullptr, &name, 42) == &fixture && market_buffer == market_stock);
  constexpr char market_name[] = "TradeCargoMenu2:gfx";
  name->length = sizeof(market_name) - 1;
  std::memcpy(str + offsetof(cobra_string, characters), market_name, sizeof(market_name));
  market_buffer[400] ^= 1;
  CHECK(call(nullptr, &name, 42) == &fixture && market_bytes.empty());
  CHECK(movie.count == market_stock.size() && market_buffer[400] != market_stock[400]);
  market_buffer[400] ^= 1;
  CHECK(call(nullptr, &name, 42) == &fixture && movie.count == market_bytes.size());
  CHECK(movie.count <= market_stock.size() && movie.bytes == market_buffer.data());
  CHECK(unpack(std::span(market_buffer).first(movie.count), actual_market) &&
        actual_market == expected_market);
  CHECK(std::equal(market_buffer.begin()+movie.count, market_buffer.end(), market_stock.begin()+movie.count));
  CHECK(replace_movie(&fixture, market_recipe, market_bytes) == result::current);
  CHECK(cfx_bytes == cockpit_cache);
  std::cout << "PASS market reconstruction: " << movie.count << " bytes packed, "
            << actual_market.size() << " bytes match FFDec output\n";
  if (argc == 8) {
    std::ifstream input(fs::path(argv[6]), std::ios::binary);
    std::ifstream rebuilt(fs::path(argv[7]), std::ios::binary);
    CHECK(input && rebuilt);
    const Bytes stock_radio(std::istreambuf_iterator<char>{input}, {});
    const Bytes verified(std::istreambuf_iterator<char>{rebuilt}, {});
    CHECK(stock_radio.size() == radio_recipe.stock_size);
    auto working = stock_radio;
    const auto market_cache = market_bytes;
    movie = {working.data(), static_cast<DWORD>(working.size())};
    CHECK(call(nullptr, &name, 42) == &fixture && working == stock_radio);
    constexpr char radio_name[] = "CockpitInternalPanel2:gfx";
    name->length = sizeof(radio_name) - 1;
    std::memcpy(str + offsetof(cobra_string, characters), radio_name, sizeof(radio_name));
    working[400] ^= 1;
    CHECK(call(nullptr, &name, 42) == &fixture && radio_bytes.empty() && movie.count == stock_radio.size());
    working[400] ^= 1;
    CHECK(working == stock_radio);
    CHECK(call(nullptr, &name, 42) == &fixture && movie.count == radio_bytes.size());
    CHECK(movie.count <= stock_radio.size() && movie.bytes == working.data());
    Bytes expected_radio(radio_recipe.target_length), actual_radio(radio_recipe.target_length);
    CHECK(unpack(verified, expected_radio));
    CHECK(unpack(std::span(working).first(movie.count), actual_radio) && actual_radio == expected_radio);
    CHECK(std::equal(working.begin()+movie.count, working.end(), stock_radio.begin()+movie.count));
    CHECK(replace_movie(&fixture, radio_recipe, radio_bytes) == result::current);
    CHECK(market_cache == market_bytes && cockpit_cache == cfx_bytes);
    std::cout << "PASS radio reconstruction: " << movie.count << " bytes packed, "
              << actual_radio.size() << " bytes match FFDec output\n";
  }
#endif
  CHECK(MH_DisableHook(target) == MH_OK && MH_Uninitialize() == MH_OK);
  test_dispatch_delivery();
  test_keyboard_messages();
  std::wcout << L"PASS: ordinary event forwarding, foreground keyboard message, bridge value, focus and lease, build, signature, CFX hashes, native lookup fixture, skips, retry, tail, idempotency\n";
}
catch(std::exception const &error) {
  std::cerr << "FAIL " << error.what() << std::endl;
  return 1;
}
