// Parts of the install screen (install_screen.cpp) that the setup screen (setup_screen.cpp) uses too: the file
// picker, the rows that find and install the game's own copy, and the card describing the supported copy.
#pragma once

#include <string>

#include <SDL.h>

#include "dash.h"
#include "games.h"

namespace trg::hub {

class App;

// What a file the player picks is for.
enum class PickFor { kGame, kTitleUpdate, kDlc };

// The system's file picker, on a thread of its own (the launcher keeps drawing). Its answer starts the job it was
// opened for (HandlePickerResult, called by the App every frame), whichever screen is open then.
void OpenPicker(SDL_Window* owner, int game, const std::string& title, bool folder = false,
                PickFor what = PickFor::kGame);
bool PickerOpen();
void PickerToFront();
void HandlePickerResult(App& app);
// Starts the install a picked or dropped file is for.
void StartPickedJob(App& app, int game, PickFor what, const std::string& path);

// The rows that install the game's own copy: copies found on this PC, then choosing one (disc or package).
void BaseInstallRows(App& app, int game, dash::Rows& rows);
// The supported copy's facts, at `a` and `w` units wide. Returns its height in pixels.
float CopyCard(const GameInfo& game, ImVec2 a, float w);

}  // namespace trg::hub
