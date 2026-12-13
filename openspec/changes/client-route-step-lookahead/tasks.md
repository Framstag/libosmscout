# Tasks

## 1. The look-ahead (spec: route-step-model)

- [x] 1.1 Add `IsManoeuvre(const RouteStep&)` and
  `FirstManoeuvreAfter(const std::vector<RouteStep>&, double meters)` to the anonymous namespace of
  `libosmscout-client/src/osmscoutclient/routing/RouteStepBuilder.cpp`. Verify: the predicate excludes
  `informative` and `unknown` and nothing else, and the search is strict (`> meters`).
- [x] 1.2 Replace the single fixed-window collection with a loop that collects
  `min(windowMeters, remainderMeters)` and doubles the window until a manoeuvre follows the position or the
  window has reached the remaining distance. Verify: the first window is still `CollectWindowMeters`.
- [x] 1.3 Select the step as the first manoeuvre after the position, extend the collection once when it does
  not reach the step plus `NextNextWindowMeters`, and select the hint as the first manoeuvre after the step
  within that window. Verify: no described node can become the step or the hint.
- [x] 1.4 Keep the arrival as the fallback (`collected.steps.back()` when no manoeuvre follows and the last node
  is the route's end) and keep the progress fields (`remainingDistance`, `remainingTime`) computed from the
  selected step. Verify: a route with no manoeuvre ahead still reports the arrival.
- [x] 1.5 Document in `libosmscout-client/include/osmscoutclient/routing/RouteStepBuilder.h` that
  `CollectWindowMeters` is the *first* distance looked ahead and that the look-ahead extends until the
  manoeuvre is found or the route ends.

## 2. Coverage (spec: route-step-model)

- [x] 2.1 Add the fixtures `AddFactsOnlyDescriptions`, `DescribedNodesRoute` (manoeuvres 400 m and 560 m apart,
  described nodes in between) and `LongLegRoute` (a motorway leave 5 km ahead) to
  `Tests/src/RouteStepModelTest.cpp`.
- [x] 2.2 Case "The step ahead is the next manoeuvre, not the next described node": the step is the turn at
  400 m and the hint the turn at 560 m.
- [x] 2.3 Case "The following manoeuvre is announced before a roundabout is entered": the hint carries the
  exit ordinal.
- [x] 2.4 Case "A manoeuvre beyond the collect window is still the step ahead": the step is the leave at 5 km
  and the arrival is not published as the hint.
- [x] 2.5 Case "A passed manoeuvre is no longer the step ahead": a manoeuvre at the position's own distance is
  behind it.
- [x] 2.6 Prove the cases discriminate: restore the "first step after the position, whatever its kind" selection
  and confirm the cases redden, then restore.

## 3. Verification (spec: route-step-model)

- [x] 3.1 `cmake --build build --target RouteStepModelTest` immediately before running it, then
  `ctest --test-dir build -R RouteStepModelTest --output-on-failure`. Verify: pass count and case count.
- [x] 3.2 `meson compile -C debug` and `meson test -C debug 'Check route step model'`.
- [x] 3.3 `openspec validate client-route-step-lookahead --strict`.

## 4. Change hygiene

- [x] 4.1 Record the commands and their results in `verification.md`, including that no map database was used
  (this machine's `maps/` is data format v26 while the library wants v27) and that every case runs on a
  hand-built `RouteDescription`.
- [x] 4.2 Verify the diff touches only
  `libosmscout-client/include/osmscoutclient/routing/RouteStepBuilder.h`,
  `libosmscout-client/src/osmscoutclient/routing/RouteStepBuilder.cpp`, `Tests/src/RouteStepModelTest.cpp`,
  plus this change's own directory.
