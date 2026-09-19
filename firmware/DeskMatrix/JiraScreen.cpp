// firmware/DeskMatrix/JiraScreen.cpp
// Lives at the sketch root, like DndScreen.cpp/SpotifyScreen.cpp --
// arduino-cli only auto-compiles root-level .cpp files.
#include "screens/JiraScreen.h"
#include "PanelPresent.h"
#include <cstdio>

namespace {
constexpr unsigned long kTickMs = 4000; // seconds per team, before advancing
unsigned long g_nextTickMs = 0;
size_t g_teamIndex = 0;

uint16_t colorRGB565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// One status cell: a count (big, colored) over a short label (dim, small),
// centered in the given quadrant box.
void drawStatusCell(Adafruit_GFX* display, int x, int y, int w, int h, int count,
                     const char* label, uint16_t valueColor, uint16_t labelColor) {
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", count);

    display->setTextSize(2);
    int16_t x1, y1;
    uint16_t tw, th;
    display->getTextBounds(buf, 0, 0, &x1, &y1, &tw, &th);
    display->setTextColor(valueColor);
    display->setCursor(x + (w - (int)tw) / 2 - x1, y + h / 2 - (int)th - y1);
    display->print(buf);

    display->setTextSize(1);
    display->getTextBounds(label, 0, 0, &x1, &y1, &tw, &th);
    display->setTextColor(labelColor);
    display->setCursor(x + (w - (int)tw) / 2 - x1, y + h / 2 + 2 - y1);
    display->print(label);
}
}  // namespace

void drawJiraScreen(Adafruit_GFX* display, const std::vector<JiraTeamStatus>& teams) {
    if (!display || teams.empty()) return;

    // Clamp in case the team list shrank (e.g. a config change) since the
    // last frame -- avoids indexing past the end below.
    if (g_teamIndex >= teams.size()) g_teamIndex = 0;

    unsigned long nowMs = millis();
    if (nowMs >= g_nextTickMs) {
        g_nextTickMs = nowMs + kTickMs;
        g_teamIndex = (g_teamIndex + 1) % teams.size();
    }

    const JiraTeamStatus& team = teams[g_teamIndex];

    display->fillScreen(0);
    display->setTextWrap(false);

    // Team name, centered at the top.
    display->setTextSize(1);
    int16_t x1, y1;
    uint16_t tw, th;
    display->getTextBounds(team.name.c_str(), 0, 0, &x1, &y1, &tw, &th);
    display->setTextColor(colorRGB565(255, 255, 255));
    display->setCursor((64 - (int)tw) / 2 - x1, 2 - y1);
    display->print(team.name.c_str());

    // 2x2 status grid: Not Started / In Progress / Testing / Done, filling
    // the remaining ~48px of vertical space below the team name.
    constexpr int kGridTop = 14;
    constexpr int kCellW = 32;
    constexpr int kCellH = 25;
    drawStatusCell(display, 0, kGridTop, kCellW, kCellH, team.notStarted, "NS",
                   colorRGB565(170, 170, 170), colorRGB565(136, 136, 136));
    drawStatusCell(display, kCellW, kGridTop, kCellW, kCellH, team.inProgress, "IP",
                   colorRGB565(58, 160, 255), colorRGB565(127, 196, 255));
    drawStatusCell(display, 0, kGridTop + kCellH, kCellW, kCellH, team.testing, "TS",
                   colorRGB565(232, 201, 58), colorRGB565(240, 221, 127));
    drawStatusCell(display, kCellW, kGridTop + kCellH, kCellW, kCellH, team.done, "DN",
                   colorRGB565(76, 217, 100), colorRGB565(140, 232, 163));

    // Position indicator ("1/3") at the bottom.
    char posBuf[8];
    snprintf(posBuf, sizeof(posBuf), "%d/%d", (int)g_teamIndex + 1, (int)teams.size());
    display->setTextSize(1);
    display->getTextBounds(posBuf, 0, 0, &x1, &y1, &tw, &th);
    display->setTextColor(colorRGB565(85, 85, 85));
    display->setCursor((64 - (int)tw) / 2 - x1, 64 - (int)th - 2 - y1);
    display->print(posBuf);

    presentFrame(display);
}
