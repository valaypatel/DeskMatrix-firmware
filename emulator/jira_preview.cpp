// emulator/jira_preview.cpp
//
// Standalone preview tool for JiraScreen, mirroring clockface_preview.cpp's
// pattern: renders drawJiraScreen() with fixed mock data (no JiraService
// exists yet) and optionally dumps BMP screenshots a few frames into each
// team's ~4s display window, for auditioning the layout without the full
// deskmatrix_emulator.
//
// Usage:
//   jira_preview                          -- interactive window, Escape to close
//   jira_preview shot1.bmp shot2.bmp ...   -- also dump one screenshot per
//                                             team, taken shortly after each
//                                             team becomes active
#include "NativePanel.h"
#include "../firmware/DeskMatrix/PanelPresent.h"
#include "../firmware/DeskMatrix/screens/JiraScreen.h"

#include <iostream>
#include <vector>

const std::vector<JiraTeamStatus> kMockJiraTeams = {
    {"Sentinels", 2, 5, 1, 8, 3},
    {"Mavericks", 4, 2, 3, 6, 1},
    {"Groot", 1, 1, 0, 2, 0},
};

int main(int argc, char** argv) {
    NativePanel panel(64, 64, 8);
    g_activeDisplay = &panel;

    std::cout << "Previewing Jira screen (mock data) -- Escape to close\n";
    std::cout.flush();

    // One screenshot path per extra CLI arg, captured in order as each
    // team's ~4s window comes up (kTickMs in JiraScreen.cpp).
    int shotIndex = 0;
    int frame = 0;
    while (panel.isRunning()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            panel.handleEvent(event);
        }
        drawJiraScreen(&panel, kMockJiraTeams);

        if (shotIndex + 1 < argc && frame == shotIndex * 250 + 30) {
            panel.saveScreenshotBMP(argv[shotIndex + 1]);
            std::cout << "Saved screenshot to " << argv[shotIndex + 1] << "\n";
            std::cout.flush();
            shotIndex++;
            if (shotIndex + 1 >= argc) break; // captured everything requested
        }
        frame++;
        SDL_Delay(16);
    }

    return 0;
}
