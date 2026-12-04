// Read-only EchoThai release host (OTA). scripts/publish_release.py uploads:
//   latest.json             GitHub-style release JSON the firmware reads
//   et-<N>/<firmware>.bin   firmware for release et-<N>
// Range requests get 206 so the firmware can resume a broken download.
const KEY = /^(latest\.json|et-\d+\/[A-Za-z0-9._-]+\.bin)$/;

export default {
  async fetch(request, env) {
    if (request.method !== "GET" && request.method !== "HEAD") {
      return new Response(null, { status: 405 });
    }
    const key = new URL(request.url).pathname.slice(1);
    if (!KEY.test(key)) return new Response("not found", { status: 404 });

    // Only "bytes=first-" and "bytes=first-last" (what the firmware sends); any other
    // Range is ignored and gets the whole file, as HTTP allows.
    const match = /^bytes=(\d+)-(\d*)$/.exec(request.headers.get("range") ?? "");
    const first = match ? Number(match[1]) : 0;
    const last = match && match[2] !== "" ? Number(match[2]) : Infinity;
    let object;
    try {
      object = await env.RELEASES.get(key, match ? { range: { offset: first, length: last === Infinity ? undefined : last - first + 1 } } : undefined);
    } catch (error) {
      if (match) return new Response(null, { status: 416 });  // R2 rejects a range past the end
      throw error;
    }
    if (!object) return new Response("not found", { status: 404 });

    const headers = new Headers();
    object.writeHttpMetadata(headers);
    headers.set("etag", object.httpEtag);
    headers.set("accept-ranges", "bytes");
    // latest.json changes with every release; a release's files never change.
    headers.set("cache-control", key === "latest.json" ? "max-age=60" : "public, max-age=31536000, immutable");

    let status = 200;
    let length = object.size;
    if (match) {
      const end = Math.min(last, object.size - 1);
      length = end - first + 1;
      headers.set("content-range", `bytes ${first}-${end}/${object.size}`);
      status = 206;
    }
    headers.set("content-length", String(length));
    return new Response(request.method === "HEAD" ? null : object.body, { status, headers });
  },
};
