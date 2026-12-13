# Proposal

## Why

The serve image enforces nothing: no per-client concurrency bound, no per-connection rate, no chunk cap on
`sendfile`, and an unbuffered access log. A single client can hold the whole link, and a second client is
isolated from it by nothing — which the app's downloader, walking up to four parallel streams, turns into
starvation. The image also ships its own nginx configuration that no pipeline step checks for syntax until the
compose smoke starts the container minutes later, and nothing asserts the cache headers the app's downloader
reads.

## What Changes

- The web server SHALL bound the concurrent connections of one peer and the connections in total, keyed on the
  peer address and never on a forwarded header, so a header cannot choose its own bound.
- It SHALL bound the rate of a single large transfer above the origin's measured single-stream throughput, and
  cap the per-`write()` chunk of a large file so several streams of one client share the link instead of being
  serialised.
- It SHALL refuse the connection that exceeds the bound with `503` while the others are served, and serve the
  path again once they close (a bound, not an outage).
- The pipeline SHALL check the shipped configuration with `nginx -t` before the server is started, SHALL assert
  the `Cache-Control` values of an immutable slot and of both manifests, and SHALL prove the bound with nine
  held-open streams of one peer.

## Capabilities

### New Capabilities

- None.

### Modified Capabilities

- `web-server`: the serve image bounds one client's streams and its transfer rate, and the pipeline checks the
  configuration, the cache headers and the bound instead of only that the server answers.

## Impact

Affected files and modules:

- `scripts/mapgen/nginx-serve-main.conf` — `worker_rlimit_nofile`, `multi_accept`, the buffered access log,
  `sendfile_max_chunk`, `tcp_nopush`, `keepalive_timeout`, `server_tokens` and the two `limit_conn_zone`
  declarations.
- `scripts/mapgen/nginx-serve.conf` — `limit_conn` in the server block, `limit_rate_after`/`limit_rate` and
  `sendfile_max_chunk` in the two immutable-slot locations.
- `.github/workflows/mapgen_image.yml` — a `nginx -t` step before the server starts, the cache-header
  assertions, the concurrency check and the large seed file it needs.

No library, database, style or file format change. No new dependency: every directive is part of the nginx
version the image already ships.

Consumers: every client of the map repository — the app's downloader above all — and the deployer who runs the
image behind a reverse proxy.
