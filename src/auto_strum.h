#pragma once
#include <rex/input/input.h>

// Keyboard "tap" mode: a newly pressed fret produces a short strum pulse while
// a song is being played. Menus and the pause screen are never affected.
void ApplyAutoStrum(rex::input::X_INPUT_STATE& state);

// Called by the gameplay detector each time the note track advances.
void MarkGameplayTick();
bool GameplayActive();
