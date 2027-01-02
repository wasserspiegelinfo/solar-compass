# solar-dial-presentation Specification

## Purpose
Define clear, accessible presentation of the static solar dial so sun state, bearings,
and daylight windows remain readable alongside the live magnetic compass needle.

## Requirements

### Requirement: 30-degree bearing labels
The static dial ring SHALL label bearings every 30 degrees, showing numbers at `30`, `60`,
`120`, `150`, `210`, `240`, `300`, and `330`, while `N`, `E`, `S`, and `W` remain at the
cardinal directions without numeric labels. Cardinal abbreviations (`N/E/S/W`) and `MN`
SHALL remain international in all locales. Numeric labels MUST be visually subordinate
to cardinal labels and remain legible without clipping across dial sizes and ambiences.

#### Scenario: Bearing labels around the dial
- **WHEN** the main dial is rendered
- **THEN** numbers appear every 30 degrees except at the cardinal directions, where only `N`, `E`, `S`, and `W` appear

#### Scenario: Resize and ambience
- **WHEN** the dial is resized or the Sailfish ambience changes between dark and light
- **THEN** all degree and cardinal labels redraw legibly without overlapping or clipping, including theme/color-scheme changes

### Requirement: Distinct sun glyph and color
The solar marker SHALL be drawn as a sun glyph with a disc and short rays, filled yellow
with a contrast outline, instead of a plain dot. Below the horizon it SHALL remain
distinguishable with a dashed or hollow treatment. Static light-window wedges SHALL keep
their existing colors and geometry.

#### Scenario: Sun above horizon
- **WHEN** the selected time has the sun above the horizon
- **THEN** the dial shows a filled yellow sun glyph with a contrast outline at the sun azimuth, recognizable over the colored wedges

#### Scenario: Sun below horizon
- **WHEN** the selected time has the sun below the horizon
- **THEN** the sun glyph is drawn in a dashed or hollow below-horizon style at the sun azimuth without being confused with an active daylight marker

### Requirement: Visual distinction between sun and magnetic needle
The magnetic needle SHALL be visually distinct from the sun marker by shape and color
treatment, using a non-yellow needle with a contrast halo, and MUST NOT rely on color
alone. When the needle and sun glyph are near the same bearing, both SHALL remain
distinguishable.

#### Scenario: Needle over colored wedges
- **WHEN** the magnetic needle points across a golden or blue light-window wedge
- **THEN** its shape and contrast halo keep it visible without resembling the sun glyph

#### Scenario: Needle aligns near the sun
- **WHEN** the magnetic needle and sun glyph point to nearly the same direction
- **THEN** both remain visually distinguishable and the sun glyph is not hidden by the needle

### Requirement: Layer ordering and upright readout
The dial SHALL layer static dial art below the moving needle, the sun glyph above the
needle, and labels and center readout above all moving art. The center azimuth/elevation
readout and cardinal/bearing labels SHALL stay upright and unoccluded while the needle
rotates.

#### Scenario: Needle rotates under readout and labels
- **WHEN** the compass needle rotates to any heading
- **THEN** the center readout and all static labels stay upright, visible, and unoccluded, and the needle appears beneath the sun glyph

### Requirement: Dial visual localization and offline packaging
All new dial visual labels and accessibility descriptions SHALL have real German
translations with zero `unfinished` entries using formal *Sie*, and the visual refresh
MUST work offline with `Permissions=Location` only and no network access.

#### Scenario: German dial labels
- **WHEN** the app runs with German locale
- **THEN** new dial accessibility text and any non-numeric labels are shown in German with no unfinished placeholders

#### Scenario: Offline visual rendering
- **WHEN** the built app renders the refreshed dial
- **THEN** no network permission or online resource is required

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
