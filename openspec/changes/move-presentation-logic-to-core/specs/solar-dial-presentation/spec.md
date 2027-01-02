# Spec Delta

## ADDED Requirements

### Requirement: Core-owned dial geometry
The dial SHALL obtain day sky arc, window wedge, normalized bearing, and star-exclusion geometry from platform-neutral core DTOs. QML SHALL keep only Canvas drawing, polar-to-pixel placement, radii, padding, colors, labels, and localized center text; visual results MUST remain equivalent in English and German.

#### Scenario: Dial paints from core geometry
- **WHEN** the main dial renders sun above or below the horizon, partial or polar arcs, wrapped windows, or southern-hemisphere paths
- **THEN** the same arc, wedge, star, and marker positions appear as before using core-provided start azimuths, signed sweeps, valid flags, and membership results

#### Scenario: No domain angle math in QML
- **WHEN** the dial source is checked offline
- **THEN** it contains no azimuth normalization, signed-sweep computation, polar-arc reason logic, or window-delta clamping; only drawing/layout math and precomputed fields remain

#### Scenario: Theme and resize redraw unchanged
- **WHEN** the dial is resized or the ambience/theme changes
- **THEN** labels, wedges, sun glyph, needle, and day/night sky redraw identically without domain recomputation in QML
