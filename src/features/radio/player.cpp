#include "player.h"
#include "audio.h"
#include "catalog.h"
#include "history.h"
#include "playback_journal.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <numeric>
#include <random>
#include <thread>
#include <utility>

namespace edui_plus::radio {
namespace {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
constexpr unsigned network = 1, local = 2;

Source source_kind(unsigned source) {
  return source == network ? Source::network : source == local ? Source::local : Source::galnet;
}

using Keys = std::vector<std::string>;
Keys index_items(std::vector<Item> const &items) {
  Keys result;
  result.reserve(items.size());
  for (auto const &item : items) result.push_back(media_key(item));
  return result;
}

// Parse entire fields. Invalid or overlong arguments cannot select row zero.
bool number(std::string_view &input, unsigned &out, bool last) noexcept {
  const auto dot = input.find('.');
  if (last != (dot == input.npos) || input.empty() || dot == 0) return false;
  auto field = input.substr(0, dot);
  const auto end = field.data() + field.size();
  auto parsed = std::from_chars(field.data(), end, out);
  if (parsed.ec != std::errc{} || parsed.ptr != end) return false;
  input.remove_prefix(field.size() + (last ? 0 : 1));
  return true;
}

struct Selection {
  std::uint64_t id{};
  unsigned source{};
  int index{-1};
  Item item;
  std::string key;
};
} // namespace

struct Player::Impl {
  std::filesystem::path ini;
  PlaybackJournal journal;
  runtime::log_callback logger;
  std::mutex lock;
  std::condition_variable wake;
  std::thread worker;
  bool quit{}, loading{}, requested{}, config_failed{}, failed{};
  Catalog catalog;
  Keys station_keys, track_keys;
  History recent;
  std::optional<unsigned> save_volume;
  std::optional<Source> save_source;
  std::optional<LocalMode> save_mode;
  std::optional<bool> save_resume, save_on_foot;
  bool save_history{};
  unsigned saved_seconds{};
  unsigned revision{}, retries{};
  Clock::time_point retry_at{};
  Audio audio;
  std::uint64_t serial{};
  Selection active, pending, last;
  // Only the worker that automatically paused an item may resume it.
  enum class Suspended { none, track, station };
  Suspended suspended{};
  bool manual_pause{};
  bool advancing{};
  unsigned remaining_attempts{};
  std::vector<unsigned> shuffle_order;
  std::mt19937 random{static_cast<unsigned>(Clock::now().time_since_epoch().count())};

  Impl(std::filesystem::path path, runtime::log_callback log, std::filesystem::path journals)
      : ini(std::move(path)), journal(std::move(journals)), logger(log), audio(log) {}
  ~Impl() {
    {
      std::lock_guard guard(lock);
      checkpoint(audio.status(), true);
      quit = true;
      audio.stop();
    }
    wake.notify_one();
    if (worker.joinable()) worker.join();
  }

  std::vector<Item> const &list(unsigned source) const {
    return source == network ? catalog.stations : catalog.tracks;
  }

  Keys const &keys(unsigned source) const {
    return source == network ? station_keys : track_keys;
  }

  int last_index(unsigned source) const {
    if (active.id && active.source == source && active.index >= 0) return active.index;
    const auto &ids = keys(source);
    for (auto const &row : recent) {
      if (row.source != source_kind(source)) continue;
      auto it = std::find(ids.begin(), ids.end(), row.key);
      if (it != ids.end()) return static_cast<int>(it - ids.begin());
    }
    return -1;
  }

  // Promote only confirmed playback. Failed requests must not displace the
  // current item, and a list refresh can change row numbers at any time.
  void remember() {
    if (active.key.empty()) return;
    std::erase_if(recent, [&](auto const &row) { return row.key == active.key; });
    recent.insert(recent.begin(), {source_kind(active.source), active.key, 0});
    if (recent.size() > 20) recent.resize(20);
    saved_seconds = 0;
    save_history = true;
  }

