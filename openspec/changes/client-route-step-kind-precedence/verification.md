# Verification

Host: Linux, CMake build in `build/` (unity build) and Meson build in `debug/`.

This branch is stacked on `routing-motorway-link-bend` (PR #1946, which is stacked on PR #1945), so the
route step model's cases here are the base's plus this change's. The counts below are from this branch's
tree, not from the base alone.

## The case, and what it runs on

`Tests/src/RouteStepModelTest.cpp` "A motorway enter through a link is the entry, not the turn" builds a
`RouteDescription` by hand — four nodes, the second of them carrying a `TurnDescription`, a
`DirectionDescription`, a `MotorwayEnterDescription` (`ref=B 236`) and a `DestinationDescription`
(`Dortmund;Schwerte`) — and collects it with `RouteStepCollector`. No map database is involved: this
machine's `maps/` is data format v26 while the library reads v27, so no import was attempted and none is
needed for this case.

## CMake

```
cmake --build build --target RouteStepModelTest
ctest --test-dir build -R RouteStepModelTest --output-on-failure
```

Result: build clean (no warnings from the changed files), `100% tests passed out of 1`,
`RouteStepModelTest #73 Passed 0.01 sec`.

The case and assertion counts behind that test, from the binary itself with the environment ctest gives it:

```
SOURCE_ROOT=<repo> build/Tests/RouteStepModelTest
```

Result: `All tests passed (131 assertions in 14 test cases)` — the base branches' cases plus the pre-existing
ones plus this change's one.

Note: run without `SOURCE_ROOT` the "Every description kind of core is handled" case fails at
`RouteStepModelTest.cpp:453` because it reads `libosmscout/include/osmscout/routing/RouteDescription.h`;
that is the test's own environment requirement, not this change. ctest sets the variable.

## The case discriminates

`NoteKind` reverted to the old first-hook-wins rule (`if (!pendingKindSet) {`), the target rebuilt and the
binary run as above:

```
RouteStepModelTest.cpp:896: FAILED:
  REQUIRE( enter.kind==RouteStep::Kind::motorwayEnter )
with expansion:
  3 == 6
test cases:  14 |  13 passed | 1 failed
assertions: 127 | 126 passed | 1 failed
```

The published kind is `turn` (3) where the entry (6) is expected — the reported defect, and the case reddens
for that reason alone, on this branch's own tree. `NoteKind` restored, target rebuilt, ctest green again as
recorded above (`131 assertions in 14 test cases`).

## Meson

```
meson compile -C debug
meson test -C debug 'Check route step model'
```

Result: compile finished (200 steps, no error), `1/1 libosmscout:Check route step model OK 0.01s`,
`Ok: 1  Fail: 0`.

## OpenSpec

```
openspec validate client-route-step-kind-precedence --strict
```

Result: `Change 'client-route-step-kind-precedence' is valid`.

## Not run, and why

- `scripts/format-check.sh` — red repo-wide on pristine `origin/master` files on this host, so it carries
  no signal for this change.
- The full `ctest` suite — outside the scope of this change; only the target the change touches was built
  and run.
- No map import and no rendering: there is no database of the format the library reads on this machine.
