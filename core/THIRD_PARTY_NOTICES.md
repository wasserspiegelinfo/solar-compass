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
