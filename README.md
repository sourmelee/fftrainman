# FFTrainman v0.0.1

Independent private preservation engine for Final Fantasy Legends Mobile (DoJa).
Foundation only: no playable Mobile chapter; verification is scoped per contract.

FFSeraph ancestry is pinned to `1bd8a167f6db156dbc6bfe638437e4542802e084`.
FFOracle research is pinned to `b913dbefd22cb44987d5195b772adb431a9007ab` in
`sourmelee/ffl-ffd-analysis`. Neither upstream repository is modified.

Portable C++17, Windows first, SDL2 behind a hardware-independent renderer.
Japanese and original episodic behavior default; English and continuous mode are
planned options. Android restoration is opt-in. The latest recoverable DoJa release
of each chapter is canonical, with documented earlier differences preserved.

See the [build instructions](docs/trainman/BUILD.md), [charter](docs/trainman/CHARTER.md),
[provenance rules](docs/trainman/PROVENANCE.md), [roadmap](docs/trainman/ROADMAP.md),
and [original JVM oracle design](docs/trainman/ORACLE.md).
The [baseline README](docs/FFSERAPH_BASELINE_README.md) describes FFSeraph only.
Historical launchers, reports and Android tests are provisional reference material.
The [native container inspector](docs/trainman/IMPORTER.md) validates explicit local
JAR/JAM/SP inputs without executing or extracting them. A playable chapter, native
MFi playback and general gameplay oracle adapter remain pending.
Supplied local retail materials were inventoried and exercised through
the original JVM oracle; see [results and gaps](docs/trainman/MOBILE_INVENTORY.md).
Retail files and captured screens stay local and must never be committed.

The first native Mobile contract, [seeded RNG](docs/trainman/RNG_VERIFICATION.md),
has been compared directly with original bytecode. This narrow result does not
establish gameplay parity, handset timing or the rest of Java's Random API.

[Audio recovery research](docs/trainman/AUDIO.md) confirms the Android OBB's leftover
MFi bank is incomplete against the recovered Mobile set. Native sound-bank and MFi
structure inspection, [event decoding](docs/trainman/MFI_EVENTS.md) and
[bounded loop dispatch](docs/trainman/MFI_DISPATCH.md) are available. Tempo mapping,
note routing, instrument handling and synthesis remain pending.
