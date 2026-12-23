# Proposal

## Why

`InstructionPostprocessor` places a turn on every node whose geometry turns and that has a usable exit. Inside
a motorway link run that has already received its enter or change, a bend of the ramp is the same decision a
second time: the bend's node carries the destination record the manoeuvre already words, and a turn placed
there replaces "A 40 towards Essen" with a bare instruction on every surface that reads the step model, because
only a motorway manoeuvre words a sign. Measured on the A 45 → A 40 link at Kreuz Dortmund-West: a
`MOTORWAY_CHANGE` at 13.0 km worded "A 40 towards Essen", then a `TURN` at 13.3 km carrying the same record and
wording nothing; the same shape sits at 10.1/10.7 km, and on another route of the same import it suppressed the
motorway enter altogether.

## What Changes

- A turn SHALL NOT be described on a node that lies on a motorway link run which has already produced its
  manoeuvre **and** carries a destination description. The link run's own enter or change SHALL remain the
  instruction for that run.
- A turn on such a run that inherits no destination record SHALL keep its description: a fork inside a link is
  a decision the driver may still need.
- A turn off the link run — an ordinary junction, before the run decided anything, or after the run ended —
  SHALL be described as before.
- The demo `Demos/src/RouteSteps.cpp` SHALL print one route's description nodes beside the published step
  model, which is how the placement above is read without a device.

## Capabilities

### New Capabilities

- None.

### Modified Capabilities

- `route-description`: a motorway link run is one instruction; a bend of the link that carries the manoeuvre's
  own destination record is not described a second time.

## Impact

Affected files and modules:

- `libosmscout/include/osmscout/routing/RoutePostprocessor.h` — the rule
  `InstructionPostprocessor::SuppressesTurnOnLinkBend` and the per-run flag the caller keeps.
- `libosmscout/src/osmscout/routing/RoutePostprocessor.cpp` — the rule, its call site and the flag's
  maintenance in `Process`.
- `Tests/src/RoutePostprocessorTest.cpp` — the rule's four cases and the guard case.
- `Demos/src/RouteSteps.cpp`, `Demos/CMakeLists.txt`, `Demos/meson.build` — the diagnostic demo and its
  registration in both build systems.

No database, importer, style or file format change: this is a placement rule over the description the
calculation already produces, so no `FileFormatVersion.md` version bump applies. No new dependency. No JNI
signature and no Java source change.

Consumers: every surface that reads the route step model and every caller of `RouteDescriptionPostprocessor`.
