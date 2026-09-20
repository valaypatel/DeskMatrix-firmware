// firmware/DeskMatrix/Logger.h
#pragma once
#include <string>
#include <vector>

// Small in-memory ring buffer of recent error-level log entries, viewable
// via ConfigServer's GET /api/logs and /logs page (see web/ConfigServer.cpp).
// Bounded to kMaxEntries (see Logger.cpp) so memory use stays flat
// regardless of uptime -- callers additionally filter by age via recent().
// Thread-safe: logError() is called from background service tasks (e.g.
// JiraService.cpp, pinned to core 0); recent() is called from ConfigServer's
// request handler on the main thread.
struct LogEntry {
    unsigned long atMs;      // millis() when logged
    std::string component;   // e.g. "jira"
    std::string message;
};

namespace Logger {
void logError(const std::string& component, const std::string& message);

// Returns entries from the last `maxAgeMs` milliseconds, oldest first.
std::vector<LogEntry> recent(unsigned long maxAgeMs);
}  // namespace Logger
