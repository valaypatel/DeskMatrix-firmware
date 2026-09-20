// firmware/DeskMatrix/services/JiraService.h
#pragma once
#include <string>
#include "../screens/JiraScreen.h"

// This header is Arduino-free (mutex_/taskHandle_ stored as opaque void*)
// for the same reason SpotifyService.h is -- see that file's comment.
// JiraService.cpp is Arduino-only and never compiled by the native emulator;
// the emulator continues to exercise drawJiraScreen() with mock data (see
// emulator/main.cpp's kMockJiraTeams).

// Polls the Jira Cloud REST API for the current sprint's tickets across the
// configured projects on its own background FreeRTOS task (pinned to core 0,
// same pattern as SpotifyService -- see JiraService.cpp's taskLoop() and
// SpotifyService.cpp's rationale comment). latest() and configure() are safe
// to call from the main thread at any time; both take mutex_ internally.
class JiraService {
public:
    JiraService(const std::string& baseUrl, const std::string& email, const std::string& apiToken,
                const std::string& jql, const std::string& teamMapping, int pollSec, bool enabled);
    ~JiraService();

    std::vector<JiraTeamStatus> latest() const;

    // Updates the site URL/credentials/JQL/team mapping/poll interval/
    // enabled flag (e.g. after a config push) and wakes the background task
    // so the change takes effect immediately -- mirrors
    // SpotifyService::configure().
    void configure(const std::string& baseUrl, const std::string& email, const std::string& apiToken,
                   const std::string& jql, const std::string& teamMapping, int pollSec, bool enabled);

private:
    static void taskEntry(void* arg);
    void taskLoop();
    void poll(); // runs on taskHandle_, never on the caller's thread

    void* mutex_ = nullptr;      // SemaphoreHandle_t -- see the note above
    void* taskHandle_ = nullptr; // TaskHandle_t -- see the note above

    // Guarded by mutex_ -- written by configure() (main thread), read by
    // taskLoop()/poll() (background task).
    std::string baseUrl_, email_, apiToken_, jql_, teamMapping_;
    int pollSec_;
    bool enabled_;

    // Guarded by mutex_ -- written by poll() (background task), read by
    // latest() (main thread).
    std::vector<JiraTeamStatus> latest_;
};
