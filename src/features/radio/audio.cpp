#include "audio.h"
#include "game_music.h"

#include <windows.h>
#include <mfplay.h>
#include <wrl.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>
#include <utility>

namespace edui_plus::radio {
namespace {
using namespace std::chrono_literals;
using Microsoft::WRL::ComPtr;
using Clock = std::chrono::steady_clock;
constexpr std::uint64_t second = 10'000'000; // MFPlay uses 100 ns ticks.

// Keep the optional Windows media runtime out of the player's static imports.
// Load it once, only when the first item is selected.
auto media_factory() noexcept {
  using Factory = decltype(&MFPCreateMediaPlayer);
  static Factory factory = [] {
    Factory fn{};
    if (auto module = LoadLibraryExW(L"mfplay.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
      const auto address = GetProcAddress(module, "MFPCreateMediaPlayer");
      static_assert(sizeof(address) == sizeof(fn));
      std::memcpy(&fn, &address, sizeof(fn));
    }
    return fn;
  }();
  return factory;
}

// Each source has its own callback. Delayed notifications from discarded
// sources never access the worker, the UI or another player's state.
struct Events final : Microsoft::WRL::RuntimeClass<
    Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IMFPMediaPlayerCallback> {
  std::atomic<HRESULT> error{S_OK};
  std::atomic<bool> ready{}, playing{}, ended{};
  void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER *event) noexcept override {
    // Seeking is optional. A rejected position leaves the file at its start.
    if (event->eEventType == MFP_EVENT_TYPE_POSITION_SET) return;
    if (event->eEventType == MFP_EVENT_TYPE_ACQUIRE_USER_CREDENTIAL) {
      reinterpret_cast<MFP_ACQUIRE_USER_CREDENTIAL_EVENT *>(event)->fProceedWithAuthentication = FALSE;
      error = E_ACCESSDENIED;
      return;
    }
    if (FAILED(event->hrEvent)) {
      error = event->hrEvent;
      return;
    }
    switch (event->eEventType) {
    case MFP_EVENT_TYPE_MEDIAITEM_CREATED: {
      auto item = reinterpret_cast<MFP_MEDIAITEM_CREATED_EVENT *>(event)->pMediaItem;
      BOOL audio{}, selected{};
      if (!item || FAILED(item->HasAudio(&audio, &selected)) || !audio || !selected) {
        error = HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
        break;
      }
      auto hr = event->pMediaPlayer->SetMediaItem(item);
      if (FAILED(hr)) error = hr;
      break;
    }
    case MFP_EVENT_TYPE_MEDIAITEM_SET: ready = true; break;
    case MFP_EVENT_TYPE_PLAY: playing = true; break;
    case MFP_EVENT_TYPE_PAUSE: playing = false; break;
    case MFP_EVENT_TYPE_PLAYBACK_ENDED: ended = true; break;
    case MFP_EVENT_TYPE_ERROR: error = E_FAIL; break;
    default: break;
    }
  }
};

bool local_source(std::wstring const &path) {
  auto drive = path.size() > 3 && ((path[0] >= L'A' && path[0] <= L'Z') ||
                                  (path[0] >= L'a' && path[0] <= L'z'));
  return drive && path[1] == L':' && (path[2] == L'\\' || path[2] == L'/') && path.size() >= 5 &&
         (!_wcsicmp(path.c_str() + path.size() - 4, L".wav") ||
          !_wcsicmp(path.c_str() + path.size() - 4, L".mp3"));
}

struct Track {
  std::uint64_t id{};
  bool network{}, started{}, paused{};
  unsigned volume{}, resume_seconds{};
  ComPtr<Events> events;
  ComPtr<IMFPMediaPlayer> player;
  Clock::time_point deadline = Clock::now() + 15s;
  Clock::time_point next_sample{};
  std::uint64_t duration_ticks{};
  unsigned duration{}, remaining{};
  void silence() noexcept {
    if (!player || !started) return;
    // Shutdown can wait on a stream. Cut the output before releasing it.
    if (FAILED(player->SetVolume(0.0f))) player->SetMute(TRUE);
    player->Stop();
    started = false;
  }
  ~Track() {
    if (player) player->Shutdown();
  }
  HRESULT open(std::wstring const &source) {
    if (source.find(L'\0') != std::wstring::npos) return E_INVALIDARG;
    network = source.starts_with(L"https://");
    if (network) {
      const auto host = source.substr(8, source.find_first_of(L"/?#", 8) - 8);
      if (host.empty() || host.find_first_of(L"@\\") != host.npos ||
          source.find_first_of(L" \t\r\n") != source.npos) return E_INVALIDARG;
    } else if (!local_source(source)) return E_INVALIDARG;
    auto factory = media_factory();
    if (!factory) return HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND);
    events = Microsoft::WRL::Make<Events>();
    if (!events) return E_OUTOFMEMORY;
    auto hr = factory(nullptr, FALSE, MFP_OPTION_FREE_THREADED_CALLBACK, events.Get(), nullptr, &player);
    if (FAILED(hr)) return hr;
    return player->CreateMediaItemFromURL(source.c_str(), FALSE, 0, nullptr);
  }
  HRESULT prepare() {
    if (FAILED(events->error.load())) return events->error.load();
    if (events->ended) return E_FAIL;
    if (Clock::now() >= deadline) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (!events->ready) return S_FALSE;
    if (!started) {
      started = true;
      auto hr = player->SetVolume(0.0f);
      if (SUCCEEDED(hr) && resume_seconds && !network) seek_before_play();
      if (SUCCEEDED(hr)) hr = player->Play();
      if (FAILED(hr)) return hr;
    }
    return events->playing ? S_OK : S_FALSE;
  }
  HRESULT gain(unsigned value) {
    const auto hr = player->SetVolume(value / 100.0f);
    if (SUCCEEDED(hr)) volume = value;
    return hr;
  }

