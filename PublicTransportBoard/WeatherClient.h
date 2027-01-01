#pragma once

// Fetches the Sofia forecast from Open-Meteo (free, no API key) and publishes
// it to AppState. Blocking - call from the network task only. Returns false on
// failure, in which case the previous forecast is kept.
bool Weather_Poll();
