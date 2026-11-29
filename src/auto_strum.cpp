// Keyboard auto-strum for guitar.
//
// Rock Band only accepts a note when the strum input changes from released to
// pressed while the right frets are held. Binding the strum to every fret key
// cannot work: holding one fret keeps "strum" held, so the next note never sees
// a new edge. Instead, each newly pressed fret schedules one short strum pulse.
//
// Frets pressed within a small window are grouped into a single pulse so a
// chord typed slightly unevenly counts as one strum, not an overstrum.
// Pulses only happen while the note track is running: in menus and on the
// pause screen the strum bar doubles as up/down navigation.
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <rex/cvar.h>
#include <rex/hook.h>
#include "auto_strum.h"
#include "input_instrument.h"

REXCVAR_DEFINE_BOOL(keyboard_auto_strum, false, "Input", "Keyboard guitar: newly pressed frets strum automatically during songs");
REXCVAR_DEFINE_INT32(auto_strum_chord_ms, 12, "Input", "Frets pressed within this many milliseconds share one automatic strum");
REXCVAR_DEFINE_INT32(auto_strum_pulse_ms, 34, "Input", "Duration of each automatic strum and of the release gap after it");
REXCVAR_DEFINE_INT32(auto_strum_gameplay_hold_ms, 250, "Input", "How long after the last note-track update a song is still considered active");
REXCVAR_DECLARE(bool, trace_guitar_input);

namespace {
using Clock = std::chrono::steady_clock;
constexpr std::uint16_t kFrets = 0x1000 | 0x2000 | 0x8000 | 0x4000 | 0x0100;  // A B Y X LB
constexpr std::uint16_t kStrumDown = 0x0002;
std::atomic<std::int64_t> last_gameplay_tick{0};

std::int64_t NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();
}

struct StrumState {
  std::uint16_t previous_frets = 0;
  bool pending = false;          // a fret went down; strum after the chord window
  std::int64_t pending_since = 0;
  std::int64_t pulse_start = -1; // current or most recent pulse
  bool queued = false;           // another fret went down during a pulse
};
StrumState strum;  // serialized by LockInputApi in the XamInputGetState hook
}

void MarkGameplayTick() { last_gameplay_tick.store(NowMs(), std::memory_order_relaxed); }

bool GameplayActive() {
  const auto last = last_gameplay_tick.load(std::memory_order_relaxed);
  return last != 0 && NowMs() - last <= REXCVAR_GET(auto_strum_gameplay_hold_ms);
}

void ApplyAutoStrum(rex::input::X_INPUT_STATE& state) {
  if (!REXCVAR_GET(keyboard_auto_strum) || DrumsSelected()) return;
  const std::uint16_t buttons = static_cast<std::uint16_t>(state.gamepad.buttons);
  const std::uint16_t frets = buttons & kFrets;
  const std::uint16_t pressed = frets & ~strum.previous_frets;
  strum.previous_frets = frets;

  static bool was_active = false;
  const bool active = GameplayActive();
  if (active != was_active) {
    was_active = active;
    REXLOG_INFO("Auto-strum {}", active ? "active: song note track running" : "idle: menu, loading or pause");
  }
  if (!active) {  // menus, loading and pause: leave input untouched
    strum.pending = strum.queued = false;
    strum.pulse_start = -1;
    return;
  }

  const auto now = NowMs();
  const auto pulse = (std::max)(10,REXCVAR_GET(auto_strum_pulse_ms));
  const bool in_pulse = strum.pulse_start >= 0 && now - strum.pulse_start < pulse;
  const bool in_gap = strum.pulse_start >= 0 && !in_pulse && now - strum.pulse_start < 2 * pulse;

  if (pressed) {
    if (in_pulse || in_gap) strum.queued = true;
    else if (!strum.pending) { strum.pending = true; strum.pending_since = now; }
  }
  if (strum.queued && !in_pulse && !in_gap) {
    strum.queued = false; strum.pending = true; strum.pending_since = now;
  }
  if (strum.pending && now - strum.pending_since >= REXCVAR_GET(auto_strum_chord_ms)) {
    strum.pending = false; strum.pulse_start = now;
    if (REXCVAR_GET(trace_guitar_input)) REXLOG_INFO("AUTO strum frets={:04X}", frets);
  }
  if (strum.pulse_start >= 0 && now - strum.pulse_start < pulse) state.gamepad.buttons = static_cast<std::uint16_t>(buttons | kStrumDown);
}
