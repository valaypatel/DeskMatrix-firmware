// firmware/DeskMatrix/ConfigModel.h
#pragma once
#include <string>

struct SpotifyConfig {
    bool enabled = true; // when false, Spotify polling/screen are skipped even if credentials are set
    std::string clientId;
    std::string clientSecret;
    std::string refreshToken;
    int pollSec = 5;
};

struct JiraConfig {
    bool enabled = false; // when false, Jira polling/screen are skipped even if credentials are set
    std::string baseUrl;  // e.g. "https://yourcompany.atlassian.net" -- no default; set via config page
    std::string email;
    std::string apiToken;
    std::string jql;      // e.g. "project in (...) AND sprint in openSprints()" -- no default; set via config page
    // One "PROJECTKEY=Team Name" pair per line -- which Jira project maps to
    // which team's display name on the rotating status screen. No default;
    // set via config page (see JiraService.cpp's parseTeamMapping()).
    std::string teamMapping;
    int pollSec = 300; // Jira sprint status doesn't need Spotify's 5s cadence
};

struct AppConfig {
    SpotifyConfig spotify;
    JiraConfig jira;
    std::string dndArt = "dnd_default";
    std::string brbArt = "brb_default";
    std::string clockFace = "mario"; // "mario" | "words" | "pacman" | "canvas" | "nyancat" | "starwars" — idle-screen clockface preset
    int brightness = 90; // 0-255, passed directly to MatrixPanel_I2S_DMA::setBrightness8()
    int timezoneOffsetMinutes = 0; // UTC offset, e.g. 330 for IST (+05:30); passed to configTime()
    bool sleep = false; // when true, screen renders black but WiFi/config/Spotify/IMU keep running; auto-wakes on Spotify playback
    std::string canvasJson; // user-pasted Canvas clockface theme JSON (see screens/clockfaces/canvas/); empty = none configured
    std::string idleMode = "auto"; // "auto" | "clock" | "gif" — overrides the automatic clock/GIF-interlude alternation in DeskMatrix.ino's loop()
};

// Returns true and fills `out` on success; returns false and fills `error` on failure.
bool parseConfig(const std::string& json, AppConfig& out, std::string& error);

std::string serializeConfig(const AppConfig& config);
