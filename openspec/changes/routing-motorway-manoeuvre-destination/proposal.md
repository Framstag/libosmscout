# Proposal

## Why

`InstructionPostprocessor` places a motorway enter or a motorway change on the node at which the route joins
the motorway or the next motorway, and the signposted destination of the way the manoeuvre leads onto is
attached by `DestinationPostprocessor` to the node the manoeuvre was decided at — usually the node before it.
The manoeuvre therefore carries no record of its own, and every surface that reads the step model publishes a
motorway enter or change without the destination it signs: the client cannot render "A 40 towards Essen" and
the voice cannot name it, although the map data holds the record.

## What Changes

- A motorway enter or a motorway change SHALL carry the destination description of the node it was decided at,
  when the node it is placed on carries none. A record the manoeuvre's own node carries SHALL win.
- The other manoeuvres that are placed one node after their decision — the motorway change/leave pair placed
  inside a link run — SHALL carry the destination the same way.
- The record SHALL only travel: the placement of the manoeuvre, its kind, its names and its direction SHALL be
  unchanged, and no description is added to a node that has no source record.

## Capabilities

### New Capabilities

- None.

### Modified Capabilities

- `route-description`: a motorway manoeuvre carries the signposted destination of the way it leads onto, read
  from the node the manoeuvre was decided at.

## Impact

Affected files and modules:

- `libosmscout/include/osmscout/routing/RoutePostprocessor.h` — `HandleDirectMotorwayEnter` takes the previous
  node, and the private `CarryDestination` helper is declared.
- `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp` — the carrier and its three call sites.
- `Tests/src/RouteStepModelTest.cpp` — the fixture a step's motorway records are read from
  (`MotorwayChangeFixture`, `FixtureContext`) and three cases over it.

No database, importer, style or file format change: the description is assembled from data the route
calculation already loads, so no `FileFormatVersion.md` version bump applies. No new dependency. No JNI
signature and no Java source change.

Consumers: every surface that reads the route step model — the Java client, the Qt client, the step demo —
and every caller of `RouteDescriptionPostprocessor`.
