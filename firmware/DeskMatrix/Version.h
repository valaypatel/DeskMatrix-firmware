// firmware/DeskMatrix/Version.h
//
// This checked-in copy is the fallback -- shown as "unknown" until
// generate_version.sh overwrites it with the real git commit hash and UTC
// build time immediately before compiling. Run that script before
// `arduino-cli compile` whenever the config page's /api/version should
// identify the actual running build; restore this fallback afterward with
// `git checkout -- firmware/DeskMatrix/Version.h` so the tracked copy
// doesn't churn on every build.
#pragma once

#define FW_GIT_HASH "unknown"
#define FW_BUILD_TIME "unknown"
