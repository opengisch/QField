self.addEventListener("install", event => event.waitUntil(self.skipWaiting()));
self.addEventListener("activate", event => event.waitUntil(self.clients.claim()));

self.addEventListener("fetch", event => {
  const request = event.request;
  const url = new URL(request.url);
  if (url.origin === self.location.origin || request.mode !== "cors")
    return;

  const response = fetch(request);
  event.respondWith(response);
  event.waitUntil(response.then(undefined, async () => {
    if (request.signal.aborted)
      return;
    const client = await self.clients.get(event.clientId);
    const clients = client?.type === "window"
      ? [client]
      : await self.clients.matchAll({ type: "window" });
    for (const window of clients)
      window.postMessage({ type: "remote-load-error", origin: url.origin });
  }));
});
