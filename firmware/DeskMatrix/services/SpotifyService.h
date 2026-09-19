// firmware/DeskMatrix/services/SpotifyService.h
#pragma once
#include <string>

// This header is included by SpotifyScreen.cpp too, which the native
// emulator build compiles (see emulator/CMakeLists.txt) using its own
// Arduino shim -- a shim that has no <freertos/*.h> to provide. mutex_/
// taskHandle_ are therefore stored as opaque void* here and only cast to
// their real FreeRTOS types (SemaphoreHandle_t/TaskHandle_t) inside
// SpotifyService.cpp, which is Arduino-only and never compiled natively.

struct SpotifyStatus {
    bool isPlaying = false;
    std::string albumArtUrl; // empty if nothing playing / no valid reading yet
};

// Polls the Spotify "currently playing" endpoint on its own background
// FreeRTOS task (pinned to core 0, alongside the WiFi/BT stack) so a slow
// or hanging connection can never stall loopTask/rendering on core 1 --
// see SpotifyService.cpp's taskLoop() for the full rationale. latest() and
// configure() are safe to call from the main thread at any time; both take
// mutex_ internally.
class SpotifyService {
public:
    SpotifyService(const std::string& clientId, const std::string& clientSecret,
                   const std::string& refreshToken, int pollSec, bool enabled);
    ~SpotifyService();

    SpotifyStatus latest() const;

    // Updates credentials/poll interval/enabled flag (e.g. after a config
    // push) and wakes the background task so the change takes effect
    // immediately. When enabled is false, the background task sleeps
    // without polling -- same as the caller simply never invoking the old
    // synchronous loop().
    void configure(const std::string& clientId, const std::string& clientSecret,
                   const std::string& refreshToken, int pollSec, bool enabled);

private:
    static void taskEntry(void* arg);
    void taskLoop();
    void poll(); // runs on taskHandle_, never on the caller's thread

    void* mutex_ = nullptr;      // SemaphoreHandle_t -- see the note above
    void* taskHandle_ = nullptr; // TaskHandle_t -- see the note above

    // Guarded by mutex_ -- written by configure() (main thread), read by
    // taskLoop() (background task).
    std::string clientId_, clientSecret_, refreshToken_;
    int pollSec_;
    bool enabled_;

    // Guarded by mutex_ -- written by poll() (background task), read by
    // latest() (main thread).
    SpotifyStatus latest_;
};

// Pure helper: true when `newUrl` is non-empty and different from
// `previousUrl`, meaning a caller should re-fetch/re-decode album art rather
// than reuse what's already drawn.
// Defined inline (like IconRenderer.h's sampleIconPixel()) so native tests
// can exercise it without linking SpotifyService.cpp, which pulls in
// Arduino-only symbols (millis(), WiFi, SpotifyArduino) that don't exist on
// the host.
inline bool albumArtChanged(const std::string& previousUrl, const std::string& newUrl) {
    return !newUrl.empty() && newUrl != previousUrl;
}
