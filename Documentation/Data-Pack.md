# GOAL! Amiga PC-Port by edremix

Release 1.0.5 · Data Pack

## Editable team, player and referee data

Windows: edit `Datenpaket.csv` beside the executable. If absent, the embedded European-edition data is used. Android: choose “Datenpaket / Vorlage exportieren” to export a template, edit it, then “Datenpaket importieren”. Invalid packs are rejected without replacing the existing pack. “Standarddaten verwenden” returns Android to built-in defaults and retains an internal copy of the custom file.

Changes affect new games. A changed pack uses the regular original startup, so Direct Play takes longer. Existing saves retain their loaded match data. Data packs do not update themselves from the Internet.

Use UTF-8, semicolons and this first data line: `META;GOALDATA;1`. Lines beginning with `#` are comments. A full template or a subset of TEAM, PLAYER and REF rows is allowed. Keep IDs and original player keys unchanged. Names must use printable ASCII, for example MUELLER instead of Müller. Duplicate IDs, unknown player keys and duplicate resulting player names in a team are rejected. Files are limited to 1 MiB.

## TEAM rows

`TEAM;ID;Name;HomeColour;HomeSecondary;HomePattern;AwayColour;AwaySecondary;AwayPattern`

IDs: 0–31. Team names: up to 19 characters. Colour codes: 0–15; commonly 1 blue, 2 sky blue, 4 white, 7 black, 8 claret, 9 red, 12 yellow, 15 green. Patterns: 0 plain, 1 vertical stripes, 2 hoops, 3 sleeves, 4 halves, 5 diagonal.

## PLAYER rows

`PLAYER;TeamID;OriginalKey;DisplayName;Pace;Stamina;Aggression;Resilience;Passing;Shooting;Tackling;Keeping`

Keys and display names: up to 15 characters. Copy OriginalKey unchanged from the template, even after renaming a player. All eight ratings are 0–99 and are mapped into verified original-game ranges. Player counts, positions and starting-lineup slots remain unchanged.

## REF rows

`REF;ID;DisplayName`

IDs: 0–15. Original fields allow 6–10 characters depending on the slot. Validation reports the exact capacity. Referee behavior values are unchanged.

## Minimal example

```csv
META;GOALDATA;1
TEAM;0;MY CLUB;9;4;1;4;7;0
REF;0;TESTREF
```

This format edits existing names, kit colours/patterns and player ratings. It does not add extra team slots, players or image assets. The included roster research dates are preserved; the 1.0.5 release is not a new roster refresh.
