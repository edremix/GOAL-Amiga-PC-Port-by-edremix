# European data snapshot

The included data pack and roster source snapshot are dated 10–11 November 2026. They describe a curated set of 32 European clubs and selected FIFA World Cup 2026 referees. This is not a live feed or an official ranking. Player profiles are editorial estimates calibrated for Goal!, not official game ratings. Source URLs are included in `rosters-source.json`; the referee source is the official FIFA match-official list in `referees.csv`.

`Datenpaket.csv` contains team names, original kit palette/muster values, player display names and editorial profiles, and referee display labels. It contains no disk image, extracted game sector, executable or memory snapshot.

To regenerate the exact CSV and the local edition patch, follow [Build from source](../../Documentation/Build-from-source.md). The scripts consume the builder's own imported IPF files. They extract the nine TMS data files into a private folder and write all generated disk data and the patch outside the repository. `disk-layout.json` records only file names, offsets and lengths needed to extract those files; it contains no disk bytes.

To update the roster snapshot later, refresh the source list and verify the source URLs before changing the snapshot date. The game does not fetch current data automatically.
