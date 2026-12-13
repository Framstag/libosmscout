# Design

## Context

`RouteStepBuilder::GenerateNextRouteInstruction(previous, last, coord, abscissa)` collects the description's
steps from `previous` up to `previousDistance + CollectWindowMeters` (400 m) and then picks the first collected
step whose `distanceFromStart` exceeds the position's distance. Because `WayNamePostprocessor` and
`WayTypePostprocessor` describe nearly every node, that first step is usually a name or a way type, and the
hint is the next described node — 50 m after a turn, for instance.

## Goals / Non-Goals

**Goals:** the step and its hint name manoeuvres the driver acts on; the behaviour of a short route and of the
existing cases is unchanged.

**Non-Goals:** the set of kinds that counts as a manoeuvre is not widened or narrowed (a `start` and a `target`
already count), and no distance/window constant is retuned — the window becomes the *first* look, not the limit.

## Decisions

1. **`IsManoeuvre` is the one predicate.** `informative` and `unknown` are facts, not manoeuvres; every other kind
   is. The step selection, the follower selection and the arrival fallback all use it.
2. **`FirstManoeuvreAfter(steps, meters)` is strictly after.** A manoeuvre that shares the passed node's
   position is behind the position: the live guidance advances node by node, so the node it stands on must not
   be re-announced as the next instruction.
3. **The window doubles until a manoeuvre is found or the route ends.** `CollectWindowMeters` remains the first
   look (so a dense part of a route costs one collection); a long leg without a manoeuvre extends it, capped by
   the remaining distance to the route's end. Without the cap the collector would be called with a distance
   beyond the route, and without the extension the arrival replaced a real manoeuvre 5 km ahead.
4. **One extra collection for the hint.** When the first look did not reach the step ahead plus the announce
   window (`NextNextWindowMeters`), a second collection extends the range so the follower can be found; the
   follower is then the next manoeuvre, not the next described node.
5. **The arrival fallback reads `collected.steps.back()`.** The previous index bookkeeping no longer carries a
   meaning once the window is variable.

## Risks / Trade-offs

- A route whose next manoeuvre lies far away collects more nodes than before; the doubling bounds it to
  logarithmic collections and the collector stops at the route's end.
- A very long leg now publishes the distant manoeuvre with a large remaining distance instead of the arrival.
  That is the intent: the arrival is the last manoeuvre, not the next one.
