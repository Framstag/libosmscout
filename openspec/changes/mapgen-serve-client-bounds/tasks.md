# Tasks

## 1. The bounds in the configuration (spec: web-server)

- [x] 1.1 In `scripts/mapgen/nginx-serve-main.conf` add `worker_rlimit_nofile 8192;` outside the `events` block,
  `multi_accept on;` inside it, and declare the two zones `limit_conn_zone $binary_remote_addr zone=perpeer:10m;`
  and `limit_conn_zone $server_name zone=perserver:10m;` in the `http` block, each with the comment that explains
  why the key is the peer address and never a forwarded header.
- [x] 1.2 In the same file add `sendfile_max_chunk 1m;`, `tcp_nopush on;`, `server_tokens off;`, change
  `keepalive_timeout 65` to `30` and replace the unbuffered access log with
  `access_log /dev/stdout combined buffer=32k flush=5s;`.
- [x] 1.3 In `scripts/mapgen/nginx-serve.conf` add `limit_conn perpeer 8;` and `limit_conn perserver 32;` to the
  server block, `limit_rate_after 8m;` and `limit_rate 8m;` beside them, and `sendfile_max_chunk 1m;` to both
  immutable-slot locations. Verify: every comment states the measurement or the reason, not a restatement of the
  directive.

## 2. The pipeline checks (spec: web-server)

- [x] 2.1 Add the step "Check the server configuration before it is started" to
  `.github/workflows/mapgen_image.yml`, running
  `docker compose -f scripts/mapgen/docker-compose.yml run --rm --no-deps --entrypoint nginx serve -t`, placed
  before the step that starts the server.
- [x] 2.2 Extend the HTTP step with the three `Cache-Control` assertions (immutable slot file, basemap manifest,
  database slot file) and with a seeded 20 MB `basemap/v27/throughput.dat`, which the concurrency check needs.
- [x] 2.3 Add the step "Verify the concurrency bound holds and is shared": nine `curl` streams of one peer with
  `--limit-rate 200k --max-time 10`, then assert eight `200` and one `503` from the captured headers, then assert
  that the same path answers `200` again once they closed.

## 3. Verification (spec: web-server)

- [x] 3.1 `python3 -c "import yaml,sys; yaml.safe_load(open('.github/workflows/mapgen_image.yml'))"` — the
  workflow is valid YAML with the new steps.
- [x] 3.2 `grep -n 'limit_conn\|limit_rate\|sendfile_max_chunk\|worker_rlimit_nofile\|server_tokens'` over the two
  configuration files — every directive of the change is present exactly once where it belongs.
- [x] 3.3 State that the configuration itself can only be proven by the `mapgen_image` CI job: no docker daemon and
  no `nginx` binary exist on this machine, so `nginx -t` and the compose smoke were not run here. The job that
  runs them is named in `verification.md`.
- [x] 3.4 `openspec validate mapgen-serve-client-bounds --strict`.

## 4. Change hygiene

- [x] 4.1 Record the commands and their results in `verification.md`, including what was not run and why.
- [x] 4.2 Verify the diff touches only `.github/workflows/mapgen_image.yml`,
  `scripts/mapgen/nginx-serve.conf`, `scripts/mapgen/nginx-serve-main.conf`, plus this change's own directory.
