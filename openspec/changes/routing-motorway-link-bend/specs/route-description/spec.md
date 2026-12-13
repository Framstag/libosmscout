# Spec Delta

## Purpose

The route description's own nodes: which node carries which description, and how many instructions one driving
decision produces.

## ADDED Requirements

### Requirement: A bend of a decided motorway link run is not a second instruction

A turn SHALL NOT be described on a node that lies on a motorway link run which has already produced its enter
or change and that carries a destination description. A turn on such a run without a destination description
SHALL keep its description, and a turn before the run decided anything, after the run ended, or off the link
SHALL be described as before.

#### Scenario: A decided link run keeps one instruction

- **GIVEN** a route whose link run has placed its enter or change, and a node further along the same run that
  turns and carries a destination description
- **WHEN** the instruction postprocessor has run
- **THEN** that node SHALL NOT carry a turn description
- **AND** the run's enter or change SHALL remain the description of that run

#### Scenario: A fork inside the link keeps its turn

- **GIVEN** a node on the same run after the manoeuvre was placed, which turns and carries no destination
  description
- **WHEN** the instruction postprocessor has run
- **THEN** it SHALL carry a turn description

#### Scenario: A node before the run decided keeps its turn

- **GIVEN** a link node whose run has not yet placed an enter or a change
- **WHEN** the instruction postprocessor has run
- **THEN** it SHALL carry a turn description

#### Scenario: A turn off the link run is unaffected

- **GIVEN** an ordinary road node that turns and carries a destination description
- **WHEN** the instruction postprocessor has run
- **THEN** it SHALL carry a turn description

#### Scenario: A turn after the run ended is described

- **GIVEN** a route that leaves a motorway and leaves the link run, whose next node turns
- **WHEN** the instruction postprocessor has run
- **THEN** that node SHALL carry a turn description
- **AND** it SHALL carry the direction change of its own junction
