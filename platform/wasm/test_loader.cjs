const assert = require("node:assert/strict");
const { readFileSync } = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const vm = require("node:vm");

async function loadPage(headers) {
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
  const container = { getBoundingClientRect: () => ({ width: 100, height: 100 }) };
  const document = {
    baseURI: "https://wasm.example/pr/1/",
    querySelector: selector => ({
      "#overlay": overlay,
      "#screen": container,
      "#download-progress": progress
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
    TransformStream, console, requestAnimationFrame: setImmediate
  });
  await ready;
  return { window, originalFetch, sources, readers, progress, overlay, classes, config };
}

test("reports combined download progress and restores fetch on exit", async () => {
  const page = await loadPage({
    "qfield.wasm": { "Content-Length": "8" },
    "qfield.data": { "Content-Length": "4" }
  });
  assert.equal(page.progress.value, undefined);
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
