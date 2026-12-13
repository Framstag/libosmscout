# Proposal

## Why

`RouteStepBuilder::GenerateNextRouteInstruction` collects the steps up to a fixed window ahead of the position and
takes the first step that lies after the position — whatever kind it has. `WayNamePostprocessor` and
`WayTypePostprocessor` describe almost every route node (a name, a way type), so the first step after the
position is normally no manoeuvre at all. The live guidance therefore announces a name change as the next
instruction, and on a long leg without a manoeuvre inside the window it falls through to the arrival, hiding the
motorway exit that lies 5 km ahead. The hint ("next next") has the same defect: it is the next collected node,
not the next manoeuvre.

## What Changes

- The step ahead SHALL be the first manoeuvre after the position, in route order, not the first described node.
  The look-ahead SHALL start at the fixed window and extend until a manoeuvre is found or the route ends.
- The hint SHALL be the next manoeuvre within the announce window beyond the step ahead, not the next collected
  node.
- A manoeuvre that shares the passed node's position SHALL be behind the position, not ahead of it: the
  look-ahead starts strictly after the position's distance.
- The arrival SHALL remain the step when the route carries no further manoeuvre, and the fixed window SHALL
  remain the first look, so a short route behaves as before.

## Capabilities

### New Capabilities

- None.

### Modified Capabilities

- `route-step-model`: live guidance publishes the next manoeuvre of the route — and its hint the manoeuvre after
  it — independent of which nodes the description happens to describe.

## Impact

Affected files and modules:

- `libosmscout-client/include/osmscoutclient/routing/RouteStepBuilder.h` — the documented meaning of
  `CollectWindowMeters` as the first look, not the limit.
- `libosmscout-client/src/osmscoutclient/routing/RouteStepBuilder.cpp` — `IsManoeuvre`, `FirstManoeuvreAfter`,
  the extending look-ahead loop and the follower selection.
- `Tests/src/RouteStepModelTest.cpp` — the fixtures (`AddFactsOnlyDescriptions`, `DescribedNodesRoute`,
  `LongLegRoute`) and four cases.

No database, importer, style or file format change, so no `FileFormatVersion.md` version bump applies. No new
dependency, no JNI signature and no Java source change: the bridge publishes the step the builder produces.

Consumers: every surface that reads live guidance — the Java client's next-turn display and voice, the Qt
client, and the full instruction list built from the same builder.
