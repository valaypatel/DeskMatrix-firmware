// firmware/DeskMatrix/screens/JiraScreen.h
#pragma once
#include <Adafruit_GFX.h>
#include <string>
#include <vector>

// One team's ticket-status breakdown for the current sprint. UI-only for
// now (see JiraScreen.cpp) -- nothing populates this from a real Jira API
// yet; the eventual JiraService will produce these the same way
// SpotifyService produces SpotifyStatus.
struct JiraTeamStatus {
    std::string name;
    int notStarted = 0;
    int inProgress = 0;
    int testing = 0;
    int done = 0;
    int defects = 0;
};

// Renders one team's status breakdown full-screen, auto-advancing to the
// next team in `teams` every few seconds (see kTickMs in JiraScreen.cpp) --
// same self-paced-tick pattern as drawSpotifyScreen(). Call every loop()
// iteration; shows a "waiting for data" placeholder (not a stale frame) if
// `teams` is empty -- e.g. before JiraService's first successful poll.
void drawJiraScreen(Adafruit_GFX* display, const std::vector<JiraTeamStatus>& teams);

// True once, each time drawJiraScreen() finishes showing every team in
// `teams` and wraps back to the first -- mirrors
// screensaverGifLoopCompleted()'s get-and-clear pattern (see
// ScreensaverScreen.h), so DeskMatrix.ino's idleMode="auto" rotation can
// count full Jira rotations the same way it already counts GIF loops.
bool jiraRotationCompleted();