  void checkpoint(AudioStatus const &now, bool flush = false) {
    if (!active.id || active.source != local || recent.empty() || recent.front().key != active.key) return;
    auto &position = recent.front().seconds;
    if (now.current == active.id && now.duration_seconds && now.remaining_seconds > 0 &&
        now.remaining_seconds <= now.duration_seconds) {
      position = now.duration_seconds - now.remaining_seconds;
    } else if (now.ended && !now.current) {
      position = 0;
      flush = true;
    }
    if (position != saved_seconds && (flush || now.paused || position >= saved_seconds + 5))
      save_history = true;
  }

  bool dirty() const { return save_history || save_volume || save_source || save_mode || save_resume || save_on_foot; }

  bool watching() const {
    return active.id || pending.id || retry_at != Clock::time_point{} || suspended != Suspended::none;
  }

  void persist(std::unique_lock<std::mutex> &guard) {
    auto history = save_history ? recent : History{};
    if (!history.empty()) saved_seconds = history.front().seconds;
    save_history = false;
    auto volume = std::exchange(save_volume, {});
    auto source = std::exchange(save_source, {});
    auto mode = std::exchange(save_mode, {});
    auto resume = std::exchange(save_resume, {});
    auto on_foot = std::exchange(save_on_foot, {});
    guard.unlock();
    const bool saved = save_preferences(ini, volume, source, mode, resume, on_foot);
    if (!history.empty()) write_history(ini, history);
    guard.lock();
    if (saved && volume) catalog.volume = *volume;
    if (saved && source) catalog.default_source = *source;
  }

  void remap(Selection &selection) {
    if (!selection.id) return;
    auto const &items = list(selection.source);
    auto it = std::find_if(items.begin(), items.end(), [&](auto const &row) {
      return row.source == selection.item.source;
    });
    // Keep the actual playing title even if its file disappears from the list.
    selection.index = it == items.end() ? -1 : static_cast<int>(it - items.begin());
    if (it != items.end()) selection.item.title = it->title;
  }

  bool select(unsigned source, unsigned index, bool automatic = false, bool resume = false) {
    if ((source != network && source != local) || index >= list(source).size()) return false;
    Selection choice{++serial, source, static_cast<int>(index), list(source)[index], keys(source)[index]};
    checkpoint(audio.status(), true);
    unsigned seconds{};
    if (resume && source == local && catalog.resume_local && choice.key != active.key) {
      auto found = std::find_if(recent.begin(), recent.end(), [&](auto const &row) {
        return row.source == Source::local && row.key == choice.key;
      });
      if (found != recent.end()) seconds = found->seconds;
    }
    audio.play(choice.item.source, choice.id, seconds);
    suspended = Suspended::none;
    // An older request may have finished exactly as play() superseded it.
    // Keep the correct title while the replacement is opening.
    confirm(audio.status());
    pending = std::move(choice);
    last = pending;
    failed = false;
    advancing = automatic && source == local;
    retry_at = {};
    if (!automatic) retries = 0;
    wake.notify_one();
    return true;
  }

  void stop() {
    checkpoint(audio.status(), true);
    audio.stop();
    if (active.id) last = active;
    pending = active = {};
    suspended = Suspended::none;
    manual_pause = false;
    retry_at = {};
    failed = advancing = false;
    retries = 0;
    wake.notify_one();
  }

  // Keep one permutation while browsing a shuffled list. Moving back follows
  // the same order, and a full traversal visits every row once.
  unsigned adjacent(unsigned source, unsigned index, bool previous) {
    const auto count = static_cast<unsigned>(list(source).size());
    const auto step = previous ? count - 1 : 1u;
    if (source != local || catalog.local_mode != LocalMode::shuffle) return (index + step) % count;
    if (shuffle_order.size() != count) {
      shuffle_order.resize(count);
      std::iota(shuffle_order.begin(), shuffle_order.end(), 0u);
      std::shuffle(shuffle_order.begin(), shuffle_order.end(), random);
    }
    const auto pos = std::ranges::find(shuffle_order, index) - shuffle_order.begin();
    return shuffle_order[(pos + step) % count];
  }

