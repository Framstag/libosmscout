# Proposal

## Why

`RouteStepCollector` derives a node's step kind from the description hooks, and the first hook that reports a
manoeuvre wins. At the node where a route enters a motorway through a `highway_*_link`, `InstructionPostprocessor`
places the direction change *and* the motorway enter, and the postprocessor fires the turn hook first. The entry
is therefore published as a bare `turn`: with the kind goes the entry wording, the entry arrow and the
signposted destination every surface keys on it, so the client announces a turn onto a ramp instead of the
entry onto the motorway (issue #993).

## What Changes

- Where more than one manoeuvre hook fires for one route node, the published step SHALL describe the strongest
  one, by a stated precedence: start/target, informative, roundabout enter/leave, motorway enter/change/leave,
  turn, name change.
- The precedence SHALL be used both where the collector is told a kind by a hook and where it derives the kind
  from the descriptions a node carries, so the two rules agree on a node that carries more than one manoeuvre.
- Every kind a node publishes today SHALL be unchanged, except that a motorway manoeuvre outranks a turn on the
  same node.

## Capabilities

### New Capabilities

- None.

### Modified Capabilities

- `route-step-model`: a node that carries more than one manoeuvre publishes the strongest of them, so an entry
  onto a motorway through a link is an entry and not a turn.

## Impact

Affected files and modules:

- `libosmscout-client/include/osmscoutclient/routing/RouteStepCollector.h` — the documented `NoteKind` contract.
- `libosmscout-client/src/osmscoutclient/routing/RouteStepCollector.cpp` — `Precedence`, `NoteKind` and the order
  inside `DeriveKind`.
- `Tests/src/RouteStepModelTest.cpp` — one case over a route description shaped like the reported entry.

No database, importer, style or file format change, so no `FileFormatVersion.md` version bump applies. No new
dependency, no JNI signature and no Java source change: the Java bridge already publishes whatever kind the
step carries.

Consumers: every surface that reads the route step model — the Java client's next-turn display and voice, the
Qt client, the step demo.
