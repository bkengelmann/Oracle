// Keeps the oracle working with no signal after the first visit.
const CACHE = 'oracle-v1';
const FILES = [
  './', 'index.html', 'manifest.webmanifest',
  'web/oracle-core.js', 'web/worker.js', 'web/known.bin',
  'web/icon-180.png', 'web/icon-192.png', 'web/icon-512.png',
  'firmware/data/model.bin', 'firmware/data/tokenizer.bin',
];
self.addEventListener('install', (e) => {
  e.waitUntil(caches.open(CACHE).then((c) => c.addAll(FILES)).then(() => self.skipWaiting()));
});
self.addEventListener('activate', (e) => {
  e.waitUntil(caches.keys().then((ks) => Promise.all(ks.filter((k) => k !== CACHE).map((k) => caches.delete(k)))).then(() => self.clients.claim()));
});
// Serve from the cache first; refresh it from the network in the background.
self.addEventListener('fetch', (e) => {
  if (e.request.method !== 'GET') return;
  e.respondWith(caches.open(CACHE).then(async (c) => {
    const hit = await c.match(e.request, { ignoreSearch: true });
    const net = fetch(e.request).then((r) => { if (r.ok) c.put(e.request, r.clone()); return r; }).catch(() => hit);
    return hit || net;
  }));
});
