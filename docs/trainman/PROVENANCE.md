# Evidence rules

| Code | Meaning |
| --- | --- |
| M-VERIFIED | Compared with original Mobile execution, with limitations recorded |
| M-STATIC | Established through Mobile bytecode analysis |
| M-ASSET | Established through recovered Mobile resources |
| M-RECONSTRUCTED | Reconstruction from partial Mobile evidence |
| SHARED-VERIFIED | Independently verified in both editions |
| A-FALLBACK | Provisional Android inheritance or optional restoration |
| HYPOTHESIS | Plausible but unverified |
| ENHANCEMENT | Deliberate departure from original behavior |
| UNKNOWN | Insufficient evidence |

Apply classifications to subsystems, functions, opcodes and assets where practical.
Each record needs an edition, chapter/build identity, source revision or local hash,
contract identifier, method, result, limitations and reproducible test reference.
No blanket promotion of inherited code or neighboring routines is permitted.

All inherited implementation and fixtures default to A-FALLBACK for Mobile purposes.
New foundation infrastructure is UNKNOWN as evidence of game behavior.
The native `doja/rng/rand-v1` routine has M-VERIFIED evidence within the precise
seeded JVM scope described in [RNG_VERIFICATION.md](RNG_VERIFICATION.md). This
classification does not extend to other RNG APIs, callers or any gameplay subsystem.
All SHARED-VERIFIED coverage remains zero.
The native container inspector has M-ASSET evidence against the supplied recovery
set; [IMPORTER.md](IMPORTER.md) records format checks, comparisons and limitations.
Resource readability does not promote game behavior to M-VERIFIED.
Native sound-bank/MFi structure checks and Android audio coverage also have M-ASSET
evidence; [AUDIO.md](AUDIO.md) records the incomplete Android set and playback limits.
[MFI_EVENTS.md](MFI_EVENTS.md) records first-pass native event framing against a
pinned independent parser. This remains M-ASSET, without original Soundlib execution.
[MFI_DISPATCH.md](MFI_DISPATCH.md) records bounded dispatch against an independent
scheduler, also M-ASSET. The separate resolved-note gate primitive has synthetic
tests only; it is not promoted to original-audio verification.
[FIELD_PROTOTYPE.md](FIELD_PROTOTYPE.md) records M-ASSET scene preparation and
provisional collision/timing. Native exploration is not Mobile behavior verification;
offline resource baking, selected avatar and custom inspection notices are explicit.
[FIELD_EVENTS.md](FIELD_EVENTS.md) records narrow M-VERIFIED evidence for seven
field dispatcher operations' compared state/request fields and message bank/string
resolution. The event runner, activation, scheduler, SDL layout and silent sound
request handling do not inherit that classification.
[NATIVE_ASSETS.md](NATIVE_ASSETS.md) records M-ASSET native decoding of maps, chip
attributes, tilesets, pictures, field animations, character sets and text, compared
item by item with FFOracle's models. Natively built scenes match the offline preparer
except for documented choices: member-name tags (MEDIUM), skipped unresolvable
messages and thresholded text (ENHANCEMENT).
[MENU.md](MENU.md) records M-ASSET menu labels/layout and original-slot reference
data. Native menu navigation, rendering and Config remain prototype choices;
menu behavior has no original-execution differential verification. The local
snapshot does not import canonical party progression into the field simulation.
The original JVM smoke and FFOracle RNG checks in MOBILE_INVENTORY.md establish
reference readiness only; no native FFTrainman routine was compared or promoted.

Keep raw inputs, screenshots, decompiles, game strings, tables and trace dumps local.
Review even synthetic fixtures for accidentally copied content. Metadata and hashes
may be tracked only without embedded game payloads or personal paths.
The exact baseline contains historical report images. Following the user's completion
of the import, their presence was verified on private `main`; this is inherited
history, not permission to add further game imagery or retail payloads.