  void advance(Selection const &from) {
    // An unreadable track must not keep a repeat mode retrying forever.
    const auto count = static_cast<unsigned>(catalog.tracks.size());
    const auto mode = catalog.local_mode;
    if (!advancing) remaining_attempts = mode == LocalMode::repeat_one ? 1 : count;
    advancing = false;
    if (from.index < 0 || !remaining_attempts) return;
    const auto current = static_cast<unsigned>(from.index);
    if (current >= count || (mode == LocalMode::sequential && current + 1 == count)) return;
    --remaining_attempts;
    select(local, mode == LocalMode::repeat_one ? current : adjacent(local, current, false), true);
  }

  void retry(Selection const &station) {
    if (station.index >= 0 && retries < 2) {
      last = station;
      ++retries;
      retry_at = Clock::now() + 2s * retries;
    } else failed = true;
  }

  void confirm(AudioStatus const &now) {
    if (pending.id && now.current == pending.id) {
      active = std::exchange(pending, {});
      manual_pause = false;
      remember();
      advancing = false;
      failed = false;
    }
  }

  void disembark() {
    if (catalog.play_on_foot || suspended != Suspended::none) return;
    const auto now = audio.cancel_pending();
    confirm(now);
    pending = {};
    advancing = false;
    if (active.id && now.current == active.id && active.source == local) {
      // A manual resume can still be in flight. The last command wins.
      if (manual_pause) return;
      checkpoint(now, true);
      audio.pause(true);
      suspended = Suspended::track;
    } else {
      // A live stream cannot be paused. Only reconnect a confirmed station,
      // including one awaiting a retry. Never start an unconfirmed choice.
      const bool reconnect = (active.id && active.source == network) ||
                             retry_at != Clock::time_point{} || (retries && last.source == network);
      stop();
      if (reconnect) suspended = Suspended::station;
    }
  }

  void embark() {
    const auto previous = std::exchange(suspended, Suspended::none);
    if (previous == Suspended::track) {
      if (active.id && active.id == audio.status().current && !manual_pause) audio.pause(false);
      else stop();
    } else if (previous == Suspended::station && last.index >= 0 && last.source == network) {
      select(network, static_cast<unsigned>(last.index));
    }
  }

  void update() {
    auto now = audio.status();
    confirm(now);
    checkpoint(now);
    if (suspended != Suspended::none) return;
    if (active.id && !now.current) {
      auto previous = std::exchange(active, {});
      if (!pending.id && (now.ended || now.failed == previous.id)) {
        if (previous.source == network) retry(previous);
        else if (now.ended) advance(previous);
        else failed = true;
        return; // The old EOF must not complete a newly scheduled selection.
      }
    }
    if (pending.id && !now.pending && !now.current && now.ended && !now.failed) {
      // A very short track may have ended between two worker ticks.
      auto finished = std::exchange(pending, {});
      if (finished.source == local) advance(finished);
      else retry(finished);
    }
    // Both sources can fail between polls. The audio backend retains the
    // last failed ID, so an old track's error can hide the candidate's ID.
    if (pending.id && !now.pending && now.failed) {
      auto rejected = std::exchange(pending, {});
      failed = true;
      if (active.id) last = active;
      else if (advancing) advance(rejected);
      else if (rejected.source == network && retries) retry(rejected);
    }
    if (retry_at != Clock::time_point{} && Clock::now() >= retry_at) {
      retry_at = {};
      if (last.index < 0 || !select(network, static_cast<unsigned>(last.index), true)) failed = true;
    }
  }

