# Native local container inspector

Contract: `doja/import/container-v1`. Evidence: **M-ASSET** for the supplied resource
set, plus synthetic parser regressions. This is not a Mobile behavior verification
claim. The existing seeded RNG contract retains its separate M-VERIFIED scope.

## Available now

Portable C++17 readers validate the selected JAR/JAM pair and scratchpad containers,
retain decoded resources in memory, and expose per-resource validity information.
They never execute Java, follow descriptor URLs, extract files, convert resources,
patch scratchpads or write to the source files. Nothing is auto-imported at startup.
Windows paths use the wide-character entry point; synthetic Unicode-path checks pass.

From the repository, after a Release build:

```powershell
.\build\foundation\Release\fftrainman.exe --inspect-mobile ..\Mobile\Final_Fantasy_Legends.jar ..\Mobile\Final_Fantasy_Legends.jam ..\Mobile\Scratchpads
```

The supplied directory includes a damaged Online sound resource, so this command
correctly returns failure for the complete set. It does not repair or discard it.
The diagnostic probe can inspect an individual scratchpad or return a detailed
partial-recovery report for an explicit list:

```powershell
.\build\foundation\Release\trainman_import_probe.exe --sp ..\Mobile\Scratchpads\Chapter3.sp
python -B tools/trainman/verify_mobile_import.py --oracle ../FFOracle --mobile ../Mobile --probe build/foundation/Release/trainman_import_probe.exe --output local/import-differential
```

Probe exit zero means the container structure could be inspected; it can still
contain invalid resources. Inspect `valid`/`resources_valid`. The application command
returns failure when any selected resource is invalid. No incomplete set is labelled
fully validated. Detailed resource names/checksums are local diagnostics.

## Checked format and limits

This initial profile accepts the supplied descriptor version 1.7.0, FFL application,
`008 0` parameters, 240x320 presentation, scratchpad bodies of 800,000 bytes (a phone's) up to 4 MiB
(chapters rebuilt by FFOracle; an extension of FFTrainman, no phone holds them) plus 64-byte
dump headers, and class-file major 46. Other profiles are not established by this
work. JAR class validation checks signatures/version and entry integrity, not complete
Java bytecode semantics. CP932 display titles remain uninterpreted; required numeric
and profile fields are read without a platform charset dependency.

The ZIP reader supports stored/DEFLATE entries and checks local/central agreement,
entry ranges, overlap, decoded lengths and CRC32. Unsupported features such as ZIP64,
encryption, data descriptors and multipart archives are rejected. Only flat ASCII
scratchpad resource names and safe relative ASCII ZIP names are accepted. Duplicate
names, traversal and absolute-path forms are rejected even though no extraction occurs.

The small native raw DEFLATE decoder uses checked bit reads and bounded output,
supporting stored, fixed-tree and dynamic-tree blocks, overlapping matches and exact
stream termination. Format reference: [RFC 1951](https://www.rfc-editor.org/rfc/rfc1951).
It introduces no new downloaded library or runtime dependency.

Default caps are 8 MiB per archive input, 512 ZIP/directory entries, 4 MiB per decoded
resource, and 16 MiB decoded JAR contents. The combined retained scratchpad output
has a separate 16 MiB cap; directory output is capped at 64 KiB. Nested archives must
contain exactly one member named `0` and are constrained by the directory's declared
resource length before decoding. At most 64 scratchpads are accepted in one request.
These are allocation limits, not a measured total resident-memory guarantee; inputs,
metadata and transient buffers add overhead. Console memory tuning remains pending.

Invalid container indexes fail the import. Invalid individual resource ZIPs are
isolated with an error and empty output. Unlike FFOracle's recovery-oriented parser,
the native runtime reader never substitutes invalid compressed bytes as raw content.
Uncompressed resources use their declared length, excluding unused final padding.
Version-6 and version-8 scratchpads are not rewritten or silently made compatible.

## Validation and known gap

The reviewed aggregate [execution record](contracts/doja-import-v1.json) records input
hashes, probe digest and per-dump counts. Across the six supplied scratchpads:

- 30 JAR entries and 21 class headers validate.
- 169 valid resources agree with pinned FFOracle/Python ZIP by name, declared/decoded
  length and CRC32, with zero unexpected mismatches.
- Online `snd.dat` has no valid ZIP end record and is rejected as a resource.
- All six final raw resources exclude padding according to the directory length field.
- All eight source-file SHA-256 identities are unchanged after validation.

Length/CRC comparison is not cryptographic byte-for-byte proof and does not establish
gameplay correctness. This verification does not run the original game. FFOracle
stays at `b913dbefd22cb44987d5195b772adb431a9007ab`, read-only.

Synthetic regressions cover independent Python ZIP/zlib generators, stored/fixed/
dynamic DEFLATE, multiple blocks, truncation at every byte of a sample ZIP, bad
checksums/headers, invalid streams, resource limits, duplicate/unsafe names, compressed
directories, damaged-resource isolation, descriptor checks and the application API.
They require no retail files. This is not exhaustive fuzzing or a general ZIP validator.
Windows Release validation passes all three CTest groups and 17 Python tests with
both native probe/application paths supplied. Python 3.8+ is optional for building
the C++ targets and required for running the importer regression group.

Next: semantic decoding of recovered resources, explicit version conversion with
provenance, per-chapter readiness, and launcher integration before native gameplay.
