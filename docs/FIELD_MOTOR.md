# Field actor motor and NPC inspection

Current 0.1.87 executes the original chip-zero fallback when a tile plane is
disabled. The actual New Game corridor now progresses beyond the frame 7937
Map 301 actor-motor boundary to **frame 7977 / Map 301 / generation 11 / event 1 /
block 2 / payload 232**, retaining `ShowHelpDialog` opcode `0x76`, packet
`76000000`. No tile plane is fabricated and the help instruction is not
acknowledged. Read [disabled-layer evidence](FIELD_DISABLED_LAYER.md) and the
[0.1.87 validation report](../reports/runtime-continuation-0.1.87.md).

The new evidence comprises **120 ARM cell comparisons, 96 complete ARM motor
chains and seven focused test groups**. All 704 original ARM calls require zero
helper stubs and zero NULL accesses. The earlier 576 motor vectors remain
unchanged; wrapping, attribute planes and motor layer changes retain their
explicit unsupported boundaries.

Historical 0.1.50 adds original stationary jump setup/motor, including the native
signed32 parabola helper, end markers and queue completion. Moving/turning jumps
and their collision check remain explicit boundaries. The actual opening reaches
3817/Map300/event5/block16/payload4902/0x6c. Read [jump evidence](FIELD_ACTOR_JUMP.md).
The0.1.28 inspection checkpoint below is historical.

Historical0.1.45: native speed commands0x25..0x29 and elevated walking let the
actual opening enter Map200 at1616 and Map1 at2254 through pending requests.
Retain2255/Map1/event0/block3/payload44295/opcode0x64, packet6401401000.
[Speed/elevation evidence](FIELD_ACTOR_ELEVATED.md) covers320 ARM cases;
[validation](../reports/actor-elevated-0.1.45.md) covers all28 CTest targets.
The0.1.44 phrase "frequency increment" for command0x25 below was a label error:
original ARM writes the speed word. Historical trace outcomes remain unchanged.

Open `../NPC Preview.cmd`. Arrows/WASD move Sol, Space selects a talk target,
H hides/shows the NPC, P pauses, R resets and Esc closes. This is room501 with
the original event2 header, image19/0 and its field animation entry. It uses
explicit flag1/50=true and flag1/61=false and a prescribed appearance Rand result0.
The status clearly distinguishes selection from dialogue, which is not executed.
The real opening remains at frame659/event3/block3/payload922/opcode0x25.

## Native contracts

`field_motor` ports the supported flat paths of GetAfterPosition and
MoveCharaAction, including the original order: increment elapsed, apply movement,
derive current cell/layer, update animation direction, then advance animation
when actor flag2 and controller enabled permit it. Destination comes from saved
action origin, not the changing current cell. Walk destinations clamp to the map.

Walk pixels advance by differences of signed truncating divisions, clamp to cell
centers at the map edge, then snap on completion. The routine's behavior at zero
duration and after elapsed passes duration is preserved; callers must issue the
next command at the original time rather than treating elapsed as a universal
stop flag. Jump/elevation, wrapping, attribute planes and layer changes refuse
explicitly. Flat keyboard walk/turn/idle setup includes full supported actor
scalar state and animation selection.

Each controller retains its own sequence, float32 phase, rate and enabled bit.
SetAnimeID resets phase; command flag16 restores it when requested. A direction
change preserves phase/rate and honors the animation lock. Exec performs the
original float32 addition; rendering truncates phase for existing key/loop lookup.
This is the scalar controller subset, not general MtxAnm resource allocation.

The geometry-aware FieldActors collision snapshot supplies these destinations
while preserving original slot order. The old no-geometry overload still refuses
unknown moving destinations. The optional NPC fixture uses persistent actor/motor
state for the player and a stationary pattern0/1 NPC, with native waiting/animation
commands. It assumes no active event or input lock and does not invent a global
RNG stream, general MoveCharaAuto or MoveCharaEvent implementation.

Rendering binds the original decoded NPC image to its parsed ANM. It supports the
same unrotated, opaque-color parts as the existing preview and preserves the map's
overhead drawing convention. Flat actor ordering includes the original signed
constant-table depth bias; equal depths put the later actor first, matching
IndexSort's equal-key exchange. Other sort modes/special layer effects are not a
complete original scene renderer. H changes the real appearance predicate and
retains shared image ownership; hidden actors stop occupying their cells.

Space calls original SelectedEvent behavior and applies its conditional look
change, recording trigger0x1e for inspection. Bump checks never invent a talk.
A later integration task is consuming the selected trigger in the owned event
loop and following the original script to supported services. Opus's opening
effect contract is now delivered and reviewed; that implementation takes priority
(see FFSERAPH_BASELINE_HANDOFF.md). No replacement conversation or automatic service acknowledgement
is used here.

## Evidence

`tools/export_motor_arm_vectors.py` uses FFOracle's read-only ARM harness against
the pinned binary `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
All576 reference cases execute native helper chains with no prescribed callees.
The NULL guard requires zero low-address accesses; unexpected callees fail.
192 cases also execute full keyboard SetCharaCommand/SetCharaAction before the
destination/motor calls. Compare all50 actor words, destination, running result,
animation sequence, phase and rate. Synthetic geometry is one8x8 flat layer;
this does not establish unsupported terrain or complete original frame ordering.

Tests add multi-tick completion, stable reserved destination after cell crossing,
unsupported-boundary preservation and float32 rounding.581 motor checks pass.
Eight retail NPC checks cover visible pixels, hidden-scene equality, blocked
approach, talk selection, hidden selection/occupancy and reset. Walking now has62
checks. All10 CTest targets and the Release/retail build pass.

Source in `../Decomp/Functions/libjniproxy_c.c`: SetAnimeID37052, Exec37064,
MoveCharaAction103595, MoveCharaActionOfWalk104435, UpdateCharaAnimeDir104803,
GetAfterPosition105478, GetAfterPositionOfWalk106035, SetCharaAnimeControl106214,
SortIndexOfChara109962 and IndexSort143992. Effect7/72 research remains Opus-owned.

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_walk.exe ../Android/proper_obb --npc on
./build/Release/ffseraph_walk.exe ../Android/proper_obb --npc on --route UUULLU --interact yes --snapshot build/diagnostics/npc-talk.png
# Optional ARM fixture regeneration:
python -B tools/export_motor_arm_vectors.py
```

Reports: `../reports/field-motor-arm.json`, `../reports/field-motor-build.txt`,
`../reports/field-motor-0.1.28.md`. Live keyboard/monitor behavior was not measured.
