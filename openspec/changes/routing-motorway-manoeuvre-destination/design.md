# Design

## Context

`InstructionPostprocessor::Process` walks the description's nodes and places one manoeuvre per node. Two
placements happen *after* the decision that identifies the signposted destination:

- `HandleDirectMotorwayEnter` places the enter on the node at which the route left an ordinary road and joined
  the motorway, i.e. on the next node after the node the driver decided at.
- `HandleMotorwayLink` places a change, a leave or an enter inside the link run; the change is placed at the
  node where the run leads onto the next motorway, one node after the junction that names it.

`DestinationPostprocessor` attaches the destination to the last node whose objects intersect a way carrying a
`destination` tag — the junction node before the manoeuvre. The manoeuvre's own node intersects the link,
which usually carries no destination tag, so the record and the manoeuvre end up on different nodes.

## Goals / Non-Goals

**Goals:** the manoeuvre that words a sign carries the sign's text; the placement, the kind, the names and the
direction of the manoeuvre stay untouched; no record is invented.

**Non-Goals:** changing which node a manoeuvre is placed on, changing `DestinationPostprocessor`, and any
consumer-side mapping — the step model publishes whatever the description carries.

## Decisions

1. **Copy the reference, do not move it.** `CarryDestination(decidedAtNode, node)` adds the preceding node's
   `DestinationDescriptionRef` to the manoeuvre's node when that node has none, and leaves the source node's
   record in place. Moving it would take the text off the node a surface may still render for the leg that
   ends there.
2. **The manoeuvre's own node wins.** The check for an existing `DestinationDescription` comes first: a link
   that names its own destination keeps it. The rule only fills a gap, so it cannot change a route whose data
   already reaches the manoeuvre.
3. **Three call sites, one helper.** `HandleDirectMotorwayEnter` (now taking the previous node) and the two
   placements inside `HandleMotorwayLink` all carry; the leave is left out on purpose — its node is the one
   the record was already found on.
4. **Shared reference, not a copy.** The description ref is shared, so the text is stored once and both nodes
   read the same record; `RouteDescription::Node` already holds shared refs for every other description.

## Risks / Trade-offs

- A consumer that renders every node's destination would now see the text twice (on the junction node and on
  the manoeuvre). Accepted: the step model publishes one step per manoeuvre, and the alternative is a
  manoeuvre that words no sign.
- The rule keys on "the previous node", which is the decision node for these placements only. A change in the
  placement order would need the rule revisited; the measurement that found the shape (A 45 → A 40 at Kreuz
  Dortmund-West) is in the test case's comment.