  bool read_time(auto get, std::uint64_t &ticks) const noexcept {
    PROPVARIANT value{};
    // MFP_POSITIONTYPE_100NS is GUID_NULL in mfplay.h.
    const auto hr = (player.Get()->*get)(GUID{}, &value);
    bool ok = SUCCEEDED(hr);
    if (ok && value.vt == VT_UI8) ticks = value.uhVal.QuadPart;
    else if (ok && value.vt == VT_I8 && value.hVal.QuadPart >= 0)
      ticks = static_cast<std::uint64_t>(value.hVal.QuadPart);
    else ok = false;
    PropVariantClear(&value);
    return ok;
  }

  void seek_before_play() noexcept {
    const auto start = resume_seconds * second;
    if (!read_time(&IMFPMediaPlayer::GetDuration, duration_ticks) ||
        duration_ticks > UINT_MAX * second || start + 3 * second >= duration_ticks) return;
    ComPtr<IMFPMediaItem> item;
    MFP_MEDIAITEM_CHARACTERISTICS flags{};
    if (FAILED(player->GetMediaItem(&item)) || !item ||
        FAILED(item->GetCharacteristics(&flags)) || !(flags & MFP_MEDIAITEM_CAN_SEEK) ||
        (flags & MFP_MEDIAITEM_IS_LIVE)) return;
    PROPVARIANT value{};
    value.vt = VT_I8;
    value.hVal.QuadPart = static_cast<LONGLONG>(start);
    // MFPlay applies a stopped player's position when Play is issued.
    // Play still runs if this optional SetPosition fails synchronously.
    (void)player->SetPosition(GUID{}, &value);
  }

  // Use the media clock so paused or buffering tracks do not drift.
  void sample_time() noexcept {
    if (network || Clock::now() < next_sample) return;
    next_sample = Clock::now() + 200ms;
    if (!duration_ticks && !read_time(&IMFPMediaPlayer::GetDuration, duration_ticks)) return;
    if (duration_ticks > second * UINT_MAX) return; // Unknown duration sentinel.
    auto seconds = [](std::uint64_t ticks) {
      return static_cast<unsigned>((ticks + second - 1) / second);
    };
    duration = seconds(duration_ticks);
    std::uint64_t position{};
    remaining = read_time(&IMFPMediaPlayer::GetPosition, position) && position < duration_ticks
        ? seconds(duration_ticks - position) : 0;
  }
};
} // namespace

struct Audio::Impl {
  explicit Impl(runtime::log_callback log) : logger(log) {}
  runtime::log_callback logger;
  std::mutex lock;
  std::condition_variable wake;
  std::thread worker;
  std::uint64_t generation{};
  unsigned resume_seconds{};
  std::wstring source;
  bool quit{}, stop_requested{}, want_pause{}, worker_failed{};
  AudioStatus state{};

  ~Impl() {
    {
      std::lock_guard guard(lock);
      quit = true;
    }
    wake.notify_one();
    if (worker.joinable()) worker.join();
  }

