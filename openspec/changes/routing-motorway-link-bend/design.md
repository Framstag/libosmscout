# Design

## Context

`InstructionPostprocessor::Process` walks the description's nodes in order and either places a manoeuvre or
falls through to `HandleDirectionChange`, which places a `TurnDescription` on every node whose geometry turns
sufficiently and that has a usable exit. A motorway link (`highway_motorway_link`) turns by construction, so a
link that received its enter or change at one node produces a turn at the next bend of the same ramp — one
driving decision described twice, once with the sign and once without one.

## Goals / Non-Goals

**Goals:** one instruction per link-run decision; no loss of a fork inside a link; every junction off the link
described as before.

**Non-Goals:** deciding *where* the enter or change is placed (that is the destination-carrying change this one
is stacked on), and rewording or reformatting any instruction.

## Decisions

1. **The rule reads three facts, not a distance.** `SuppressesTurnOnLinkBend(context, node,
   motorwayLinkDecisionPlaced)` returns true when the run already placed its manoeuvre, the node is still on a
   motorway link, and the node carries a `DestinationDescription`. The third fact is what makes the rule safe:
   the record is the visible trace of the manoeuvre whose sign the turn would replace. A fork inside the run
   inherits no record and keeps its turn, and the driver still gets that instruction.
2. **A per-run flag in `Process`, not a search.** Whether the run decided is one `bool` that is set when
   `HandleMotorwayLink` places a manoeuvre and cleared whenever the walk reaches a node that is not on a link.
   No lookahead, no state on the postprocessor, no change to any other postprocessor.
3. **A static predicate, so it can be tested without a route.** `IsMotorwayLink` needs a
   `PostprocessorContext`, and the placement needs a node with a usable exit that the test mock cannot build.
   The rule is therefore a static function of (context, node, flag) and takes its own cases in
   `RoutePostprocessorTest`; the placement is measured on the real route and documented in its comment.
4. **The rule precedes `HandleDirectionChange` at its call site.** `SuppressesTurnOnLinkBend` is evaluated
   before the direction change, so a suppressed node does not consume a direction description either — it is
   skipped exactly like a node that carries a manoeuvre.

## Risks / Trade-offs

- A legitimate sharp bend inside a long link run whose node inherits a destination record is not described. The
  trade is deliberate: the alternative is a wordless turn that destroys the manoeuvre's sign on the surface,
  and the measurement in the reference case is one bend 300 m after the change.
- The rule depends on the destination-carrying change: without it, the record sits on the junction node and the
  bend carries none, so no turn is suppressed. That is why this change is stacked on
  `routing-motorway-manoeuvre-destination`.
