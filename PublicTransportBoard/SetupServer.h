#pragma once
// The phone setup page. It is only reachable while the setup screen is open on
// the board: over the home WiFi if connected, else over the board's own hotspot.

#define SETUP_HOTSPOT_NAME "Sofia Board"
#define SETUP_HOSTNAME "sofia-board" // .local

// Called by the UI when the setup screen opens or closes.
void Setup_Request(bool on);
bool Setup_IsRequested();

// Serves the page until the setup screen closes. WiFi task only. Restarts the
// board after settings are saved.
void Setup_Run();
