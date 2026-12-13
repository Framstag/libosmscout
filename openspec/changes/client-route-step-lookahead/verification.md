# Verification

Host: Linux, CMake build in `build/` (unity build) and Meson build in `debug/`.

This branch is stacked on `client-route-step-kind-precedence` (PR #1947, which is stacked on #1946, which is
stacked on #1945), so the route step model's cases here are the base's plus this change's four. The counts
below are from this branch's tree, not from the base alone.

## The cases, and what they run on

`Tests/src/RouteStepModelTest.cpp` builds its routes as `RouteDescription` values by hand and collects them
with `RouteStepCollector` / `RouteStepBuilder`:

- `DescribedNodesRoute()` — a name and a way type on every node, a turn at 400 m, a second turn at 560 m and
  the arrival at 900 m.
- `LongLegRoute()` — a motorway leg whose first manoeuvre, the leave, lies 5 km ahead.
- the roundabout case builds its own five-node description (enter at 1000 m, a described node at 1010 m, the
  leave with exit ordinal 2 at 1035 m).

No map database is involved: this machine's `maps/` is data format v26 while the library reads v27, so no
import was attempted and none is needed for these cases.

## CMake

```
cmake --build build --target RouteStepModelTest
ctest --test-dir build -R RouteStepModelTest --output-on-failure
```

Result: build clean (no warnings from the changed files), `100% tests passed out of 1`,
`RouteStepModelTest #73 Passed 0.03 sec`.

The case and assertion counts behind that test:

```
ctest --test-dir build -R RouteStepModelTest -V | grep -E 'assertions|test cases'
```

Result: `All tests passed (156 assertions in 18 test cases)` — the base branch's `131 assertions in 14 test
cases` plus this change's four cases.

## The cases discriminate

The new selection replaced by the old one — the first collected step whose distance exceeds the position,
whatever its kind, and its direct successor as the hint — with the same test binary:

```
ctest --test-dir build -R RouteStepModelTest --output-on-failure
```

Result: `assertions: 137 | 133 passed | 4 failed`, one failure in each of the four new cases, each on the
assertion that names the defect:

```
"The step ahead is the next manoeuvre, not the next described node"
RouteStepModelTest.cpp:1040: FAILED:
  REQUIRE( step.kind==RouteStep::Kind::turn )
with expansion:
  '\n' == 3

"The following manoeuvre is announced before a roundabout is entered"
RouteStepModelTest.cpp:1092: FAILED:
  REQUIRE( step.nextNext )
with expansion:
  0

"A manoeuvre beyond the collect window is still the step ahead"
RouteStepModelTest.cpp:1111: FAILED:
  REQUIRE( step.kind==RouteStep::Kind::motorwayLeave )
with expansion:
  '\n' == 8

"A passed manoeuvre is no longer the step ahead"
RouteStepModelTest.cpp:1135: FAILED:
  REQUIRE( step.kind==RouteStep::Kind::turn )
with expansion:
  '\n' == 3
```

In order: an informative step instead of the turn; no hint at all, so no exit ordinal; the arrival instead
of the motorway leave 5 km ahead; the described node after the passed turn instead of the turn behind it.

The new implementation restored, the target rebuilt and ctest run again: green as recorded above
(`156 assertions in 18 test cases`).

## Meson

```
meson compile -C debug
meson test -C debug 'Check route step model'
```

Result: compile finished (202 steps, no error), `1/1 libosmscout:Check route step model OK 0.02s`,
`Ok: 1  Fail: 0`; `debug/meson-logs/testlog.txt` records `All tests passed (156 assertions in 18 test
cases)`.

## OpenSpec

```
openspec validate client-route-step-lookahead --strict
```

Result: `Change 'client-route-step-lookahead' is valid`.

## Not run, and why

- `scripts/format-check.sh` — red repo-wide on pristine `origin/master` files on this host, so it carries
  no signal for this change.
- The full `ctest` suite — outside the scope of this change; only the target the change touches was built
  and run.
- No map import and no rendering: there is no database of the format the library reads on this machine.
