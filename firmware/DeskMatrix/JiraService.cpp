// firmware/DeskMatrix/JiraService.cpp
// Lives at the sketch root, like SpotifyService.cpp/JiraScreen.cpp --
// arduino-cli only auto-compiles root-level .cpp files.
#include "services/JiraService.h"
#include "Logger.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <base64.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <cstring>
#include <cctype>

namespace {
// Project-per-team model (see project_jira_screen.md): one Jira project key
// maps to one team's display name. Config-page-editable (JiraConfig::
// teamMapping) rather than compiled in, so project keys/team names aren't
// baked into source -- see parseTeamMapping() below for the text format.
struct TeamMapping {
    std::string projectKey;
    std::string displayName;
};

// Trims leading/trailing whitespace -- config text arriving from the web
// form/textarea commonly has trailing \r or accidental spaces per line.
std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Parses JiraConfig::teamMapping's "PROJECTKEY=Team Name" (one per line)
// text into structured pairs. Blank lines and lines without '=' are
// skipped rather than treated as errors, so a stray blank line in the
// textarea doesn't break the whole mapping.
std::vector<TeamMapping> parseTeamMapping(const std::string& text) {
    std::vector<TeamMapping> result;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t newlinePos = text.find('\n', pos);
        std::string line = (newlinePos == std::string::npos) ? text.substr(pos) : text.substr(pos, newlinePos - pos);
        size_t eq = line.find('=');
        if (eq != std::string::npos) {
            std::string key = trim(line.substr(0, eq));
            std::string name = trim(line.substr(eq + 1));
            if (!key.empty() && !name.empty()) result.push_back({key, name});
        }
        if (newlinePos == std::string::npos) break;
        pos = newlinePos + 1;
    }
    return result;
}

int findTeamIndex(const std::vector<TeamMapping>& teams, const std::string& projectKey) {
    for (size_t i = 0; i < teams.size(); i++) {
        if (projectKey == teams[i].projectKey) return (int)i;
    }
    return -1;
}

// Case-insensitive substring search -- used both for the "test" match below
// and for the exact-name lists, since Jira status names' casing isn't
// guaranteed stable across workspace edits.
bool containsCI(const std::string& haystack, const char* needle) {
    std::string h = haystack;
    for (char& c : h) c = (char)tolower((unsigned char)c);
    return h.find(needle) != std::string::npos;
}

bool equalsCI(const std::string& a, const char* b) {
    if (a.size() != strlen(b)) return false;
    for (size_t i = 0; i < a.size(); i++) {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false;
    }
    return true;
}

enum class Bucket { ToDo, Dev, Testing, Done };

// Status-name-based classification -- deliberately NOT based on Jira's
// built-in statusCategory (new/indeterminate/done), because this workflow's
// human categorization doesn't line up with it (e.g. "Awaiting for
// deployment" is Done here but Jira tags it indeterminate). Verified against
// a live JQL probe of the real sprint data (see project_jira_screen.md).
Bucket classifyStatus(const std::string& statusName) {
    static const char* kDoneNames[] = {"Done", "Closed", "Deployed", "Awaiting for deployment"};
    for (const char* n : kDoneNames) {
        if (equalsCI(statusName, n)) return Bucket::Done;
    }
    static const char* kToDoNames[] = {"New", "Ready", "Accepted"};
    for (const char* n : kToDoNames) {
        if (equalsCI(statusName, n)) return Bucket::ToDo;
    }
    if (containsCI(statusName, "test")) return Bucket::Testing;
    return Bucket::Dev; // catches "In Progress", "Code Review", and any future/renamed status
}

bool isOpenDefect(const std::string& issuetypeName, Bucket bucket) {
    return equalsCI(issuetypeName, "Defect") && bucket != Bucket::Done;
}
}  // namespace

JiraService::JiraService(const std::string& baseUrl, const std::string& email,
                          const std::string& apiToken, const std::string& jql,
                          const std::string& teamMapping, int pollSec, bool enabled)
    : baseUrl_(baseUrl), email_(email), apiToken_(apiToken), jql_(jql), teamMapping_(teamMapping),
      pollSec_(pollSec), enabled_(enabled) {
    mutex_ = xSemaphoreCreateMutex();
    // Same priority/stack/core reasoning as SpotifyService's task -- see
    // SpotifyService.cpp's constructor comment.
    xTaskCreatePinnedToCore(&JiraService::taskEntry, "jira_poll", 8192, this, 1,
                             (TaskHandle_t*)&taskHandle_, 0);
}

