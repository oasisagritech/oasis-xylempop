# XylemPop: 3D-printable parts

Logger box and padded branch clamp. Fit the piezo disc (nominal 20 mm) in the fixed jaw with coupling gel; close with an elastic band over the hooks.

**Status:** CAD available: drafted in OpenSCAD and rendered to STL. Not sliced, printed or fit-checked.

Source: `xylempop.scad` (OpenSCAD 2021.01 or later). Board and sensor sizes are nominal: measure yours and edit the source before printing.

| File | Size X × Y × Z (mm) | Solid volume, before (cm³) | Revision 3 (cm³) | Saved |
|---|---|---|---|---|
| `stl/box-base.stl` | 129.8 × 94.8 × 34.4 | 60.4 | 57.2 | 5% |
| `stl/box-lid.stl` | 129.8 × 94.8 × 5.35 | 25.9 | 25.7 | 1% |
| `stl/jaw-sensor.stl` | 56 × 34 × 16 | 19.7 | 15.3 | 22% |
| `stl/jaw-back.stl` | 56 × 34 × 16 | 21.4 | 17.1 | 20% |
| **All** | | 127.4 | 115.2 | 10% |

**Revision 3 (2026-12-18).** Logger box: the lid-post ears now end in a 55-degree corbel instead of running to the bed, with the shared revision 3 soft edges (rbox_soft, post_ear); lid softened. Jaws: the top lands slope away from the unchanged groove lips, two teardrop channels run through the body, rounded corners and softened band hooks. Hole sizes and positions, seats, fits and overall sizes are unchanged (checked with `parts_check.json` and the shared checker); about 10% less plastic overall. Status is unchanged: CAD only, not sliced or printed.

## Printing

- Stage 1, bench and demo: PLA+, indoors only. It softens at about 55–60 °C: never outdoors or in a barn, and never left in a parked vehicle or closed trunk in a warm climate.
- Stage 2, field trial, once the geometry is settled: ASA for sun and barns, or PETG for shade. Set `material_profile` to `ASA_FIELD` or `PETG_FIELD` and export again; the STL files are `PLA_BENCH`.
- Guide: https://oasisagritech.org/designs/print-guide/

3D view: https://oasisagritech.org/designs/xylempop/

Licence: CERN-OHL-P-2.0 (hardware).
