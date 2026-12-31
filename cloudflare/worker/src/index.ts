export interface Env {
  // Bindings are intentionally optional until the owner provisions Cloudflare.
  DB?: D1Database;
  TRAINING?: R2Bucket;
  UPDATES?: R2Bucket;
}

const json = (body: unknown, status = 200) => new Response(JSON.stringify(body), {
  status,
  headers: { "content-type": "application/json; charset=utf-8", "cache-control": "no-store" },
});

export default {
  async fetch(request: Request, _env: Env): Promise<Response> {
    const url = new URL(request.url);
    if (request.method === "GET" && url.pathname === "/health") {
      return json({ service: "vz-shorts-maker", status: "scaffold-only", cloud_enabled: false });
    }
    // Upload/update routes are not enabled until Ed25519, quotas, D1, R2,
    // retention and explicit-consent checks are implemented and tested.
    return json({ error: "not_implemented", message: "Optional cloud service is not enabled." }, 501);
  },
};
