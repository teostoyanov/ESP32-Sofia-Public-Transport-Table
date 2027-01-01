#pragma once

// Fetches and decodes the GTFS-realtime feed once, publishing arrivals to
// AppState. Blocking - call from the network task only.
void Gtfs_Poll();
