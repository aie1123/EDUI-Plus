#include "search_keyboard.h"
#include "probe/bridge.h"
#ifndef EDUI_PROBE_ONLY
#include "features/market_search/market_aliases.h"
#ifdef EDUI_PLUS_RADIO
#include "features/radio/bridge.h"
#endif
#endif

#include <MinHook.h>
#include <Xinput.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>

namespace edui_plus::search_keyboard {
namespace {

constexpr unsigned char communication_dispatch_entry[] = {
    0x40, 0x57, 0x41, 0x56, 0x48, 0x83, 0xec, 0x68, 0x48, 0x8b, 0x42, 0x30};

struct GfxValue {
  void *reserved[2];
  void *object_interface;
  std::uint32_t type;
  std::uint32_t padding;
  union {
    double number;
    char const *string;
    char const *const *managed_string;
  };
  std::uint64_t reserved_tail;
};

struct GfxCall {
  GfxValue *result;
  void *movie;
  void *receiver;
  void *arguments_with_receiver;
  GfxValue const *arguments;
  unsigned argument_count;
  unsigned padding;
  std::uintptr_t method;
};

static_assert(offsetof(GfxValue, type) == 0x18 && offsetof(GfxValue, number) == 0x20 && sizeof(GfxValue) == 0x30);
static_assert(offsetof(GfxCall, arguments) == 0x20 && offsetof(GfxCall, argument_count) == 0x28);
static_assert(offsetof(GfxCall, method) == 0x30);

using communication_dispatch_fn = void(__fastcall *)(void *, GfxCall const *);
communication_dispatch_fn original_communication_dispatch{};
void *installed_dispatcher{};
#ifndef EDUI_PROBE_ONLY
using xinput_state_fn = DWORD(WINAPI *)(DWORD, XINPUT_STATE *);
constexpr unsigned key_command = 256;
// Search.Read returns 512 + length followed by the printable bytes of one edit.
constexpr unsigned paste_command = 512;
struct Paste {
  std::array<unsigned char, 80> text{};
  unsigned length{};
  unsigned cursor{};
};

Paste copy_search_line(HGLOBAL data) noexcept {
  Paste line{};
  if (!data) return line;
  const auto units = (std::min)(GlobalSize(data) / sizeof(wchar_t), std::size_t{4096});
  auto const *text = static_cast<wchar_t const *>(GlobalLock(data));
  if (!text) return line;
  for (std::size_t i = 0; i < units && line.length < line.text.size(); ++i) {
    const wchar_t ch = text[i];
    if (!ch || ch == L'\r' || ch == L'\n') break;
    if (ch == L'\t') line.text[line.length++] = ' ';
    else if (ch >= L' ' && ch <= L'~') line.text[line.length++] = static_cast<unsigned char>(ch);
  }
  GlobalUnlock(data);
  return line;
}

Paste read_clipboard_line() noexcept {
  if (!OpenClipboard(nullptr)) return {};
  const auto line = copy_search_line(GetClipboardData(CF_UNICODETEXT));
  CloseClipboard();
  return line;
}

auto clipboard_line = &read_clipboard_line;
constexpr ULONGLONG lease_ms = 2000;
constexpr std::size_t queue_capacity = 128;
xinput_state_fn xinput_state{};
HMODULE module{};
runtime::log_callback log_line{};
unsigned get_parameter_method{};
std::mutex input_mutex;
HHOOK message_hook{};
DWORD window_thread{};
HWND game_window{};
void *editing_owner{};
bool query_session{};
std::uint64_t session_id{};
Paste paste{};
ULONGLONG last_poll{};
std::array<unsigned, queue_capacity> pending{};
std::size_t read_index{};
std::size_t write_index{};
std::atomic_flag logged_parameter_call{};
auto foreground_window = &GetForegroundWindow;
std::atomic_flag logged_first_read{};
std::atomic_flag logged_first_delivered{};
bool logged_character{};

void clear_session() noexcept {
  editing_owner = nullptr;
  query_session = false;
  paste = {};
  game_window = nullptr;
  read_index = write_index = 0;
}

bool enqueue(unsigned value, unsigned repeat) noexcept {
  bool wrote = false;
  for (unsigned i = 0; i < repeat; ++i) {
    const auto next = (write_index + 1) % pending.size();
    if (next == read_index) break;
    pending[write_index] = value;
    write_index = next;
    wrote = true;
  }
  return wrote;
}

unsigned decode_key(MSG const &msg) noexcept {
  const auto key = static_cast<UINT>(msg.wParam);
  if (key > 255) return 0;

  BYTE state[256]{};
  if (!GetKeyboardState(state)) return 0;
  const bool ctrl = (state[VK_CONTROL] & 0x80) != 0;
  const bool alt = (state[VK_MENU] & 0x80) != 0;
  const bool alt_gr = ctrl && (state[VK_RMENU] & 0x80);
  if ((alt && !alt_gr) || (state[VK_LWIN] & 0x80) || (state[VK_RWIN] & 0x80)) return 0;
  if (ctrl && !alt_gr) {
    if (key == 'V' && query_session) return paste_command;
    return key == 'A' ? key_command + VK_SELECT : 0;
  }

  switch (key) {
  case VK_BACK: case VK_DELETE: case VK_RETURN: case VK_ESCAPE:
  case VK_LEFT: case VK_RIGHT: case VK_HOME: case VK_END:
  case VK_UP: case VK_DOWN:
    return key_command + key;
  default:
    break;
  }

  state[key] |= 0x80;
  wchar_t chars[8]{};
  const UINT scan = static_cast<UINT>((msg.lParam >> 16) & 0xff);
  // Flag 4 translates with the game's keyboard layout without modifying its dead-key state.
  const int count = ToUnicodeEx(key, scan, state, chars, static_cast<int>(std::size(chars)),
                                4, GetKeyboardLayout(0));
  if (count != 1 || chars[0] < L' ' || chars[0] > L'~') return 0;
  return static_cast<unsigned>(chars[0]);
}

bool process_window_message(MSG &msg, HWND foreground, ULONGLONG now) noexcept {
  const bool key_down = msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN;
  if (!key_down && msg.message != WM_CHAR) return false;

  std::lock_guard guard(input_mutex);
  if (editing_owner && (foreground != game_window || now - last_poll > lease_ms)) clear_session();
  if (!editing_owner || !msg.hwnd ||
      (msg.hwnd != game_window && !IsChild(game_window, msg.hwnd))) return false;

  // Some layouts or the input method deliver a character without a matching key-down.
  // Swallow translated key-down messages before TranslateMessage to prevent duplicates.
  const auto value = msg.message == WM_CHAR
      ? (msg.wParam >= L' ' && msg.wParam <= L'~' ? static_cast<unsigned>(msg.wParam) : 0)
      : decode_key(msg);
  if (!value) return false;

  if (value == paste_command) {
    // Queue the gesture only. Never open the clipboard inside WH_GETMESSAGE.
    if (!(msg.lParam & (1L << 30))) enqueue(value, 1);
    msg.message = WM_NULL;
    return false;
  }
  const auto repeat = std::clamp<unsigned>(LOWORD(msg.lParam), 1, 32);
  if (!enqueue(value, repeat)) return false;
  msg.message = WM_NULL;
  const bool first_character = value < key_command && !logged_character;
  logged_character |= first_character;
  return first_character;
}

LRESULT CALLBACK read_window_message(int code, WPARAM remove, LPARAM data) {
  if (code == HC_ACTION && remove == PM_REMOVE && data) {
    auto &msg = *reinterpret_cast<MSG *>(data);
    if (process_window_message(msg, foreground_window(), GetTickCount64()) && log_line) {
      log_line(L"search: first foreground keyboard character received");
    }
  }
  return CallNextHookEx(nullptr, code, remove, data);
}

bool begin_session(void *owner, HWND foreground, bool query = false) noexcept {
  DWORD process = 0;
  const DWORD thread = foreground ? GetWindowThreadProcessId(foreground, &process) : 0;
  if (!thread || process != GetCurrentProcessId()) {
    if (log_line) {
      log_line(foreground ? L"search: open refused because the foreground window is not owned by the game"
                          : L"search: open refused because no window is foreground");
    }
    return false;
  }

  DWORD hook_error = ERROR_SUCCESS;
  bool installed_hook = false;
  {
    std::lock_guard guard(input_mutex);
    if (window_thread != thread) {
      if (message_hook) UnhookWindowsHookEx(message_hook);
      message_hook = nullptr;
      window_thread = 0;
    }
    if (!message_hook) {
      message_hook = SetWindowsHookExW(WH_GETMESSAGE, read_window_message, module, thread);
      if (message_hook) {
        window_thread = thread;
      } else {
        hook_error = GetLastError();
      }
    }
    installed_hook = message_hook != nullptr;
    if (installed_hook) {
      clear_session();
      ++session_id;
      editing_owner = owner;
      query_session = query;
      game_window = foreground;
      last_poll = GetTickCount64();
    }
  }
  if (log_line && !installed_hook) {
    wchar_t line[120]{};
    swprintf_s(line, L"search: WH_GETMESSAGE registration failed (Win32 error %lu)", hook_error);
    log_line(line);
  }
  if (log_line && installed_hook) log_line(L"search: keyboard capture active for the game window");
  return installed_hook;
}

double read_key(void *owner) noexcept {
  std::unique_lock guard(input_mutex);
  if (editing_owner != owner) return -1;
  if (game_window != foreground_window() || GetTickCount64() - last_poll > lease_ms) {
    clear_session();
    return -1;
  }
  last_poll = GetTickCount64();
  if (paste.cursor < paste.length) {
    const auto ch = paste.text[paste.cursor++];
    if (paste.cursor == paste.length) paste = {};
    return ch;
  }
  if (read_index == write_index) return 0;
  const auto value = pending[read_index];
  read_index = (read_index + 1) % pending.size();
  if (value == paste_command && query_session) {
    // A delayed-rendering clipboard owner can dispatch messages. Do not hold
    // the input lock or deliver its text to a newly opened field.
    const auto session = session_id;
    guard.unlock();
    const auto line = clipboard_line();
    guard.lock();
    if (session != session_id || editing_owner != owner) return -1;
    if (game_window != foreground_window() || GetTickCount64() - last_poll > lease_ms) {
      clear_session();
      return -1;
    }
    paste = line;
    return paste_command + paste.length;
  }
  return value;
}

bool controller_up() noexcept {
  if (!xinput_state) return false;
  for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index) {
    XINPUT_STATE state{};
    if (xinput_state(index, &state) == ERROR_SUCCESS &&
        ((state.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) || state.Gamepad.sThumbLY > 16000)) {
      return true;
    }
  }
  return false;
}

bool set_number(GfxValue &value, double number) noexcept {
  value.object_interface = nullptr;
  value.number = number;
  value.type = 5;
  return true;
}

#endif
char const *first_string_argument(GfxCall const *call) noexcept {
  if (!call || !call->argument_count || !call->arguments) return nullptr;
  auto const &arg = *call->arguments;
  if ((arg.type & 0x8f) != 6) return nullptr;
  return (arg.type & 0x40) ? (arg.managed_string ? *arg.managed_string : nullptr) : arg.string;
}

#ifndef EDUI_PROBE_ONLY
bool parameter_request(void *owner, GfxCall const *call) noexcept {
  if (!call || call->method != get_parameter_method || call->argument_count != 1) return false;
  auto const *name = first_string_argument(call);
  if (!name) return false;
#ifdef EDUI_PLUS_RADIO
  constexpr char radio_prefix[] = "EDUI-Plus.Radio.";
  if (std::strncmp(name, radio_prefix, sizeof(radio_prefix) - 1) == 0) {
    // Verify the numeric return slot before performing any operation.
    if (!call->result || call->result->type > 5) return false;
    auto op = name + sizeof(radio_prefix) - 1;
    const auto length = strnlen_s(op, 48);
    double result{};
    if (length == 48 || !radio::bridge::request({op, length}, result)) return false;
    return set_number(*call->result, result);
  }
#endif
  if (log_line && !logged_parameter_call.test_and_set())
    log_line(L"search: GetGenericParam reached the communication dispatcher");
  if (std::strncmp(name, "EDUI-Plus.Search.", sizeof("EDUI-Plus.Search.") - 1) != 0) return false;

  const bool query = std::strcmp(name, "EDUI-Plus.Search.OpenQuery") == 0;
  const bool open = query || std::strcmp(name, "EDUI-Plus.Search.Open") == 0;
  if (open && log_line) log_line(L"search: keyboard session open request reached the DLL");
  // Match the stock number write. Never overwrite a managed result or object.
  if (!call->result || call->result->type > 5) {
    if (open && log_line) log_line(L"search: open refused by the result guard");
    return false;
  }

  double result = 0;
  constexpr char market_match[] = "EDUI-Plus.Search.MarketMatch.";
  if (std::strcmp(name, "EDUI-Plus.Search.PanelVersion") == 0) {
    // A shared panel can check compatibility without taking keyboard focus.
    result = 1;
  } else if (open) {
    result = begin_session(owner, foreground_window(), query) ? 1 : 0;
  } else if (std::strcmp(name, "EDUI-Plus.Search.Read") == 0) {
    result = read_key(owner);
    if (log_line && !logged_first_read.test_and_set()) {
      log_line(result < 0 ? L"search: first editor read found no active keyboard session"
                         : L"search: editor is polling the keyboard session");
    }
    if (result > 0 && result < key_command && log_line && !logged_first_delivered.test_and_set()) {
      log_line(L"search: first character returned to the editor");
    }
  } else if (std::strcmp(name, "EDUI-Plus.Search.Applied") == 0) {
    if (log_line) log_line(L"search: editor confirmed nonempty native text after filtering");
  } else if (std::strcmp(name, "EDUI-Plus.Search.Close") == 0) {
    std::lock_guard guard(input_mutex);
    if (editing_owner == owner) clear_session();
  } else if (std::strcmp(name, "EDUI-Plus.Search.ControllerUp") == 0) {
    result = controller_up() ? 1 : 0;
  } else if (std::strcmp(name, "EDUI-Plus.Search.MarketRefresh") == 0) {
    auto count = market_search::refresh();
    if (log_line) log_line(count ? L"market: loaded local commodity aliases" :
                                  L"market: no local aliases, using display names and tokens");
    result = static_cast<double>(count);
  } else if (std::strncmp(name, market_match, sizeof(market_match) - 1) == 0) {
    auto const *request = name + sizeof(market_match) - 1;
    const auto match = market_search::lookup({request, strnlen_s(request, 594)});
    result = static_cast<int>(match);
    static std::atomic_flag matched{};
    if (match == market_search::Match::alias && log_line && !matched.test_and_set())
      log_line(L"market: English commodity alias matched");
  } else {
    return false;
  }
  return set_number(*call->result, result);
}
#endif

void __fastcall communication_dispatch(void *owner, GfxCall const *call) noexcept {
  // Only the reviewed SendEventToGame method carries names of UI actions.
  if (call && call->method == 4) {
    const auto *event = first_string_argument(call);
    if (probe::active()) probe::event(event);
#if defined(EDUI_PLUS_RADIO) && !defined(EDUI_PROBE_ONLY)
    if (event && (!std::strcmp(event, "Confirmed Quit Game") ||
                  !std::strcmp(event, "Confirmed Quit To Main Menu")))
      radio::bridge::stop_for_exit();
#endif
  }
#ifndef EDUI_PROBE_ONLY
  if (parameter_request(owner, call)) return;
#endif
  original_communication_dispatch(owner, call);
}

} // namespace

