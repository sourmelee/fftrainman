# FFTrainman development rules

Read HANDOFF.md first and update it, CHANGELOG.md and VERSION with each change set.
Version PATCH freely; ask the user before a MINOR or MAJOR bump.
Work only in FFTrainman. FFSeraph and FFOracle are read-only sources unless the user separately authorizes edits.
Preserve the agreed pinned ancestry; never mirror-push, force-push, import tags, or add source branches.
Never commit game JAR/JAM/SP files, decompiled game source, extracted assets, saves, or retail trace dumps.
Inherited source behavior is provisional A-FALLBACK; Android tests cannot establish Mobile verification.
Images in Git show only FFTrainman's own interface; captures with game graphics or logos stay local (owner rule, all repositories, 2026-12-22).
Record edition, source revision, contract, inputs, outputs, RNG consumption, timing and limitations for evidence.
Do not mark M-VERIFIED without actual original Mobile execution and recorded harness limitations.
Use portable C++17 and a hardware-independent renderer, SDL2 on Windows first.
Keep Android restoration opt-in. Japanese and original episodic behavior are defaults.
The user's permission for Android-retained Mobile audio is conditional on a complete Mobile audio set. The current OBB bank fails that condition (docs/trainman/AUDIO.md); do not activate audio fallback without completeness evidence or new user instructions.
Build and run synthetic contracts before committing foundation changes. Do not run inherited launchers or import scripts without reviewing their external effects.
