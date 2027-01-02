# Third-Party Notices

## solunatus 0.2.0

The solar position formulas in `src/vendor/solunatus/` and the embedded city
database in `data/urban_areas.json` are extracted from the `solunatus` crate
version 0.2.0 (https://github.com/FunKite/solunatus), licensed under the MIT
License. The extracted code has been reduced and patched for this project
(clamping, pole/zenith guards, strict azimuth normalization, sub-second
precision, and removal of unused modules).

Copyright (c) 2025 Michael A. McLarney

The full MIT license text is included in `LICENSE-SOLUNATUS`.

## World Magnetic Model 2025 (WMM2025)

The geomagnetic declination coefficients in `core/src/declination/wmm2025.rs`
are from NOAA NCEI's `WMM2025.COF` coefficient file (released 2024-12-17),
developed by the US National Geospatial-Intelligence Agency (NGA) and the UK
Defence Geographic Centre (DGC) and distributed by NOAA NCEI and the British
Geological Survey (BGS). WMM source code and data are works of the United States
Government and are not subject to copyright protection in the United States; they
are public domain. The model is valid for the UTC interval 2025-01-01 through
2029-12-31 and assumes height above the WGS84 ellipsoid. See NOAA NCEI's World
Magnetic Model documentation and the WMM2025 technical report.
