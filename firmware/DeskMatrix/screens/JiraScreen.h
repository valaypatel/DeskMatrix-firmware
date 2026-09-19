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
// iteration; a no-op (blank screen) if `teams` is empty.
void drawJiraScreen(Adafruit_GFX* display, const std::vector<JiraTeamStatus>& teams);
