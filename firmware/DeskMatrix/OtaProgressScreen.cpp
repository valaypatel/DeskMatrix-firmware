// firmware/DeskMatrix/OtaProgressScreen.cpp
// Lives at the sketch root, like DndScreen.cpp/JiraScreen.cpp --
// arduino-cli only auto-compiles root-level .cpp files.
#include "screens/OtaProgressScreen.h"
#include "PanelPresent.h"
#include <cstdio>

namespace {
uint16_t colorRGB565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
}  // namespace

void drawOtaProgressScreen(Adafruit_GFX* display, int percent) {
    if (!display) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    display->fillScreen(0);
    display->setTextWrap(false);
    display->setTextSize(1);
    display->setTextColor(colorRGB565(255, 200, 60));
    display->setCursor(6, 14);
    display->print("UPDATING");

    constexpr int kBarX = 4;
    constexpr int kBarY = 34;
    constexpr int kBarW = 56;
    constexpr int kBarH = 10;
    display->drawRect(kBarX, kBarY, kBarW, kBarH, colorRGB565(120, 120, 120));
    int fillW = (kBarW - 2) * percent / 100;
    if (fillW > 0) display->fillRect(kBarX + 1, kBarY + 1, fillW, kBarH - 2, colorRGB565(80, 220, 120));

    char buf[5];
    snprintf(buf, sizeof(buf), "%d%%", percent);
    int16_t x1, y1;
    uint16_t tw, th;
    display->getTextBounds(buf, 0, 0, &x1, &y1, &tw, &th);
    display->setTextColor(colorRGB565(255, 255, 255));
    display->setCursor((64 - (int)tw) / 2 - x1, kBarY + kBarH + 6);
    display->print(buf);

    presentFrame(display);
}
