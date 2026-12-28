# Verification — routing-motorway-link-bend

## What was run

| # | command | result |
|---|---------|--------|
| 1 | `cmake --build build --target RoutePostprocessorTest` | passed — `RoutePostprocessorTest.cpp` recompiled, `libosmscout` relinked, the test linked |
| 2 | `ctest --test-dir build -R RoutePostprocessorTest --output-on-failure` | passed — 1/1 |
| 3 | `./build/Tests/RoutePostprocessorTest` | passed — `All tests passed (146 assertions in 12 test cases)`; the change adds the two cases and their five assertions |
| 4 | `cmake --build build --target RouteSteps` | passed — `Demos/RouteSteps` compiled and linked against `OSMScout::Client` |
| 5 | `meson compile -C debug` | passed — `[200/200]`, including `debug/Demos/RouteSteps` |
| 6 | `meson test -C debug 'Check route postprocessor'` | passed — `Ok: 1`, `Fail: 0` |
| 7 | `openspec validate routing-motorway-link-bend --strict` | passed — `Change 'routing-motorway-link-bend' is valid` |

## Discrimination check

The rule was relaxed to `return false;` in
`RoutePostprocessor::InstructionPostprocessor::SuppressesTurnOnLinkBend`, `RoutePostprocessorTest`
rebuilt and run:

```
/home/tim/projects/libosmscout/Tests/src/RoutePostprocessorTest.cpp:1600: FAILED:
  REQUIRE( RoutePostprocessor::InstructionPostprocessor::SuppressesTurnOnLinkBend(context, *bend, true) )
with expansion:
  false
assertions: 143 | 142 passed | 1 failed
0% tests passed, 1 tests failed out of 1
```

That is the first expectation of "A bend on a motorway link is suppressed only where the link already
decided" — the on-link node that carries the destination record after the run decided — so the case
discriminates for the rule and not for anything else. The conjunction was restored, the target rebuilt
and the test re-run green (rows 1–3 are the restored run).

## What could not be run

- **The demo itself.** `Demos/src/RouteSteps.cpp` opens a map database and calculates routes, and this
  checkout has none: the databases under `maps/` are data format v26 while the library reads v27, so
  `Database::Open` fails before any route exists. No database was imported to obtain one. The demo's
  evidence is therefore compile- and link-verified only (rows 4–5, both build systems).
- **The measurement the rule is motivated by was not repeated here.** The A 45 → A 40 link at Kreuz
  Dortmund-West (a `MOTORWAY_CHANGE` at 13.0 km, then a `TURN` at 13.3 km carrying the same destination
  record) needs the same routable database. The rule's placement on a real route is recorded in its
  comment and in `proposal.md`; what is measured on this machine is the rule itself and the guard.
- **The full test suite** was not run, and `scripts/format-check.sh` was not used — it is red repo-wide,
  including pristine files; the change matches the surrounding style by hand.

## Files changed

- `libosmscout/include/osmscout/routing/RoutePostprocessor.h`
- `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp`
- `Tests/src/RoutePostprocessorTest.cpp`
- `Demos/src/RouteSteps.cpp` (new)
- `Demos/CMakeLists.txt`
- `Demos/meson.build`
- `openspec/changes/routing-motorway-link-bend/` (proposal, design, tasks, spec delta, this file)
