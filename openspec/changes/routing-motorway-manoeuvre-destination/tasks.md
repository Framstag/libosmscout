# Tasks

## 1. The carrier in the instruction postprocessor (spec: route-description)

- [x] 1.1 Add the private helper `CarryDestination(const RouteDescription::Node& decidedAtNode,
  RouteDescription::Node& node)` to `InstructionPostprocessor` in
  `libosmscout/include/osmscout/routing/RoutePostprocessor.h`, documented as "attach the destination of the
  node a motorway enter or change was decided at, when the manoeuvre's node carries none". Verify: the
  declaration sits beside `HandleDirectMotorwayEnter` and names both parameters.
- [x] 1.2 Implement it in `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp`: return when the target
  node already has a `DestinationDescription`, otherwise add the source node's
  `DestinationDescriptionRef` when it has one. Verify: no empty or default-constructed description is ever
  added.
- [x] 1.3 Call it from `HandleDirectMotorwayEnter`, which gains the previous node as its first parameter, and
  from both placements inside `HandleMotorwayLink` (the change/leave pair inside a link run and the change
  onto the next motorway). Verify: the three call sites pass the node the manoeuvre was decided at.
- [x] 1.4 Pass the previous node at the `HandleDirectMotorwayEnter` call site in `Process`. Verify: the
  argument order matches the new signature (`*lastNode, *node, targetName`).

## 2. Coverage (spec: route-description)

- [x] 2.1 Cover the fixture shape with `MotorwayChangeFixture` in `Tests/src/RouteStepModelTest.cpp`: a route
  description with the destination record on the node before a link, and a `FixtureContext` that answers the
  postprocessor's way-type questions from the fixture. Verify: every other context method aborts, so no case
  asserts about a value it invented itself.
- [x] 2.2 Case "A motorway change through a link carries the destination of the way it leads onto": the
  published step's `destination` equals the record, and its `motorwayChange` names from/to. Verify:
  `RouteStepModelTest` is green.
- [x] 2.3 Case "A motorway step keeps its own destination when its node carries one": the node's own record
  wins.
- [x] 2.4 Case "A motorway change carries no destination when no node carries a record": the manoeuvre is
  placed and `destination` has no value.
- [x] 2.5 Verify the cases discriminate: relax `CarryDestination` to a no-op and confirm cases 2.2 and 2.4's
  expectations redden for the right reason, then restore.

## 3. Verification (spec: route-description)

- [x] 3.1 `cmake --build build --target RouteStepModelTest` immediately before running it, then
  `ctest -R RouteStepModelTest --output-on-failure` in `build/`. Verify: pass count and no failure.
- [x] 3.2 `meson compile -C debug` (and `meson test 'Check route step model' -C debug`) so both build systems
  see the same source. Verify: exit code 0.
- [x] 3.3 `openspec validate routing-motorway-manoeuvre-destination --strict`.

## 4. Change hygiene

- [x] 4.1 Record the commands and their results in `verification.md`, including that no map database was
  used (this machine's `maps/` is data format v26 and the library wants v27) and that the case runs on a
  hand-built description.
- [x] 4.2 Verify the diff touches only `libosmscout/include/osmscout/routing/RoutePostprocessor.h`,
  `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp`, `Tests/src/RouteStepModelTest.cpp`, plus this
  change's own directory.
