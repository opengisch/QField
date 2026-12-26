const assert = require("node:assert/strict");
const { readFileSync } = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const vm = require("node:vm");

async function loadPage(headers, serviceWorker) {
  const html = readFileSync(path.join(__dirname, "qfield.html"), "utf8");
  const script = html.match(/<script type="text\/javascript">([\s\S]*?)<\/script>/)[1]
    .replaceAll("@QFIELD_WASM_TARGET@", "qfield");
  const classes = new Set();
  const overlay = {
    classList: {
      add: value => classes.add(value),
      remove: value => classes.delete(value)
    },
    textContent: ""
  };
  const progress = {};
  const warning = { hidden: true };
  const warningMessage = {};
  const dismiss = { addEventListener: (type, listener) => { dismiss[type] = listener; } };
  const container = { getBoundingClientRect: () => ({ width: 100, height: 100 }) };
  const document = {
    baseURI: "https://wasm.example/pr/1/builds/42/qfield.html",
    querySelector: selector => ({
      "#overlay": overlay,
      "#screen": container,
      "#download-progress": progress,
      "#network-warning": warning,
      "#network-warning-message": warningMessage,
      "#network-warning-dismiss": dismiss
    })[selector]
  };
  const sources = {};
  const originalFetch = async input => {
    const name = new URL(input, document.baseURI).pathname.split("/").pop();
    return new Response(new ReadableStream({
      start(controller) { sources[name] = controller; }
    }), { headers: headers[name] });
  };
  const window = { fetch: originalFetch, location: { search: "" }, qfield_entry() {} };
  let resolveReady;
  const ready = new Promise(resolve => { resolveReady = resolve; });
  let config;
  let readers;
  const qtLoad = async value => {
    config = value;
    const responses = await Promise.all([
      window.fetch("qfield.wasm"),
      window.fetch("qfield.data")
    ]);
    readers = responses.map(response => response.body.getReader());
    resolveReady();
    return new Promise(() => {});
  };
  vm.runInNewContext(script, {
    document, window, qtLoad, URL, URLSearchParams, Request, Response,
    TransformStream, console, requestAnimationFrame: setImmediate,
    navigator: { serviceWorker }, location: new URL(document.baseURI),
    setTimeout, clearTimeout
  });
  await ready;
  return { window, originalFetch, sources, readers, progress, overlay, classes, config, warning, warningMessage, dismiss };
}

test("reports combined download progress and restores fetch on exit", async () => {
  const page = await loadPage({
    "qfield.wasm": { "Content-Length": "8" },
    "qfield.data": { "Content-Length": "4" }
  });
  assert.equal(page.progress.value, undefined);
  assert.match(page.warningMessage.textContent, /may not be reported/);
  const read = page.readers[0].read();
  page.sources["qfield.wasm"].enqueue(new Uint8Array(4));
  await read;
  assert.equal(page.progress.value, 1 / 3);
  page.config.qt.onExit({ code: 1, text: "test" });
  assert.equal(page.overlay.textContent, "QField exited: 1 test");
  assert.equal(page.window.fetch, page.originalFetch);
});

test("keeps progress indeterminate when transfer sizes are unreliable", async () => {
  const page = await loadPage({
    "qfield.wasm": { "Content-Length": "8", "Content-Encoding": "gzip" },
    "qfield.data": {}
  });
  const read = page.readers[0].read();
  page.sources["qfield.wasm"].enqueue(new Uint8Array(4));
  await read;
  assert.equal(page.progress.value, undefined);
  page.config.qt.onLoaded();
  assert.ok(page.classes.has("hidden"));
  assert.equal(page.window.fetch, page.originalFetch);
});

test("registers the stable worker and shows dismissible remote failure warnings", async () => {
  const listeners = {};
  const workerUrl = "https://wasm.example/pr/1/service-worker.js";
  const serviceWorker = {
    addEventListener: (type, listener) => { listeners[type] = listener; },
    removeEventListener: type => { delete listeners[type]; },
    register: async (url, options) => {
      assert.equal(url, workerUrl);
      assert.equal(options.scope, "/pr/1/");
      serviceWorker.controller = { scriptURL: url };
      listeners.controllerchange();
    }
  };
  const page = await loadPage({}, serviceWorker);
  assert.equal(page.warning.hidden, true);
  listeners.message({
    source: serviceWorker.controller,
    data: { type: "remote-load-error", origin: "https://data.example" }
  });
  assert.match(page.warningMessage.textContent, /data\.example.*CORS/);
  assert.equal(page.warning.hidden, false);
  page.dismiss.click();
  assert.equal(page.warning.hidden, true);
  listeners.message({
    source: serviceWorker.controller,
    data: { type: "remote-load-error", origin: "https://data.example" }
  });
  assert.equal(page.warning.hidden, true);
});

test("continues loading if worker registration fails", async () => {
  const serviceWorker = {
    addEventListener() {},
    removeEventListener() {},
    register: async () => { throw new Error("registration failed"); }
  };
  const page = await loadPage({}, serviceWorker);
  assert.equal(page.warning.hidden, false);
  assert.match(page.warningMessage.textContent, /may not be reported/);
});

test("worker reports failed CORS requests without changing their result", async () => {
  const handlers = {};
  const messages = [];
  const error = new TypeError("Failed to fetch");
  const self = {
    location: new URL("https://wasm.example/pr/1/service-worker.js"),
    addEventListener: (type, handler) => { handlers[type] = handler; },
    clients: { get: async () => ({ type: "window", postMessage: value => messages.push(value) }) }
  };
  vm.runInNewContext(readFileSync(path.join(__dirname, "service-worker.js"), "utf8"), {
    self, URL, fetch: () => Promise.reject(error)
  });
  let response;
  let notification;
  const event = {
    clientId: "client",
    request: { url: "https://data.example/file?secret=value", mode: "cors", signal: { aborted: false } },
    respondWith: value => { response = value; },
    waitUntil: value => { notification = value; }
  };
  handlers.fetch(event);
  await assert.rejects(response, error);
  await notification;
  assert.equal(messages.length, 1);
  assert.equal(messages[0].origin, "https://data.example");
  event.request.signal.aborted = true;
  handlers.fetch(event);
  await assert.rejects(response, error);
  await notification;
  assert.equal(messages.length, 1);
  event.request = { url: "https://wasm.example/local", mode: "cors" };
  response = undefined;
  handlers.fetch(event);
  assert.equal(response, undefined);
  event.request = { url: "https://data.example/file", mode: "no-cors" };
  handlers.fetch(event);
  assert.equal(response, undefined);
});

test("worker passes HTTP responses through without a CORS warning", async () => {
  let handler;
  const expected = new Response("Not found", { status: 404 });
  const self = {
    location: new URL("https://wasm.example/service-worker.js"),
    addEventListener: (type, callback) => { if (type === "fetch") handler = callback; }
  };
  vm.runInNewContext(readFileSync(path.join(__dirname, "service-worker.js"), "utf8"), {
    self, URL, fetch: async () => expected
  });
  let response;
  let notification;
  handler({
    request: { url: "https://data.example/file", mode: "cors" },
    respondWith: value => { response = value; },
    waitUntil: value => { notification = value; }
  });
  assert.equal(await response, expected);
  await notification;
});
