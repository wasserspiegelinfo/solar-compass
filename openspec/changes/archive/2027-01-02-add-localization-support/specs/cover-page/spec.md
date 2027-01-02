# Spec Delta

## MODIFIED Requirements

### Requirement: Current or next light window
The cover SHALL select the current/next available photographic light window by UTC instant: current is `[start, end)`, next is the earliest `start > selected`; unavailable/invalid windows are skipped and displayed times MUST use the active display locale's formatting. Display formatting MUST be presentation-only and MUST NOT affect selection. Selection MUST be host-tested for exact boundaries and DST transitions.

#### Scenario: Inside a window
- **WHEN** the selected instant is within `[start, end)` of an available window
- **THEN** the cover shows that window’s title and time range

#### Scenario: Exact boundary
- **WHEN** the selected instant equals a window’s start or end instant
- **THEN** start is treated as inside the window and end is treated as outside, selecting the next window if one remains

#### Scenario: DST transition and next window
- **WHEN** the selected local time is on a DST transition day or before an available window
- **THEN** selection uses the resolved UTC instant and shows the correct next available window’s title and start time

#### Scenario: Loading or schedule error
- **WHEN** the day schedule is loading or has an error
- **THEN** the cover shows an explicit loading or schedule-unavailable label and does not show a false no-light-window state

#### Scenario: No available windows after successful calculation
- **WHEN** a successful day calculation finds no current or later available window
- **THEN** the cover shows the explicit no-light-window state
