# Spec Delta

## Purpose

The client library's language-agnostic model of a route's manoeuvres, and the collector that turns one route
description into one step per manoeuvre.

## ADDED Requirements

### Requirement: A node that carries more than one manoeuvre publishes the strongest one

Where more than one manoeuvre hook reports a manoeuvre for the same route node, the published step SHALL
describe the strongest of them. The ranking SHALL be start and target above informative, informative above
roundabout enter and leave, roundabout above motorway enter/change/leave, motorway above turn, and turn above
name change.

#### Scenario: An entry onto a motorway through a link is the entry

- **GIVEN** a route node that carries a direction change and a motorway enter, as the instruction postprocessor
  places them where the route joins a motorway through a link
- **WHEN** the node's step is published
- **THEN** its kind SHALL be the motorway enter
- **AND** the step SHALL carry the entry's own values, including the reference of the motorway it leads onto
- **AND** it SHALL carry the signposted destination of that way

#### Scenario: The strongest manoeuvre wins even when a turn is reported first

- **GIVEN** the same node, whose turn hook fires before its motorway-enter hook
- **WHEN** the node's step is published
- **THEN** the step's kind SHALL be the motorway enter
- **AND** it SHALL NOT be the turn

### Requirement: The derived kind follows the same ranking as the hooks

Where no hook reports a manoeuvre for a route node and the kind is derived from the descriptions the node
carries, the derivation SHALL rank them as the hooks do.

#### Scenario: Deriving the kind agrees with the hook

- **GIVEN** a route node that carries both a turn and a motorway manoeuvre description
- **WHEN** no hook reports a manoeuvre and the kind is derived from the descriptions
- **THEN** the derived kind SHALL be the motorway manoeuvre, not the turn

#### Scenario: A single manoeuvre keeps its kind

- **GIVEN** a route node that carries exactly one manoeuvre
- **WHEN** its step is published
- **THEN** its kind SHALL be that manoeuvre's kind
