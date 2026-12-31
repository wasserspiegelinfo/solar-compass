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

### Current/next light-window selection
Read `appController.windows` and ignore unavailable entries. Parse `startTime`
and `endTime` (`HH:MM`) to minute-of-day, compare with `selectedMinute`: show the
window containing the selected minute as current (title and `start – end`),
otherwise the earliest available window starting after the selected minute as
next (title and start time), and otherwise a translated no-light-window label.
Use the same four window id titles/colors as the main screen. Since core marks
midnight-crossing windows unavailable, no midnight wrapping is needed; invalid
or missing times are skipped safely.

### Cover reset action
Add a `CoverActionList` with `enabled: !appController.startupLocationRequired &&
!appController.liveMode` and one `CoverAction` calling
`appController.resetToNow()`. Use a verified theme icon (`icon-cover-refresh` or
sibling's `icon-s-sync`; confirm on device); if no suitable icon renders, the
action is optional and may be omitted, but the spec currently includes it and
the device check must verify it.

### Localization and docs
Translate all new strings in `harbour-solarcompass-de.ts` using formal *Sie*;
refresh both tracked catalogs; ensure zero `unfinished` and a clean build leaves
them unchanged. Update README/packaging notes with cover behavior, activation
snapshot limitation, no KeepAlive, and unchanged `Permissions=Location`.

## Risks / Trade-offs

- [Cover snapshot ages while left open on home screen] -> Refresh on cover
  activation and app resume; document limitation; no false per-minute claim.
- [Small cover text clipping] -> Compact labels/font sizes and verify both
  cover sizes on device.
- [Window selection edge cases near exact start/end or DST] -> Use inclusive
  minute comparisons and skip invalid/unavailable entries; verify live/scrubbed
  and polar/no-window cases on device or fixture state.
- [Cover activation hook accidentally starts a timer] -> Guard startup/live state
  and rely on `LiveSession::shouldRunTimer()` while inactive; verify no timer
  runs while minimized.
- [Theme icon availability] -> Check device theme assets and verify action
  rendering; fallback/omit action only if required and keep spec aligned.
- [Qt 5.6.3/Silica compatibility] -> Use existing cover/label/action patterns
  from sibling app and no newer Qt APIs.
