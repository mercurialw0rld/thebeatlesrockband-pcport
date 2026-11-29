// Song-activity signal for keyboard auto-strum.
//
// sub_822688E8 was identified by sampling the game in menus, song select
// (with preview audio), active songs and the pause screen: it ran in 92% of
// sampled song seconds and in none of the menu or song-select seconds, and
// stops while paused. It calls the other song-only candidates (sub_82254E40,
// sub_82267CD0) and has no direct callers, consistent with a per-frame
// virtual update of the note track. Each call marks the song as active.
#include <rex/hook.h>
#include "auto_strum.h"

extern "C" REX_FUNC(__imp__sub_822688E8);
REX_HOOK_RAW(sub_822688E8) {
  MarkGameplayTick();
  __imp__sub_822688E8(ctx, base);
}
