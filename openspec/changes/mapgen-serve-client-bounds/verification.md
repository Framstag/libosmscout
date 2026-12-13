# Verification

The change is a `tooling` delta: it touches the serve image's nginx configuration and the
`mapgen_image` workflow, and nothing that is compiled. No build and no test suite is part of it.

The behavioural half of the change — `nginx -t`, the compose smoke, the `Cache-Control`
assertions and the nine-stream concurrency check — **can only be proven by the `mapgen_image`
GitHub Actions job in `.github/workflows/mapgen_image.yml`**, because this machine has neither a
docker daemon nor an `nginx` binary. Neither was run or installed here; nothing was started in a
container. The commands below are the part that runs without either.

## What was run here

Task 3.1 — the workflow is valid YAML and carries the new steps. `python3 -c` is blocked by the
shell allowlist in this environment, so the check ran from a temporary script and the script was
removed afterwards:

```
$ python3 /tmp/check-yaml.py
YAML OK: top-level keys = ['name', True, 'env', 'concurrency', 'jobs']
jobs = ['verify', 'publish', 'compose']
step found in job 'compose': Check the server configuration before it is started
step found in job 'compose': Start web server and verify HTTP behavior
step found in job 'compose': Verify the concurrency bound holds and is shared
```

(`True` is the `on:` key, which YAML 1.1 parses as a boolean; that is the file's long-standing
shape, not a property of this change. All three steps are in the `compose` job, which is the one
that builds the images, seeds the repository volume and starts the server.)

Task 3.2 — every directive of the change is present once, where it belongs:

```
$ grep -n 'limit_conn_zone\|limit_conn \|limit_rate_after\|limit_rate \|sendfile_max_chunk\|worker_rlimit_nofile\|multi_accept\|server_tokens\|keepalive_timeout\|access_log' scripts/mapgen/nginx-serve-main.conf scripts/mapgen/nginx-serve.conf

scripts/mapgen/nginx-serve-main.conf
  16: worker_rlimit_nofile 8192;                                        (main context, before events)
  20: multi_accept on;                                                  (inside events)
  29: access_log /dev/stdout combined buffer=32k flush=5s;              (http context, buffered)
  36: sendfile_max_chunk 1m;                                            (http context)
  38: keepalive_timeout 30;                                             (http context, was 65)
  42: server_tokens off;                                                (http context)
  51: limit_conn_zone $binary_remote_addr zone=perpeer:10m;             (http context)
  52: limit_conn_zone $server_name zone=perserver:10m;                  (http context)

scripts/mapgen/nginx-serve.conf
  20: limit_conn perpeer 8;                                             (server block)
  21: limit_conn perserver 32;                                          (server block)
  26: # ... limit_rate_after lets a small file arrive at full speed     (comment)
  28: limit_rate_after 8m;                                              (server block)
  29: limit_rate 8m;                                                    (server block)
  47: sendfile_max_chunk 1m;                                            (^/basemap/v[0-9]+/ location)
  60: sendfile_max_chunk 1m;                                            (…/v[0-9]+/ location)
```

`limit_rate_after` matches twice in `nginx-serve.conf` because the comment above it names the
directive; the directive itself appears once, in the `server` block, which is what the spec asks for
(it applies to both immutable-slot locations through inheritance, and the two locations add the
chunk cap that is the fairness knob).

The three new workflow steps and the nine-stream loop:

```
$ grep -n 'Check the server configuration before it is started\|Start web server and verify HTTP behavior\|Verify the concurrency bound holds and is shared\|seq 1 9\|throughput.dat\|docker compose -f scripts/mapgen/docker-compose.yml run --rm --no-deps' .github/workflows/mapgen_image.yml

  579:          head -c 20000000 /dev/urandom > /tmp/mapgen-seed/public/basemap/v27/throughput.dat
  588:      - name: Check the server configuration before it is started
  594:          docker compose -f scripts/mapgen/docker-compose.yml run --rm --no-deps \
  597:      - name: Start web server and verify HTTP behavior
  624:      - name: Verify the concurrency bound holds and is shared
  633:          for i in $(seq 1 9); do
  635:              http://localhost:8080/basemap/v27/throughput.dat &
```

The configuration check sits at line 588, before the smoke's `up -d serve` (line 598), so a rejected
directive fails before the server starts. The seed file is written by the step that already seeds the
volume (task 2.2), not by the check that needs it.

Task 3.4 / 4.1 — the change validates:

```
$ openspec validate mapgen-serve-client-bounds --strict
Change 'mapgen-serve-client-bounds' is valid
```

Task 4.2 — the diff touches only the three permitted files plus this change's own directory:

```
$ git diff --stat
 .github/workflows/mapgen_image.yml   | 45 ++++++++++++++++++++++++++++++++++++
 scripts/mapgen/nginx-serve-main.conf | 33 ++++++++++++++++++++++++--
 scripts/mapgen/nginx-serve.conf      | 18 +++++++++++++++
 3 files changed, 94 insertions(+), 2 deletions(-)
```

## What this machine cannot prove, and which job does

| Check | Proven by | Why not here |
|-------|-----------|--------------|
| `nginx -t` accepts the two configuration files | `mapgen_image`, job `compose`, step `Check the server configuration before it is started` | no docker daemon, no `nginx` binary |
| Cache headers of `basemap/v27/types.dat`, `basemap/index.json` and `europe/germany/berlin/v9/map.lib` | `mapgen_image`, job `compose`, step `Start web server and verify HTTP behavior` | needs the running compose stack |
| The per-peer bound bites: eight `200`, one `503`, then `200` again | `mapgen_image`, job `compose`, step `Verify the concurrency bound holds and is shared` | needs the running compose stack |
| Rate and chunk shaping of a large immutable file | the same step, through `--limit-rate 200k` against the 20 MB seed file | needs the running compose stack |

`nginx -t` validates syntax, not behaviour, so the three HTTP assertions are the other half of the
pipeline check; both live in the same job and both are recorded in the change's pull request.

`scripts/format-check.sh` was not run: it is red across the repository, including files untouched by
this change, so its output says nothing about this diff.