  // All Media Foundation calls, including shutdown, happen outside the
  // command mutex. UI operations only replace the latest request.
  void run() noexcept {
    const auto com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    try {
      std::uint64_t seen{};
      GameMusic music(logger);
      std::unique_ptr<Track> active, next;
      for (;;) {
        // Both live and local sources are silent until playback succeeds.
        // A pending replacement does not interrupt an audible current track.
        music.update(active && active->volume && active->events->playing &&
                     !active->events->ended && SUCCEEDED(active->events->error.load()));
        std::unique_lock guard(lock);
        auto changed = [&] {
          return quit || generation != seen ||
                 (active && (state.volume != active->volume || want_pause != active->paused));
        };
        if (next || active) wake.wait_for(guard, next ? 10ms : 50ms, changed);
        else wake.wait(guard, changed);
        if (quit || stop_requested) {
          const bool exiting = quit;
          stop_requested = false;
          guard.unlock();
          if (active) active->silence();
          music.update(false);
          active.reset();
          next.reset();
          if (exiting) break;
          // Re-read the latest generation in case play followed stop.
          continue;
        }
        const auto level = state.volume;
        const bool pause = want_pause;
        if (generation != seen) {
          seen = generation;
          const auto id = state.pending;
          const auto resume = std::exchange(resume_seconds, 0u);
          auto path = std::move(source);
          guard.unlock();
          next.reset();
          if (!id) continue;
          next = std::make_unique<Track>();
          next->id = id;
          next->resume_seconds = resume;
          auto hr = FAILED(com) ? com : next->open(path);
          if (FAILED(hr)) {
            next.reset();
            guard.lock();
            if (seen == generation) {
              state.pending = 0;
              state.failed = id;
              state.error = hr;
            }
          }
          continue;
        }
        guard.unlock();
        if (active) {
          auto hr = active->events->error.load();
          if (SUCCEEDED(hr) && active->volume != level) hr = active->gain(level);
          if (SUCCEEDED(hr) && active->paused != pause && !active->network) {
            hr = pause ? active->player->Pause() : active->player->Play();
            if (SUCCEEDED(hr)) active->paused = pause;
          }
          const bool ended = active->events->ended;
          if (!ended && SUCCEEDED(hr)) active->sample_time();
          guard.lock();
          if (generation != seen) continue;
          if (active->network) want_pause = false;
          state.paused = !active->network && !active->events->playing;
          state.duration_seconds = active->duration;
          state.remaining_seconds = active->remaining;
          if (ended || FAILED(hr)) {
            state.current = 0;
            state.duration_seconds = state.remaining_seconds = 0;
            state.paused = want_pause = false;
            state.ended = ended;
            if (FAILED(hr)) { state.failed = active->id; state.error = hr; }
            guard.unlock();
            music.update(false);
            active.reset();
          } else guard.unlock();
        }
        if (!next) continue;
        auto hr = next->prepare();
        if (hr == S_FALSE) continue;
        if (SUCCEEDED(hr)) next->sample_time();
        guard.lock();
        if (seen != generation || quit) continue;
        guard.unlock();
        if (SUCCEEDED(hr)) {
          // Keep the previous track audible until the candidate is playing
          // muted. Only one track may have a nonzero gain during handoff.
          if (active) hr = active->gain(0);
          if (SUCCEEDED(hr)) hr = next->gain(level);
        }
        guard.lock();
        if (generation != seen || quit) {
          const bool stopping = quit || stop_requested;
          guard.unlock();
          next->silence();
          if (stopping) continue;
          next.reset();
          if (active) active->gain(level);
          continue;
        }
        state.pending = 0;
        if (FAILED(hr)) {
          state.error = hr;
          state.failed = next->id;
          guard.unlock();
          next.reset();
          if (active && active->volume != level) active->gain(level);
        } else {
          state = AudioStatus{next->id, 0, 0, false, false, state.volume, S_OK,
                              next->remaining, next->duration};
          want_pause = false;
          guard.unlock();
          active = std::move(next);
        }
      }
    } catch (...) {
      std::lock_guard guard(lock);
      state = AudioStatus{0, 0, state.pending ? state.pending : state.current, false, false, state.volume, E_FAIL};
      worker_failed = true;
    }
    if (SUCCEEDED(com)) CoUninitialize();
  }
};

Audio::Audio(runtime::log_callback log) : impl_(std::make_unique<Impl>(log)) {}
Audio::~Audio() = default;
void Audio::play(std::wstring source, std::uint64_t id, unsigned resume_seconds) {
  if (!id) return;
  auto &p = *impl_;
  std::lock_guard guard(p.lock);
  if (!p.worker.joinable()) {
    try {
      p.worker = std::thread([&p] { p.run(); });
    } catch (...) {
      p.state.failed = id;
      p.state.error = E_OUTOFMEMORY;
      return;
    }
  } else if (p.worker_failed) {
    p.state.failed = id;
    p.state.error = E_FAIL;
    return;
  }
  ++p.generation;
  p.source = std::move(source);
  p.resume_seconds = resume_seconds;
  p.state.pending = id;
  p.state.failed = 0;
  p.state.ended = false;
  p.state.error = S_OK;
  p.wake.notify_one();
}
AudioStatus Audio::cancel_pending() {
  auto &p = *impl_;
  std::lock_guard guard(p.lock);
  if (p.state.pending) {
    ++p.generation;
    p.source.clear();
    p.state.pending = 0;
    p.wake.notify_one();
  }
  return p.state;
}
void Audio::stop() {
  auto &p = *impl_;
  std::lock_guard guard(p.lock);
  ++p.generation;
  p.source.clear();
  p.stop_requested = true;
  p.want_pause = false;
  p.state = AudioStatus{0, 0, 0, false, false, p.state.volume, S_OK};
  p.wake.notify_one();
}
void Audio::pause(bool paused) {
  std::lock_guard guard(impl_->lock);
  impl_->want_pause = paused;
  impl_->wake.notify_one();
}
void Audio::volume(unsigned percent) {
  std::lock_guard guard(impl_->lock);
  impl_->state.volume = std::min(percent, 100u);
  impl_->wake.notify_one();
}
AudioStatus Audio::status() const {
  std::lock_guard guard(impl_->lock);
  return impl_->state;
}
} // namespace edui_plus::radio
