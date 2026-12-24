# Spec Delta

## Purpose

The route description's own nodes: which node carries which description, and which descriptions a manoeuvre
carries when the client reads it without a map.

## ADDED Requirements

### Requirement: A motorway manoeuvre carries the destination it was decided at

A motorway enter description and a motorway change description SHALL carry the destination description of the
node the manoeuvre was decided at, when the node the manoeuvre is placed on carries none. A destination the
manoeuvre's own node carries SHALL be kept unchanged. No destination description SHALL be created where no
source node carries one.

#### Scenario: A motorway change through a link carries the signposted destination

- **GIVEN** a route whose motorway change is placed on the link node, and whose preceding node carries the
  destination of the way the change leads onto
- **WHEN** the description's instruction postprocessor has run
- **THEN** the node carrying the change SHALL carry that destination
- **AND** the published step for the change SHALL report the same text

#### Scenario: A destination on the manoeuvre's own node wins

- **GIVEN** the same route, whose link node carries a destination of its own
- **WHEN** the description's instruction postprocessor has run
- **THEN** the manoeuvre SHALL carry its own node's destination
- **AND** the destination of the node it was decided at SHALL NOT appear on it

#### Scenario: A way without a destination tag yields no record

- **GIVEN** the same route whose ways carry no destination tag
- **WHEN** the description's instruction postprocessor has run
- **THEN** the manoeuvre SHALL still be placed
- **AND** its node SHALL carry no destination description
- **AND** the published step SHALL report no destination rather than an empty one

#### Scenario: An enter onto a motorway carries the destination of the way it leads onto

- **GIVEN** a route that enters a motorway from an ordinary road
- **WHEN** the description's instruction postprocessor has run
- **THEN** the node carrying the enter SHALL carry the destination of the motorway it leads onto
