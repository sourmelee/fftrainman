# Mobile walking audit

The original JAR and FFOracle at `b913dbefd22cb44987d5195b772adb431a9007ab`
agreed on all 3,438 checks in the Chapter3 field-character run. This included 96
animation ID cases, 24 synthetic drawing sequences, 42 synthetic action cases
and 3,276 action or frame checks across three sampled maps. The run used FFOracle's
offline DoJa stubs with seed 1 and the `fieldchr` parts `ids,draw,action,choose`
with `--n 96 --maps 3` and the default case seed.

A separate check compared the animation index over time and the frame counter
for four walking directions at speed values 8, 16, 24 and 32. For each combination,
32 calls to the original `a.d()V` were compared with FFOracle's `Picture.tick`
and `anim.frame_at`. All 512 observations agreed. These calls consumed zero RNG
draws. The JAR and scratchpad hashes matched before and after the checks.

| Input | SHA-256 |
| --- | --- |
| Mobile JAR | `83bca60ee71ab558e5b700f1abf6971b2e2bd87675ac911bf31e40410a811eb7` |
| Chapter3 scratchpad | `1b78a67543ff365e810a05438de3fdd136790be8202a0c693a85e4aee4169123` |

Bytecode inspection confirmed that the clock consumes elapsed duration before
incrementing by speed. An apparent disagreement in the decompile's loop comparison
is a decompiler artifact. The running bytecode compares the current frame to the
loop endpoint itself, as FFOracle does. FFOracle's local documentation and module
docstring now explain this order. The model code required no change.

The earlier FFTrainman preview selects baked frames by the four movement ticks
of each tile step. That preview cadence is provisional and outside the successful
Java comparison. The check did not establish handset input or display timing.
