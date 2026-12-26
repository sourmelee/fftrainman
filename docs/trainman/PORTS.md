# Portable player builds

These are test builds of the FFTrainman Mobile player. No game files, external audio bank or desktop chapter rebuilder are included. Back up saves before testing. Copy your own chapter .sp files and Final_Fantasy_Legends.jar into the game directory under the root below. Keep the supplied font beside the executable. Settings and saves go in saves under the same root.

| Target | Root and startup |
| --- | --- |
| macOS 11+, Apple silicon and Intel | Extract the whole archive into a writable folder and run FFTrainman.command there. The universal binary is ad hoc signed, without notarization. |
| Windows ARM64 | Extract and run FFTrainman.cmd. |
| Linux ARM64 | Extract and run FFTrainman.sh. SDL2 is bundled. |
| ROCKNIX R36S | Extract into the Ports folder. Keep FFTrainman.sh beside the FFTrainman directory and launch from Ports. |
| FreeBSD 14+, amd64, i386 and arm64 | Install the system SDL2 package and run ./FFTrainman.command. |
| New 3DS and New 2DS | Copy the 3ds folder onto the SD card. Use 3ds/FFTrainman and launch the 3DSX. |
| Switch | Copy switch/FFTrainman to the SD card. Launch the NRO in application mode. |
| Wii U | Copy wiiu/apps/FFTrainman to the SD card. Launch the RPX. |
| Vita | Install FFTrainman.vpk and use ux0:data/FFTrainman/game for data. The font is in the VPK. |
| PS3 | Install the test package. The root is /dev_hdd0/game/FFTR00001/USRDIR. Back up files before changing the package. |
| PS4 | Install the test package. The root is /data/FFTrainman. |
| Xbox 360 | Copy the FFTrainman directory to a writable volume. Place game beside default.xex and launch that executable. |
| Android ARM and Intel | Install the debug APK for your CPU. Start once to create the game directory under Android/data/org.fftrainman.player/files. Copy the files there using adb push, then reopen. |

Android packages have temporary debug keys. Back up app files before uninstalling or changing builds. A different signing key prevents an in-place upgrade. Android here is a deployment target only. The game uses the Mobile MFi synth on every platform.

## Controls

Use arrows to move, Enter to confirm, C and X for the left and right phone keys, Q and E for pages, Escape for the pause menu and P for battle pause. The Android strip sends the same keys. On an SDL controller use the D-pad, A for Enter, X and B for the soft keys, shoulders for pages and Start for pause. Letters follow SDL mappings and can differ from printed labels.

During name entry, use Backspace or C to delete. Select OK with Enter or press End, Shift+Enter or controller Y. Move up from No to Yes and confirm. To keep the starting name, press Enter, Up, Enter.

## Build and verification

The separate PS3, PS4 and Xbox 360 workflow uses the open SDKs and SDL platform drivers from FFSeraph commit 00ab0ca.
Use these packages only on homebrew-capable hardware. Each has a separate title identifier from FFSeraph.

Run the Portable player builds workflow to make test artifacts without a release. For a local Unix build, install CMake, Ninja, Bash and SDL2 development files and run `bash tools/trainman/build-port.sh native` from the repository root. See .github/workflows/ports.yml for the SDKs, pinned FFSeraph build helpers and environment for each target.

Build success checks the toolchain and packaging. On hardware, check the whole 240 by 320 image and soft labels, select and accept a name, walk and turn with the D-pad, test pause and sound, then save, quit and reload. Record the device, commit and result. The debug builds have no emulator or hardware certification.