JiraService::~JiraService() {
    if (taskHandle_ != nullptr) vTaskDelete((TaskHandle_t)taskHandle_);
    if (mutex_ != nullptr) vSemaphoreDelete((SemaphoreHandle_t)mutex_);
}

std::vector<JiraTeamStatus> JiraService::latest() const {
    xSemaphoreTake((SemaphoreHandle_t)mutex_, portMAX_DELAY);
    std::vector<JiraTeamStatus> copy = latest_;
    xSemaphoreGive((SemaphoreHandle_t)mutex_);
    return copy;
}

void JiraService::configure(const std::string& baseUrl, const std::string& email,
                             const std::string& apiToken, const std::string& jql,
                             const std::string& teamMapping, int pollSec, bool enabled) {
    xSemaphoreTake((SemaphoreHandle_t)mutex_, portMAX_DELAY);
    baseUrl_ = baseUrl;
    email_ = email;
    apiToken_ = apiToken;
    jql_ = jql;
    teamMapping_ = teamMapping;
    pollSec_ = pollSec;
    enabled_ = enabled;
    xSemaphoreGive((SemaphoreHandle_t)mutex_);
    if (taskHandle_ != nullptr) xTaskNotifyGive((TaskHandle_t)taskHandle_);
}

void JiraService::taskEntry(void* arg) {
    static_cast<JiraService*>(arg)->taskLoop();
}

void JiraService::taskLoop() {
    for (;;) {
        bool enabled;
        int sleepSec;
        xSemaphoreTake((SemaphoreHandle_t)mutex_, portMAX_DELAY);
        enabled = enabled_;
        sleepSec = pollSec_;
        xSemaphoreGive((SemaphoreHandle_t)mutex_);
        if (enabled) poll();
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS((unsigned long)sleepSec * 1000UL));
    }
}

