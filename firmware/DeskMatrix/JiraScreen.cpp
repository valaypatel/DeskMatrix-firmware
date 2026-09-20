// firmware/DeskMatrix/JiraScreen.cpp
// Lives at the sketch root, like DndScreen.cpp/SpotifyScreen.cpp --
// arduino-cli only auto-compiles root-level .cpp files.
#include "screens/JiraScreen.h"
#include "PanelPresent.h"
#include <cstdio>

namespace {
constexpr unsigned long kTickMs = 10000; // ms per team, before advancing
unsigned long g_nextTickMs = 0;
size_t g_teamIndex = 0;
bool g_rotationCompletedFlag = false;

uint16_t colorRGB565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// One status row: a short label, a proportional bar (count/total of
// `barWidth`), and the count printed after it. y/rowH define the row's
// vertical slot; the bar itself is vertically centered within it.
void drawStatusRow(Adafruit_GFX* display, int y, int rowH, const char* label, int count,
                    int total, uint16_t color) {
    constexpr int kLabelX = 3;  // left margin -- previously 0, ran flush to the panel edge
    constexpr int kLabelW = 24; // fits "DONE"/4 chars at textSize(1); "DN" now uses less of it
    constexpr int kBarX = kLabelX + kLabelW;
    constexpr int kBarW = 23; // trimmed by kLabelX's 3px so kCountX lands where it did before
    constexpr int kCountX = kBarX + kBarW + 2;
    constexpr int kBarH = 6;

    int barY = y + (rowH - kBarH) / 2;

    display->setTextSize(1);
    display->setTextColor(color);
    display->setCursor(kLabelX, y + (rowH - 8) / 2);
    display->print(label);

    display->fillRect(kBarX, barY, kBarW, kBarH, colorRGB565(26, 26, 26));
    int fillW = (total > 0) ? (kBarW * count) / total : 0;
    if (fillW > 0) display->fillRect(kBarX, barY, fillW, kBarH, color);

    char buf[4];
    snprintf(buf, sizeof(buf), "%d", count);
    display->setTextColor(color);
    display->setCursor(kCountX, y + (rowH - 8) / 2);
    display->print(buf);
}
}  // namespace

namespace {
// Shown while JiraService hasn't produced any teams yet -- not configured,
// still waiting on the first successful poll, or every configured project
// came back with zero matching issues. Presents every call (unlike the old
// silent no-op) so this never leaves a stale frame from whatever screen was
// showing before idleMode switched to "jira" frozen on-screen indefinitely.
// Centers `text` horizontally at the given text baseline y -- pulled out
// since this screen (unlike the team-status view) is all centered text, and
// at textSize(1)'s ~6px/char, anything wider than ~10 chars overflows the
// 64px panel width if left-aligned instead.
void drawCenteredLine(Adafruit_GFX* display, const char* text, int y) {
    int16_t x1, y1;
    uint16_t tw, th;
    display->getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display->setCursor((64 - (int)tw) / 2 - x1, y - y1);
    display->print(text);
}

void drawWaitingScreen(Adafruit_GFX* display) {
    display->fillScreen(0);
    display->setTextWrap(false);
    display->setTextSize(1);
    display->setTextColor(colorRGB565(255, 255, 255));
    drawCenteredLine(display, "Jira", 14);
    display->setTextColor(colorRGB565(255, 200, 60));
    drawCenteredLine(display, "Waiting", 30);
    drawCenteredLine(display, "for data", 40);
    presentFrame(display);
}
}  // namespace

bool jiraRotationCompleted() {
    bool completed = g_rotationCompletedFlag;
    g_rotationCompletedFlag = false;
    return completed;
}

void drawJiraScreen(Adafruit_GFX* display, const std::vector<JiraTeamStatus>& teams) {
    if (!display) return;
    if (teams.empty()) {
        drawWaitingScreen(display);
        return;
    }

    // Clamp in case the team list shrank (e.g. a config change) since the
    // last frame -- avoids indexing past the end below.
    if (g_teamIndex >= teams.size()) g_teamIndex = 0;

    unsigned long nowMs = millis();
    if (nowMs >= g_nextTickMs) {
        g_nextTickMs = nowMs + kTickMs;
        g_teamIndex = (g_teamIndex + 1) % teams.size();
        if (g_teamIndex == 0) g_rotationCompletedFlag = true;
    }

    const JiraTeamStatus& team = teams[g_teamIndex];
    // Defects deliberately excluded from `total` -- it's a "how many bugs
    // relative to this sprint's ticket volume" bar, not itself part of the
    // ToDo/Dev/Testing/Done breakdown those 4 counts sum to.
    int total = team.notStarted + team.inProgress + team.testing + team.done;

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

    // 5 status rows -- ToDo/Dev/Testing/Done/Bugs -- spread across the full
    // ~52px of vertical space below the team name (no pagination text
    // taking up the bottom strip anymore -- that space went to row padding
    // instead, so the bars aren't as cramped).
    constexpr int kRowsTop = 12;
    constexpr int kRowH = 10;
    drawStatusRow(display, kRowsTop + 0 * kRowH, kRowH, "TD", team.notStarted, total,
                  colorRGB565(170, 170, 170));
    drawStatusRow(display, kRowsTop + 1 * kRowH, kRowH, "DEV", team.inProgress, total,
                  colorRGB565(58, 160, 255));
    drawStatusRow(display, kRowsTop + 2 * kRowH, kRowH, "TST", team.testing, total,
                  colorRGB565(232, 201, 58));
    drawStatusRow(display, kRowsTop + 3 * kRowH, kRowH, "DN", team.done, total,
                  colorRGB565(76, 217, 100));
    drawStatusRow(display, kRowsTop + 4 * kRowH, kRowH, "BUG", team.defects, total,
                  colorRGB565(255, 90, 70));

    presentFrame(display);
}
