// Tile provider adapter. OpenStreetMap needs no key. To use another provider whose terms
// allow Leaflet tiles, set VITE_TILE_URL and VITE_TILE_ATTRIBUTION in frontend/.env.local.
export const tiles = {
  url: import.meta.env.VITE_TILE_URL || 'https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',
  attribution: import.meta.env.VITE_TILE_ATTRIBUTION || '&copy; OpenStreetMap contributors',
};