void JiraService::poll() {
    std::string baseUrl, email, apiToken, jql, teamMappingText;
    xSemaphoreTake((SemaphoreHandle_t)mutex_, portMAX_DELAY);
    baseUrl = baseUrl_;
    email = email_;
    apiToken = apiToken_;
    jql = jql_;
    teamMappingText = teamMapping_;
    xSemaphoreGive((SemaphoreHandle_t)mutex_);

    if (baseUrl.empty() || email.empty() || apiToken.empty() || jql.empty()) {
        // Logged (not just silently skipped) so the /logs page can tell
        // "not configured yet" apart from "configured but failing" --
        // otherwise both look identical from the JiraScreen placeholder.
        Logger::logError("jira", "not configured: baseUrl=" + std::string(baseUrl.empty() ? "empty" : "set") +
                                      " email=" + std::string(email.empty() ? "empty" : "set") +
                                      " apiToken=" + std::string(apiToken.empty() ? "empty" : "set") +
                                      " jql=" + std::string(jql.empty() ? "empty" : "set"));
        return;
    }
    if (WiFi.status() != WL_CONNECTED) {
        Logger::logError("jira", "WiFi not connected, skipping poll");
        return;
    }

    std::vector<TeamMapping> teamMapping = parseTeamMapping(teamMappingText);
    if (teamMapping.empty()) {
        Logger::logError("jira", "team mapping empty or unparseable (raw length=" +
                                      std::to_string(teamMappingText.size()) + ")");
        return; // no teams configured yet, nothing to aggregate
    }

    std::vector<JiraTeamStatus> teams(teamMapping.size());
    for (size_t i = 0; i < teamMapping.size(); i++) teams[i].name = teamMapping[i].displayName;

    String authHeader = "Basic " + base64::encode(String(email.c_str()) + ":" + String(apiToken.c_str()));

    // Bounded, but generously -- unlike SpotifyService's connection (whose
    // 10s timeout guards loopTask itself), this task stalling can't affect
    // rendering/config-server at all (own core/task), so there's no reason
    // to race a tight timeout against Jira's real response time. A live
    // probe against this workspace found chunked (no Content-Length),
    // 50KB+ responses that a 10s read timeout was cutting off mid-stream
    // (deserializeJson's IncompleteInput) -- 20s/25s gives real responses
    // room to finish instead.
    WiFiClientSecure client;
    client.setInsecure(); // same accepted trade-off as SpotifyService.cpp -- see its comment
    client.setTimeout(25000);

    String nextPageToken;
    constexpr int kMaxPages = 5; // bounds worst-case poll duration to a handful of requests
    for (int page = 0; page < kMaxPages; page++) {
        HTTPClient http;
        http.setConnectTimeout(15000);
        http.setTimeout(25000);
        if (!http.begin(client, String(baseUrl.c_str()) + "/rest/api/3/search/jql")) {
            Serial.println("[jira] http.begin failed");
            Logger::logError("jira", "http.begin failed");
            return;
        }
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Authorization", authHeader);

        JsonDocument reqDoc;
        reqDoc["jql"] = jql.c_str();
        // Smaller pages (was 100) download and parse faster individually,
        // reducing the odds any single request needs its full timeout --
        // pagination (kMaxPages above) already covers more issues than this
        // in aggregate, so nothing is lost by shrinking the per-page size.
        reqDoc["maxResults"] = 50;
        JsonArray fields = reqDoc["fields"].to<JsonArray>();
        fields.add("status");
        fields.add("issuetype");
        fields.add("project");
        if (nextPageToken.length() > 0) reqDoc["nextPageToken"] = nextPageToken;
        String reqBody;
        serializeJson(reqDoc, reqBody);

        int status = http.POST(reqBody);
        if (status != 200) {
            Serial.printf("[jira] search/jql failed, status=%d\n", status);
            Logger::logError("jira", "search/jql failed, status=" + std::to_string(status));
            http.end();
            return; // keep last-known-good latest_, per SpotifyService's error handling precedent
        }

        // Buffered via getString() rather than streamed directly into
        // deserializeJson(), specifically so the raw body is still
        // available to log a snippet of below if parsing fails or the
        // shape is wrong -- streaming straight from http.getStream()
        // leaves nothing inspectable once the parse attempt has consumed
        // (or partially consumed) it.
        int contentLength = http.getSize(); // -1 if unknown (e.g. chunked transfer-encoding)
        String respBody = http.getString();
        http.end();
        JsonDocument respDoc;
        DeserializationError err = deserializeJson(respDoc, respBody);
        if (err || !respDoc["issues"].is<JsonArray>()) {
            std::string snippet(respBody.c_str());
            if (snippet.size() > 150) snippet = snippet.substr(0, 150) + "...";
            std::string detail = "unexpected response shape: err=" + std::string(err ? err.c_str() : "none") +
                                  " bodyLen=" + std::to_string(respBody.length()) +
                                  " contentLength=" + std::to_string(contentLength) + " snippet=" + snippet;
            Serial.printf("[jira] %s\n", detail.c_str());
            Logger::logError("jira", detail);
            return;
        }

        for (JsonObject issue : respDoc["issues"].as<JsonArray>()) {
            JsonObject f = issue["fields"];
            std::string projectKey = std::string(f["project"]["key"] | "");
            int teamIdx = findTeamIndex(teamMapping, projectKey);
            if (teamIdx < 0) continue; // not one of the configured teams' projects

            std::string statusName = std::string(f["status"]["name"] | "");
            std::string issuetypeName = std::string(f["issuetype"]["name"] | "");
            Bucket bucket = classifyStatus(statusName);
            JiraTeamStatus& t = teams[teamIdx];
            switch (bucket) {
                case Bucket::ToDo: t.notStarted++; break;
                case Bucket::Dev: t.inProgress++; break;
                case Bucket::Testing: t.testing++; break;
                case Bucket::Done: t.done++; break;
            }
            if (isOpenDefect(issuetypeName, bucket)) t.defects++;
        }

        bool isLast = respDoc["isLast"] | true;
        nextPageToken = respDoc["nextPageToken"] | "";
        if (isLast || nextPageToken.length() == 0) break;
    }

    xSemaphoreTake((SemaphoreHandle_t)mutex_, portMAX_DELAY);
    latest_ = teams;
    xSemaphoreGive((SemaphoreHandle_t)mutex_);
}
