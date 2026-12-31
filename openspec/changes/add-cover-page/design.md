# Design

## Context

See `proposal.md` for motivation. `harbour-solarcompass.qml` currently has no
`cover:` binding, so Sailfish shows the generic `Default cover`. The controller
already exposes `startupLocationRequired`, `locationName`, `dateText`,
`timeText`, `liveMode`, `hasSun`, `sunAzimuth`, `sunElevation`,
`sunBelowHorizon`, `dayLoading`, `dayError`, `windows`, and sunrise/sunset
properties. The live timer is stopped when the application becomes inactive
(`onApplicationActiveChanged(false)` calls `stopLiveTimer()`), so a plain cover
binding freezes at the last live snapshot when minimized. The sibling
`sailfish-app` cover uses `Nemo.KeepAlive` `BackgroundJob` for network refresh,
whose minimum slot is 5 minutes; solar live values change per minute, so that
dependency does not provide per-minute accuracy and is not selected here.

## Goals / Non-Goals

**Goals:**
- Real, offline Silica cover with useful at-a-glance content and safe no-location
  state.
- Small, minimal controller hook for cover activation refresh; no new
  dependencies, permissions, persistence, or background jobs.
- German translations, packaging, docs, and device verification.

**Non-Goals:**
- Per-minute background updates while the cover stays open; KeepAlive/libkeepalive.
- Canvas compass-dial rendering in the cover; cover action beyond Jump to Now.
- New core/FFI calculations or changed live-mode timer semantics.
- Showing raw coordinates or storing new cover state.

## Decisions

### Text-based Silica cover
Add `qml/cover/CoverPage.qml` as a `CoverBackground` with vertically arranged
`Label`s and a `CoverActionList`. Show app name, location name, date/time,
live/scrubbed mode, sun summary, and current/next window with a small color
swatch. Reuse the existing window title/format mapping and palette colors
consistent with `CompassPage.qml`/`CompassDial.qml`; keep the layout simple
enough for both cover sizes and Qt 5.6.3/Silica 1.0. A Canvas mini-dial is
rejected as too crowded in small cover sizes.

Wire `cover: Qt.resolvedUrl("cover/CoverPage.qml")` in
`harbour-solarcompass.qml` and add the file to `harbour-solarcompass.pro`
`DISTFILES`.

### Snapshot + activation refresh, no KeepAlive
Add `Q_INVOKABLE void refreshLiveForCover()` to `SolarController`. It returns
immediately when startup is unresolved or `liveMode()` is false; otherwise it
calls the existing `applyLiveCurrentEpoch(QDateTime::currentMSecsSinceEpoch(),
false)`, which updates date/minute/sun and requests a day computation only when
the local date changed. Because `m_liveSession.appActive` is false while
minimized, `scheduleLiveTimer()` will not leave a background timer running.

`CoverPage` calls `refreshLiveForCover()` when `status === Cover.Active` and in
`Component.onCompleted` if already active. Scrubbed state is therefore preserved,
and live mode refreshes to the activation moment. The snapshot can age while the
cover stays open; this is explicitly accepted to avoid `libkeepalive` complexity
and misleading per-minute background claims. Returning to the app retains the
existing live resume refresh.

### No-location and loading/unavailable states
When `startupLocationRequired` is true, show app name plus a translated `Choose
a location` placeholder and omit sun/window data so Berlin defaults, zeros, or
stale calculations are never presented. When a location is resolved, show
`dayLoading`/`dayError` or `hasSun`/sun values explicitly; avoid showing zero
azimuth/elevation when sun data is unavailable.

### Current/next light-window selection by UTC instant
The FFI `FfiBoundary` already carries `instant_utc_ms` for window start/end and
`FfiSunResult.resolved` carries `instant_utc_ms` for the resolved selected time.
Extend `WindowUiData`/`windowsVariant()` to expose `startEpochMs`/`endEpochMs`
(cast to `qlonglong` before `QVariant`), and expose the resolved selected UTC
milliseconds (for example `selectedEpochMs`) from `SolarController`, updated
with sun/minute state. Do not compare `HH:MM` display strings.

Add a Qt-free helper in `src/solarstate.h/.cpp` (the existing host-test seam)
that selects the cover window from the selected UTC instant and available
window boundaries:
- current when `start <= selected < end` (explicit half-open `[start, end)`),
- otherwise the earliest available window with `start > selected` as next,
- invalid boundary/epoch pairs and unavailable windows are skipped.
Host-test deterministic exact start/end boundaries, a spring-forward/fall-back
DST transition, and no-window cases via `state_smoke`. Cover display keeps the
local `HH:MM` strings from controller only for presentation.

Precedence for the cover window row: while `dayLoading` is true show a loading
label; when `dayError` is non-empty show an explicit schedule-unavailable label;
only after a successful calculation with no current or later window show the
translated no-light-window state. An empty `windows` array during a request must
not be misreported as “no light window”.

### Cover reset action
Add a `CoverActionList` with `enabled: !appController.startupLocationRequired &&
!appController.liveMode` and one `CoverAction` calling
`appController.resetToNow()`. Use a verified theme icon (`icon-cover-refresh` or
sibling's `icon-s-sync`; confirm on device) and keep the action required in the
spec. Activating it resets in place without foregrounding the app, disables the
action immediately when `liveMode` becomes true, and leaves the live timer
stopped until normal foreground resume (`shouldRunTimer()` remains false while
inactive).

### Localization and docs
Translate all new strings in `harbour-solarcompass-de.ts` using formal *Sie*;
refresh both tracked catalogs before the final commit. The German catalog must
have zero `unfinished` entries; the source template intentionally keeps
`unfinished` entries. Verify after the final clean build that both tracked
catalogs are unchanged. Update README/packaging notes with cover behavior,
activation snapshot limitation, no KeepAlive, and unchanged
`Permissions=Location`.

## Risks / Trade-offs

- [Cover snapshot ages while left open on home screen] -> Refresh on cover
  activation and app resume; document limitation; no false per-minute claim.
- [Small cover text clipping] -> Compact labels/font sizes and verify both cover
  sizes, including long German labels, on device.
- [Window selection boundary/DST errors] -> Select by UTC instants with `[start,
  end)`, add host-tested exact-boundary and DST cases, and skip invalid data.
- [Loading/error state misreported as no light window] -> Apply explicit
  loading/error/no-window precedence and never infer no-window from empty
  `windows` mid-request.
- [Polar day/night/twilight states] -> Use existing core fixtures (Longyearbyen
  `2026-06-21` always-above, `2026-12-21` always-below, `2026-02-10` twilight
  with morning blue only, plus exact-pole `no_daily_extremum`) and verify on
  device that solstice covers show no-light-window while twilight shows the
  available blue window and localized main-screen reason labels.
- [Cover activation hook or reset action starts a timer or foregrounds app] ->
  Guard startup/live state, verify action resets in place without foregrounding,
  and use the existing `live_timer_start` trace to confirm no timer while
  minimized.
- [Theme icon availability] -> Check device theme assets and verify action
  rendering; keep the action required and use a verified theme icon.
- [Qt 5.6.3/Silica compatibility] -> Use existing cover/label/action patterns
  from sibling app and no newer Qt APIs.
