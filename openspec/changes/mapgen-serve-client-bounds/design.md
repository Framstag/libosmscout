# Design

## Context

`scripts/mapgen/nginx-serve-main.conf` is the image's `nginx.conf` and `scripts/mapgen/nginx-serve.conf` its
server block; the image is published by `.github/workflows/mapgen_image.yml`, whose serve job seeds a repository
volume, starts the compose stack and asserts a handful of HTTP responses. Before this change the configuration
enforced nothing beyond `worker_connections 1024`: no per-client bound, no rate, no chunk cap, an unbuffered
access log, and the pipeline checked nothing about the configuration itself.

## Goals / Non-Goals

**Goals:** one client cannot hold the whole link; the per-peer bound is real behind the reverse proxy; the bound
does not shape today's single-stream download; the pipeline fails fast on a wrong directive and asserts what the
downloader reads.

**Non-Goals:** authentication, per-region limits, proxy configuration (the reverse proxy is the deployment's, not
the image's) and any change to what is served.

## Decisions

1. **`limit_conn` keyed on `$binary_remote_addr`, never on `X-Forwarded-For`.** Behind the proxy every request
   arrives from the proxy's address, so the per-peer zone collapses to the global one. That is recorded and
   accepted: a bound a header can choose is not a bound. `8` per peer leaves headroom over the downloader's four
   concurrent streams so a retry or a metadata request does not push a legitimate client into a `503`; the
   global `32` is four such clients.
2. **`limit_rate_after 8m` + `limit_rate 8m`.** The origin measured 5.95 MB/s on a single stream, so the rate sits
   above today's path and cannot become the bottleneck the day the proxy ceiling is lifted; what it stops is one
   stream eating the link. `limit_rate_after` lets a small file arrive at full speed.
3. **`sendfile_max_chunk 1m` is the fairness knob that matters** once a client opens several streams: without it
   one connection sends a whole large file per `write()` and the others wait their turn. It is applied globally
   and in the two immutable-slot locations, where the large files live.
4. **`worker_rlimit_nofile 8192`** because the downloader opens several connections to one host: the default 1024
   soft limit is what turns into `worker_connections are not enough` under load.
5. **`server_tokens off`, buffered access log, `tcp_nopush`, `keepalive_timeout 30`, `multi_accept on`.** The
   version banner only tells a scanner which build to try; an unbuffered access log serialises every request on
   a write to stdout, and `flush=5s` keeps a quiet server's lines visible.
6. **The check lives in the pipeline, not in a second container.** `nginx -t` runs through the same image the
   smoke will start (`docker compose run --rm --no-deps --entrypoint nginx serve -t`), so a rejected directive
   fails in seconds instead of after two images were built.
7. **The concurrency check holds its connections.** Nine `curl` processes with `--limit-rate` against a 20 MB
   seed file keep the first eight open while the ninth arrives; a check against finished requests would measure
   nothing. The seed file is written by the step that already seeds the volume.

## Risks / Trade-offs

- A per-peer bound of 8 also bounds a legitimate deployment behind a proxy to 32 streams in total. Documented in
  the configuration's own comment; raising it is a configuration change, not a code change.
- The concurrency check needs a file large enough to stay open for the whole check; the workflow writes 20 MB
  from `/dev/urandom` for it, which costs the job a second.
- `nginx -t` validates syntax, not behaviour: a directive with a wrong value still passes. The behavioural
  assertions (cache headers, bound) are the second half of the pipeline check.