bool initialize(HMODULE image, HMODULE plugin, std::uintptr_t dispatch_rva, unsigned generic_param_method,
                runtime::log_callback log) noexcept {
  auto *dispatcher = reinterpret_cast<unsigned char *>(image) + dispatch_rva;
  if (std::memcmp(dispatcher, communication_dispatch_entry, sizeof(communication_dispatch_entry))) return false;
#ifdef EDUI_PROBE_ONLY
  (void)plugin;
  (void)generic_param_method;
  (void)log;
#else
  module = plugin;
  get_parameter_method = generic_param_method;
  log_line = log;
  if (auto xinput = LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
    xinput_state = reinterpret_cast<xinput_state_fn>(GetProcAddress(xinput, "XInputGetState"));
  }
#endif
  if (MH_CreateHook(dispatcher, reinterpret_cast<void *>(&communication_dispatch),
                    reinterpret_cast<void **>(&original_communication_dispatch)) != MH_OK) return false;
  if (MH_EnableHook(dispatcher) == MH_OK) {
    installed_dispatcher = dispatcher;
    return true;
  }
  MH_RemoveHook(dispatcher);
  return false;
}

void shutdown() noexcept {
  if (installed_dispatcher && MH_RemoveHook(installed_dispatcher) == MH_OK)
    installed_dispatcher = nullptr;
#ifndef EDUI_PROBE_ONLY
#ifdef EDUI_PLUS_RADIO
  radio::bridge::shutdown();
#endif
  std::lock_guard guard(input_mutex);
  clear_session();
  if (message_hook) UnhookWindowsHookEx(message_hook);
  message_hook = nullptr;
  window_thread = 0;
#endif
}

} // namespace edui_plus::search_keyboard
