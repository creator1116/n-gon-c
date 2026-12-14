# Updating the C port to a new n-gon release

The port tracks n-gon release by release, unit by unit (a tech, gun, mob spawner, method of m / b / powerUps /
simulation / mobs, engine function, level or level device, lore chapter, the save system).

1. Put the new release's files in a folder: all of js/*.js, lib/matter.min.js, index.html, style.css.
2. `python3 tools/ngon_update.py report <that folder>` writes UPDATE_REPORT.md: every unit that is NEW, CHANGED
   since the C version was ported (with its diff and the C function to update), or REMOVED, biggest first.
3. Regenerate the table-driven parts from the new files (they need no hand porting):
   tools/gen_tech_ref.py (tech names / static descriptions), tools/gen_tech_desc.py (live descriptions;
   verify with tools/check_tech_desc.js), tools/gen_lore.js (lore sentences; verify with tools/check_lore.js),
   tools/gen_field_ref.py, tools/gen_subway.py.
4. Port the remaining units by hand, then `python3 tools/ngon_update.py mark <folder> <unit>` for each, or
   `mark <folder> all-unchanged` for the units the release did not touch. The ledger (tools/port_ledger.json)
   then records what the C was ported from, so the NEXT release's report lists only what changed since.
5. Run the suite (make headless && ./ngon_headless) and the checks in AUDIT_TURN319.md.
6. Re-measure: `python3 tools/measure_port.py <folder> --json tools/port_measure.json` gives per-file gameplay and
   drawing % and the PROJECT totals (`--units FILE.js` for the per-unit list; the method is in the script's header). The
   generators (tools/gen_level_decor.js, tools/gen_level_layers.py, ...) regenerate from the release too.
7. Screen the enemies: `python3 tools/audit_mob_units.py` ranks every spawn.js mob type by how far its C port's
   vocabulary (mob methods called, numbers, colours) is from the JS; `python3 tools/js_vs_c.py --do NAME` prints a
   unit's JS beside its C for reading. A high score means "read this one"; a low one is not a proof (turn 344).

What cannot be automated: translating new gameplay JavaScript into C. A translator would produce code that compiles
and behaves differently; this port's checks exist because hand porting is the only way it stayed faithful.

Current state (turn 320): the ledger holds reference/ngon-baseline (the version the C was ported from);
reference/ngon-latest is the uploaded release. UPDATE_REPORT.md lists the work: ~220 changed + 50 new techs,
111 changed + 33 new mob spawners, ~80 bullet / gun units, ~55 player units, ~40 power-up units, ~320 level units,
the new save system and Matter's Query.rayAny.
