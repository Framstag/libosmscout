# Tasks

## 1. The rule (spec: route-description)

- [x] 1.1 Declare `static bool SuppressesTurnOnLinkBend(const PostprocessorContext& context,
  const RouteDescription::Node& node, bool motorwayLinkDecisionPlaced)` on `InstructionPostprocessor` in
  `libosmscout/include/osmscout/routing/RoutePostprocessor.h`, documented as: the link run the route is on has
  produced its enter or change, the node is still on that run, and it carries the destination record the
  manoeuvre words. Verify: the declaration is public beside `Process` — the predicate is static so that
  `RoutePostprocessorTest` can take its cases without a route (design decision 3).
- [x] 1.2 Implement it in `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp` as the conjunction of the
  three facts, with the measurement that motivates it in the comment. Verify: no geometry, distance or time
  threshold is involved.
- [x] 1.3 Keep the per-run flag in `InstructionPostprocessor::Process`: set it where `HandleMotorwayLink` places
  a manoeuvre, clear it on every node that is not on a motorway link. Verify: the flag is declared beside the
  walk and never read outside the loop.
- [x] 1.4 Apply the rule at the `HandleDirectionChange` call site so a suppressed node does not consume a
  direction description. Verify: the fall-through order is `inRoundabout`, then the suppression guard with the
  direction change.

## 2. Coverage (spec: route-description)

- [x] 2.1 Case "A bend on a motorway link is suppressed only where the link already decided" in
  `Tests/src/RoutePostprocessorTest.cpp`: on the link with a record and after the decision → suppressed; the
  same node before the decision → not suppressed; on the link without a record → not suppressed; on an ordinary
  road with a record → not suppressed.
- [x] 2.2 Case "A turn off a motorway link run keeps its description": a route that leaves the motorway, runs
  down the ramp and continues on a street keeps the turn and its direction change on the street node.
- [x] 2.3 Prove the cases discriminate: relax the rule to `false` and confirm case 2.1's first expectation
  reddens, then restore.

## 3. The diagnostic demo (spec: route-description)

- [x] 3.1 Add `Demos/src/RouteSteps.cpp`: print one route's description nodes (which node carries which
  description, how many objects intersect it, which node carries the destination record) beside the published
  step model (`RouteStepCollector`: kind, motorway from/to, destination, name), for coordinate pairs given on
  the command line.
- [x] 3.2 Register it in `Demos/CMakeLists.txt` and `Demos/meson.build` beside the other demos, linking
  `OSMScout::Client`. Verify: `cmake --build build --target RouteSteps` links, and `meson compile -C debug`
  accepts it.
- [x] 3.3 State in the demo's own header comment that it is a diagnostic tool, that it prints and does not
  assert, and that the postprocessor chain it runs is the one the Java bridge runs, in the same order.

## 4. Verification (spec: route-description)

- [x] 4.1 `cmake --build build --target RoutePostprocessorTest` immediately before running it, then
  `ctest --test-dir build -R RoutePostprocessorTest --output-on-failure`. Verify: pass count.
- [x] 4.2 `cmake --build build --target RouteSteps`, then `meson compile -C debug` and
  `meson test -C debug 'Check route postprocessor'`.
- [x] 4.3 `openspec validate routing-motorway-link-bend --strict`.

## 5. Change hygiene

- [x] 5.1 Record the commands and their results in `verification.md`, including that the demo cannot be run on
  this machine (the databases under `maps/` are data format v26 while the library reads v27), so its evidence is
  compile- and link-verified only.
- [x] 5.2 Verify the diff touches only `libosmscout/include/osmscout/routing/RoutePostprocessor.h`,
  `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp`, `Tests/src/RoutePostprocessorTest.cpp`,
  `Demos/src/RouteSteps.cpp`, `Demos/CMakeLists.txt`, `Demos/meson.build`, plus this change's own directory.
