// firmware/DeskMatrix/Logger.cpp
#include "Logger.h"
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <deque>

namespace {
constexpr size_t kMaxEntries = 50;
std::deque<LogEntry> g_entries;

// Magic-static init: thread-safe on this toolchain (guard-variable locking
// is provided by the ESP32 Arduino core's C++ runtime support), so no
// separate explicit-init step is needed even though logError() can be
// called from a background task before ConfigServer's request handler ever
// runs recent() on the main thread.
SemaphoreHandle_t mutex() {
    static SemaphoreHandle_t m = xSemaphoreCreateMutex();
    return m;
}
}  // namespace

void Logger::logError(const std::string& component, const std::string& message) {
    xSemaphoreTake(mutex(), portMAX_DELAY);
    g_entries.push_back({millis(), component, message});
    while (g_entries.size() > kMaxEntries) g_entries.pop_front();
    xSemaphoreGive(mutex());
}

std::vector<LogEntry> Logger::recent(unsigned long maxAgeMs) {
    std::vector<LogEntry> result;
    unsigned long now = millis();
    xSemaphoreTake(mutex(), portMAX_DELAY);
    for (const LogEntry& e : g_entries) {
        if (now - e.atMs <= maxAgeMs) result.push_back(e);
    }
    xSemaphoreGive(mutex());
    return result;
}
