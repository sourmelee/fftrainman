# First native Mobile field events — 2026-12-01

The local forest prototype can now inspect the blue save point and display its
recovered Japanese explanation. The native runner evaluates the original command
sequence: a sound request (kept silent), a flag condition, a message wait, then a
flag write after dismissal. Repeating the interaction does not repeat the explanation
until the prototype is reset. These flags live only in memory; no save system is
implemented. The original message's description of saving is not a claim that the
prototype can save.

In the prepared scene, press Right once, Up once to face the save point, then
Enter/Z. Enter/Z advances a page or dismisses the last page. Movement is paused
while a message is open. R resets position and event state. Existing launcher and
movement controls remain available; see [FIELD_PROTOTYPE.md](FIELD_PROTOTYPE.md).

## Native coverage

| Opcode | Implemented scope | Evidence |
| --- | --- | --- |
| 0x00 | Message bank/id decoding and wait/mode request | M-VERIFIED for compared frame fields and field/system bank selection |
| 0x04 | Direct/indirect flag clear, set, toggle; Mobile bank sizes | M-VERIFIED within generated routine cases |
| 0x32 | Frame-wait/mode request | M-VERIFIED request fields; runner timing not verified |
| 0x36 | Decode and count a sound request; no playback | M-STATIC layout; not acoustically or dynamically verified |
| 0x3D | Conditional jump with constant, flag, boolean, variable and immediate references | M-VERIFIED for compared operand/reference combinations |
| 0x3F | Absolute jump request | M-VERIFIED request fields |
| 0x57 | Script-end request | M-VERIFIED request fields |
| 0x6B | Bulk variable writes, Mobile banks 0–5 | M-VERIFIED within generated routine cases |

Everything else is unsupported. In particular there is no event-call stack, map
change, automatic/touch event scheduler, party operation, inventory, battle or
network operation. Unsupported opcodes are rejected before the runner starts a
program. Unsupported reference targets and invalid dynamic indices stop execution
at the affected command. Previously completed commands are not undone.

The runner limits a program to 1,024 commands and an activation to 4,096 executed
commands, including work resumed after message/frame waits. Jump targets must
remain inside the program or exactly at its end. Variable/flag accesses are
bounds checked. Bulk variable writes validate on a copy before updating state.
Presentation accepts acknowledged, non-continuing, untimed paged messages; other
message modes are explicitly rejected. No program can run arbitrary native code,
read files, make network calls, or activate Android/audio fallback.

## Original routine comparison

`verify_field_events.py` generates 488 synthetic cases against the user's original
JAR dispatcher `i.b([B[I)V` (decompile identity `class_10.method_482`). It compares
the 17-word output frame, all five Mobile variable/flag banks, both bank-5 variables,
the bank-5 flag word and RNG consumption. All 488 match, with zero RNG draws per
case. Cases exercise bank boundaries, negative Java flag shifts, direct/indirect
operands, signed comparisons, bit conditions and bulk writes. Seven malformed
native probe inputs are also rejected.

Message cases use injected synthetic chapter/system strings to check that the
native bank selector agrees with the original routine. Separately, the original
text-table loader and resolver read the actual recovered save-point explanation;
its UTF-8 hash matches the preparer's field-table text. No game string or command
payload is stored in the repository. Exact source/probe/schedule/text hashes and
the result are in [the evidence record](contracts/doja-field-events-v1.json).

Reproduce from the FFTrainman root, with the supplied local JAR/scratchpad and
decompile directory present:

```powershell
python -B tools/trainman/verify_field_events.py --oracle ../FFOracle --mobile ../Mobile --probe build-field/foundation/Release/trainman_field_event_probe.exe --output local/field-events
```

The runner reads the clean pinned FFOracle checkout, writes Python/JVM outputs only
under `local/`, and checks hashes of all source inputs before/after. The comparison
loads original routines without starting the game loop, modifying scratchpad bytes
or upconverting resources. FFOracle's DoJa stubs, reflection and counting RNG are
part of the harness. The synthetic and raw local observations remain ignored.

## Limits of this result

M-VERIFIED applies only to the listed routine requests/state updates and the tested
string resolver. It does not cover original event activation, the full scheduler,
wait timing, typewriter text, native fonts, window graphics, visibility changes,
map collision, menus, saving, sound playback or handset behavior. M7 remains open.

The SDL renderer still uses offline-baked pixels and three-line message pages with
prototype wrapping/layout. Adjacent Enter/Z activation, pause handling and reset are
prototype choices. The selected character and zero-initialized session state are
demonstration state, not canonical chapter progression. The desktop tool's previous
timeout still leaves a manual keyboard session unconfirmed; automatic replay uses
the same interaction handler as keyboard input and tests page/flag timing.
