# Design

## Context

`RouteStepCollector::Collect` walks a `RouteDescription` and asks `RouteDescriptionPostprocessor` to report
manoeuvres through hooks (`NoteKind`), falling back to `DeriveKind` for a node whose descriptions no hook claimed.
`InstructionPostprocessor::HandleMotorwayLink` adds a `TurnDescription` and a `MotorwayEnterDescription` to the
same node, and the postprocessor fires the turn hook before the motorway-enter hook, so the first-hook-wins rule
published the entry as a turn.

## Goals / Non-Goals

**Goals:** a node with several manoeuvres publishes the one a driver acts on; the change is invisible for every
node that carries one manoeuvre.

**Non-Goals:** the wording of any instruction, and which descriptions the postprocessor places (that is the
`route-description` capability).

## Decisions

1. **One order, two rules.** `Precedence(kind)` is a function of the kind alone and both `NoteKind` and
   `DeriveKind` use it: `NoteKind` replaces the pending kind when the new kind ranks higher, and `DeriveKind`
   tests the descriptions in that order instead of the order they happen to be listed in. The two rules can
   therefore not disagree — the alternative, a precedence in the hook path and a different order in the
   derivation, would reintroduce the same class of bug on the fallback path.
2. **start/target above everything, informative above manoeuvres.** Those two ranks reproduce today's
   behaviour: no node carries a start or target description together with a manoeuvre, and an informative
   description never competes for a kind (it is a fact, not a manoeuvre).
3. **The ranks are a switch, not a table.** A `switch` over the enum makes a new `Kind` a compile-time
   question and keeps the default rank (0) for the kinds that must never win a node.
4. **Documented at `NoteKind`.** The contract "where more than one hook fires for a node, the strongest
   manoeuvre is the step's kind" is stated at the declaration, because that is the rule a future hook author
   reads.

## Risks / Trade-offs

- Reordering `DeriveKind` is visible on exactly the node shape the change is about; any other node carries one
  manoeuvre, so its derived kind is unchanged. The existing cases of `RouteStepModelTest` cover the shapes.
- A future hook whose kind should outrank a motorway manoeuvre has to be given a higher rank; the `switch`
  makes that a deliberate edit.
