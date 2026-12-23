# Tasks

## 1. The precedence (spec: route-step-model)

- [x] 1.1 Add `Precedence(RouteStep::Kind)` in the anonymous namespace of
  `libosmscout-client/src/osmscoutclient/routing/RouteStepCollector.cpp`: start/target 6, informative 5,
  roundabout enter/leave 4, motorway enter/change/leave 3, turn 2, name change 1, everything else 0. Verify: it
  is a `switch` over the enum with a `default` rank.
- [x] 1.2 Make `NoteKind` replace the pending kind only when `Precedence(kind)` is greater than the pending
  kind's. Verify: the first hook for a node still wins when it is the strongest.
- [x] 1.3 Reorder `DeriveKind` to test the descriptions in precedence order, so a node carrying a turn and a
  motorway manoeuvre derives the motorway manoeuvre. Verify: no other description check moved.
- [x] 1.4 Document the contract at `NoteKind` in
  `libosmscout-client/include/osmscoutclient/routing/RouteStepCollector.h`: where more than one hook fires for a
  node, the strongest manoeuvre is the step's kind.

## 2. Coverage (spec: route-step-model)

- [x] 2.1 Case "A motorway enter through a link is the entry, not the turn" in `Tests/src/RouteStepModelTest.cpp`:
  a description whose node carries a turn and a motorway enter, as the postprocessor places them; the published
  step's kind is the enter, it carries the motorway reference and the signposted destination.
- [x] 2.2 Prove the case discriminates: revert `NoteKind` to first-hook-wins and confirm the case reddens, then
  restore.

## 3. Verification (spec: route-step-model)

- [x] 3.1 `cmake --build build --target RouteStepModelTest` immediately before running it, then
  `ctest --test-dir build -R RouteStepModelTest --output-on-failure`. Verify: pass count and case count.
- [x] 3.2 `meson compile -C debug` and `meson test -C debug 'Check route step model'`.
- [x] 3.3 `openspec validate client-route-step-kind-precedence --strict`.

## 4. Change hygiene

- [x] 4.1 Record the commands and their results in `verification.md`, including that no map database was used
  (this machine's `maps/` is data format v26 while the library wants v27) and that the case runs on a hand-built
  `RouteDescription`.
- [x] 4.2 Verify the diff touches only
  `libosmscout-client/include/osmscoutclient/routing/RouteStepCollector.h`,
  `libosmscout-client/src/osmscoutclient/routing/RouteStepCollector.cpp`, `Tests/src/RouteStepModelTest.cpp`,
  plus this change's own directory.
