import assert from "node:assert/strict";
import { test } from "node:test";
import worker from "./worker.js";

function bucket(objects) {
  return {
    async get(key, options) {
      if (!(key in objects)) return null;
      const full = objects[key];
      // Mimics R2: {offset, length?}; an offset past the end throws.
      const range = options?.range;
      if (range && range.offset >= full.length) throw new Error("InvalidRange");
      return {
        body: range ? full.slice(range.offset, range.length === undefined ? undefined : range.offset + range.length) : full,
        size: full.length,
        httpEtag: '"e"',
        writeHttpMetadata(h) { h.set("content-type", "application/octet-stream"); },
      };
    },
  };
}
const env = { RELEASES: bucket({ "latest.json": "{}", "flasher.json": "{}", "et-1/echothai-et-1-metalio_eink4_plus.bin": "bin" }) };
const get = (path, method = "GET", headers = {}) =>
  worker.fetch(new Request(`https://h${path}`, { method, headers }), env);

test("serves latest.json with a short cache", async () => {
  const res = await get("/latest.json");
  assert.equal(res.status, 200);
  assert.equal(await res.text(), "{}");
  assert.equal(res.headers.get("cache-control"), "max-age=60");
});

test("serves the flasher manifest with a short cache", async () => {
  const res = await get("/flasher.json");
  assert.equal(res.status, 200);
  assert.equal(res.headers.get("cache-control"), "max-age=60");
});

test("lets the flasher page on another origin read files", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin");
  assert.equal(res.headers.get("access-control-allow-origin"), "*");
  assert.equal(res.headers.get("content-disposition"), null);
});

test("?sd downloads the firmware as firmware.bin", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin?sd");
  assert.equal(res.status, 200);
  assert.equal(res.headers.get("content-disposition"), 'attachment; filename="firmware.bin"');
});

test("serves release firmware with its size", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin");
  assert.equal(res.status, 200);
  assert.equal(res.headers.get("content-length"), "3");
  assert.match(res.headers.get("cache-control"), /immutable/);
});

test("HEAD has no body", async () => {
  const res = await get("/latest.json", "HEAD");
  assert.equal(res.status, 200);
  assert.equal(await res.text(), "");
});

test("refuses other keys, missing objects and writes", async () => {
  for (const path of ["/", "/other.json", "/et-1/sub/a.bin", "/et-x/a.bin", "/et-2/missing.bin"]) {
    assert.equal((await get(path)).status, 404, path);
  }
  assert.equal((await get("/latest.json", "PUT")).status, 405);
});

test("resumes with 206 and an exact content-range", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin", "GET", { range: "bytes=1-" });
  assert.equal(res.status, 206);
  assert.equal(res.headers.get("content-range"), "bytes 1-2/3");
  assert.equal(res.headers.get("content-length"), "2");
  assert.equal(await res.text(), "in");
});

test("range past the end is 416", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin", "GET", { range: "bytes=9-" });
  assert.equal(res.status, 416);
});

test("a closed range gets exactly those bytes", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin", "GET", { range: "bytes=0-1" });
  assert.equal(res.status, 206);
  assert.equal(res.headers.get("content-range"), "bytes 0-1/3");
  assert.equal(res.headers.get("content-length"), "2");
  assert.equal(await res.text(), "bi");
});

test("an unsupported range form gets the whole file", async () => {
  const res = await get("/et-1/echothai-et-1-metalio_eink4_plus.bin", "GET", { range: "bytes=-1" });
  assert.equal(res.status, 200);
  assert.equal(await res.text(), "bin");
});