  void run() noexcept {
    std::unique_lock guard(lock);
    for (;;) {
      try {
        // More adjustments (or the final stop) can arrive during unlocked I/O.
        while (dirty()) persist(guard);
        if (quit) break;
        if (requested) {
          requested = false;
          const bool first = !revision;
          const bool idle = !watching();
          guard.unlock();
          journal.attach(idle);
          Catalog candidate;
          const bool valid = refresh_catalog(ini, candidate);
          // This worker is the only writer. Compare large track lists
          // without making panel reads wait on the command mutex.
          const bool changed = valid && (first || candidate.stations != catalog.stations ||
                                         candidate.tracks != catalog.tracks);
          auto stations = changed ? index_items(candidate.stations) : Keys{};
          auto tracks = changed ? index_items(candidate.tracks) : Keys{};
          auto restored = first && valid ? read_history(ini) : History{};
          guard.lock();
          if (quit) continue;
          config_failed = !valid;
          if (valid) {
            if (!save_volume && (first || candidate.volume != catalog.volume)) audio.volume(candidate.volume);
            if (save_mode) candidate.local_mode = *save_mode;
            if (save_resume) candidate.resume_local = *save_resume;
            if (save_on_foot) candidate.play_on_foot = *save_on_foot;
            if (changed || candidate.local_mode != catalog.local_mode) shuffle_order.clear();
            catalog.local_mode = candidate.local_mode;
            catalog.resume_local = candidate.resume_local;
            catalog.play_on_foot = candidate.play_on_foot;
            catalog.volume = candidate.volume;
            catalog.default_source = candidate.default_source;
          }
          if (changed) {
            if (first) recent.swap(restored);
            station_keys.swap(stations);
            track_keys.swap(tracks);
            std::swap(catalog, candidate);
            ++revision;
            remap(active);
            remap(pending);
            remap(last);
          }
          loading = requested;
          guard.unlock();
          candidate = {};
          guard.lock();
          if (quit) continue;
        }
        if (watching()) {
          guard.unlock();
          const auto event = journal.poll();
          guard.lock();
          if (quit) continue;
          if (event == PlaybackEvent::shutdown) {
            stop();
            guard.unlock();
            if (logger) logger(L"radio: stopped for Journal Shutdown");
            guard.lock();
            continue;
          }
          const auto previous = suspended;
          if (event == PlaybackEvent::reset && previous != Suspended::none) stop();
          else if (event == PlaybackEvent::disembark) disembark();
          else if (event == PlaybackEvent::embark) embark();
          if (logger && previous != suspended) {
            guard.unlock();
            logger(event == PlaybackEvent::disembark ? L"radio: playback suspended on foot" :
                   event == PlaybackEvent::embark ? L"radio: returning to vehicle" :
                                                    L"radio: discarded suspended playback");
            guard.lock();
            if (quit) continue;
          }
        }
        update();
      } catch (...) {
        if (!guard.owns_lock()) guard.lock();
        if (quit) break;
        loading = requested;
        failed = true;
      }
      if (quit || requested || dirty()) continue;
      if (watching()) wake.wait_for(guard, 40ms);
      else wake.wait(guard);
    }
  }

