// firmware/DeskMatrix/screens/OtaProgressScreen.h
#pragma once
#include <Adafruit_GFX.h>

// Renders a full-screen "UPDATING" progress bar during OTA firmware
// upload. Called directly from ConfigServer::handleOtaUpload() -- NOT from
// DeskMatrix.ino's loop() -- because the entire upload is handled inside
// one blocking WebServer::handleClient() call; loop() doesn't get control
// back (and so can't drive rendering) until the upload finishes.
void drawOtaProgressScreen(Adafruit_GFX* display, int percent);
