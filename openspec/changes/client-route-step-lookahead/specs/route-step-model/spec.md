# Spec Delta

## Purpose

The client library's model of a route's manoeuvres, and the builder that turns a live position into the step
that lies ahead of it.

## ADDED Requirements

### Requirement: The step ahead is the next manoeuvre of the route

Live guidance SHALL publish the first manoeuvre after the position in route order, not the first route node that
carries any description. The look-ahead SHALL begin at a fixed window ahead of the position and extend until a
manoeuvre is found or the route ends. A manoeuvre at the position's own distance SHALL count as behind it.

#### Scenario: A described node is not the manoeuvre ahead

- **GIVEN** a position at the start of a route whose next manoeuvre is a turn 400 m ahead, and described nodes at
  300 m and 350 m that carry only a name and a way type
- **WHEN** the next instruction is generated
- **THEN** the step SHALL be the turn
- **AND** it SHALL carry the turn node's distance from the start
- **AND** its remaining distance SHALL be the distance to that turn

#### Scenario: A manoeuvre beyond the window is still found

- **GIVEN** a motorway leg whose next manoeuvre, the leave, lies 5 km ahead, with described nodes in between
- **WHEN** the next instruction is generated
- **THEN** the step SHALL be the motorway leave
- **AND** it SHALL NOT be the arrival

#### Scenario: A passed manoeuvre is not the step ahead

- **GIVEN** a position at a manoeuvre's own distance
- **WHEN** the next instruction is generated
- **THEN** the step SHALL be the manoeuvre after it

### Requirement: The hint is the next manoeuvre of the route

The hint SHALL be the next manoeuvre beyond the step ahead, when it lies within the announce window of that
step. A described node between the two SHALL NOT become the hint, and a manoeuvre outside the window SHALL NOT
be published as one.

#### Scenario: A roundabout's exit is the hint before the ring

- **GIVEN** a position before a roundabout enter, whose exit is the manoeuvre after it
- **WHEN** the next instruction is generated
- **THEN** the step SHALL be the roundabout enter
- **AND** the hint SHALL be the roundabout leave with its exit ordinal

#### Scenario: A described node between two manoeuvres is not the hint

- **GIVEN** a turn 400 m ahead, described nodes after it, and a second turn 560 m ahead
- **WHEN** the next instruction is generated
- **THEN** the hint SHALL be the second turn

#### Scenario: A follower beyond the window yields no hint

- **GIVEN** a manoeuvre 5 km ahead whose follower lies 1 km after it
- **WHEN** the next instruction is generated
- **THEN** the step SHALL carry no hint
