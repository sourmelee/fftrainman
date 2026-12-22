# FFSeraph, FFOracle and FFSmith — who is authoritative for what

*Added 2026-09-22 from the FFOracle side as a documentation-only note (no FFSeraph code,
build, README, HANDOFF or version file was changed; the FFSeraph integrator may link or
fold this into its own docs). Full version:
`../../FFOracle/docs/architecture/repository_relationships.md`.*

The workspace holds three repositories:

| Project | Role |
|---|---|
| **FFOracle** (`../FFOracle`, `sourmelee/FFOracle`; formerly the "FFL/FFD Toolkit", repository `ffl-ffd-analysis` and folder `../Python` until 2026-12-22) | Source of truth for recovered behaviour: raw-format decoding, reverse engineering, the ARM oracle (original `libjniproxy.so` routines run under Unicorn), executable Python reference models, synthetic acceptance vectors, retail census, conversion / baking, contradiction tracking. |
| **FFSmith** (`../Engine`) | Experimental / reference runtime and broad gameplay prototype. Proves that field, events, cutscenes, menus, battles, audio and saves can run natively; its historical approximations are **not** evidence of original behaviour. |
| **FFSeraph** (this repo) | The intended final production engine: FFSmith's proven breadth where valid + FFOracle's recovered mechanics + a clean native architecture. |

**Rules for FFSeraph work**

1. Before reverse engineering a system, check FFOracle's spec (`../FFOracle/docs/formats/*.md`;
   the battle system is `battle_resolution.md` and `battle_scripts.md`). Systems marked
   HIGH / ARM there were executed from the original binary and matched byte for byte —
   implement them rather than re-deriving them.
2. Acceptance: FFOracle's redistribution-safe vectors (`../FFOracle/tests/fixtures/*_vectors.json`,
   schema notes in `../FFOracle/docs/development/conformance_vectors.md`) are the
   language-independent contract; the Python models in `../FFOracle/ffd/` are the readable
   reference.
3. If FFSeraph's own evidence contradicts FFOracle, the Android original decides: report it
   so it can be re-checked with the oracle and logged in
   `../FFOracle/docs/reverse_engineering/contradictions.md`.
4. Evidence hierarchy: Android machine behaviour (ARM oracle) > Android decompile >
   Android retail data > Mobile > FFV > inference. FFSmith and FFSeraph implementations are
   evidence that an implementation works, never of what the original did.

Information flow: original evidence → FFOracle discovery → executable model → ARM / corpus
verification → portable vectors + spec → FFSmith reference and/or FFSeraph production
implementation → retail / story regression.

## Update 2026-09-28 — the combat execution path is closed

FFOracle now specifies and ARM-verifies the whole normal combat path, so FFSeraph should not
reverse engineer any of it:

* **Action layer** — `../FFOracle/docs/formats/battle_resolution.md` §8.9: the action stack and
  `ChrActionExec`'s 22 action ids, `ChrActionStart` (party commands, pass by pass),
  `ChrActionAttack` (swings, **Cover**, the **counter stance**), the magic chain
  (`ChrActionMagic` → `MagicUse` → `PlayMagicEffect`, **Reflect**, **Runic**),
  `EneActionStart` → `ChrActionEnd` (monster turns), **Backup**, **`CheckCounter`**, and the
  death / transform / swap / self-destruct actions. §8.9.9 splits gameplay from presentation.
* **Escape / Run** — §8.10: a hold-to-run frame counter (no chance roll), the ambush debt, the
  blockers, phase 5, the escaped result bit, **no rewards**, plus the encounter-initiative roll.
* **Acceptance** — `../FFOracle/tests/fixtures/action_oracle_vectors.json`
  (schema `fforacle.battle.action/1`): whole actions and escapes run frame by frame through the
  original `BattleScadule`; consuming them from another language is described in
  `../FFOracle/docs/development/conformance_vectors.md`.
* **Migration classifications** (PORT / KEEP / REIMPLEMENT / MERGE / DISCARD / STILL-NEEDS-RE),
  including the FFSmith behaviours now known to be obsolete:
  `../FFOracle/docs/development/migration_notes.md`.
* Still open in this area (do not guess): **Fusion**, chain explosion (magic special 11, unused
  in retail) and **Auto-battle** — `../FFOracle/docs/reverse_engineering/unresolved_questions.md` 1e.
