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

    const ranged = request.headers.has("range");
    let object;
    try {
      object = await env.RELEASES.get(key, ranged ? { range: request.headers } : undefined);
    } catch (error) {
      if (ranged) return new Response(null, { status: 416 });  // R2 rejects a range past the end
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
    if (ranged && object.range) {
      const r = object.range;
      const first = "suffix" in r ? object.size - r.suffix : r.offset;
      length = "suffix" in r ? r.suffix : (r.length ?? object.size - first);
      headers.set("content-range", `bytes ${first}-${first + length - 1}/${object.size}`);
      status = 206;
    }
    headers.set("content-length", String(length));
    return new Response(request.method === "HEAD" ? null : object.body, { status, headers });
  },
};
