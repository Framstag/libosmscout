# Spec Delta

## Purpose

The containerized read-only web server that exposes the public part of the map repository, and the pipeline
that proves it serves what the app's downloader expects.

## ADDED Requirements

### Requirement: One client's streams are bounded

The web server SHALL bound the concurrent connections of one peer and the connections in total, keyed on the
peer address and never on a forwarded header. A request that exceeds the bound SHALL be refused with `503`
while the connections already held keep being served, and the same request SHALL be served again once they
close.

#### Scenario: The bound bites per peer and is shared

- **GIVEN** a running server and one client that opens nine simultaneous streams of a large file
- **WHEN** the ninth request arrives while the first eight are still held open
- **THEN** eight of them SHALL be served with `200`
- **AND** the ninth SHALL be refused with `503`
- **AND** the per-peer bound SHALL be the one that bites, not only the global one

#### Scenario: The refusal is a bound, not an outage

- **GIVEN** the same client whose exceeded connections have been closed
- **WHEN** it requests the file again
- **THEN** the request SHALL be served with `200`

#### Scenario: A forwarded header cannot choose its own bound

- **GIVEN** requests that carry different forwarded-for headers and arrive from one peer address
- **WHEN** the server accounts for them
- **THEN** they SHALL be accounted against the peer address
- **AND** the header's value SHALL NOT grant a separate bound

### Requirement: A single transfer is rate and chunk bounded

The web server SHALL bound the rate of one large transfer above the origin's measured single-stream throughput,
so the bound does not become the bottleneck on today's path, and SHALL cap the per-`write()` chunk of a large
file so several streams of one client share the link. A small file SHALL arrive at full speed.

#### Scenario: A large immutable file is shaped, a small one is not

- **GIVEN** a version slot whose files are served as immutable
- **WHEN** a client requests a large file and, separately, a small one
- **THEN** the large transfer SHALL be rate limited
- **AND** the small transfer SHALL NOT be shaped before its size is reached
- **AND** both SHALL be served with their `Cache-Control` header intact

### Requirement: The pipeline checks configuration, headers and bound

The map repository pipeline SHALL check the shipped nginx configuration with `nginx -t` before the server is
started, SHALL assert the `Cache-Control` value of an immutable slot file and of both manifests, and SHALL prove
the concurrency bound with held-open streams.

#### Scenario: A wrong directive fails before two images are built

- **GIVEN** the pipeline's serve job
- **WHEN** the shipped configuration carries a directive nginx rejects
- **THEN** the job SHALL fail at the configuration check
- **AND** it SHALL fail before the compose smoke starts the server

#### Scenario: The cache headers are asserted, not assumed

- **GIVEN** a running server and a seeded repository
- **WHEN** the pipeline requests an immutable slot file and the two manifests
- **THEN** each response's `Cache-Control` SHALL equal the value the downloader relies on

#### Scenario: The bound is measured against held connections

- **GIVEN** the pipeline's concurrency check
- **WHEN** nine streams of one peer are opened against a file large enough to stay open
- **THEN** eight SHALL be served and one refused, as the bound requires
