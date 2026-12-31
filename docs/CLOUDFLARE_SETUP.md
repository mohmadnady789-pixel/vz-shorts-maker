# Optional Cloudflare setup (M3/M5)

Cloudflare is not required to use the app. It is limited to optional model updates and JSON-only training uploads. Never upload rendered video, original video/audio, images, or model prompts that contain private user material unless explicitly covered by future consent and policy review.

## Planned resources

- R2 bucket `vz-shorts-training`: optional JSON contributions only.
- R2 bucket `vz-shorts-updates`: signed `.vzpack` and manifest objects.
- Worker routes: `POST /upload-url`, `POST /upload-confirm`, `GET /updates/manifest`, `GET /updates/download/{version}`.
- D1: `uploads` and `licenses` tables. Migration scaffold: `cloudflare/migrations/0001_initial.sql`.

## Required controls

- Ed25519 license token and expiry validation before issuing upload URL.
- Short-lived presigned PUT/GET URLs; upload URL expiry is five minutes.
- 100 files/device/day; each JSON file <= 1 MB; JSON content type only.
- 429 with a clear message when daily limits are reached; alert/guard at 80% of available Cloudflare quota.
- 90-day retention and deletion handling.
- R2 credentials and private signing key in Worker secrets only. Public verification key may be embedded in a client, private key may not.
- GitHub release workflows require secrets configured by the owner. No production account, bucket, Worker, or database is created by this repository scaffold.

Do not paste secrets into issues, source files, CI logs, or chat.