  double dispatch(std::string_view op) {
    if (op == "Default") {
      auto value = save_source.value_or(catalog.default_source);
      return value == Source::network ? network : value == Source::local ? local : 0;
    }
    if (op == "Browse.0" || op == "Browse.1" || op == "Browse.2") {
      save_source = source_kind(static_cast<unsigned>(op.back() - '0'));
      wake.notify_one();
      return 1;
    }
    if (op == "Last.1" || op == "Last.2") return last_index(op == "Last.1" ? network : local);
    if (op == "LocalMode") return static_cast<unsigned>(catalog.local_mode);
    if (op == "ResumeLocal") return catalog.resume_local;
    if (op == "PlayOnFoot") return catalog.play_on_foot;
    if (op == "ToggleOnFoot") {
      catalog.play_on_foot = !catalog.play_on_foot;
      save_on_foot = catalog.play_on_foot;
      wake.notify_one();
      return 1;
    }
    if (op == "NextMode" || op == "ToggleResume") {
      if (op == "NextMode") {
        catalog.local_mode = static_cast<LocalMode>((static_cast<unsigned>(catalog.local_mode) + 1) % 4);
        save_mode = catalog.local_mode;
        shuffle_order.clear();
      } else {
        catalog.resume_local = !catalog.resume_local;
        save_resume = catalog.resume_local;
      }
      wake.notify_one();
      return 1;
    }
    if (op == "Loading") return loading;
    if (op == "Revision") return revision;
    if (op == "Count.1") return static_cast<double>(catalog.stations.size());
    if (op == "Count.2") return static_cast<double>(catalog.tracks.size());
    unsigned source{}, index{}, chunk{};
    if (op.starts_with("Title.")) {
      op.remove_prefix(6);
      if (!number(op, source, false) || (source != network && source != local) ||
          !number(op, index, false) || !number(op, chunk, true) || index >= list(source).size()) return 0;
      return title_chunk(list(source)[index].title, chunk);
    }
    if (op == "Stop") {
      stop();
      return 1;
    }
    if (op.starts_with("Play.")) {
      op.remove_prefix(5);
      if (!number(op, source, false)) return 0;
      const bool versioned = op.find('.') != op.npos;
      if (!number(op, index, !versioned)) return 0;
      unsigned version{};
      if (versioned && (!number(op, version, true) || version != revision)) return 0;
      return select(source, index, false, true);
    }
    const auto now = audio.status();
    const bool connecting = pending.id || retry_at != Clock::time_point{};
    auto const &selected = active.id ? active : pending.id ? pending : last;
    if (op == "Failed") return failed || config_failed;
    if (op == "State") return suspended == Suspended::station ? 2 :
                              connecting ? 3 : !active.id ? 0 : now.paused ? 2 : 1;
    if (op == "Restart") {
      if (connecting || active.source != local || active.index < 0 || active.id != now.current) return 0;
      return select(local, static_cast<unsigned>(active.index));
    }
    if (op == "Source") return watching() ? selected.source : 0;
    if (op == "Index") return watching() ? selected.index : -1;
    if (op == "Remaining") return now.current == active.id ? now.remaining_seconds : 0;
    if (op == "Duration") return now.current == active.id ? now.duration_seconds : 0;
    if (op == "Volume") return now.volume;
    if (op == "VolumeUp" || op == "VolumeDown") {
      audio.volume(op == "VolumeUp" ? now.volume + 5 : now.volume > 5 ? now.volume - 5 : 0);
      save_volume = audio.status().volume;
      wake.notify_one();
      return 1;
    }
    if (op.starts_with("Now.")) {
      op.remove_prefix(4);
      auto const &shown = suspended == Suspended::station ? last : active;
      return shown.id && number(op, chunk, true) ? title_chunk(shown.item.title, chunk) : 0;
    }
    if (op == "Toggle") {
      if (connecting || suspended == Suspended::station || (active.id && active.source == network)) stop();
      else if (active.id) {
        suspended = Suspended::none;
        manual_pause = !now.paused;
        audio.pause(manual_pause);
      }
      else if (last.index >= 0) return select(last.source, static_cast<unsigned>(last.index));
      else return 0;
      return 1;
    }
    if (op == "Next" || op == "Prev") {
      auto const &cursor = pending.id ? pending : selected;
      if (!cursor.id || cursor.index < 0) return 0;
      const auto count = static_cast<unsigned>(list(cursor.source).size());
      if (!count) return 0;
      return select(cursor.source, adjacent(cursor.source, static_cast<unsigned>(cursor.index), op == "Prev"));
    }
    return 0;
  }
};

Player::Player(std::filesystem::path ini, runtime::log_callback log, std::filesystem::path journal_directory)
    : impl_(std::make_unique<Impl>(std::move(ini), log, std::move(journal_directory))) {}
Player::~Player() = default;
void Player::refresh() noexcept {
  std::lock_guard guard(impl_->lock);
  try {
    if (!impl_->worker.joinable()) impl_->worker = std::thread(&Impl::run, impl_.get());
    impl_->loading = impl_->requested = true;
    impl_->wake.notify_one();
  } catch (...) {
    impl_->config_failed = true;
  }
}
double Player::call(std::string_view op) noexcept try {
  std::lock_guard guard(impl_->lock);
  return impl_->dispatch(op);
} catch (...) {
  return 0;
}
} // namespace edui_plus::radio
