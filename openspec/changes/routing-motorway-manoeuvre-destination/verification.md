# Verification evidence

Revision: branch `routing-motorway-manoeuvre-destination` off `origin/master` (`0bdfd7cc1`).

## 1. Diff

- `git diff --stat` — exactly the three source files of the proposal's Impact section plus this
  change's own directory:

  ```
   Tests/src/RouteStepModelTest.cpp                   | 350 +++++++++++++++++++++
   .../include/osmscout/routing/RoutePostprocessor.h  |   9 +-
   .../src/osmscout/routing/RoutePostprocessor.cpp    |  30 +-
   3 files changed, 386 insertions(+), 3 deletions(-)
  ```

  The header and implementation hunks are the ones of `901127b84` on `naviveylin-local`; the test
  hunks are those of `901127b84` and `c7ac5846c` combined (350 added lines of test code, no other
  line of these files touched). The other work of that branch — `b97029223`, "a bend on a motorway
  link is not a second instruction" — is deliberately not part of this change.

  No database, importer, style or file-format-version file is in the diff, so no
  `FileFormatVersion.md` bump applies: the description is assembled from data the route calculation
  already loads.

## 2. Build

- `cmake -S . -B build` — reconfigured the existing `build/` with its cached options (no option was
  invented). This step was needed because the cached `CMAKE_COMMAND`
  (`.../cmake-4.4.5-linux-x86_64/bin/cmake`) no longer exists on this machine, so `ninja` could not
  re-run CMake on its own; the configure reported `Configuring done` / `Generating done` with the
  same feature set as before.
- `cmake --build build --target RouteStepModelTest` — built only that target (the `OSMScout`,
  `OSMScoutMap` and `OSMScoutClient` unity units and the test unity unit), linked
  `Tests/RouteStepModelTest-1.1.1`, exit 0.

## 3. Test

Run immediately after that build, so the binary under `build/` carries the change:

- `ctest --test-dir build -R RouteStepModelTest --output-on-failure`:

  ```
  1/1 Test #73: RouteStepModelTest ...............   Passed    0.03 sec
  100% tests passed out of 1
  ```

- `ctest --test-dir build -R RouteStepModelTest -V` — the case count and assertion count:

  ```
  73: All tests passed (124 assertions in 13 test cases)
  ```

  13 cases is the 10 pre-existing ones plus the three added here.

- `meson compile -C debug` — exit 0, 889 targets, no error; the run after this change's restore
  rebuilt `libosmscout.so.1.1.1` and the targets above it.
- `meson test -C debug 'Check route step model'`:

  ```
  1/1 libosmscout:Check route step model OK              0.03s
  Ok:                1
  Fail:              0
  ```

## 4. The new cases have teeth

`CarryDestination` was relaxed to a no-op (its body commented out, both parameters cast to `void`),
the target rebuilt and the test run again:

- `cmake --build build --target RouteStepModelTest`, then
  `ctest --test-dir build -R RouteStepModelTest --output-on-failure`:

  ```
  A motorway change through a link carries the destination of the way it leads
  onto
  -------------------------------------------------------------------------------
  /home/tim/projects/libosmscout/Tests/src/RouteStepModelTest.cpp:744
  ...............................................................................
  /home/tim/projects/libosmscout/Tests/src/RouteStepModelTest.cpp:774: FAILED:
    REQUIRE( change->destination.has_value() )
  with expansion:
    false

  test cases:  13 |  12 passed | 1 failed
  assertions: 123 | 122 passed | 1 failed
  ```

  So the carrying case fails for the right reason: the manoeuvre is still placed (the previous
  `REQUIRE`s on `kind`, `currentNodeIndex==1` and the from/to names pass) and only its destination is
  missing. The other two cases stay green, which is their point and not a gap: the own-record case
  never consults the carrier (a record the manoeuvre's own node holds wins before and after), and
  the absence case asserts that nothing is added, so a no-op cannot redden it. Only the carrying
  expectation is pinned by the carrier.

The implementation was then restored verbatim, `cmake --build build --target RouteStepModelTest` and
`ctest --test-dir build -R RouteStepModelTest --output-on-failure` re-run:
`All tests passed (124 assertions in 13 test cases)`, `100% tests passed out of 1`. The final diff
carries no trace of the relaxation (`git diff` shows only the hunks of section 1).

## 5. Spec validation

- `openspec validate routing-motorway-manoeuvre-destination --strict` —
  `Change 'routing-motorway-manoeuvre-destination' is valid`.

## 6. What is not verified here, and why

- **No map database was used and none could be.** The databases under `maps/` are data format v26
  while this build reads v27, so they cannot be opened, and importing a v27 database is out of scope
  for this change. Every case here runs on a hand-built `RouteDescription`: `FixtureContext` answers
  `IsMotorway`/`IsMotorwayLink`/`IsRoundabout`/`IsMiniRoundabout` out of the fixture's own way types
  and `std::abort()`s on every other question, so a case cannot silently assert about a value the
  fixture invented. The description's nodes carry no objects, so the destination record the
  postprocessor's own placement would produce is put on the junction node by hand — the shape that
  `DestinationPostprocessor` leaves behind.
- **The enter scenario of the spec has no case of its own.** `HandleDirectMotorwayEnter` carries the
  destination of the node before the enter and is covered by the same helper as the change; the two
  reference commits added no case for it either, and this change does not widen the test surface
  beyond them.
- **The whole suite was not run.** Only `RouteStepModelTest` (and its meson counterpart) is affected
  by these files; `RoutePostprocessor`'s other paths are untouched, and a full `ctest` would need the
  map data this machine cannot read.
- **`scripts/format-check.sh` was not run.** It is red repo-wide on this machine, including pristine
  master files, so it is not a gate here; the added lines follow the style of the code around them
  and the hunks are byte-identical to the reviewed ones on `naviveylin-local`.
