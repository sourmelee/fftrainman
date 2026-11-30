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
All current FFTrainman M-VERIFIED and SHARED-VERIFIED coverage is zero.

Keep raw inputs, screenshots, decompiles, game strings, tables and trace dumps local.
Review even synthetic fixtures for accidentally copied content. Metadata and hashes
may be tracked only without embedded game payloads or personal paths.
Historical images in the exact baseline were discovered during review; upload of
that ancestry is held pending resolution of the user's no-assets constraint.
